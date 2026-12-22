"""Return one saved character to town in the Castle fixture's session disk.

Run only after stopping the emulator. The Castle fixture cannot resume a party
left in the maze, but W68SCEN.DAT still marks its characters as away.
"""
import argparse
from hashlib import sha256
from pathlib import Path

from session import SECTOR, current_session_path, file_sectors
from cheat_party import RECORD_SIZE, ROSTER_SLOTS, record_offset


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('name', help='saved character name, for example DAVE')
    args = parser.parse_args()
    name = args.name.upper().encode('ascii')
    if not 1 <= len(name) <= 15 or not name.isalpha():
        parser.error('Expected a character name of 1 to 15 letters')

    root = Path(__file__).resolve().parents[1]
    session = current_session_path(root)
    original = session.read_bytes()
    image = bytearray(original)
    sectors = file_sectors(image, 'W68SCEN.DAT')
    payload = b''.join(image[offset + 4:offset + SECTOR] for offset in sectors)
    needle = bytes((len(name),)) + name
    matches = [i for slot in range(ROSTER_SLOTS)
               if (i := record_offset(slot)) + RECORD_SIZE <= len(payload)
               and payload.startswith(needle, i)]
    if len(matches) != 1:
        raise SystemExit(f'Expected one roster record for {name.decode()}, found {len(matches)}')
    flag_offset = matches[0] + 32
    if payload[flag_offset] == 0:
        print(f'{name.decode()} is already available in {session.name}')
        return
    if payload[flag_offset] != 1:
        raise SystemExit(f'Unexpected location flag {payload[flag_offset]} for {name.decode()}')

    digest = sha256(original).hexdigest()[:12]
    backup = root / 'build' / f'wiz-before-recover-{name.decode()}-{digest}.dsk'
    if backup.exists():
        if backup.read_bytes() != original:
            raise SystemExit(f'Backup differs: {backup}')
    else:
        backup.write_bytes(original)
    sector = sectors[flag_offset // (SECTOR - 4)]
    image[sector + 4 + flag_offset % (SECTOR - 4)] = 0
    if session.read_bytes() != original:
        raise SystemExit('Session changed during recovery; stop the emulator and retry')
    temporary = session.with_suffix('.dsk.tmp')
    temporary.write_bytes(image)
    temporary.replace(session)
    print(f'{name.decode()} returned to town in {session.name}; backup: {backup.name}')


if __name__ == '__main__':
    main()
