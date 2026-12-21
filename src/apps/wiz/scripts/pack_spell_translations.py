"""Generate the combat overlay's spell translation table from the manual index."""
import csv
import json
from pathlib import Path
import re
import sys


def picker_translation(translation):
    """Shorten the manual's strength qualifiers for the picker."""
    base, separator, qualifier = translation.rpartition(' (')
    marks = {'more)': '+', 'big)': '+', 'greatly)': '++', 'incredibly)': '+++'}
    return base + marks[qualifier] if separator and qualifier in marks else translation


def main():
    root = Path(__file__).resolve().parents[1]
    source = (root / 'asm/combat-spells.inc').read_text()
    catalog = source.split('\nspell_catalog:\n', 1)[1].split('\nspell_overlay_start:', 1)[0]
    spells = {int(spell_id): name for spell_id, name in re.findall(
        r'\.byte (\d+), 0x[\da-f]+\s+\.ascii "([A-Z]+)"', catalog)}
    if not spells or not 0 < min(spells) <= max(spells) < 128:
        raise SystemExit('Invalid spell catalog')

    with (root / 'assets/spell-translations.csv').open(encoding='ascii', newline='') as file:
        rows = list(csv.DictReader(file))
    translations = {row['spell']: row['translation'] for row in rows}
    if len(translations) != len(rows):
        raise SystemExit('Duplicate spell in spell-translations.csv')

    lines = ['; Generated from assets/spell-translations.csv.', 'spell_translation_table:']
    banks = [[], []]
    offsets = [0, 0]
    for spell_id in range(max(spells) + 1):
        if spell_id not in spells:
            lines.append('        .byte 0')
            continue
        name = spells[spell_id]
        translation = translations.get(name, '')
        if not translation or any(not 32 <= ord(char) <= 126 for char in translation):
            raise SystemExit(f'Missing or invalid translation for {name}')
        translation = picker_translation(translation)
        if len(name) + len(translation) + 7 > 40:
            raise SystemExit(f'{name} and its translation are too wide for the spell picker')
        bank = int(spell_id >= 27)
        lines.append(f'        .byte {offsets[bank]}')
        banks[bank].extend((f'        .ascii {json.dumps(translation)}', '        .byte 4'))
        offsets[bank] += len(translation) + 1
    if any(size > 256 for size in offsets):
        raise SystemExit('Spell translations exceed their byte-indexed banks')
    lines.extend(['spell_translation_first:', *banks[0], 'spell_translation_second:', *banks[1]])
    Path(sys.argv[1]).write_text('\n'.join(lines) + '\n', encoding='ascii')


if __name__ == '__main__':
    main()
