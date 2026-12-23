import argparse
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "os/flex2/tools"))
from mkimage import DRIVE_BYTES, binary_records, make_drive

LOAD_ADDRESS = 0x0300


def main():
    parser = argparse.ArgumentParser(description="Package FT for Crank68 FLEX 2")
    parser.add_argument("action", choices=("command", "session"))
    parser.add_argument("source", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    data = args.source.read_bytes()

    if args.action == "command":
        if not 0 < len(data) <= 0x7E00 - LOAD_ADDRESS:
            parser.error("FT exceeds FLEX application RAM")
        data = binary_records(data, LOAD_ADDRESS, LOAD_ADDRESS)
    else:
        if len(data) != 2 * DRIVE_BYTES:
            parser.error("expected a 1 MiB FLEX SRAM image")
        command = Path("FT.CMD").read_bytes()
        drive, _, _ = make_drive(args.output.parent, 1, [("FT.CMD", command)])
        data = data[:DRIVE_BYTES] + drive

    args.output.write_bytes(data)


if __name__ == "__main__":
    main()
