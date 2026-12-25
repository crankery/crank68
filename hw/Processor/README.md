# C68 Processor rev 02

The PCB silkscreen reads `C68CPU.02`. This revision routes BUS Φ2 to DBE,
routes R/W to the backplane, and uses U3A to invert BUS Φ2 for the U4 data
transceiver. JP1 connects the processor GAL’s `/BANK_SEL` output to the
backplane. The [GAL programming notes](../../src/hw/pld/README.md) cover rev 01
rework and its dedicated GAL images.

## Pre-order checks

Run from `hw/Processor` with KiCad CLI and the repository’s GALasm build tool.

```sh
make -C ../../src pld
kicad-cli sch export netlist --format kicadxml -o /tmp/c68-processor.xml Processor.kicad_sch
python3 verify_decode.py /tmp/c68-processor.xml ../../src/build/pld/cpu.jed
kicad-cli sch erc --exit-code-violations -o /tmp/c68-processor-erc.rpt Processor.kicad_sch
kicad-cli pcb drc --schematic-parity --exit-code-violations -o /tmp/c68-processor-drc.rpt Processor.kicad_pcb
```

The script checks the processor, transceiver, GAL and connector pin assignments.
It reads the JEDEC fuse map and evaluates all 256 address pages with both
levels of BUS Φ2, VMA and R/W. PCB DRC with schematic parity checks the routed
board against the checked schematic. Refill zones before plotting and use the
rev 02 Gerbers and corresponding drill files. The layout is 100 × 100 mm,
two copper layers and 1.6 mm thick, with exposed edge contacts on both faces.
[Lattice GAL22V10 fuse map](https://www.latticesemi.com/-/media/LatticeSemi/Documents/DataSheets/GAL/GAL22V10DataSheet.ashx#page=8)

| CPU address | Active-low select | Condition |
| --- | --- | --- |
| `$0000–$BFFF` | `/RAM_SEL` | VMA and BUS Φ2 high |
| `$C000–$DFFF` | `/BANK_SEL` | VMA and BUS Φ2 high, JP1 fitted |
| `$E000–$E0FF` | `/IO_SEL` | VMA high. Selection starts before the rising edge of BUS Φ2 so the I/O card can settle before E. |
| `$E100–$FFFF` | `/ROM_SEL` | VMA and BUS Φ2 high |

## Minimal bring-up

Use `C68CPU.02`, `C68MEM.02` and `C68IO.02` on the `C68BP.01` backplane.
The goal is the `MIKBUG 2/C68` banner and a serial RAM write/readback.
Leave Banked Memory and the other peripheral cards out. MIKBUG2 starts
from ROM with its stack in `$BC00–$BCFF` and workspace beginning at
`$BE00`. It writes to the empty sound slot at `$E060` during startup and
then uses ACIA 1. The FLEX boot command `F` is for a later test.

Connected schematic pins match the PCB pads. The address and data buses,
selects, R/W, BUS Φ2, reset and power contacts match across all eight
backplane slots. The four PCBs pass DRC. Backplane ERC flags the shared
supply rails because the slot symbols mark their power contacts as
outputs. J9 feeds those rails across the slots.

### Assembly and console settings

For an ACIA 1-only I/O build, populate U1 (74LS85), U2 (74LS139),
U3 (MC14411), U4 (MC6850), Y1 (1.8432 MHz), the bypass capacitors, R1–R4,
and the serial connection at J4. Fit the JP1 baud shunt and JP6 slot shunt
specified below. U5 (ACIA 2), U6/U7 (the PIAs), JP2, and J2/J3 can be left
unpopulated.

For slot `$1`, close **JP6 (A4)** and leave JP3–JP5 open. The 10 kΩ pulldowns
R1–R4 are too weak to guarantee a low on U1's 74LS85 B inputs. The TI part
can source 1.2 mA per low B input at 0.4 V. With the specified 74LS85, fit
300 Ω, 1%, ¼ W at R1–R4 and check the three open-strap inputs are low at U1
pins 9, 11 and 14. This board's shared `/IRQ` is valid with the specified
MC6850 and MC6821. KiCad flags it because the MC6850 symbol marks pin 7 as
a generic output, while the part has an open-drain output.
[TI 74LS85 electrical characteristics](https://www.ti.com/lit/ds/symlink/sn74ls85.pdf#page=5),
[Motorola MC6850 and MC6821 interface data](https://www.bitsavers.org/components/motorola/6800/MC6800_Microcomputer_System_Design_Data_1976.pdf#page=55)

For a 9600 baud console, fit **JP1 pins 5–6 on the I/O card**. This routes
MC14411 F5 at 153.6 kHz to ACIA 1's TX and RX clocks with both MC14411 rate
select pins high. MIKBUG2 writes `$11` to the ACIA for divide-by-16 and **8N2**.
Use a 5 V CMOS-output 1.8432 MHz oscillator for I/O Y1. The MC14411 specifies
a 3.5 V minimum high at its clock input with a 5 V supply.
[Motorola MC14411 clock rates and input levels](https://colorcomputerarchive.com/repo/Documents/Datasheets/MC14411%20Bit%20Rate%20Generator%20Rev.%202%20%28Motorola%29.pdf#page=2),
[Motorola MC6850 control register](https://www.cpcwiki.eu/imgs/3/3f/MC6850.pdf)

Use a TTL serial adapter whose RX input accepts 5 V signaling, or use a
level shifter. Connect adapter TX to **J4.3**, adapter RX to **J4.5**, and
ground to **J4.11** on the I/O card. For a three-wire adapter, tie **J4.9**
(/CTS1) low and leave hardware flow control off. CTS high inhibits
the MC6850 transmit-ready indication.
[Motorola MC6850 CTS behavior](https://www.cpcwiki.eu/imgs/3/3f/MC6850.pdf#page=6)

### First power-up

1. Feed regulated +5 V and ground to backplane J9.1 and J9.2. Program and
   verify Processor U7 with `src/build/pld/cpu.jed`. Program and verify
   Memory U4 (28C64) with the full 8 KiB `src/build/system/mikbug2.rom`,
   starting at chip offset zero. The CPU reads the reset vector from the
   final two bytes of that image.
2. With power off and the processor ICs out of their sockets, confirm
   continuity from U2.7 (BUS Φ2) to U1.36 (DBE) and U7.1, from J1.46 to
   U4.1 (R/W), and from U3.3 to U4.19 (`/CE`). Power up and verify reset
   release, roughly 1 MHz MPU clocks with the 4 MHz oscillator fitted,
   and that U4.19 goes low during BUS Φ2 high.
3. If the monitor is silent, trigger on reset release and capture the
   reads at `$FFFE/$FFFF`. Processor U7.22 and Memory U4.20 should go low
   during those reads. Compare the data at the CPU with the last two ROM
   bytes. The base MC6800 requires 100 ns of read-data setup before the
   falling edge of MPU Φ2 at U1.37.
   [Motorola MC6800 timing data](https://www.bitsavers.org/components/motorola/6800/MC6800_Microcomputer_System_Design_Data_1976.pdf#page=25)
4. If the vector reads are correct and the monitor is still silent,
   check Memory U3.20 selects the upper RAM for the monitor's stack and
   variables. Then look for the ACIA control writes `$03` and `$11` to
   `$E010`. Confirm `/IO_SEL` and I/O U4.9 (`/CS2`) settle before the
   rising edge of BUS Φ2, and check 153.6 kHz at I/O U4.3 and U4.4.
5. At the monitor, type `M0200`, then `A5` and Return. Repeat with
   `M8200` then `5A`, and `MA200` then `3C`. Re-enter the three `M`
   addresses to read the values back, using Return to exit each command.
   These addresses are in the three different SRAM chips. The built ROM
   passed this sequence in a CPU-level simulation with RAM, ROM and ACIA 1
   only, with writes to the empty sound slot ignored.

## Banked Memory rev 02

The `C68MEGA.02` card uses U8 and U9 (74HCT157) to select the low seven bits
of the SRAM page address. A12 selects the latch written at `$E002` for
`$C000–$CFFF`, or the latch written at `$E003` for `$D000–$DFFF`. Both
mux enables are tied low. U8 drives `BANK_0–BANK_3` and U9 drives
`BANK_4–BANK_6`. The previous indicator circuitry is removed.
[Banked Memory schematic](../BankedMemory/BankedMemory.kicad_sch)

Fit Processor JP1 and program Processor U7 with the standard `cpu.jed`.
Program Banked Memory U4 with `src/build/pld/banked-memory.jed`, produced by
`make -C src pld` from the repo root. The Processor owns the backplane
`/BANK_SEL` signal and the Banked Memory GAL receives it at U4.3.
[Banked Memory GAL source](../../src/hw/pld/banked-memory.gal)

| Banked Memory U4 output | Assert when |
| --- | --- |
| 15 `LOAD_H` | Valid write to `$E003` |
| 16 `LOAD_L` | Valid write to `$E002` |
| 17 `/WE` | Valid banked-memory write |
| 18 `/OE` | Valid banked-memory read |
| 19 `/CS_RAM_H` | Valid banked-memory access, selected page bit 7 clear. U7 passes this select to U2. |
| 20 `/CS_RAM_L` | Valid banked-memory access, selected page bit 7 set. U6 passes this select to U1. |

A valid cycle requires `BUS_OK` high and exactly one of `/IO_SEL` and
`/BANK_SEL` low. U4.21 and U4.22 take latch bit 7 from U3 and U5 respectively,
U4.23 takes A12, and U4.14 stays high impedance because the board grounds it.
The assembled GAL fuse map passed all 32,768 input states and 524,288 cycles
with the Processor decoder. Rev 02 also passed PCB DRC with schematic parity
after a fresh zone refill.

After the base monitor is working, explicitly set both page latches before
testing. Use distinct values in pages `$00` and `$80`, and change one window
at a time to check for chip and window aliasing. Check data setup and hold at
the 74HCT573's falling `LOAD` edge and compare SRAM data timing with the
actual `/CE` after the DS1210. Both DS1210s have `TOL` grounded, so check
for at least 4.75 V at pin 8 under load. A battery below 2 V can cause a
DS1210 to suppress the second memory access after power-up.
[DS1210 supply and battery behavior](https://www.analog.com/media/en/technical-documentation/data-sheets/DS1210.pdf#page=2)
