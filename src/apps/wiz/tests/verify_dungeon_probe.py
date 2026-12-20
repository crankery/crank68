"""Check that the reference reached the command loop and F changed the view."""
import csv
from pathlib import Path

root = Path(__file__).resolve().parents[1] / 'build'
base = root / 'dungeon'
forward = root / 'dungeon-forward'

def rows(folder):
    with (folder / 'trace.csv').open(newline='') as stream:
        return list(csv.DictReader(stream))

first, second = rows(base), rows(forward)
if len(first) != 43618 or len(second) != 44931:
    raise SystemExit(f'Unexpected RUNNER trace lengths: {len(first)}, {len(second)}')
for trace in (first, second):
    if (trace[-1]['segment'], trace[-1]['procedure'], trace[-1]['pc']) != ('1', '13', '0437'):
        raise SystemExit('Did not stop at the RUNNER keyboard request')
if (base / 'maze.txt').read_bytes() == (forward / 'maze.txt').read_bytes():
    raise SystemExit('Forward did not change the ASCII maze view')
for folder in (base, forward):
    resources = (folder / 'resources.txt').read_text()
    serial = (folder / 'serial.txt').read_text()
    if 'F)ORWARD  C)AMP    S)TATUS' not in serial or '\x1b' in serial:
        raise SystemExit(f'Missing plain ASCII dungeon menu in {folder}')
    if [line for line in serial.splitlines() if line.startswith('[RESOURCE')] != resources.splitlines():
        raise SystemExit(f'Resource callouts missing from serial output in {folder}')
    for marker in ('[RESOURCE graphics.WIZARDRY_P27',
                   '[RESOURCE disk.read file=SCENARIO.DATA',
                   '[RESOURCE disk.write file=SCENARIO.DATA'):
        if marker not in resources:
            raise SystemExit(f'Missing {marker} in {folder}')
print('PASS dungeon command loop and forward view')
