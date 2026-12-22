"""Compare the real C68 dungeon wait and ASCII serial output with the probe."""
import csv
from collections import Counter
from pathlib import Path
import sys

root = Path(__file__).resolve().parents[1]
case = sys.argv[1] if len(sys.argv) > 1 else 'dungeon'
if case not in ('dungeon', 'forward', 'encounter'):
    raise SystemExit('Expected dungeon, forward, or encounter')
reference = root / 'build' / {'dungeon': 'dungeon', 'forward': 'dungeon-forward',
                               'encounter': 'encounter-probe'}[case]
with (reference / 'trace.csv').open(newline='') as stream:
    expected = list(csv.DictReader(stream))
with (root / 'build' / f'{case}.csv').open(newline='') as stream:
    actual = list(csv.DictReader(stream))
fields = ('step', 'segment', 'procedure', 'pc', 'opcode', 'frames', 'depth')
if len(actual) != len(expected):
    raise SystemExit(f'{case}: {len(actual)} steps, expected {len(expected)}')
for i, (want, got) in enumerate(zip(expected, actual), 1):
    if any(want[field] != got[field] for field in fields):
        raise SystemExit(f'{case}: trace differs at step {i}: {want} / {got}')

serial = (root / 'build' / f'{case}-output.bin').read_bytes()
for marker, path, rows in ((b'W68 SCREEN\r\n', 'screen.txt', 24),
                           (b'W68 MAZE\r\n', 'cell-maze.txt', 20)):
    if marker not in serial:
        raise SystemExit(f'{case}: missing {marker!r}')
    screen = serial.rsplit(marker, 1)[1].split(b'\r\n')[:rows]
    if len(screen) != rows or any(len(row) != 40 for row in screen):
        raise SystemExit(f'{case}: expected {rows} rows of 40 ASCII columns')
    shown = '\n'.join(row.decode('ascii').rstrip() for row in screen).rstrip() + '\n'
    want = '\n'.join(row.rstrip() for row in (reference / path).read_text().splitlines()).rstrip() + '\n'
    if shown != want:
        raise SystemExit(f'{case}: {path} differs from the probe')

markers = [line.decode('ascii') for line in serial.splitlines()
           if line.startswith(b'[RESOURCE')]
if len(markers) != serial.count(b'[RESOURCE') or any(not line.endswith(']') for line in markers):
    raise SystemExit(f'{case}: malformed resource marker')
source = (reference / 'resources.txt').read_text().splitlines()
party_writes = [line for line in markers if line.startswith('[RESOURCE disk.write file=W68PARTY.DAT ')]
if party_writes != ['[RESOURCE disk.write file=W68PARTY.DAT block=0000 bytes=0007]']:
    raise SystemExit(f'{case}: expected one saved party choice, got {party_writes}')
def kind(line):
    return line.split()[1]
target_kinds = Counter(map(kind, (line for line in markers if line not in party_writes)))
source_kinds = Counter(map(kind, source))
target_kinds.pop('asset.W68', None)
target_kinds.pop('graphics.HGR', None)
if target_kinds != source_kinds:
    raise SystemExit(f'{case}: resource calls differ: {target_kinds} / {source_kinds}')
if not any(line.startswith('[RESOURCE asset.W68 segment=') for line in markers):
    raise SystemExit(f'{case}: missing segment asset markers')
if b'\x1b' in serial:
    raise SystemExit(f'{case}: unexpected terminal escape')
print(f'PASS {case}: {len(actual)} P-code steps, ASCII screen and maze, {len(markers)} resource markers')
