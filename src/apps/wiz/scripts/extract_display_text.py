"""Write an editable inventory of W68A's original display text."""

import argparse
import ast
import csv
from pathlib import Path
import re
import sys

from pack_spell_translations import picker_translation

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'W68'))
import wizdis


FIELDS = ('id', 'source', 'kind', 'original', 'keep_uppercase', 'proper_names',
          'layout', 'replacement', 'notes')
PROPER_NAMES = (
    'Proving Grounds of the Mad Overlord', 'Andrew Greenberg', 'Robert Woodhead',
    'Dave Hamilton', 'Wizardry', 'Werdna', 'Trebor', 'Gilgamesh', 'Boltac',
    'Radiant Cant', 'Murphy', 'Llylgamyn',
)
ASCII_LITERAL = re.compile(r'\.ascii\s+("(?:[^"\\]|\\.)*")')
LABEL = re.compile(r'^([A-Za-z_][A-Za-z_0-9]*):')
COMMAND = re.compile(r'\b[A-Z]\)|\[[A-Z][A-Z ]*\]|\b[A-Z](?:/[A-Z])+\b')


def entry(key, source, kind, original, layout='review', notes=''):
    # Make control bytes visible in a spreadsheet. Keep real newlines for
    # the original line breaks within a message or drawing.
    original = ''.join(char if char.isprintable() or char == '\n'
                       else f'\\x{ord(char):02x}' for char in original)
    return dict(id=key, source=source, kind=kind, original=original,
                layout=layout, notes=notes)


def annotate(row, spells, input_tokens):
    original = row['original']
    protected = []
    names = []
    if row['kind'] == 'guest comparison':
        protected.append(original)
    elif row['layout'] != 'verbatim':
        protected.extend(COMMAND.findall(original))
        protected.extend(word for word in re.findall(r'\b[A-Z]+\b', original)
                         if word in spells or word in {'HP', 'AC', 'GP', 'XP', 'FLEX', 'ASCII'})
        if 'MAPIRO MAHAMA DIROMAT' in original:
            protected.append('MAPIRO MAHAMA DIROMAT')
        protected.extend(token for token in input_tokens
                         if re.search(rf'(?<!\w){re.escape(token)}(?!\w)', original))
        if row['kind'] == 'spell':
            protected.append(original.lstrip('*'))
        if row['kind'] in ('monster', 'item'):
            protected.append(original)
        names.extend(name for name in PROPER_NAMES
                     if re.search(rf'\b{re.escape(name)}\b', original, re.IGNORECASE))
    row['keep_uppercase'] = '; '.join(dict.fromkeys(protected))
    row['proper_names'] = '; '.join(names)
    row['replacement'] = ''
    return row


def pcode_entries(code):
    procedures, names = wizdis.read(code)
    for key, (segment, attributes, file_offset) in sorted(procedures.items()):
        if not segment[attributes]:
            continue
        pc = wizdis.back(segment, attributes - 2)
        exit_pc = wizdis.back(segment, attributes - 4)
        sid, _ = key
        instructions = []
        while pc <= exit_pc:
            next_pc, opcode, operand, _, call = wizdis.decode(segment, sid, attributes, pc, names)
            if opcode in ('LSA', 'LPA') and segment[pc + 1]:
                original = segment[pc + 2:next_pc].decode('latin1')
                name = names[key]
                kind = 'p-code string'
                layout = 'review'
                if re.fullmatch(r'[A-Z0-9]+\.[A-Z0-9]+', original):
                    kind, layout = 'guest filename', 'verbatim'
                elif next_pc < exit_pc:
                    following, operation, _, _, _ = wizdis.decode(
                        segment, sid, attributes, next_pc, names)
                    if operation == 'NOP':
                        _, operation, _, _, _ = wizdis.decode(segment, sid, attributes, following, names)
                    if operation in ('EQU', 'NEQ'):
                        kind, layout = 'guest comparison', 'verbatim'
                yield entry(f'pcode:{name}:{pc:04X}',
                            f'WIZARDRY.CODE ${file_offset + pc:05X}', kind, original, layout,
                            'Review the surrounding procedure before editing this literal.')
            # Include direct character literals passed to the graphics text
            # routine or the Pascal character writer with a constant width.
            character = None
            if call == (1, 22) and instructions:
                character = instructions[-1]
            elif call == (0, 17) and len(instructions) >= 2 and instructions[-1][1] == 'SLDC':
                character = instructions[-2]
            if character and character[1] == 'SLDC' and 32 <= character[2] <= 126:
                yield entry(f'pcode:{names[key]}:{pc:04X}:char',
                            f'WIZARDRY.CODE ${file_offset + character[0]:05X}',
                            'character literal', chr(character[2]), 'verbatim')
            instructions.append((pc, opcode, operand))
            pc = next_pc
        if instructions[-1][0] != exit_pc:
            raise ValueError(f'Invalid procedure end in {names[key]}')


def scenario_entries(data):
    if len(data) != 116 * 512 or data[1:16] != b'PROVING GROUNDS':
        raise ValueError('Expected Wizardry V2.1 SCENARIO.DATA')

    def field(key, offset, capacity, kind, layout='fixed'):
        length = data[offset]
        if length > capacity:
            raise ValueError(f'Invalid Pascal string length in {key} at ${offset:04X}')
        return entry(f'scenario:{key}', f'SCENARIO.DATA ${offset:04X}', kind,
                     data[offset + 1:offset + 1 + length].decode('latin1'), layout,
                     f'Pascal field capacity is {capacity} bytes.')

    yield field('title', 0, 40, 'proper name')
    for kind, start, count in (('race', 106, 6), ('class', 166, 8),
                               ('condition', 246, 8), ('alignment', 326, 4)):
        for index in range(count):
            yield field(f'{kind}:{index}', start + 10 * index, 9, kind)

    for kind, table, size, per_page, fields in (
        ('monster', 2, 158, 6, ('unknown-singular', 'unknown-plural', 'known-singular', 'known-plural')),
        ('item', 4, 78, 13, ('known', 'unknown')),
        ('roster', 5, 208, 4, ('name',)),
    ):
        start = wizdis.word(data, 90 + 2 * table) * 512
        count = wizdis.word(data, 58 + 2 * table)
        for index in range(count):
            record = start + (index // per_page) * 1024 + (index % per_page) * size
            for index_in_record, name in enumerate(fields):
                offset = record + index_in_record * 16
                if data[offset]:
                    layout = 'verbatim' if kind == 'roster' and data[record + 0x28] == 7 else 'fixed'
                    yield field(f'{kind}:{index:03}:{name}', offset, 15, kind, layout)

    for school, block in (('mage', 4), ('priest', 5)):
        start = block * 512
        for index, match in enumerate(re.finditer(rb'[^\r]+', data[start:start + 512]), 1):
            yield entry(f'scenario:spell:{school}:{index:02}',
                        f'SCENARIO.DATA ${start + match.start():04X}', 'spell',
                        match.group().decode('ascii'), 'fixed', 'Spell book command.')


def message_records(data):
    if len(data) != 15 * 512:
        raise ValueError('Expected Wizardry V2.1 SCENARIO.MESGS')
    for number in range(12 * (len(data) // 512)):
        offset = (number // 12) * 512 + (number % 12) * 42
        length = data[offset]
        last = wizdis.word(data, offset + 40)
        if length > 39 or last not in (0, 1):
            raise ValueError(f'Invalid scenario message record {number}')
        yield number, offset, length, last


def message_entries(data):
    lines = []
    for number, offset, length, last in message_records(data):
        if not length and not last and not lines:
            continue  # unused records at the end of the table
        if not lines:
            first, start = number, offset
        lines.append(data[offset + 1:offset + 1 + length].decode('latin1'))
        if last:
            yield entry(f'message:{first:03}',
                        f'SCENARIO.MESGS ${start:04X}, records {first}–{number}',
                        'room message', '\n'.join(lines), 'wrap',
                        'Original line breaks shown. Use replacement for the complete message.')
            lines.clear()
    if lines:
        raise ValueError('Unterminated scenario message')


def native_entries():
    for path in sorted((ROOT / 'asm').glob('*.inc')):
        anchor, ordinal = 'start', 0
        for line_number, line in enumerate(path.read_text().splitlines(), 1):
            if label := LABEL.match(line):
                anchor, ordinal = label[1], 0
            if not (literal := ASCII_LITERAL.search(line)) or ';' in line[:literal.start()]:
                continue
            ordinal += 1
            original = ast.literal_eval(literal[1])
            internal = (anchor.startswith('resource_') or anchor in {
                'ansi_csi', 'ansi_clear', 'ansi_cursor_hide', 'ansi_cursor_show',
                'ansi_erase_line_tail', 'hex_digits', 'location_rooms',
                'combat_choice_labels', 'maze_dot_edges', 'maze_front_edges', 'maze_side_edges',
            })
            kind = 'native internal' if internal else 'native text'
            if anchor == 'spell_catalog':
                kind = 'spell'
            yield entry(f'native:{path.stem}:{anchor}:{ordinal}',
                        f'{path.relative_to(ROOT)}:{line_number}', kind, original,
                        'verbatim' if internal else 'review')
            if anchor == 'combat_choice_labels':
                for offset in range(0, len(original), 6):
                    key, action = original[offset], original[offset + 1:offset + 6].rstrip()
                    yield entry(f'native:{path.stem}:{anchor}:{key}',
                                f'{path.relative_to(ROOT)}:{line_number}', 'combat action',
                                action, 'fixed', f'Action label for the {key} key.')

    for path in [ROOT / 'assets/splash.txt', *sorted((ROOT / 'assets/W68-Gallery').glob('[0-9][0-9]-*.txt'))]:
        relative = path.relative_to(ROOT)
        yield entry(f'art:{relative.stem}', str(relative), 'ASCII art',
                    path.read_text().removesuffix('\n'), 'verbatim')

    translation_path = ROOT / 'assets/spell-translations.csv'
    with translation_path.open(newline='', encoding='ascii') as source:
        for row in csv.DictReader(source):
            spell = row['spell']
            original = f"{spell} - {picker_translation(row['translation'])}"
            yield entry(f'translation:{spell}', str(translation_path.relative_to(ROOT)),
                        'spell picker', original, 'fixed')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--extracted', type=Path, default=ROOT / 'W68/extracted')
    parser.add_argument('--output', type=Path, default=ROOT / 'W68/text-review/display-strings.csv')
    args = parser.parse_args()

    try:
        scenario = list(scenario_entries((args.extracted / 'SCENARIO.DATA').read_bytes()))
        spells = {row['original'].lstrip('*') for row in scenario if row['kind'] == 'spell'}
        rows = [*pcode_entries((args.extracted / 'WIZARDRY.CODE').read_bytes()), *scenario,
                *message_entries((args.extracted / 'SCENARIO.MESGS').read_bytes()), *native_entries()]
        if len({row['id'] for row in rows}) != len(rows):
            raise ValueError('Duplicate inventory identifiers')
        input_tokens = sorted({row['original'] for row in rows
                               if row['kind'] == 'guest comparison'
                               and re.fullmatch(r'\*?[A-Z][A-Z -]+', row['original'])})
        rows = [annotate(row, spells, input_tokens) for row in rows]
        args.output.parent.mkdir(parents=True, exist_ok=True)
        with args.output.open('x', newline='', encoding='utf-8') as stream:
            writer = csv.DictWriter(stream, FIELDS)
            writer.writeheader()
            writer.writerows(rows)
    except FileExistsError:
        parser.exit(1, f'{args.output} already exists. Use --output for a new copy.\n')
    except (FileNotFoundError, ValueError) as error:
        parser.exit(1, f'{error}\n')
    print(f'Wrote {len(rows)} entries to {args.output}')


if __name__ == '__main__':
    main()
