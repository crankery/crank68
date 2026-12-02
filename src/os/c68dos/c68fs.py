#!/usr/bin/env python3
"""Read and write C68FS v1 images. Run with --help for the commands."""

import argparse
from contextlib import contextmanager
from dataclasses import dataclass
import fcntl
import os
from pathlib import Path
import struct
import sys
import tempfile


SECTOR = 256
MAGIC = b"C68F"
VERSION = 1
ROOT = 1
FILE = 1
DIRECTORY = 2
DIRECT_COUNT = 4
POINTERS = SECTOR // 2
MAX_SIZE = (DIRECT_COUNT + POINTERS + POINTERS ** 2) * SECTOR
SUPER = struct.Struct(">4s6H")
INODE = struct.Struct(">B3xI4HHH12x")
DIRENT = struct.Struct(">H30s")
INDEX = struct.Struct(">128H")


class FSError(Exception):
    pass


def ceil_div(value, divisor):
    return (value + divisor - 1) // divisor


def name_bytes(name):
    if not 1 <= len(name) <= 30 or "/" in name:
        raise FSError(f"invalid name: {name!r}")
    if any(not 32 <= ord(char) <= 126 for char in name):
        raise FSError(f"name must use printable ASCII: {name!r}")
    return name.encode("ascii")


@dataclass(frozen=True)
class Inode:
    kind: int
    size: int = 0
    direct: tuple = (0,) * DIRECT_COUNT
    single: int = 0
    double: int = 0


class Image:
    def __init__(self, data):
        self.data = bytearray(data)
        if len(data) < 2 * SECTOR:
            raise FSError("image is too short")
        magic, version, self.total, self.count, self.table, self.first, root = (
            SUPER.unpack_from(data, SECTOR)
        )
        if magic != MAGIC or version != VERSION:
            raise FSError("expected a C68FS v1 image")
        expected_table = 2 + ceil_div(self.total, SECTOR * 8)
        if (
            len(data) != self.total * SECTOR or not self.count or root != ROOT
            or self.table != expected_table
            or self.first != self.table + ceil_div(self.count * INODE.size, SECTOR)
            or self.first >= self.total
        ):
            raise FSError("invalid filesystem geometry")

    @classmethod
    def format(cls, total=4096, count=128):
        if not 1 <= total <= 65535 or not 1 <= count <= 65535:
            raise FSError("sector and inode counts must be in 1..65535")
        table = 2 + ceil_div(total, SECTOR * 8)
        first = table + ceil_div(count * INODE.size, SECTOR)
        if first >= total:
            raise FSError("image has no room for the root directory")
        data = bytearray(total * SECTOR)
        SUPER.pack_into(data, SECTOR, MAGIC, VERSION, total, count, table, first, ROOT)
        image = cls(data)
        for sector in range(first):
            image.set_used(sector, True)
        image.write_entries(ROOT, [(ROOT, "."), (ROOT, "..")])
        return image

    def used(self, sector):
        return bool(self.data[2 * SECTOR + (sector >> 3)] & (1 << (sector & 7)))

    def set_used(self, sector, used):
        offset = 2 * SECTOR + (sector >> 3)
        mask = 1 << (sector & 7)
        if used:
            self.data[offset] |= mask
        else:
            self.data[offset] &= ~mask

    def inode_offset(self, number):
        if not 1 <= number <= self.count:
            raise FSError(f"inode out of range: {number}")
        return self.table * SECTOR + (number - 1) * INODE.size

    def inode(self, number):
        kind, size, *pointers = INODE.unpack_from(self.data, self.inode_offset(number))
        return Inode(kind, size, tuple(pointers[:DIRECT_COUNT]), *pointers[DIRECT_COUNT:])

    def set_inode(self, number, inode):
        INODE.pack_into(
            self.data, self.inode_offset(number),
            inode.kind, inode.size, *inode.direct, inode.single, inode.double,
        )

    def free_inode(self):
        for number in range(1, self.count + 1):
            if self.inode(number).kind == 0:
                return number
        raise FSError("out of inodes")

    def blocks(self, inode):
        """Return data sectors in file order, followed separately by index sectors."""
        if inode.size > MAX_SIZE:
            raise FSError("inode size exceeds addressing limit")
        data_sectors = []
        index_sectors = []
        seen = set()

        def use(sector, destination):
            if not self.first <= sector < self.total or not self.used(sector):
                raise FSError(f"invalid or free sector referenced: {sector}")
            if sector in seen:
                raise FSError(f"sector referenced twice by an inode: {sector}")
            seen.add(sector)
            destination.append(sector)

        def read_array(pointers, count, visit):
            for sector in pointers[:count]:
                visit(sector)
            if any(pointers[count:]):
                raise FSError("nonzero unused block pointer")

        def read_data_pointer(sector):
            use(sector, data_sectors)

        def read_index(sector, count, visit):
            use(sector, index_sectors)
            read_array(INDEX.unpack_from(self.data, sector * SECTOR), count, visit)

        remaining = ceil_div(inode.size, SECTOR)
        direct = min(remaining, DIRECT_COUNT)
        read_array(inode.direct, direct, read_data_pointer)
        remaining -= direct
        if remaining:
            single = min(remaining, POINTERS)
            read_index(inode.single, single, read_data_pointer)
            remaining -= single
        elif inode.single:
            raise FSError("unexpected single-indirect block")

        if remaining:
            def read_leaf(sector):
                nonlocal remaining
                count = min(remaining, POINTERS)
                read_index(sector, count, read_data_pointer)
                remaining -= count

            read_index(inode.double, ceil_div(remaining, POINTERS), read_leaf)
        elif inode.double:
            raise FSError("unexpected double-indirect block")
        return data_sectors, index_sectors

    def read_inode(self, inode):
        sectors, _ = self.blocks(inode)
        return b"".join(
            self.data[sector * SECTOR:(sector + 1) * SECTOR] for sector in sectors
        )[:inode.size]

    def write_inode(self, number, kind, content):
        """Preflight all space, then reuse old sectors and allocate any extra sectors."""
        if len(content) > MAX_SIZE:
            raise FSError(f"file exceeds {MAX_SIZE} bytes")
        old_data, old_indexes = self.blocks(self.inode(number))
        reusable = old_data + old_indexes
        count = ceil_div(len(content), SECTOR)
        beyond_single = max(0, count - DIRECT_COUNT - POINTERS)
        index_count = int(count > DIRECT_COUNT)
        if beyond_single:
            index_count += 1 + ceil_div(beyond_single, POINTERS)
        needed = count + index_count
        sectors = reusable[:needed]
        for sector in range(self.first, self.total):
            if len(sectors) == needed:
                break
            if not self.used(sector):
                sectors.append(sector)
        if len(sectors) != needed:
            raise FSError("out of data sectors")

        for sector in reusable[needed:]:
            self.set_used(sector, False)
        for sector in sectors:
            self.set_used(sector, True)

        data_sectors = sectors[:count]
        for block, sector in enumerate(data_sectors):
            start = sector * SECTOR
            chunk = content[block * SECTOR:(block + 1) * SECTOR]
            self.data[start:start + SECTOR] = chunk.ljust(SECTOR, b"\0")

        available_indexes = iter(sectors[count:])

        def write_index(pointers):
            sector = next(available_indexes)
            padded = pointers + [0] * (POINTERS - len(pointers))
            INDEX.pack_into(self.data, sector * SECTOR, *padded)
            return sector

        direct = tuple((data_sectors[:DIRECT_COUNT] + [0] * DIRECT_COUNT)[:DIRECT_COUNT])
        overflow = data_sectors[DIRECT_COUNT:]
        single = write_index(overflow[:POINTERS]) if overflow else 0
        overflow = overflow[POINTERS:]
        double = 0
        if overflow:
            leaves = [
                write_index(overflow[start:start + POINTERS])
                for start in range(0, len(overflow), POINTERS)
            ]
            double = write_index(leaves)
        self.set_inode(number, Inode(kind, len(content), direct, single, double))

    def entries(self, number):
        inode = self.inode(number)
        if inode.kind != DIRECTORY:
            raise FSError(f"inode {number} is not a directory")
        if inode.size % DIRENT.size:
            raise FSError(f"misaligned directory inode: {number}")
        entries = {}
        for child, raw in DIRENT.iter_unpack(self.read_inode(inode)):
            if not child:
                continue
            name = raw.rstrip(b"\0").decode("ascii", errors="replace")
            name_bytes(name)
            if name in entries:
                raise FSError(f"duplicate name in directory {number}: {name!r}")
            entries[name] = child
        return entries

    def write_entries(self, number, entries):
        content = b"".join(DIRENT.pack(child, name_bytes(name)) for child, name in entries)
        self.write_inode(number, DIRECTORY, content)

    def lookup(self, path):
        number = ROOT
        for name in filter(None, path.split("/")):
            name_bytes(name)
            child = self.entries(number).get(name)
            if child is None:
                raise FSError(f"no such path: {path}")
            number = child
        if path.endswith("/") and self.inode(number).kind != DIRECTORY:
            raise FSError(f"not a directory: {path}")
        return number

    def parent(self, path, allow_trailing_slash=False):
        if allow_trailing_slash:
            path = path.rstrip("/")
        prefix, _, name = path.rpartition("/")
        if name in ("", ".", ".."):
            raise FSError(f"expected a file or directory name: {path!r}")
        name_bytes(name)
        number = self.lookup(prefix)
        return number, name, self.entries(number)

    def put(self, path, content):
        directory, name, entries = self.parent(path)
        number = entries.get(name)
        if number is not None:
            if self.inode(number).kind != FILE:
                raise FSError(f"not a regular file: {path}")
            self.write_inode(number, FILE, content)
            return
        number = self.free_inode()
        self.write_inode(number, FILE, content)
        entries[name] = number
        self.write_entries(directory, ((child, key) for key, child in entries.items()))

    def mkdir(self, path):
        directory, name, entries = self.parent(path, allow_trailing_slash=True)
        if name in entries:
            raise FSError(f"path already exists: {path}")
        number = self.free_inode()
        self.write_entries(number, [(number, "."), (directory, "..")])
        entries[name] = number
        self.write_entries(directory, ((child, key) for key, child in entries.items()))

    def remove(self, path, kind):
        directory, name, entries = self.parent(path, allow_trailing_slash=kind == DIRECTORY)
        number = entries.get(name)
        if number is None:
            raise FSError(f"no such path: {path}")
        if self.inode(number).kind != kind:
            expected = "directory" if kind == DIRECTORY else "regular file"
            raise FSError(f"expected a {expected}: {path}")
        if kind == DIRECTORY and self.entries(number).keys() - {".", ".."}:
            raise FSError(f"directory is not empty: {path}")
        self.write_inode(number, 0, b"")
        del entries[name]
        self.write_entries(directory, ((child, key) for key, child in entries.items()))

    def check(self):
        """Check allocation ownership and walk the directory tree from inode 1."""
        claimed = set(range(self.first))
        kinds = {}
        for number in range(1, self.count + 1):
            inode = self.inode(number)
            if inode.kind == 0:
                if inode != Inode(0):
                    raise FSError(f"free inode has live fields: {number}")
                continue
            if inode.kind not in (FILE, DIRECTORY):
                raise FSError(f"unknown inode type: {number}")
            kinds[number] = inode.kind
            data, indexes = self.blocks(inode)
            for sector in data + indexes:
                if sector in claimed:
                    raise FSError(f"sector belongs to multiple inodes: {sector}")
                claimed.add(sector)
        for sector in range(self.total):
            if self.used(sector) != (sector in claimed):
                raise FSError(f"bitmap disagrees with sector ownership: {sector}")

        if kinds.get(ROOT) != DIRECTORY:
            raise FSError("missing root directory")
        pending = [(ROOT, ROOT)]
        visited = set()
        while pending:
            number, parent = pending.pop()
            if number in visited:
                raise FSError(f"cycle or multiple links to inode: {number}")
            if number not in kinds:
                raise FSError(f"directory references missing inode: {number}")
            visited.add(number)
            if kinds[number] == DIRECTORY:
                entries = self.entries(number)
                if entries.pop(".", None) != number or entries.pop("..", None) != parent:
                    raise FSError(f"bad dot entries in directory: {number}")
                pending.extend((child, number) for child in entries.values())
        if visited != kinds.keys():
            raise FSError("unreachable inodes")
        return len(visited), len(claimed)


@contextmanager
def locked_parent(path):
    # The directory stays stable when the image inode is replaced.
    fd = os.open(path.parent, os.O_RDONLY)
    try:
        fcntl.flock(fd, fcntl.LOCK_EX)
        yield
    finally:
        os.close(fd)


def atomic_write(path, data, *, overwrite=True):
    # Commit only a complete image. A failed command leaves the old image intact.
    if not overwrite and path.exists():
        raise FSError(f"already exists: {path}")
    temp = tempfile.NamedTemporaryFile(dir=path.parent, delete=False)
    temp_path = Path(temp.name)
    try:
        with temp:
            temp.write(data)
            temp.flush()
            os.fsync(temp.fileno())
        if overwrite:
            os.replace(temp_path, path)
        else:
            os.link(temp_path, path)
    finally:
        temp_path.unlink(missing_ok=True)


def run(args):
    command = args.command
    path = Path(args.image).resolve()
    if command == "format":
        image = Image.format(args.sectors, args.inodes)
        with locked_parent(path):
            atomic_write(path, image.data, overwrite=args.force)
        return

    if command in {"put", "mkdir", "rm", "rmdir"}:
        content = None
        if command == "put":
            with open(args.host, "rb") as source:
                content = source.read(MAX_SIZE + 1)
        with locked_parent(path):
            image = Image(path.read_bytes())
            image.check()
            if command == "put":
                image.put(args.path, content)
            elif command == "mkdir":
                image.mkdir(args.path)
            else:
                image.remove(args.path, FILE if command == "rm" else DIRECTORY)
            atomic_write(path, image.data)
        return

    image = Image(path.read_bytes())
    if command == "check":
        inodes, sectors = image.check()
        print(f"OK: {inodes}/{image.count} inodes, {sectors}/{image.total} sectors in use")
        return
    number = image.lookup(args.path)
    inode = image.inode(number)
    if command == "ls":
        for name, child in image.entries(number).items():
            if name not in (".", ".."):
                entry = image.inode(child)
                print(f"{child:5d}  {entry.size:8d}  {name}" +
                      ("/" if entry.kind == DIRECTORY else ""))
        return
    if inode.kind != FILE:
        raise FSError(f"not a regular file: {args.path}")
    content = image.read_inode(inode)
    if command == "cat":
        sys.stdout.buffer.write(content)
    else:
        atomic_write(Path(args.host).absolute(), content, overwrite=False)


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    commands = parser.add_subparsers(dest="command", required=True)
    format_cmd = commands.add_parser("format", help="create a blank image")
    format_cmd.add_argument("image")
    format_cmd.add_argument("--sectors", type=int, default=4096)
    format_cmd.add_argument("--inodes", type=int, default=128)
    format_cmd.add_argument("--force", action="store_true", help="replace an existing image")
    commands.add_parser("check", help="verify directory tree and sector allocation").add_argument("image")
    for command, help_text in (
        ("ls", "list a directory"),
        ("mkdir", "create a directory"),
        ("put", "import or replace a regular file"),
        ("get", "extract a regular file to a new host file"),
        ("cat", "write a regular file to stdout"),
        ("rm", "remove a regular file"),
        ("rmdir", "remove an empty directory"),
    ):
        sub = commands.add_parser(command, help=help_text)
        sub.add_argument("image")
        if command == "put":
            sub.add_argument("host")
        if command == "ls":
            sub.add_argument("path", nargs="?", default="/")
        else:
            sub.add_argument("path")
        if command == "get":
            sub.add_argument("host")
    try:
        run(parser.parse_args())
    except (FSError, OSError) as error:
        parser.exit(1, f"c68fs: {error}\n")


if __name__ == "__main__":
    main()
