# C68 DOS ROM walkthrough

The C68 BIOS contains the DOS shell, SWI dispatcher, and C68FS reader. The
6800 executes the shell and filesystem routines from ROM. The original SRAM
board supplies the filesystem bytes through the `$C000` window. Applications
run from fixed RAM. The BIOS's first ACIA supplies the console byte stream.

## Where to start in the source

| Source | What to read there |
| --- | --- |
| [bios.s](bios.s) | Reset, boot selection, the monitor, ACIA console, and the SWI vector target |
| [dos.s](dos.s) | The shell, flat program loader, descriptor table, and SWI handlers |
| [c68fs.s](c68fs.s) | C68FS mount, pathname lookup, sector mapping, and file reads |
| [c68.ln](c68.ln) | RAM and ROM placement, including the fixed boot entry and vectors |
| [abi.inc](../../../os/c68dos/abi.inc) | SWI call numbers and application address bounds |

The [DOS README](../../../os/c68dos/README.md) gives the public request
layouts and build commands. [FORMAT.md](../../../os/c68dos/FORMAT.md) gives
the exact on-disk offsets.

## From reset to the application

On cold reset, `rst_handler` initializes the console and selects SRAM bank
zero in both windows. During the three startup dots a key enters the monitor.
Otherwise BIOS calls `cfs_mount`, which looks at logical sector 1 for the
`C68F` signature, version 1, and a consistent volume layout. Carry clear
enters `dos_shell`. Carry set goes to `flexboot`. The latter selects page
zero, copies sector 0 into `$0100–$01FF`, and jumps to `$0100`. Its fixed
entry is `$FFC0`. A retained warm-reset signature takes RESET to the monitor.

At the monitor prompt, a standalone `C` requests the C68FS shell and reports
`No C68FS volume` if the mount fails. `F` requests FLEX boot. At the DOS prompt,
`exit` jumps to the monitor.

The shell splits the line at the first space. A bare command is looked up in
`/bin`; a command containing a slash supplies its own filesystem path.
Both kinds of path resolve from the root. The DOS line reader preserves case
and shares the BIOS monitor's echo and editing code. Once the lookup succeeds,
the shell requires a nonempty regular file that fits below `$8000` and loads it
at `$0300`. There is no header, so the first byte is executable. The shell
clears the file slots, saves its stack pointer, sets `dos_active`, and calls
`$0300` with X pointing to the NUL-terminated argument tail in the BIOS line
buffer. The app can consume that tail directly and must copy a pathname into
app RAM before giving it to `OPEN`.

## Fixed RAM, ROM and the bank window

| Address | Role |
| --- | --- |
| `$0300–$7FFF` | Application code, data, SWI requests and I/O buffers |
| `$9B20–$9B27` | BIOS warm-reset signature, NMI state and console line mode |
| `$9B40–$9B65` | BIOS monitor scratch |
| `$9C00–$9CFF` | BIOS line and upload staging buffer |
| `$9D00` onward | `.c68dos` geometry, cached inode, transfer scratch and shell state |
| `$BFFF` downward | Initial fixed shell stack |
| `$C000–$CFFF` | Original board's lower 4 KiB window. The filesystem selects the bank at `$E002`. |
| `$D000–$DFFF` | Second 4 KiB window controlled by `$E003`. The filesystem reader leaves it alone. |
| `$E000–$E0FF` | I/O decode. The first ACIA uses `$E010/$E011`. |
| `$E100–$FFFF` | BIOS and DOS code, ROM data, FLEX boot entry and CPU vectors |

The linker marks `.c68dos` as `NOLOAD`. It reserves RAM without adding
initialized bytes to the ROM image. The filesystem changes the lower bank
latch as it reads. Treat a pointer into `$C000–$CFFF` as valid only for the
current bank. The DOS owns that window while it runs, so applications use
fixed RAM for code and syscall buffers. The ROM has one shared filesystem and
SWI workspace for a single foreground application.

## What a SWI call does

The SWI vector at `$FFFA` reaches `swi_handler` in `bios.s`. With
`dos_active` clear it immediately executes `RTI`. With DOS active it jumps
to `dos_swi`. On entry, `TSX` points X at the first saved byte:

| Offset from X | Saved value |
| --- | --- |
| 0 | Condition code register |
| 1 | B |
| 2 | A, initially holding the call number |
| 3–4 | X, initially pointing at the request |
| 5–6 | PC after the SWI instruction |

The dispatcher saves the frame pointer and decodes the call from saved A.
The handlers validate the argument record and any referenced memory against
`$0300–$7FFF` before accessing it. On success the dispatcher patches saved
A:B with the result and clears the saved carry bit. On failure it stores the
error in saved A, zeroes saved B, and sets saved carry. It preserves the
remaining saved flags, X, and PC. Finally `RTI` resumes the app.

`EXIT` is the exception. It saves the exit status and restores the stack
pointer recorded before the shell's `JSR $0300`. That discards the app's
stack and its SWI frame. A plain `RTS` to the shell is equivalent to status
zero. The shell clears `dos_active` on either return and prints a nonzero
status in hex.

The BIOS uses a separate saved frame for NMI and can resume it through
monitor `R`. If the monitor is used to change the SRAM bank before resuming,
`R` restores the CPU frame only. The bank latch retains the value written
by the monitor.

## From a pathname to file bytes

**OPEN.** `d_open` validates the request and the NUL-terminated
pathname, then calls `cfs_lookup`. Lookup starts at inode 1. For each
component it scans the directory as 32-byte records containing an inode
number and a case-sensitive name. Inode zero marks an unused record.
A match advances the lookup to the child inode. `.` and `..` work because
they are ordinary directory entries. OPEN accepts a regular file and allocates
one of four handles, 3 through 6. Each six-byte slot holds a two-byte inode
number and a four-byte file position. An inode number of zero marks a free slot.

**SEEK and READ.** `d_seek` copies the four offset bytes to the descriptor.
`d_read` reloads that descriptor's inode, uses the descriptor's position to
initialize the shared cursor and calls `cfs_read_file`. The cursor advances
as each byte is copied and goes back into the descriptor on a successful or
short read. The function returns zero at or beyond EOF. If a bad sector comes
after a readable prefix, READ returns that prefix and advances to the bad
sector. The next READ at that position returns the mapping error.

**Mapping a read.** `cfs_inode` copies the inode's type, 32-bit length and
six sector pointers into fixed RAM. After checking the position against EOF,
`cfs_map` uses the low position byte as the byte offset and the next two
bytes as the logical file block:

| File block | Where to get the absolute sector number |
| --- | --- |
| 0–3 | One of the four direct inode pointers |
| 4–131 | Entry `block - 4` in the single-indirect sector |
| 132 onward | With `n = block - 132`, entry `n >> 7` selects a leaf sector and entry `n & $7F` selects its data sector |

Every index entry is a two-byte big-endian sector number. At each step the
reader fetches the pointer before changing banks. It checks that the sector
is within the volume's data area. The Python checker performs the broader
bitmap and ownership checks.

For the smoke test's seek to `$00014BFC`, the file block is `$014B` and the
byte offset is `$FC`. When the lookup returns an absolute sector number
`s`, BIOS writes `s >> 4` to `$E002` and reads from
`$C000 + ((s & $0F) << 8) + $FC`. Four bytes later the cursor wraps to
the next **file** block. The next physical sector is resolved through the
inode again, so this also works for a fragmented file.

**Console and close.** A nonzero READ request on handle 0 blocks for one
byte from BIOS `getc`. WRITE on handles 1 and 2 sends the requested bytes
through BIOS `putc`. Regular files are read-only on the 6800; use the Python
host tool to update the disk image. CLOSE clears the descriptor's inode word.
