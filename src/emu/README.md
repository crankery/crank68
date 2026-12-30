# crank68 emulator

Build with `make`; run tests with `make test`.

Per-instruction tracing is off by default. Pass `--trace` to keep the recent
instruction trace in the emulator's diagnostic ring buffer. From `src`,
`make run TRACE=1` enables it for a system session. Breakpoint and error
snapshots remain available without continuous tracing.

The CPU runs as fast as the host permits by default. Pass `--throttle` to
limit it to roughly 1 MHz, or use `make run THROTTLE=1` from `src`.
The CPU still pauses when a TCP console is disconnected.

The emulated IO board uses slot 1, matching the corrected 74LS139 decode in
the board schematic: ACIA 1 at `$E010/$E011`, ACIA 2 at `$E014/$E015`,
PIA 1 at `$E018–$E01B`, and PIA 2 at `$E01C–$E01F`. The first ACIA is the
console. The board's slot comparator is configurable on hardware; the
emulator uses slot 1.

The SRAM card provides 1 MiB (two 512K × 8 chips), mapped through two
independent 4 KiB windows:

| CPU addresses | Write-only page latch | Page values |
| --- | --- | --- |
| `$C000–$CFFF` | `$E002` | `$00–$FF` |
| `$D000–$DFFF` | `$E003` | `$00–$FF` |

Both windows address the same storage, so selecting the same page aliases
its contents. The physical image offset is `page * 4096 + window_offset`.
Latch bit 7 selects the chip; bits 0–6 select one of its 128 pages.
Latch reads return `$FF`. SRAM and both latches start at zero for a new
emulator process; CPU reset does not clear them.

Add `--sram-image flex.sram` to your usual emulator command, for example:

```sh
build/bin/emu --load ../hw/roms/mikbug2/mikbug2_trim.bin@E100 --sram-image flex.sram
```

An existing image must be exactly 1,048,576 bytes. A missing image starts
with cleared SRAM and is created on exit. The file contains all 256 pages
in page-number order, without headers or latch state. It is saved when the
emulator exits with Ctrl-] or stops its execution loop (including caught
CPU errors). Forced termination does not save it. Saving writes a temporary
`<image>.tmp` file and renames it over the image after closing successfully.
Without `--sram-image`, SRAM lasts only for the current process.

Existing `--load file@address` loads through the CPU memory map; it does not
load the full SRAM image or change I/O latches.

## SN76489AN sound

On macOS, pass `--audio` to play the 4 MHz BOOP board through the host's
audio output. It also enables the 1 MHz CPU throttle. From `src`, use
`make run AUDIO=1` or `make run-mikbug AUDIO=1`, then enter `BOOP` in FLEX.
The speaker output is local to the emulator host, including with the TCP console.

The emulated board is write-only at `$E060`. Revision 1 reverses the data bits
and is the standalone emulator default. Use `--sound-board-rev 2` with
revision 2 firmware. The system make targets use `SOUND_BOARD_REV` for both
firmware and emulator audio.

Use `--audio-wav recording.wav` in place of `--audio` to capture 48 kHz mono PCM
without a speaker or real-time throttle. The WAV header is finalized when the
emulator exits normally, including on Ctrl-] or SIGTERM.

The model implements the three tone channels, periodic and white noise, and the
chip's attenuation steps. It uses emulated CPU cycles for timing and a
DC-blocked digital mix. The board leaves READY disconnected.

References include the [SN76489AN data sheet](https://whycan.com/files/members/3746/SN76489AN_-_Manual.pdf)
and [MAME's SN76489A model](https://github.com/mamedev/mame/blob/master/src/devices/sound/sn76496.cpp).

## Legacy RTC and Instore SD interface

The emulated Ricoh RP5C01A calendar uses an address latch at `$E070` and a
4-bit data port at `$E071`. Select register `$D` and write mode `$8` to read
the host's local calendar in BCD nibbles: day at registers `$7/$8`, month at
`$9/$A`, and two-digit year at `$B/$C`. Mode `$01` exposes the 24-hour and leap
year registers; modes `$10/$11` provide the chip's two 13-nibble RAM banks.
Calendar writes are ignored because host time is authoritative. FLEX uses its
original date prompt when the device is absent, such as on hardware without
the clock.

Add `--sd-image FLEX.DSK` to connect the Instore SD registers at `$E080/$E081`
to a host image. The image must already
exist, be writable, and be exactly 1,048,576 bytes. Sector writes are flushed
to the file immediately; the emulator does not create or resize it. It uses
the AVR firmware's protocol parser, including INFO, STATUS, checksums and
sector addresses, including the RX/TX sequence acknowledgments.

From `src`, `make run` prepares separate writable SRAM and SD session images
and passes the SD image to the I²C expansion board. `make DRIVE_LAYOUT=sd-first run` puts SD at
FLEX drive 0 and keeps the two SRAM volumes at drives 1 and 2. MIKBUG's `F`
command still starts from physical SRAM; SD boot is a separate step.

## I2C expansion board

Use `--i2c` to enable the expansion board without any storage images.
The DS1307 at 7-bit address `$68` exposes the host's local date and time
in 24-hour BCD. Each read transaction gets one calendar snapshot. The
control register and the 56 bytes of RTC RAM are writable for the
current emulator session. The calendar remains tied to the host clock.

Pass `--eeprom-image` once per populated socket, in order from U3 through U8
(U3, U6, U7, U8). Each file is one raw 64 KiB EEPROM programmer image. The
emulator exposes the chips read-only at the 7-bit addresses `$50` through
`$53`. Higher unpopulated sockets return NACK.

Pass `--i2c-sd-image` to mount a writable host file as `/FLEX.DSK` on the
ATtiny bridge at 7-bit address `$55`. Use a working copy of the image. The
bridge accepts the [ATtiny sketch](../hw/sd-i2c/sd-i2c.ino) file commands.
`F` selects the filename, `R` reads, `S` reads a four-byte
big-endian size, `A` appends, and `W` truncates the image before writing.
Send the command and use a repeated START to read the response for `R` or
`S`. Writes reach the host file when the transaction stops.

FLEX uses the ROM's fixed-sector commands. They require a 1 MiB image and
use the standard geometry of 128 tracks and 32 sectors per track.

| Command | Transfer |
| --- | --- |
| `I` | ACK if the mounted image has the expected size |
| `B` | Send track (0–127) and sector (1–32), then use repeated START to read 256 bytes |
| `P` | Send track and sector, then 256 bytes. The last byte is acknowledged after the write is flushed. |
| `M` | Send an 8.3 `.DSK` filename followed by NUL. An ACK on NUL means the image was mounted. |
| `G` | Read the mounted filename. An empty name means the selected image is unavailable. |
| `L` | Read the first eligible image filename in the card's root directory. |
| `N` | Read the next eligible image filename. An empty name marks the end of the list. |

The AVR sketch and emulator share the command parser. Read each name as
13 bytes, NUL padded, after a repeated START. Mount and listing check both
the 1 MiB file size and the FLEX geometry in the System Information Record.
`I`, `B`, and `P` use the currently selected image. Selection starts at
`FLEX.DSK` when the bridge starts and persists across a FLEX reboot.

`--i2c-sd-dir path` exposes additional images to the guest from a host directory.
`--i2c-sd-image path` explicitly supplies the initial `FLEX.DSK`, even if its
host filename differs. The EEPROM launcher uses the apps image's directory.
Enter `MON` in FLEX, then `SD` at the C68 BIOS prompt to list the files or
`SD GAMES.DSK` to select one. Enter `F` to boot FLEX with the new drive 2.

Each of these options enables the PCF8584 at `$E090` (S0) and `$E091` (S1).
The model implements polled transactions, including ACK/NACK, repeated START,
and the controller's dummy read before incoming data. Transfers complete at
register access. The SD backing file represents the file on the card's FAT
volume. The expansion board replaces the RP5C01A in an I²C emulator session.
From `src`, run `make run` or `make run-mikbug` to refresh the FLEX system file
on the saved SRAM image and boot using I²C SD and the DS1307.

## TCP console

Add `--tcp-console 6800` to connect ACIA #1 to a raw TCP client instead of
stdin/stdout. The listener binds to **127.0.0.1** and accepts one client.
Example from this directory, using your existing working SRAM image:

```sh
build/bin/emu --load ../hw/roms/mikbug2/mikbug2_trim.bin@E100 --sram-image ../os/flex2/build/session.dsk --tcp-console 6800
```

In PuTTY (or another terminal emulator), select **Raw**, host `127.0.0.1`,
port `6800`. Set **Local echo** and **Local line editing** to **Force off**;
the guest software handles those. Configure Return to send carriage return.
This is a raw serial-byte stream, with no Telnet negotiation. A basic connection
can also be opened with `nc 127.0.0.1 6800`.

The CPU waits for the first connection so the boot banner is not lost. On
disconnect it pauses; reconnecting continues the existing machine without a
reset or banner replay. Extra simultaneous clients are closed. Socket buffers
are bounded, with CPU backpressure if the output queue fills. Unsent bytes in
the disconnected client's transport queues are discarded, as for a disconnected
serial terminal; this is not a terminal-screen history service.

Socket input/output preserves every byte, including letter case, NUL,
backspace, and escape sequences. The local console's historical case swap,
backspace rendering and `--show-control` display apply only to local mode.
Use uppercase input when running software that requires it, such as BASIC.

The launching terminal remains the debug/control console. Stop there with
**Ctrl-]** (Control plus `]`), or send SIGINT/SIGTERM to the emulator process;
normal exit saves the SRAM image as before. Ctrl-] received over TCP is guest
input, not a shutdown command. Breakpoint messages and continuation keys remain
on the launching terminal. Without `--tcp-console`, the existing local console
continues to work.
If the connected guest has hidden the cursor, a normal emulator shutdown sends
the ANSI show-cursor sequence before closing the connection. A forced kill or
an earlier terminal disconnect cannot restore a terminal that is no longer
connected; run `printf '\033[?25h'` there if needed.

Press **Ctrl-\\** (Control plus backslash) in the emulator's launching
terminal to pulse the emulated 6800 NMI pin. TCP input passes all byte values,
including Ctrl-\\ (`$1C`), to the guest ACIA so binary uploads work. The CPU
stacks its state and follows the NMI vector at `$FFFC`.
MIKBUG now vectors directly to its NMI handler. While MIKBUG owns RAM it
displays the interrupted registers; if FLEX has replaced its workspace, it
reinitializes the monitor and abandons the running FLEX session.
MIKBUG's `C` command cannot resume that abandoned session; it reports
`NO SAVED CONTEXT`.

`make test` covers raw transport bytes, connection rejection/reconnect,
bounded output queuing, occupied-port errors, and a real 6800 ACIA echo program
through the executable. The process test checks its startup banner, reconnect,
signal shutdown/SRAM save, port validation, and the default local-console path.
These tests require permission to bind localhost sockets.
