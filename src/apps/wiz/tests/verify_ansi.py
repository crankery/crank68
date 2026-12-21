"""Check the 80x25 in-place dungeon display from real C68 serial output."""
from pathlib import Path
import csv
import re
import subprocess

from dungeon_probe import ROUTE
from ansi_status import location
from maze_view import map_cells, render_cells

root = Path(__file__).resolve().parents[1]
serial = (root / 'build/ansi-output.bin').read_bytes()
last = serial.rfind(b'\x1b[2J')
if last < 0:
    raise SystemExit('ANSI clear missing')
if b'\x1b[?25l' not in serial[:last] or b'\x1b[?25h' in serial:
    raise SystemExit('Cursor did not stay hidden while playing')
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
right = (reference / 'cell-maze.txt').read_text().splitlines()
if len(right) != 20:
    raise SystemExit('Unexpected probe dimensions')
if any(line[:40].strip() for line in screen[8:21]):
    raise SystemExit('Maze commands should leave room for messages')
for row in range(20):
    if screen[row][40:].decode() != right[row]:
        raise SystemExit(f'Maze differs at row {row + 1}')
if screen[4][52] != ord('\\') or screen[4][67] != ord('/'):
    raise SystemExit('Open corridor did not extend into the third square')
for near, middle, far in ((48, 50, 52), (71, 69, 67)):
    counts = [sum(row[col] == ord('.') for row in screen[:20])
              for col in (near, middle, far)]
    if not counts[0] > counts[1] > counts[2] > 0:
        raise SystemExit('Side-wall dots should get sparser down the corridor')
if screen[24][:40].rstrip() != b'?) Help  V) View' or b'Key W' not in screen[24][40:]:
    raise SystemExit('Bottom row is missing help or accepted-key indicator')
if location(tail) != (0, 1, 1, 0):
    raise SystemExit('Forward move did not update position and direction')
if (not screen[0].startswith(b'1 DAVE') or
        screen[0][27:40].strip() != b'10/10 OK' or screen[1][:40].strip()):
    raise SystemExit('The maze roster should start on row 1 with current/max HP and status')
if len(positions) != 1 + 20 + 2:
    raise SystemExit(f'Expected 23 positioned rows, got {len(positions)}')

with (root / 'build/ansi.csv').open(newline='') as stream:
    actual = list(csv.DictReader(stream))
with (reference / 'trace.csv').open(newline='') as stream:
    expected = list(csv.DictReader(stream))
fields = ('step', 'segment', 'procedure', 'pc', 'opcode', 'frames', 'depth')
if len(actual) != len(expected) or any(
        any(got[field] != want[field] for field in fields)
        for got, want in zip(actual, expected)):
    raise SystemExit('ANSI W move differs from the Python guest trace')
activity = b'\x1b[25;65H*'
if (activity not in serial or activity in tail or b'[RESOURCE ' in serial or
        re.search(rb'E\d+ N\d+ L\d+ H\d+', serial)):
    raise SystemExit('ANSI mode did not replace resource text and visible coordinates')
for chunk in re.split(rb'\x1b\[(?:2J|25;65H )', serial):
    if chunk.count(activity) > 1:
        raise SystemExit('Resource indicator was redrawn while already visible')
if b'\r\n' in tail:
    raise SystemExit('Redraw scrolled the terminal')
print('PASS ANSI 80x25 text, maze, help footer, key feedback, and guest trace')

subprocess.run(['./build/prompt-test', 'explore-ansi', ROUTE + 'W?WW'],
               cwd=root, check=True, capture_output=True)
before, restored, moved = (root / 'build/explore-ansi-output.bin').read_bytes().rsplit(b'\x1b[2J', 3)[1:]
maze, help_panel = before.split(b'\x1b[1;1H' + b' ' * 40, 1)
help_lines = dict((int(row), line) for row, line in
                  re.findall(rb'\x1b\[(\d+);1H([^\x1b]*)', help_panel))
if (help_lines.get(2) != b'Maze help' or
        [help_lines[row][:5].strip() for row in range(4, 14)] !=
        [b'F / W', b'L / A', b'R / D', b'K', b'C', b'S', b'I', b'Q', b'T', b'V'] or
        help_lines.get(25) != b'Press any key to return' or
        any(len(line) > 40 for line in help_lines.values()) or
        re.search(rb'\x1b\[\d+;41H', help_panel)):
    raise SystemExit('Help needs the complete set of maze commands in the left pane')
if not restored.startswith(maze) or location(moved) != (0, 2, 1, 0):
    raise SystemExit('Help did not restore the maze or swallowed the next real command')
print('PASS maze help redraw and dismissal without a guest command')

subprocess.run(['./build/prompt-test', 'explore-ansi', ROUTE + 'WWWWWWWWRWW'],
               cwd=root, check=True, capture_output=True)
corridor = (root / 'build/explore-ansi-output.bin').read_bytes().rsplit(b'\x1b[2J', 1)[1]
rows = re.findall(rb'\x1b\[\d+;41H([ -~]{40})', corridor)
scenario = (root / 'W68/extracted/SCENARIO.DATA').read_bytes()
expected = render_cells(map_cells(scenario, 2, 8, 1, 1))
if location(corridor) != (2, 8, 1, 1) or rows != [line.encode() for line in expected]:
    raise SystemExit('Side opening at E2 N8 differs from the map')
if rows[9][28:29] != b'|' or b'|' in rows[9][:20]:
    raise SystemExit('Right opening needs a vertical edge and the continuing left wall must stay open')
print('PASS map-based side opening at E2 N8')

subprocess.run(['./build/prompt-test', 'explore-ansi', ROUTE + 'W' * 8 + 'R'],
               cwd=root, check=True, capture_output=True)
right_wall = (root / 'build/explore-ansi-output.bin').read_bytes().rsplit(b'\x1b[2J', 1)[1]
rows = re.findall(rb'\x1b\[\d+;41H([ -~]{40})', right_wall)
expected = render_cells(map_cells(scenario, 0, 8, 1, 1))
if (location(right_wall) != (0, 8, 1, 1) or rows != [line.encode() for line in expected] or
        rows[9][28:29] != b'|' or rows[3][28:] != b'+' + b'-' * 11):
    raise SystemExit('Right wall at E0 N8 needs a vertical edge and a return across the side passage')
print('PASS right wall has a corner and side extension at E0 N8')

subprocess.run(['./build/prompt-test', 'explore-ansi', ROUTE + 'WWWWWWWWRWWWRWWWW'],
               cwd=root, check=True, capture_output=True)
door = (root / 'build/explore-ansi-output.bin').read_bytes().rsplit(b'\x1b[2J', 1)[1]
rows = re.findall(rb'\x1b\[\d+;41H([ -~]{40})', door)
expected = render_cells(map_cells(scenario, 3, 4, 1, 2))
if (location(door) != (3, 4, 1, 2) or rows != [line.encode() for line in expected] or
        b'+------------+' not in rows[5] or b'+------------+' not in rows[16] or
        rows[15][13:27] != b'|' + b' ' * 12 + b'|'):
    raise SystemExit('Door at E3 N4 must have a lintel and reach the wall’s floor line')
print('PASS map-based front door reaches the floor at E3 N4')

subprocess.run(['./build/prompt-test', 'explore-ansi', ROUTE + 'W' * 8 + 'RWWWRWWRR'],
               cwd=root, check=True, capture_output=True)
far_wall = (root / 'build/explore-ansi-output.bin').read_bytes().rsplit(b'\x1b[2J', 1)[1]
rows = re.findall(rb'\x1b\[\d+;41H([ -~]{40})', far_wall)
expected = render_cells(map_cells(scenario, 3, 6, 1, 0))
if (location(far_wall) != (3, 6, 1, 0) or rows != [line.encode() for line in expected] or
        rows[5][12:28] != b'+--------------+' or rows[14][12:28] != rows[5][12:28] or
        sum(row[13:27].count(b'.') for row in rows[6:14]) != 4):
    raise SystemExit('Front wall at E3 N6 must stop at both nearer corridor walls')
print('PASS front wall is clipped by the corridor at E3 N6')

subprocess.run(['./build/prompt-test', 'explore-ansi', ROUTE + 'LLWVV'],
               cwd=root, check=True, capture_output=True)
blocked, _, restored = (root / 'build/explore-ansi-output.bin').read_bytes().rsplit(b'\x1b[2J', 3)[1:]
if location(blocked) != (0, 0, 1, 2) or b'Key W  BLOCKED' not in blocked:
    raise SystemExit('Compact status did not report a blocked forward move')
rows = re.findall(rb'\x1b\[\d+;41H([ -~]{40})', blocked)
wall_posts = rows[3].index(b'+')
if sum(b'.' in row[:wall_posts] for row in rows[4:16]) < 3 or restored != blocked:
    raise SystemExit('The close face should scatter dots across heights and stay stable on redraw')
