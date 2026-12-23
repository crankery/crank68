import sys
from pathlib import Path


def build_level(source, output):
    # Source character, display character, ANSI foreground and background.
    tiles = [
        ('.', ' ', 30, 44), ('~', '~', 37, 44), ('*', '*', 97, 44),
        (':', '.', 90, 44), ('^', '^', 94, 44), ('/', '/', 36, 44),
        ('\\', '\\', 96, 44), ('=', '=', 92, 42), ('#', '#', 32, 40),
        ('%', '%', 31, 40), ('+', '+', 91, 40), ('-', '-', 33, 40),
        ('o', 'o', 93, 44), ('[', '[', 35, 45), (']', ']', 95, 45),
        ('|', '|', 37, 45),
    ]
    tile_ids = {tile[0]: index for index, tile in enumerate(tiles)}
    rows = source.read_text(encoding='ascii').splitlines()
    if not rows or not 80 < len(rows[0]) <= 255 or len(rows) != 20:
        raise SystemExit('Level must be 81–255 columns wide and 20 rows high')
    width = len(rows[0])
    lines = [f'        .equ level_width, {width}', 'tile_styles:']
    lines.extend(f'        .word style_{index}' for index in range(len(tiles)))
    for index, (_, glyph, fg, bg) in enumerate(tiles):
        # Each record emits its SGR followed by one printable cell.
        lines.append(f'style_{index}: .byte 27')
        lines.append(f'        .ascii "[{fg};{bg}m"')
        lines.append(f'        .byte {ord(glyph)},0')
    lines.append('level_map:')
    for number, row in enumerate(rows, 1):
        if len(row) != width or any(tile not in tile_ids for tile in row):
            raise SystemExit(f'{source}:{number}: expected {width} known tile characters')
        for start in range(0, width, 32):
            data = ','.join(str(tile_ids[tile]) for tile in row[start:start + 32])
            lines.append(f'        .byte {data}')
    output.write_text('\n'.join(lines) + '\n', encoding='ascii')


def main():
    action, source, output = sys.argv[1:]
    source, output = Path(source), Path(output)
    if action == 'level':
        build_level(source, output)
        return

    sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'os/flex2/tools'))
    from mkimage import DRIVE_BYTES, binary_records, make_drive

    data = source.read_bytes()
    if action == 'command':
        if not 0 < len(data) <= 0x7E00 - 0x0300:
            raise SystemExit('SCW exceeds FLEX application RAM')
        output.write_bytes(binary_records(data, 0x0300, 0x0300))
    elif action == 'session':
        if len(data) != 2 * DRIVE_BYTES:
            raise SystemExit('Expected a 1 MiB FLEX SRAM image')
        drive, _, _ = make_drive(output.parent, 1, [('SCW.CMD', Path('SCW.CMD').read_bytes())])
        output.write_bytes(data[:DRIVE_BYTES] + drive)


if __name__ == '__main__':
    main()
