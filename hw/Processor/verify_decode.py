#!/usr/bin/env python3
"""Check the C68CPU.02 schematic pinout and a GALasm-built cpu.jed."""

import argparse
from itertools import product
from pathlib import Path
import re
import xml.etree.ElementTree as ET


def check_wiring(netlist):
    nets = ET.parse(netlist).findall("./nets/net")
    members = {
        f"{node.get('ref')}.{node.get('pin')}": net
        for net in nets
        for node in net
    }

    def connected(*pins):
        net = members.get(pins[0])
        if net is None or any(members.get(pin) is not net for pin in pins):
            raise ValueError(f"expected a shared net for {', '.join(pins)}")

    # A12 follows VSS on the MPU package. The GAL sees A15 through A8.
    cpu_address_pins = (*range(9, 21), *range(22, 26))
    for bit, pin in enumerate(cpu_address_pins):
        pins = [f"U1.{pin}", f"J1.{2 * bit + 1}"]
        if bit >= 8:
            pins.append(f"U7.{19 - bit}")
        connected(*pins)

    for bit in range(8):
        connected(f"U1.{33 - bit}", f"U4.{18 - bit}")
        connected(f"U4.{2 + bit}", f"J1.{35 + 2 * bit}")

    connected("U1.5", "U7.3", "J1.B2")  # VMA
    connected("U1.34", "U4.1", "U7.2", "J1.46")  # R/W and direction
    connected("U2.7", "U1.36", "U3.1", "U3.2", "U7.1", "J1.B3", "J1.B7")
    connected("U2.13", "U1.37")  # MPU Φ2
    connected("U3.3", "U4.19")  # Inverted BUS Φ2
    connected("U2.14", "U1.40", "J1.50")  # Reset
    connected("U1.1", "U1.21", "U3.7", "U4.10", "U7.12", "U7.13", "J1.P2")
    connected("U1.8", "U3.14", "U4.20", "U7.24", "J1.P1")
    connected("U7.19", "J1.33")  # BUS_OK
    connected("U7.20", "J1.8")  # /IO_SEL
    connected("U7.22", "J1.4")  # /ROM_SEL
    connected("U7.23", "J1.2")  # /RAM_SEL
    connected("U7.21", "JP1.2")
    connected("JP1.1", "J1.6")
    if members["JP1.1"] is members["JP1.2"]:
        raise ValueError("JP1 must isolate U7.21 from the backplane when open")
    if "U7.18" in members and len(members["U7.18"]) != 1:
        raise ValueError("expected U7.18 to be unconnected on C68CPU.02")

    # Connected net groups above must also remain distinct where they meet.
    # U1 has two VSS pins, U7's unused input 13 is grounded, and J1's
    # DBE intentionally shares BUS Φ2.
    intentional_duplicates = {"U1.21", "U7.13", "J1.B7"}
    for ref in ("U1", "U4", "U7", "J1"):
        distinct_nets = [net for pin, net in members.items()
                         if pin.startswith(f"{ref}.") and pin not in intentional_duplicates]
        if len(distinct_nets) != len(set(distinct_nets)):
            raise ValueError(f"unexpected short between pins on {ref}")


def read_fuses(jedec):
    jedec = jedec.read_text(encoding="ascii")
    if "*QF5892" not in jedec or "*F0" not in jedec:
        raise ValueError("expected a 5892-fuse GALasm GAL22V10 image")
    fuses = [0] * 5892
    for offset, bits in re.findall(r"\*L(\d+)\s+([01]+)", jedec):
        start = int(offset)
        fuses[start:start + len(bits)] = map(int, bits)
    checksum = sum(bit << (index % 8) for index, bit in enumerate(fuses)) & 0xFFFF
    expected = re.search(r"\*C([0-9a-fA-F]{4})\b", jedec)
    if expected is None or checksum != int(expected[1], 16):
        raise ValueError("JEDEC fuse checksum mismatch")
    return fuses


def check_decode(fuses):
    # GAL22V10 DIP fuse map. Each pair of columns is a true/complement
    # input. Pin 13 and I/O feedback columns are unused by cpu.gal.
    input_columns = (0, 4, 8, 12, 16, 20, 24, 28, 32, 36, 40)
    enable_rows = (1, 10, 21, 34, 49, 66, 83, 98, 111, 122, 131)
    terms = []
    for row in range(132):
        columns = [column for column in range(44) if not fuses[44 * row + column]]
        # A product term containing both polarities of any input is false.
        if any(column % 2 == 0 and column + 1 in columns for column in columns):
            terms.append(None)
        else:
            if any(column - column % 2 not in input_columns for column in columns):
                raise ValueError(f"unexpected pin 13 or feedback connection in row {row}")
            terms.append(columns)

    def pin_level(pin, signal):
        index = 23 - pin
        start, stop = enable_rows[index:index + 2]

        def active(columns):
            return columns is not None and all(signal[column] for column in columns)

        if not active(terms[start]):
            return None  # High impedance
        polarity, combinational = fuses[5808 + 2 * index:5810 + 2 * index]
        if not combinational:
            raise ValueError(f"U7.{pin} is a registered output")
        return any(active(term) for term in terms[start + 1:stop]) == bool(polarity)

    levels = (False, True)
    for page, phi2, vma, read in product(range(256), levels, levels, levels):
        address_bits = [bool(page & (1 << bit)) for bit in reversed(range(8))]
        signal = {}
        for column, level in zip(input_columns, (phi2, read, vma, *address_bits)):
            signal[column] = level
            signal[column + 1] = not level
        valid = phi2 and vma
        expected = {
            19: valid,
            20: not (vma and page == 0xE0),
            21: not (valid and 0xC0 <= page <= 0xDF),
            22: not (valid and page >= 0xE1),
            23: not (valid and page <= 0xBF),
        }
        for pin in range(14, 24):
            actual = pin_level(pin, signal)
            if actual != expected.get(pin):
                raise ValueError(f"U7.{pin} at ${page:02X}xx, Φ2={int(phi2)}, VMA={int(vma)}, "
                                 f"R/W={int(read)}: expected {expected.get(pin)}, got {actual}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("netlist", type=Path, help="KiCad XML schematic netlist")
    parser.add_argument("jedec", type=Path, help="freshly assembled standard cpu.jed")
    args = parser.parse_args()
    try:
        check_wiring(args.netlist)
        check_decode(read_fuses(args.jedec))
    except (ValueError, OSError, ET.ParseError) as error:
        parser.exit(1, f"Decode check failed: {error}\n")
    print("C68CPU.02 wiring and 2,048 GAL input combinations passed")


if __name__ == "__main__":
    main()
