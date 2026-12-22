"""Select a persistent W68 image and restore its saved party at startup."""
import argparse
from hashlib import sha256
from pathlib import Path
import sys

SECTOR = 256
DRIVE_BYTES = 512 * 1024
LEGACY_SAVE_NAMES = {'W68SCEN.DAT': 'SCEN.DAT', 'W68PARTY.DAT': 'PARTY.DAT'}


class MissingFlexFile(ValueError):
    """The requested file is absent from the FLEX directory."""


def file_sectors(image, name):
    """Return the payload sector offsets of a FLEX file on drive 1."""
    if len(image) != 2 * DRIVE_BYTES:
        raise ValueError('Expected a two-drive C68 image')
    base = DRIVE_BYTES
    for number in range(120):
        offset = base + (4 + number // 10) * SECTOR + 16 + (number % 10) * 24
        entry = image[offset:offset + 24]
        filename = (entry[:8].rstrip(b' \0') + b'.' +
                    entry[8:11].rstrip(b' \0')).decode('ascii')
        if filename != name:
            continue
        count = int.from_bytes(entry[17:19], 'big')
        track, sector = entry[13:15]
        offsets = []
        for _ in range(count):
            index = track * 16 + sector - 1
            if not 1 <= sector <= 16 or not 0 <= index < DRIVE_BYTES // SECTOR:
                raise ValueError(f'Invalid {name} sector chain')
            position = base + index * SECTOR
            offsets.append(position)
            track, sector = image[position:position + 2]
        return offsets
    legacy_name = LEGACY_SAVE_NAMES.get(name)
    if legacy_name is not None:
        return file_sectors(image, legacy_name)
    raise MissingFlexFile(f'Missing {name} on drive 1')


def carry_scenario_state(fresh, previous):
    old = file_sectors(previous, 'W68SCEN.DAT')
    new = file_sectors(fresh, 'W68SCEN.DAT')
    if len(old) != len(new):
        raise ValueError('W68SCEN.DAT changed size; cannot carry saved state')
    for source_offset, dest_offset in zip(old, new):
        fresh[dest_offset + 4:dest_offset + SECTOR] = previous[
            source_offset + 4:source_offset + SECTOR]


def file_data(image, name):
    return b''.join(image[offset + 4:offset + SECTOR]
                    for offset in file_sectors(image, name))


def put_file_data(image, name, data):
    sectors = file_sectors(image, name)
    if len(data) > len(sectors) * (SECTOR - 4):
        raise ValueError(f'{name} is too small')
    for number, offset in enumerate(sectors):
        chunk = data[number * (SECTOR - 4):(number + 1) * (SECTOR - 4)]
        image[offset + 4:offset + 4 + len(chunk)] = chunk


def carry_party_choice(fresh, previous):
    try:
        choice = file_data(previous, 'W68PARTY.DAT')[:7]
    except MissingFlexFile:
        return
    put_file_data(fresh, 'W68PARTY.DAT', choice)


def recover_roster(scenario):
    """Return saved characters to town and restore their health."""
    from cheat_party import RECORD_SIZE, ROSTER_SLOTS, SENTINEL, record_offset, record_name

    for slot in range(ROSTER_SLOTS):
        start = record_offset(slot)
        record = scenario[start:start + RECORD_SIZE]
        if not record_name(record) or (record[0x28] == 7 and record[1:14] == SENTINEL):
            continue
        record[0x20:0x22] = b'\0\0'  # Available in town
        record[0x28:0x2A] = b'\0\0'  # OK, including characters who need resurrection
        record[0x86:0x88] = record[0x88:0x8A]  # Current HP from max HP
        record[0xC8:0xCA] = b'\0\0'  # Poison
        scenario[start:start + RECORD_SIZE] = record


def prepare_party(image, package, *, recover=False):
    """Build a Castle startup state from the saved ordered roster slots."""
    from cheat_party import RECORD_SIZE, ROSTER_SLOTS, record_offset, record_name

    choice = file_data(image, 'W68PARTY.DAT')[:7]
    count = choice[0]
    requested = list(choice[1:1 + count])
    if count > 6 or len(requested) != count or len(set(requested)) != count or any(
            slot >= ROSTER_SLOTS for slot in requested):
        raise ValueError('Invalid saved party in W68PARTY.DAT')
    state = bytearray(file_data(package, 'W680.DAT')[:3438])
    scenario = bytearray(file_data(image, 'W68SCEN.DAT'))
    if recover:
        recover_roster(scenario)
    slots = [slot for slot in requested
             if (record := scenario[record_offset(slot):record_offset(slot) + RECORD_SIZE])
             and record_name(record) and record[0x28] != 7]
    count = len(slots)
    if slots != requested:
        put_file_data(image, 'W68PARTY.DAT', bytes((count, *slots)) +
                      bytes((255,)) * (6 - count))
    state[4:6] = count.to_bytes(2, 'little')
    state[10:12] = count.to_bytes(2, 'little')
    for member, slot in enumerate(slots):
        start = record_offset(slot)
        record = bytearray(scenario[start:start + RECORD_SIZE])
        record[0x20] = 1
        scenario[start:start + RECORD_SIZE] = record
        state[134 + 2 * member:136 + 2 * member] = slot.to_bytes(2, 'little')
        state[146 + RECORD_SIZE * member:146 + RECORD_SIZE * (member + 1)] = record
    put_file_data(image, 'W680.DAT', state)
    put_file_data(image, 'W68SCEN.DAT', scenario)
    return [record_name(scenario[record_offset(slot):record_offset(slot) + RECORD_SIZE])
            for slot in slots]

def current_session_path(root):
    source = root / 'build/wiz-test.dsk'
    digest = sha256(source.read_bytes()).hexdigest()[:12]
    return root / 'build' / f'wiz-session-{digest}.dsk'

def main():
    root = Path(__file__).resolve().parents[1]
    source = root / 'build/wiz-test.dsk'
    package = source.read_bytes()
    session = current_session_path(root)

    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--ensure', action='store_true', help='create this session if needed')
    parser.add_argument('--prepare', action='store_true',
                        help='restore the saved party into the Castle startup state')
    parser.add_argument('--recover', action='store_true',
                        help='heal all roster characters and restore the saved party at the Castle')
    args = parser.parse_args()
    prepare = args.prepare or args.recover
    if (args.ensure or prepare) and not session.exists():
        fresh = bytearray(package)
        previous = sorted((path for path in (root / 'build').glob('wiz-session-*.dsk')
                           if path != session), key=lambda path: path.stat().st_mtime,
                          reverse=True)
        if previous:
            saved = previous[0].read_bytes()
            carry_scenario_state(fresh, saved)
            carry_party_choice(fresh, saved)
            print(f'Carried W68SCEN.DAT from {previous[0].name}', file=sys.stderr)
        temporary = session.with_suffix('.dsk.tmp')
        temporary.write_bytes(fresh)
        temporary.replace(session)
    if prepare:
        original = session.read_bytes()
        prepared = bytearray(original)
        names = prepare_party(prepared, package, recover=args.recover)
        if prepared != original:
            temporary = session.with_suffix('.dsk.tmp')
            temporary.write_bytes(prepared)
            temporary.replace(session)
        if names:
            print('Restored party: ' + ', '.join(names), file=sys.stderr)
    print(session.relative_to(root))


if __name__ == '__main__':
    main()
