# C68 system build

Source is grouped by purpose. `hw/` holds ROMs, GALs, board firmware, and video.
`os/` holds FLEX, and `apps/` holds the [FLEX applications](../README.md#applications).
Earlier experiments remain in `_deprecated/` for reference.

> The ROM, FLEX, emulator, and AVR firmware in this build use the
> [Instore](../hw/Instore/) direct SD interface. The separate PIA SD daughterboard
> in [legacy SD](_deprecated/sd/) and the VERA adapter remain as historical sources.

From this directory (`src`), run `make`. It builds and verifies FLEX, MIKBUG2,
every `hw/pld/*.gal`, the Instore SD AVR firmware and the emulator, then gathers matching outputs in
`build/system/`:

| File | Use |
| --- | --- |
| `mikbug2.rom` | 8 KiB C68 monitor ROM, mapped at `$E000–$FFFF` |
| `flex2.dsk` | 1 MiB image for the two SRAM drives |
| `FLEX.DSK` | 1 MiB FAT32 SD-card volume for the configured SD drive |
| `instore_sd.hex` | Instore ATmega328P-PU firmware, compiled for internal 8 MHz |
| `avr-fuses.conf` | Minipro fuses for the internal 8 MHz clock |
| `emu` | Host emulator executable |
| `pld/*.jed` | JEDEC programming files for all GALasm sources in `hw/pld/` |
| `pld/*.fus`, `pld/*.pin` | Fuse maps and pin reports for those GALs |
| `MANIFEST.txt` | File sizes and SHA-256 hashes for the packaged set |

Run `make pld` to build just the GALs. Their generated files also live in
`build/pld/`; the full system package copies them into `build/system/pld/`.

The default `make` layout is SRAM volumes at FLEX drives 0/1 and SD at drive 2.
Use `make DRIVE_LAYOUT=sd-first` for SD at drive 0 and SRAM at drives 1/2.
The drive numbers are compiled into FLEX; `MANIFEST.txt` records the selected
layout. `SD_VOLUME` selects which SRAM volume seeds the SD image: default 1 for
the usual layout, default 0 for `sd-first`. Override it explicitly if needed.
The converter expands the selected source to 32 sectors per track. This rebuilds
the packaged `FLEX.DSK` from the source image; keep any SD card with user files
separate. The build does not flash chips or write a card.

`make run` launches the emulator with C68 BIOS and writable SRAM and
SD images. The default SRAM image is `build/session.dsk`; the SD-first layout
uses `build/session-sram-sd-first.dsk`. The SD image is
`build/session-sd-<layout>.dsk`. Each session
image is copied from its factory image only the first time; later runs preserve
its files. Session preparation refreshes `FLEX2.SYS` in place when its build
changes and saves a full image backup named `*.pre-flex-*` first. The emulator
exposes the SD image through the Instore direct-register protocol.
`make DRIVE_LAYOUT=sd-first run` puts SD at FLEX drive 0. C68 BIOS boots FLEX
from SRAM automatically and enters its monitor on NMI; see
[`hw/roms/c68bios/README.md`](hw/roms/c68bios/README.md). Use `make run-mikbug`
to boot with MIKBUG2 instead; its `F` command starts from physical SRAM before
FLEX selects its configured drives. `make run-c68bios` remains an alias for
`make run`. Use `make DRIVE_LAYOUT=sd-first test` to run its driver and FMS
tests without the SRAM boot smoke test.

For a raw TCP terminal, run `make run TCP_PORT=6800` and connect PuTTY in Raw
mode to `127.0.0.1:6800`. The emulator waits for the connection before running
the CPU. This uses the same persistent SRAM and SD session images. Continuous
instruction tracing is off by default; add `TRACE=1` to `make run` to enable it.
The emulator also runs without speed pacing by default; add `THROTTLE=1` to
pace the CPU at roughly 1 MHz.

## Applications

The packaged SRAM image has all nine C68 application commands on its system
volume. See the [application list](../README.md#applications) for controls and
for apps that need local data or specific terminal support.

To try the new apps while keeping your current session, copy the factory
image to a new session file and boot it from this directory.

```sh
make system
cp -n build/system/flex2.dsk build/apps-session.dsk
make run SRAM_SESSION=build/apps-session.dsk TCP_PORT=6800 THROTTLE=1
```

`make test` also runs the MIKBUG boot, FLEX and emulator suites. `make` already
runs FLEX image verification, direct SD protocol tests and AVR compilation. The test suite boots the real emulator and catalogs the SD drive
through FLEX in the selected layout. The AVR hex is for ISP programming of an
internal-8-MHz target;
the build does not set clock fuses. See [SD firmware](hw/sd/README.md) and
[MIKBUG ROM API](hw/roms/mikbug2/README.md#sd-bridge-rom-api).

For the socketed ATmega328P-PU in its narrow DIP-28 package,
`make program-avr-dry-run` prints the Minipro commands. `make program-avr`
explicitly writes the firmware and [fuses](hw/sd/fuses.conf), then verifies
both. Ordinary `make`, `make run`, and `make test` do not contact a programmer.
The Instore board has no dedicated ISP header; program the removed chip in a
socket before installing it.
