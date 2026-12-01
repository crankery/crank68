# C68 DOS

The C68 BIOS boots C68 DOS when it sees a C68FS v1 SRAM image. The monitor
command `C` runs the same shell. The monitor's `F` command still boots FLEX,
and a cold boot with a FLEX image still takes the FLEX path.

From the repository root:

```sh
make -C src c68dos
make -C src run-c68dos
```

The emulator listens on TCP port 6800 by default. Connect to it from another
terminal with `nc 127.0.0.1 6800` and enter:

```text
c68> z68 /games/zork1.z3
```

This launches the C68 DOS build of the existing Z68 interpreter. It takes a
case-sensitive pathname, runs the story by default and still accepts `RUN VT100`.
The story backend uses 32-bit seeks and two 256-byte cache slots. The DOS port
seeds its default RNG from a local nonce and state because there is no timing
or date service in this ABI. The FLEX build retains its original source of seed
data.

`make -C src test-c68dos` boots the real ROM in the emulator, loads a probe
from `/bin`, and reads across a sector boundary above 64 KiB. It then launches
Z68, plays a command, quits to the shell, and exercises the monitor's `C`
command. The generated image is `build/c68fs.img` here. The emulator receives a
session copy so its exit save does not change the generated image.

## Shell and file I/O

An executable is a flat image linked at `$0300`. The shell searches `/bin` for
bare names or accepts an explicit path. It calls `$0300` with X pointing to the
NUL-terminated argument tail. The shell owns that fixed-RAM string until the
program returns. An app can return by `RTS` or use `EXIT`. The shell discards
the app's file handles on exit. Enter `exit` at the prompt to return to the BIOS
monitor.

C68 DOS currently reads files and directories from the original 1 MiB SRAM
board. The DOS owns the bank latch at `$E002` and uses `$C000–$CFFF` to read
sectors. The ROM contains the shell, SWI dispatcher and filesystem code.
Application code, arguments used by syscalls, and I/O buffers live in fixed
RAM `$0300–$7FFF`. The command tail supplied on launch lives in BIOS RAM, so
copy it into app RAM before using it in an `OPEN` request.

File creation and writes use the Python host tool. The 6800 `WRITE` call
currently supports console output. The shell runs one foreground application
and has four regular-file descriptors. Pipes, redirection, save/restore, and
the 74LS612 board driver are future work.

## SWI ABI

SWI takes the call number in A and a request pointer in X. Carry clear returns
a 16-bit result in A:B. Carry set returns an error code in A and zero in B.
X is preserved. All multibyte fields are big endian. Standard descriptors are
0 for input, 1 for output and 2 for diagnostics.

| A | Call | Request bytes, in order | A:B on success |
|---|---|---|---|
| 1 | OPEN | Path pointer (2) | Handle |
| 2 | READ | Handle (1), buffer pointer (2), count (2) | Bytes read |
| 3 | WRITE | Handle (1), buffer pointer (2), count (2) | Bytes written |
| 4 | SEEK | Handle (1), absolute byte offset (4) | Zero |
| 5 | CLOSE | Handle (1) | Zero |
| 6 | EXIT | Status (1) | Returns to shell |

`READ` returns zero at or beyond EOF. Console input blocks for a byte and
returns one byte for a nonzero request. If a bad sector is encountered after
some data was transferred, the caller receives a short read and its file
position advances by the transferred count. The next read at the bad sector
returns an error. `SEEK` can set a position past EOF. Error codes are
1 invalid request, 2 missing path, 3 wrong file type, 4 bad descriptor,
5 no free descriptor, 6 invalid filesystem metadata, and 7 read-only file.

See [FORMAT.md](FORMAT.md) for the on-disk byte layout and host tool commands.
The [ROM walkthrough](../../hw/roms/c68bios/ROM.md) follows the boot path,
SWI stack frame and filesystem reads through the assembly.
