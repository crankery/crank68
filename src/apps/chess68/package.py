import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "os/flex2/tools"))
from mkimage import DRIVE_BYTES, binary_records, make_drive


def main():
    action, source, output = sys.argv[1:]
    output = Path(output)
    data = Path(source).read_bytes()
    if action == "command":
        if not 0 < len(data) <= 0x7E00 - 0x0300:
            raise SystemExit("CHESS exceeds FLEX application RAM")
        data = binary_records(data, 0x0300, 0x0300)
    elif action == "session":
        if len(data) != 2 * DRIVE_BYTES:
            raise SystemExit("Expected a 1 MiB FLEX SRAM image")
        command = Path("CHESS.CMD").read_bytes()
        drive, _, _ = make_drive(output.parent, 1, [("CHESS.CMD", command)])
        data = data[:DRIVE_BYTES] + drive
    else:
        raise SystemExit(f"Unknown package action: {action}")
    output.write_bytes(data)


if __name__ == "__main__":
    main()
