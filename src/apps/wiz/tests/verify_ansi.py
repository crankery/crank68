"""Check the 80x25 in-place dungeon display from real C68 serial output."""
from pathlib import Path
import csv
import re
import subprocess

from dungeon_probe import ROUTE

root = Path(__file__).resolve().parents[1]
serial = (root / 'build/ansi-output.bin').read_bytes()
last = serial.rfind(b'\x1b[2J')
if last < 0:
    raise SystemExit('ANSI clear missing')
tail = serial[last + 4:]
screen = [bytearray(b' ' * 80) for _ in range(25)]
row = col = 0
positions = []
i = 0
while i < len(tail):
    if tail[i] == 27:
        match = re.match(rb'\x1b\[([0-9]+);([0-9]+)H', tail[i:])
        if not match:
            raise SystemExit(f'Unexpected ANSI sequence at {i}')
        row, col = int(match[1]) - 1, int(match[2]) - 1
        if not 0 <= row < 25 or not 0 <= col < 80:
            raise SystemExit('Cursor outside 80x25')
        positions.append((row, col))
        i += len(match[0])
        continue
    if not 32 <= tail[i] < 127:
        raise SystemExit(f'Unexpected control character in redraw: {tail[i]:02x}')
    if col >= 80:
        raise SystemExit('Redraw wrapped past column 80')
    screen[row][col] = tail[i]
    col += 1
    i += 1

reference = root / 'build/dungeon-w'
right = (reference / 'maze.txt').read_text().splitlines()
if len(right) != 20:
    raise SystemExit('Unexpected probe dimensions')
if screen[8][:40].decode().rstrip() != 'MAZE COMMANDS':
    raise SystemExit('Maze command prompt missing')
if b'F)ORWARD L)EFT R)IGHT K)ICK' not in screen[10][:40]:
    raise SystemExit('Movement menu missing')
if b'C)AMP S)TATUS I)NSPECT' not in screen[11][:40]:
    raise SystemExit('Dungeon command menu missing')
for row in range(20):
    if screen[row][40:].decode().rstrip() != right[row]:
        raise SystemExit(f'Maze differs at row {row + 1}')
if b'F/W forward' not in screen[23][:40] or b'Last key: W' not in screen[22]:
    raise SystemExit('Missing controls or accepted-key indicator')
if b'E0 N1 L1 H0' not in screen[21]:
    raise SystemExit('Forward move did not update position and direction')
if b'PARTY' not in screen[0][:40] or b'DAVE' not in screen[1][:40]:
    raise SystemExit('Maze view is missing party status')
if len(positions) != 3 + 7 + 20 + 5:
    raise SystemExit(f'Expected 35 positioned rows, got {len(positions)}')

with (root / 'build/ansi.csv').open(newline='') as stream:
    actual = list(csv.DictReader(stream))
with (reference / 'trace.csv').open(newline='') as stream:
    expected = list(csv.DictReader(stream))
fields = ('step', 'segment', 'procedure', 'pc', 'opcode', 'frames', 'depth')
if len(actual) != len(expected) or any(
        any(got[field] != want[field] for field in fields)
        for got, want in zip(actual, expected)):
    raise SystemExit('ANSI W move differs from the Python guest trace')
if serial.count(b'\x1b[25;1H\x1b[2K[RESOURCE ') != 325:
    raise SystemExit('Resource markers lost in ANSI mode')
if b'\r\n' in tail:
    raise SystemExit('Redraw scrolled the terminal')
print('PASS ANSI 80x25 text, maze, controls, key feedback, and guest trace')

subprocess.run(['./build/prompt-test', 'explore-ansi', ROUTE + 'WWWWWWWWRWW'],
               cwd=root, check=True, capture_output=True)
corridor = (root / 'build/explore-ansi-output.bin').read_bytes().rsplit(b'\x1b[2J', 1)[1]
rows = re.findall(rb'\x1b\[\d+;41H([ -~]{40})', corridor)
if (b'E2 N8 L1 H1' not in corridor or len(rows) != 20 or
        not rows[6].rstrip().endswith(b'+---+') or any(row[19:].strip() for row in rows[2:19])):
    raise SystemExit('Near wall did not clip the far hallway at E2 N8')
print('PASS corridor clipping at E2 N8')
