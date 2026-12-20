"""Make a private test drive with the raw Pascal segments and W68.CMD."""
from pathlib import Path
import sys
import re
import contextlib
import io

ROOT = Path(__file__).resolve().parents[1]
FLEX = ROOT / '../../os/flex2'
sys.path.insert(0, str(FLEX / 'tools'))
from mkimage import binary_records, make_drive, DRIVE_BYTES  # noqa: E402

def gallery_data():
    """Pack each portrait in one 252-byte FLEX sector payload."""
    gallery = ROOT / 'W68-Gallery'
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

def main():
    build = ROOT / 'build'
    extracted = ROOT / 'W68/extracted'
    segments = sorted(extracted.glob('[0-9][0-9]_*.bin'))
    if len(segments) != 15:
        raise SystemExit(f'Expected 15 extracted code segments, found {len(segments)}')
    sys.path.insert(0, str(ROOT / 'W68'))
    from w68 import Machine
    with contextlib.redirect_stderr(io.StringIO()):
        fixture = Machine(ROOT / 'W68/disks/Scenario.dsk', '')
        fixture.castle()
    castle_state = bytes(fixture.ram[fixture.glob:fixture.glob + 3438])
    listing = (build / 'w68.lst').read_text()
    match = re.search(r'^castle_entry +[AS]:([0-9A-Fa-f]{4})$', listing, re.M)
    if not match:
        raise SystemExit('Missing castle_entry assembler symbol')
    ansi_match = re.search(r'^castle_ansi_entry +[AS]:([0-9A-Fa-f]{4})$', listing, re.M)
    if not ansi_match:
        raise SystemExit('Missing castle_ansi_entry assembler symbol')
    code = (build / 'w68.bin').read_bytes()
    files = [
        ('W68.CMD', binary_records(code, 0x0300, 0x0300)),
        ('W68C.CMD', binary_records(code, 0x0300, int(match[1], 16))),
        ('W68A.CMD', binary_records(code, 0x0300, int(ansi_match[1], 16))),
        ('WIZ0.DAT', castle_state),
        ('PARTY.DAT', bytes((0, 255, 255, 255, 255, 255, 255))),
        ('DIR.DAT', fixture.disk[:6 * 512]),
    ]
    files.extend((f'WIZ{int(path.name[:2])}.DAT', path.read_bytes()) for path in segments)
    files.extend((name, (extracted / source).read_bytes()) for name, source in
                 (('SCEN.DAT', 'SCENARIO.DATA'), ('MESGS.DAT', 'SCENARIO.MESGS')))
    files.append(('ART.DAT', gallery_data()))
    drive, _, _ = make_drive(build, 1, files)
    source = (FLEX / 'build/flex2.dsk').read_bytes()
    if len(source) != 2 * DRIVE_BYTES:
        raise SystemExit('Build the C68 FLEX image first')
    (build / 'flex2.dsk').write_bytes(source)
    (build / 'wiz-test.dsk').write_bytes(source[:DRIVE_BYTES] + drive)

if __name__ == '__main__':
    main()
