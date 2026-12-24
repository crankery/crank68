"""Make a private test drive with the raw Pascal segments and W68.CMD."""
import argparse
from pathlib import Path
import sys
import re
import contextlib
import io
import struct

from pack_message_text import MessageText

ROOT = Path(__file__).resolve().parents[1]
FLEX = ROOT / '../../os/flex2'
sys.path.insert(0, str(FLEX / 'tools'))
from mkimage import binary_records, make_drive, DRIVE_BYTES  # noqa: E402

def gallery_data():
    """Pack each portrait in one 252-byte FLEX sector payload."""
    gallery = ROOT / 'assets/W68-Gallery'
    payloads = []
    for number in range(28):
        matches = list(gallery.glob(f'{number:02}-*.txt'))
        if len(matches) != 1:
            raise SystemExit(f'Expected one gallery file for portrait {number:02}')
        rows = matches[0].read_bytes().splitlines()
        if (len(rows) != 15 or any(len(row) != 15 for row in rows) or
                any(not 32 <= byte <= 126 for row in rows for byte in row)):
            raise SystemExit(f'{matches[0]} must contain 15 rows of 15 printable ASCII characters')
        payloads.append(b''.join(rows).ljust(252, b' '))
    return b''.join(payloads)

def scenario_files(edition):
    sys.path.insert(0, str(ROOT / 'W68'))
    from w68 import Machine

    if edition == 2:
        from wizdisk import read_disk

        disks = ROOT / 'W68/disks/wizardry-ii'
        _, boot = read_disk(disks / 'Boot.dsk')
        _, files = read_disk(disks / 'Scenario.dsk')
        code = files['WIZARDRY.CODE']
        scenario = files['SCENARIO.DATA']
        messages = files['SCENARIO.MESGS']
        fixture = Machine(disks / 'Scenario.dsk', '')
        layout = struct.iter_unpack('<HH', code[:64])
        data_segments = [code[block * 512:block * 512 + size]
                         for block, size in layout if size]
        segments = [(data[-2], data) for data in data_segments]
        expected = dict(zip((1, *range(7, 21)),
                            (3428, 7794, 7476, 6122, 50, 1736, 6986, 196,
                             4942, 3650, 5710, 3570, 6270, 4744, 5170)))
        data_block = fixture.disk.index(b'\x0dSCENARIO.DATA', 1024, 3072) - 6
        text_block = fixture.disk.index(b'\x0eSCENARIO.MESGS', 1024, 3072) - 6
        if (boot.get('WIZARDRY.CODE') != code or
                {sid: len(data) for sid, data in segments} != expected or
                struct.unpack_from('<HH', fixture.disk, data_block) != (148, 262) or
                struct.unpack_from('<HH', fixture.disk, text_block) != (262, 275) or
                len(scenario) != 114 * 512 or scenario[1:23] != b'THE KNIGHT OF DIAMONDS'):
            raise ValueError('Wizardry II disks must match the supported Knight of Diamonds release')
        fixture.copy(fixture.glob + 703 * 2, scenario[:504])
        for index, value in ((5, 148), (7, 2000), (10, 2)):
            fixture.put(fixture.glob + 2 * (index - 1), value)
        global_size = 3450
    else:
        extracted = ROOT / 'W68/extracted'
        paths = sorted(extracted.glob('[0-9][0-9]_*.bin'))
        if len(paths) != 15:
            raise ValueError(f'Expected 15 extracted code segments, found {len(paths)}')
        scenario = (extracted / 'SCENARIO.DATA').read_bytes()
        message_text = MessageText((extracted / 'WIZARDRY.CODE').read_bytes(), scenario)
        messages = message_text.rooms((extracted / 'SCENARIO.MESGS').read_bytes())
        segments = [(int(path.name[:2]),
                     message_text.segment(path.stem.split('_', 1)[1], path.read_bytes()))
                    for path in paths]
        with contextlib.redirect_stderr(io.StringIO()):
            fixture = Machine(ROOT / 'W68/disks/Scenario.dsk', '')
            fixture.castle()
        global_size = 3438
    castle_state = bytes(fixture.ram[fixture.glob:fixture.glob + global_size])
    return segments, scenario, messages, castle_state, fixture.disk[:6 * 512]


def packaged_files(build, edition):
    splash_rows = (ROOT / 'assets/splash.txt').read_bytes().removesuffix(b'\n').split(b'\n')
    if len(splash_rows) != 20 or any(
            len(row) > 80 or any(not 32 <= byte <= 126 for byte in row) for row in splash_rows):
        raise SystemExit('assets/splash.txt must contain 20 printable ASCII rows of at most 80 columns')
    listing = (build / 'w68.lst').read_text()
    app_end = re.search(r'^app_end +[AS]:([0-9A-Fa-f]{4})$', listing, re.M)
    if not app_end or int(app_end[1], 16) > 0x2700:
        raise SystemExit('W68 main segment must end at or below the guest segment at $2700')
    match = re.search(r'^castle_entry +[AS]:([0-9A-Fa-f]{4})$', listing, re.M)
    if not match:
        raise SystemExit('Missing castle_entry assembler symbol')
    ansi_match = re.search(r'^castle_ansi_entry +[AS]:([0-9A-Fa-f]{4})$', listing, re.M)
    if not ansi_match:
        raise SystemExit('Missing castle_ansi_entry assembler symbol')
    code = (build / 'w68.bin').read_bytes()
    load_address = 0x0100
    files = [
        ('W68.CMD', binary_records(code, load_address, 0x0300)),
        ('W68C.CMD', binary_records(code, load_address, int(match[1], 16))),
        ('W68A.CMD', binary_records(code, load_address, int(ansi_match[1], 16))),
    ]
    if not edition:
        return files

    segments, scenario, messages, castle_state, directory = scenario_files(edition)
    overlays = {}
    overlay_segments = [(12, 'spell'), (18, 'spell'), (20, 'maze')]
    if edition == 1:
        overlay_segments.extend(((9, 'specials'), (19, 'reward')))
    for segment, name in overlay_segments:
        bounds = re.findall(rf'^{name}_overlay_(?:start|end) +[AS]:([0-9A-Fa-f]{{4}})$',
                            listing, re.M)
        if len(bounds) != 2:
            raise SystemExit(f'Missing {name} overlay bounds')
        start, end = sorted(int(bound, 16) for bound in bounds)
        if not 0x3500 < start < end <= 0x5356:
            raise SystemExit(f'{name.capitalize()} code must fit in overlay {segment}')
        overlays[segment] = start, end
    files.extend((
        ('W680.DAT', castle_state),
        ('W68PARTY.DAT', bytes((0, 255, 255, 255, 255, 255, 255))),
        ('W68DIR.DAT', directory),
    ))
    for segment, data in segments:
        if segment in overlays:
            start, end = overlays[segment]
            if len(data) > start - 0x3500:
                raise SystemExit(f'Native code overlaps the original segment {segment}')
            data = data.ljust(start - 0x3500, b'\0') + code[start - load_address:end - load_address]
        files.append((f'W68{segment}.DAT', data))
    files.extend((('W68SCEN.DAT', scenario), ('W68MESGS.DAT', messages)))
    files.append(('W68ART.DAT', gallery_data()))
    return files


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--scenario', type=int, choices=(1, 2), default=1)
    args = parser.parse_args()
    build = ROOT / ('build/ii' if args.scenario == 2 else 'build')
    try:
        files = packaged_files(build, args.scenario)
    except (OSError, ValueError, KeyError) as error:
        parser.exit(1, f'Cannot package Wizardry {args.scenario}: {error}\n')
    drive, _, _ = make_drive(build, 1, files)
    source = (FLEX / 'build/flex2.dsk').read_bytes()
    if len(source) != 2 * DRIVE_BYTES:
        raise SystemExit('Build the C68 FLEX image first')
    (build / 'flex2.dsk').write_bytes(source)
    (build / 'wiz-test.dsk').write_bytes(source[:DRIVE_BYTES] + drive)

if __name__ == '__main__':
    main()
