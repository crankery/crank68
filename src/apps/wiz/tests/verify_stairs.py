"""Check that the stair question stays visible after an unrelated W key."""
from pathlib import Path
import re
from ansi_status import location

root = Path(__file__).resolve().parents[1]
serial = (root / 'build/ansi-stairs-output.bin').read_bytes()
last = serial.rfind(b'\x1b[2J')
if last < 0:
    raise SystemExit('Missing ANSI redraw at the stairs question')
tail = serial[last:]
def line(row, col):
    match = re.search(rb'\x1b\[' + str(row).encode() + b';' +
                      str(col).encode() + rb'H([^\x1b]*)', tail)
    if not match:
        raise SystemExit(f'Missing row {row}, column {col}')
    return match[1]

if b'STAIRS GOING UP' not in line(9, 1) or b'TAKE THEM (Y/N)?' not in line(11, 1):
    raise SystemExit('Stairs question not shown')
if b'STAIRS: Y up  N stay in maze' not in line(25, 1):
    raise SystemExit('Stairs controls missing')
if location(tail) != (0, 0, 1, 0):
    raise SystemExit('Stairs key changed position')
if b'Key W' not in line(25, 41) or b'BLOCKED' in line(25, 41):
    raise SystemExit('W was incorrectly treated as a blocked maze move')
if b'CAMP' in tail or b'\r\n' in tail:
    raise SystemExit('Stale camp screen or terminal scroll in stairs display')
print('PASS stairs question remains visible after W; N can decline it')
