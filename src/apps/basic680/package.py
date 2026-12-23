import argparse
from hashlib import sha256
from pathlib import Path
from stat import S_IMODE
import sys
from tempfile import NamedTemporaryFile, TemporaryDirectory

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "os/flex2/tools"))
sys.path.insert(0, str(ROOT / "tools"))
from mkimage import DRIVE_BYTES, binary_records, make_drive
from session_flex import flex_sectors

COMMAND = "MSBASIC.CMD"
LOAD_ADDRESS = 0x0000
SECTOR_BYTES = 256
PAYLOAD_BYTES = SECTOR_BYTES - 4


def new_session(source, command):
    data = source.read_bytes()
    if len(data) != 2 * DRIVE_BYTES:
        raise ValueError("expected a 1 MiB FLEX SRAM image")
    with TemporaryDirectory() as staging:
        drive, _, _ = make_drive(Path(staging), 1, [(COMMAND, command)])
    return data[:DRIVE_BYTES] + drive


def refresh_session(path, command):
    original = path.read_bytes()
    if len(original) != 2 * DRIVE_BYTES:
        raise ValueError("expected a 1 MiB FLEX SRAM session image")

    drive = original[DRIVE_BYTES:]
    sectors = flex_sectors(drive, 16, b"MSBASIC", b"CMD")
    if not sectors:
        raise ValueError(f"{path} has no 1.MSBASIC.CMD to refresh. "
                         "Set SESSION_IMAGE to a new path to create a separate disk.")

    capacity = len(sectors) * PAYLOAD_BYTES
    if len(command) > capacity:
        raise ValueError(f"1.MSBASIC.CMD exceeds its allocated sectors in {path}. "
                         "Set SESSION_IMAGE to a new path to create a separate disk.")

    payload = command.ljust(capacity, b"\0")
    if payload == b"".join(drive[offset + 4:offset + SECTOR_BYTES] for offset in sectors):
        print(f"1.MSBASIC is current on {path}")
        return

    updated = bytearray(original)
    for index, offset in enumerate(sectors):
        start = DRIVE_BYTES + offset + 4
        updated[start:start + PAYLOAD_BYTES] = payload[
            index * PAYLOAD_BYTES:(index + 1) * PAYLOAD_BYTES
        ]

    backup = path.with_name(f"{path.name}.pre-msbasic-{sha256(original).hexdigest()[:12]}")
    try:
        with backup.open("xb") as saved:
            saved.write(original)
    except FileExistsError:
        if backup.read_bytes() != original:
            raise ValueError(f"Existing backup does not match the session image: {backup}")

    with NamedTemporaryFile(dir=path.parent, prefix=f".{path.name}.", delete=False) as output:
        temporary = Path(output.name)
        try:
            output.write(updated)
            output.close()
            if path.read_bytes() != original:
                raise ValueError(f"{path} changed during refresh. Stop the emulator and try again.")
            temporary.chmod(S_IMODE(path.stat().st_mode))
            temporary.replace(path)
        finally:
            temporary.unlink(missing_ok=True)
    print(f"Refreshed 1.MSBASIC on {path}; backup saved at {backup}")


def main():
    parser = argparse.ArgumentParser(description="Package MSBASIC for Crank68 FLEX 2")
    parser.add_argument("action", choices=("command", "session", "refresh"))
    parser.add_argument("source", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()

    try:
        if args.action == "command":
            data = args.source.read_bytes()
            if not 0 < len(data) <= 0x7E00 - LOAD_ADDRESS:
                raise ValueError("MSBASIC exceeds FLEX application RAM")
            args.output.write_bytes(binary_records(data, LOAD_ADDRESS, LOAD_ADDRESS))
            return

        command = Path(__file__).with_name(COMMAND).read_bytes()
        if args.action == "refresh" and args.output.exists():
            refresh_session(args.output, command)
        else:
            data = new_session(args.source, command)
            args.output.parent.mkdir(parents=True, exist_ok=True)
            mode = "xb" if args.action == "refresh" else "wb"
            with args.output.open(mode) as output:
                output.write(data)
            if args.action == "refresh":
                print(f"Created {args.output} with the current 1.MSBASIC")
    except (OSError, ValueError) as error:
        parser.exit(1, f"{error}\n")


if __name__ == "__main__":
    main()
