"""Put a ready to play six person party into a W68 FLEX session.

Run with the emulator stopped. The script backs up the entire disk, updates
six W68SCEN.DAT character records and the W68PARTY.DAT selection, and leaves other
roster entries alone.
"""
import argparse
from dataclasses import dataclass
from hashlib import sha256
from pathlib import Path

from session import SECTOR, current_session_path, file_sectors, put_file_data


RECORD_SIZE = 208
ROSTER_START = 43008
ROSTER_SLOTS = 20
SENTINEL = b'ABCDEFGHIJKLM'


@dataclass(frozen=True)
class Character:
    name: str
    race: int
    profession: int
    alignment: int
    stats: tuple[int, int, int, int, int, int]  # STR INT PIE VIT AGI LUCK
    hits: int
    armor_class: int
    gear: tuple[int, ...]
    mage_spells: int = 0
    priest_spells: int = 0


# Item numbers and record offsets follow the Apple II format documented at
# https://www.zimlab.com/wizardry/recovered/wizardrygame/pages/w1/cheat.htm
# 1 long sword, 2 short sword, 3 mace, 5 staff, 7/8 shields,
# 9 robes, 10 leather, 11 chain, 13 plate, 14 helm.
PARTY = (
    Character('DAVE', 1, 0, 2, (16, 8, 8, 15, 10, 10), 32, 2, (1, 13, 8, 14)),
    Character('BRONN', 3, 0, 1, (17, 7, 9, 16, 8, 10), 36, 2, (1, 13, 8, 14)),
    Character('MIRA', 4, 2, 1, (10, 10, 16, 14, 9, 10), 25, 4, (3, 11, 7, 14), priest_spells=4),
    Character('SHADE', 5, 3, 1, (12, 12, 8, 13, 17, 15), 20, 8, (2, 10)),
    Character('LYRA', 2, 1, 1, (8, 17, 10, 11, 13, 10), 16, 10, (5, 9), mage_spells=4),
    Character('SAGE', 2, 4, 1, (9, 15, 15, 12, 11, 11), 19, 10, (5, 9), mage_spells=2, priest_spells=2),
)


def record_offset(slot: int, roster_start: int = ROSTER_START) -> int:
    # The scenario stores four 208-byte characters in each 1024-byte group.
    return roster_start + (slot // 4) * 1024 + (slot % 4) * RECORD_SIZE


def record_name(record: bytes) -> str:
    length = record[0]
    if not 1 <= length <= 15:
        return ''
    return record[1:1 + length].decode('ascii', errors='replace')


def packed_stats(stats: tuple[int, ...]) -> bytes:
    positions = ((4, 5, 6, 7, 8), (15, 16, 1, 2, 3),
                 (10, 11, 12, 13, 14), (20, 21, 22, 23, 24),
                 (31, 32, 17, 18, 19), (26, 27, 28, 29, 30))
    bits = [0] * 32
    for value, places in zip(stats, positions):
        if not 3 <= value <= 18:
            raise ValueError(f'Invalid attribute {value}')
        for place, bit in zip(places, f'{value:05b}'):
            bits[place - 1] = int(bit)
    return bytes(int(''.join(str(bit) for bit in bits[n:n + 8]), 2)
                 for n in range(0, 32, 8))


def put_word(record: bytearray, offset: int, number: int) -> None:
    record[offset:offset + 2] = number.to_bytes(2, 'little')


def make_record(template: bytes, character: Character) -> bytes:
    record = bytearray(template)
    name = character.name.encode('ascii')
    record[:16] = bytes((len(name),)) + name.ljust(15, b'\0')
    record[0x10:0x20] = b'\0' * 16  # no password
    for offset, number in ((0x20, 0), (0x22, character.race),
                           (0x24, character.profession), (0x28, 0),
                           (0x2A, character.alignment), (0x3A, len(character.gear)),
                           (0x82, 3), (0x84, 3), (0x86, character.hits),
                           (0x88, character.hits), (0xAE, character.armor_class),
                           (0xB0, character.armor_class)):
        put_word(record, offset, number)
    record[0x2C:0x30] = packed_stats(character.stats)
    record[0x34:0x39] = (500).to_bytes(5, 'little')
    record[0x3C:0x7C] = b'\0' * 64
    for i, item in enumerate(character.gear):
        start = 0x3C + i * 8
        record[start] = 1  # equipped
        record[start + 4] = 1  # identified
        record[start + 6:start + 8] = item.to_bytes(2, 'little')
    record[0x7C:0x81] = (2500).to_bytes(5, 'little')
    record[0x8A:0x92] = b'\0' * 8
    if character.mage_spells:
        record[0x8A] = 0x1E  # Halito, Mogref, Katino, Dumapic
        put_word(record, 0x92, character.mage_spells)
    if character.priest_spells:
        record[0x8C] = 0xC0  # Kalki, Dios
        record[0x8D] = 0x06  # Milwa, Porfic
        put_word(record, 0xA0, character.priest_spells)
    for offset in list(range(0x94, 0xA0, 2)) + list(range(0xA2, 0xAE, 2)):
        put_word(record, offset, 0)
    return bytes(record)


def change_party(image: bytes) -> tuple[bytes, list[tuple[str, int]]]:
    modified = bytearray(image)
    sectors = file_sectors(modified, 'W68SCEN.DAT')
    payload = bytearray().join(modified[offset + 4:offset + SECTOR]
                               for offset in sectors)
    slots = [(record_offset(i), bytes(payload[record_offset(i):record_offset(i) + RECORD_SIZE]))
             for i in range(ROSTER_SLOTS)]
    names = [record_name(record) for _, record in slots]
    if names.count('DAVE') > 1:
        raise ValueError('Duplicate roster name: DAVE')
    template_index = names.index('DAVE') if 'DAVE' in names else next(
        (i for i, (_, record) in enumerate(slots)
         if record[0x28] == 7 and record[1:14] == SENTINEL), None)
    if template_index is None:
        raise ValueError('No DAVE or unused sentinel character template')
    template = slots[template_index][1]
    assigned = []
    used = set()
    for character in PARTY:
        matches = [i for i, name in enumerate(names) if name == character.name]
        if len(matches) > 1:
            raise ValueError(f'Duplicate roster name: {character.name}')
        if matches:
            index = matches[0]
        else:
            index = next((i for i, (_, record) in enumerate(slots)
                          if i not in used and record[0x28] == 7
                          and record[1:14] == SENTINEL), None)
            if index is None:
                raise ValueError(f'No unused sentinel slot for {character.name}')
        used.add(index)
        offset, _ = slots[index]
        payload[offset:offset + RECORD_SIZE] = make_record(template, character)
        assigned.append((character.name, index + 1))
    for number, sector in enumerate(sectors):
        start = number * (SECTOR - 4)
        modified[sector + 4:sector + SECTOR] = payload[start:start + SECTOR - 4]
    put_file_data(modified, 'W68PARTY.DAT', bytes((len(assigned),)) +
                  bytes(slot - 1 for _, slot in assigned))
    return bytes(modified), assigned


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--disk', type=Path, help='FLEX image (default: current W68 session)')
    parser.add_argument('--dry-run', action='store_true', help='show changes without writing')
    args = parser.parse_args()
    root = Path(__file__).resolve().parents[1]
    disk = args.disk or current_session_path(root)
    original = disk.read_bytes()
    updated, assigned = change_party(original)
    for character, slot in assigned:
        print(f'{character:<6} slot {slot}')
    if updated == original:
        print('Party is already ready; no changes needed')
        return
    if args.dry_run:
        print(f'Would update {disk}')
        return
    digest = sha256(original).hexdigest()[:12]
    backup = disk.parent / f'wiz-before-party-{digest}.dsk'
    if backup.exists():
        if backup.read_bytes() != original:
            raise ValueError(f'Backup differs: {backup}')
    else:
        backup.write_bytes(original)
    if disk.read_bytes() != original:
        raise ValueError('Disk changed during preparation; stop the emulator and retry')
    temporary = disk.with_suffix('.dsk.tmp')
    temporary.write_bytes(updated)
    temporary.replace(disk)
    print(f'Updated {disk}; backup: {backup}')


if __name__ == '__main__':
    main()
