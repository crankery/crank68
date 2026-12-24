# C68

One day I thought to myself I want to build a computer with the simplest 8 bit CPU I can think of". That CPU is the Motorola M6800 and this is the computer.

It's going to be pretty useless but it's fun to play around with all of this.

## Hardware

This isn't intended to be historically accurate. It's a 1970s CPU, but I'll use modern components where they make things simpler. I like using parts such as the MC6850 and MC6821 that were available when the M6800 was in use, while avoiding microcontrollers that would render the CPU redundant.

The computer is split up across a bunch of 100x100mm boards. This is an attempt to reduce the cost of production as that's the maxiumum size the Chinese fabs will produce at bargain pricing. The one exception (thus far) is the actual keyboard; its dimensions are dictated by the keyboard layout.

I'm currently using some SPLDs as there were analogs of these back in the day. I am using them for decode logic for the most part but I'm trying to replace them with simple 74 series logic slowly.

### Boards

The computer uses mostly single-function cards. The backplanes can be chained together, with slots 13.5 mm apart and about 12 mm of component clearance per card. Connectors can go on the left edge for devices such as serial ports, video and sound.

Progress is tracked as **initial development → PCB created → PCB built → complete**. The revision number is shown from PCB created onward. A created PCB has not necessarily been built.

| Project | Purpose | Status |
| --- | --- | --- |
| [Beep (76489)](hw/76489/) | SN76489 sound board | PCB created (rev 01) |
| [Backplane](hw/Backplane/) | Chainable card slots | PCB created (rev 01) |
| [Banked Memory](hw/BankedMemory/) | 1 MB battery-backed SRAM in two 4 KB windows | PCB created (rev 01) |
| [Height](hw/Height/) | Max RAM / banked ROM experiment; plans still undecided | PCB created (rev 01) |
| [IO](hw/IO/) | Two MC6850 ACIAs and two MC6821 PIAs | PCB created (rev 01) |
| [Keyboard](hw/Keyboard/) | Keyboard board | PCB created (rev 01) |
| [Memory](hw/Memory/) | 48 KB FRAM and 8 KB EEPROM | PCB created (rev 01) |
| [Processor](hw/Processor/) | M6800 CPU and MC6875 clock generator | PCB created (rev 01) |
| [RTC](hw/RTC/) | Real-time clock | Initial development |
| [Instore](hw/Instore/) | Keyboard and microSD add-on | Initial development |
| [Math](hw/Math/) | AMD AM9511 FPU | Initial development |
| [Video](hw/Video/) | Video board | Initial development |
| [C68.5](hw/C68.5/) | Backplane with onboard SRAM | PCB layout in repo |
| [C68II](hw/C68II/) | Integrated M6800 system board | Design in progress |
| [C68II+](hw/C68II+/) | C68II variant with DMA and interrupt-controller circuitry | Design in progress |
| [CV4](hw/CV4/) | MIDI and control-voltage board. See the [SPI timing notes](src/docs/cv4-spi-timing.md). | Design in progress |
| [Memex](hw/Memex/) | Banked SRAM card based on the 74LS612 memory mapper | PCB layout in repo |
| [Test68](hw/Test68/) | M6800 test board | Design in progress |
| [js](hw/js/) | Joystick board and enclosure | PCB ordered |

## Software

The [system build guide](src/README.md) covers the build tools, disk images,
and emulator options. From the repository root, run `make -C src run` to
boot [FLEX 2](src/os/flex2/README.md) through [C68 BIOS](src/hw/roms/c68bios/README.md).
Use `make -C src run-mikbug` to start in the [MIKBUG2 monitor](src/hw/roms/mikbug2/README.md).

### Emulator

The [M6800 emulator](src/emu/README.md) models C68 peripherals and memory,
including the serial console, banked SRAM, SD interface, and sound board.
For full-screen apps, start with `make -C src run TCP_PORT=6800 THROTTLE=1`
and connect with an ANSI-capable terminal in raw TCP mode.

### Applications

| Application | FLEX command | Description |
| --- | --- | --- |
| [Microsoft BASIC](src/apps/basic680/readme.md) | `MSBASIC` | Altair 680 BASIC adapted for C68, with FLEX file I/O. |
| [CHESS68](src/apps/chess68/README.md) | `CHESS` | Play either side against a 6800 chess engine with adjustable search depth. |
| [Cribbage](src/apps/crib/README.md) | `CRIB` | Six-card cribbage against the computer, with automatic scoring. |
| [FT](src/apps/ft/readme.md) | `FT` | Falling-block puzzle with SN76489AN music and sound effects. |
| [Ladder](src/apps/ladder/README.md) | `LADDER` | Seven-level port of the CP/M platform game, with high scores. |
| [Rogue](src/apps/rogue/README.md) | `ROGUE` | Dungeon exploration prototype with 26 floors. |
| [Super Claudio World](src/apps/scw/readme.md) | `SCW` | ANSI side-scrolling prototype that requires Scroll Left support. |
| [W68](src/apps/wiz/README.md) | `W68A` | Runs Wizardry or Wizardry II using Apple II disk images you supply. |
| [Z68](src/apps/z68/README.md) | `Z68` | Version 3 Z-machine interpreter in development. Bring your own story files. |

All nine commands are on the standard FLEX system volume. W68 needs local
game data. The build includes Wizardry when its extracted files are present.
Build with `WIZARDRY=2` to use your Wizardry II disks or `WIZARDRY=0` to
package the interpreter alone. For an existing emulator session, see the
[instructions for starting from a fresh image](src/README.md#applications).

## Tools

Everything is being done using open source tools. This includes, but is not limited to:

- kicad
- vasm
- vlink
- galasm
- minipro
- GCC
