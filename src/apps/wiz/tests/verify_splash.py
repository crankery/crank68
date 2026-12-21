"""Verify the art, footer, and first Castle redraw from W68A's serial output."""
from pathlib import Path
import re

root = Path(__file__).resolve().parents[1]
serial = (root / 'build/splash-output.bin').read_bytes()
_, splash, after_key, castle = serial.split(b'\x1b[2J')
drawn = [(int(row), int(col), line)
         for row, col, line in re.findall(rb'\x1b\[(\d+);(\d+)H([^\x1b]*)', splash)]
art = (root / 'assets/splash.txt').read_bytes().splitlines()
if drawn[:20] != [(row, 1, line) for row, line in enumerate(art, 1)]:
    raise SystemExit('Startup drawing differs from the 20 rows in assets/splash.txt')
footer = [
    (21, 19, b'by Andrew Greenberg and Robert Woodhead 1981'),
    (22, 16, b'Motorola 6800 Flex 2 Version by Dave Hamilton 2026'),
    (24, 30, b'Press any key to enter'),
]
if drawn[20:] != footer:
    raise SystemExit('Startup credits or prompt are missing from the splash footer')
if b'! CASTLE' in after_key or b'MARKET' not in castle or b'Key ?' not in castle:
    raise SystemExit('Startup did not go to the Castle with a clean input state')
print('PASS startup art, footer, keypress wait, and Castle entry')
