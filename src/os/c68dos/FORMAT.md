# C68FS v1

C68FS is an inode filesystem prototype for the C68/C68II. The Python tool is a
reference implementation for creating and inspecting raw disk images on the
host. It uses Python 3.9+ and its standard library on POSIX hosts.

## Make an image

```sh
python3 c68fs.py format disk.img
python3 c68fs.py mkdir disk.img /etc
printf 'Hello from the C68\r\n' > motd.txt
python3 c68fs.py put disk.img motd.txt /etc/motd
python3 c68fs.py ls disk.img /etc
python3 c68fs.py cat disk.img /etc/motd
python3 c68fs.py get disk.img /etc/motd recovered.txt
python3 c68fs.py check disk.img
```

`rm IMAGE PATH` removes a file. `rmdir IMAGE PATH` removes an empty directory.
`put` creates or replaces a regular file. `get` creates a new host file.
`format` requires `--force` to replace an existing image. File transfers are
binary. Relative image paths start at the root, and names are case-sensitive.
Use `--help` or `COMMAND --help` for invocation details.

The default image is 4096 sectors (1 MiB) with 128 inode slots. Use
`format floppy.img --sectors 2880` for a 720 KiB image. Both geometries use
256-byte **logical** sectors. A driver for PC-format 720 KiB disks would
map two logical sectors onto each 512-byte physical sector.

## On-disk layout

All offsets below are zero-based. All multibyte integers are unsigned and
big-endian. Sector numbers are absolute and zero-based. Sector `s` starts at
byte `s << 8` in the raw image. Inode numbers start at 1. A zero block pointer
or directory-entry inode number marks an unused slot. Hex offsets use `$`.

| Logical sector | Contents |
| --- | --- |
| 0 | Reserved for a future boot sector. The formatter clears it and other commands preserve it. |
| 1 | Superblock |
| 2 through just before the inode table | Allocation bitmap |
| Inode table through just before the first data sector | Fixed-size inode records |
| First data sector through end of image | Directory data, regular file data, and indirect blocks |

### Superblock at sector 1

| Offset | Bytes | Field |
| --- | ---: | --- |
| `$00` | 4 | ASCII magic `C68F` |
| `$04` | 2 | Format version, 1 |
| `$06` | 2 | Total sector count, including metadata |
| `$08` | 2 | Inode slot count |
| `$0A` | 2 | First inode table sector |
| `$0C` | 2 | First data sector |
| `$0E` | 2 | Root inode number, 1 |
| `$10` | 240 | Reserved, initialized to zero |

The bitmap occupies `ceil(total sectors / 2048)` sectors. For disk sector
`s`, the bitmap sector is `2 + (s >> 11)`, the byte offset within it is
`(s >> 3) & $FF`, and the mask is `1 << (s & 7)`. A set bit means allocated.
Metadata sectors are allocated. Bits beyond the end of the disk are ignored.

The inode table occupies `ceil(inode count / 8)` sectors. For inode number
`n`, read sector `inode table + ((n - 1) >> 3)` and start at byte
`((n - 1) & 7) << 5`. An inode's type byte doubles as its allocation marker.
The first data sector immediately follows the inode table. On a default image
the bitmap is at sectors 2–3, the table is at 4–19, and data starts at 20.

### Inode record, 32 bytes

| Offset | Bytes | Field |
| --- | ---: | --- |
| `$00` | 1 | Type, 0 free, 1 regular file, 2 directory |
| `$01` | 3 | Reserved |
| `$04` | 4 | Exact byte length |
| `$08` | 8 | Four direct data sector numbers |
| `$10` | 2 | Single-indirect sector number |
| `$12` | 2 | Double-indirect sector number |
| `$14` | 12 | Reserved |

Every index sector holds 128 big-endian 16-bit sector numbers. Densely pack
the pointers in file order, starting with the direct slots, and zero the unused
slots in the inode and index sectors. Initialize reserved bytes to zero. An
empty file has zero block pointers. The last file sector is zero-padded when
written by the host. Readers stop at the inode's exact byte length.

### Map a file block

First reject any byte offset at or beyond the inode's length. Then use the
following mapping with `block = byte_offset >> 8`. The byte offset within the
resulting data sector is the low byte of `byte_offset`.

```text
if block < 4:
    return inode.direct[block]

block -= 4
if block < 128:
    return read_pointer(inode.single, block)

block -= 128
leaf = read_pointer(inode.double, block >> 7)
return read_pointer(leaf, block & $7F)
```

`read_pointer(sector, slot)` reads a sector and takes the 16-bit value at
`slot << 1`. On the 6800, copy the inode fields or the relevant pointer out
before reusing the sector buffer. A lookup needs up to two index reads before
the data read. Double indirection starts at byte 33,792 (`$8400`), so a
roughly 85 KiB Z68 story fits without any special handling. The pointer layout
covers at most 4,228,096 bytes per file, subject to available disk space.

### Directory record, 32 bytes

| Offset | Bytes | Field |
| --- | ---: | --- |
| `$00` | 2 | Child inode number, 0 for an unused record |
| `$02` | 30 | Name, printable ASCII with zero padding. A 30-byte name fills the field. |

Directory contents use the same block mapping as files. A sector holds eight
records. The directory's byte length is a multiple of 32. Skip unused
records and compare each live name exactly up to the first zero or the end
of the field. Names cannot contain `/`. Every directory contains real `.`
and `..` records. In the root, both point to inode 1. Other entries form
a tree with one incoming entry per inode.

## First ROM reader

1. Read sector 1 and validate the magic and version.
2. Read inode 1 and scan its directory records for `etc`.
3. Repeat with the `etc` inode to find `motd`.
4. Read the file inode and send exactly its recorded byte count to the console.

The prototype has regular files and directories. Permissions, timestamps,
hard links, sparse files, and recovery after an interrupted on-device write
are outside v1. Host edits stage changes in memory and publish a complete
replacement image only on success. The host `check` command validates the
directory tree, sector ownership, and allocation bitmap.
