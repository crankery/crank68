#!/usr/bin/env python3
"""List or extract Apple Pascal files from 140 KiB DOS-order Apple II disks.

    python3 wizdisk.py -l *.dsk
    python3 wizdisk.py -o files *.dsk

Each image gets its own directory. Files are copied verbatim.
"""
import argparse
from pathlib import Path
import struct

BLOCK = 512
ENTRY = 26
# Pascal logical sector number -> sector position in a DOS-order track.
ORDER = (0, 14, 13, 12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1, 15)


def pascal_name(entry, limit):
    length = entry[6]
    name = entry[7:7 + length].decode('ascii')
    if (not 1 <= length <= limit or not name.isprintable()
            or name in ('.', '..') or any(c in name for c in '/\\:')):
        raise ValueError('invalid Pascal filename or volume label')
    return name


def read_disk(path):
    raw = path.read_bytes()
    if len(raw) != 280 * BLOCK:
        raise ValueError('expected a 143360-byte image')
    disk = b''.join(raw[t + s*256:t + s*256 + 256]
                    for t in range(0, len(raw), 4096) for s in ORDER)
    directory = disk[2*BLOCK:6*BLOCK]
    first, end, kind, blocks, count = struct.unpack_from('<3H8x2H', directory)
    if (first, end, kind, blocks) != (0, 6, 0, 280) or count > 77:
        raise ValueError('expected an Apple Pascal directory in DOS sector order')
    volume = pascal_name(directory, 7)
    files = {}
    # The first entry is the volume header. Ignore stale entries after count.
    for i in range(1, count + 1):
        entry = directory[i*ENTRY:(i+1)*ENTRY]
        name = pascal_name(entry, 15)
        start, stop, last = struct.unpack_from('<HH18xH', entry)
        if not end <= start < stop <= blocks or last > BLOCK or name in files:
            raise ValueError(f'invalid directory entry for {name}')
        # Stop is exclusive. The final block may only be partially filled.
        files[name] = disk[start*BLOCK:(stop-1)*BLOCK + last]
        end = stop
    return volume, files


def main():
    parser = argparse.ArgumentParser(description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('images', nargs='+', type=Path)
    parser.add_argument('-l', '--list', action='store_true', help='list only')
    parser.add_argument('-o', '--output', type=Path, default=Path('.'),
                        help='parent directory for extraction')
    args = parser.parse_args()
    for path in args.images:
        try:
            volume, files = read_disk(path)
            target = args.output / path.stem
            print(f'{path.name} [{volume}]')
            for name, data in files.items():
                print(f'  {name:15} {len(data):7,} bytes')
            if not args.list:
                target.mkdir(parents=True, exist_ok=False)
                for name, data in files.items():
                    with (target / name).open('xb') as out:
                        out.write(data)
                print(f'Extracted to {target}')
        except (ValueError, OSError) as error:
            parser.exit(1, f'{path}: {error}\n')


if __name__ == '__main__':
    main()
