"""Verify repeated forward moves when the ASCII maze view looks unchanged."""
import csv
from pathlib import Path
import re

root = Path(__file__).resolve().parents[1]
serial = (root / 'build/ansi-repeat-output.bin').read_bytes()
last = serial.rfind(b'\x1b[2J')
if last < 0:
    raise SystemExit('Missing final ANSI redraw')
tail = serial[last:]
position = re.search(rb'\x1b\[22;41H([^\x1b]*)', tail)
key = re.search(rb'\x1b\[23;41H([^\x1b]*)', tail)
if not position or b'E0 N2 L1 H0' not in position[1]:
    raise SystemExit('Second W did not advance north')
if not key or b'Last key: W' not in key[1] or b'BLOCKED' in key[1]:
    raise SystemExit('Second W was not reported as a successful move')
if b'\r\n' in tail:
    raise SystemExit('ANSI redraw scrolled')
with (root / 'build/ansi-repeat.csv').open(newline='') as stream:
    actual = list(csv.DictReader(stream))
with (root / 'build/dungeon-ww/trace.csv').open(newline='') as stream:
    expected = list(csv.DictReader(stream))
fields = ('step', 'segment', 'procedure', 'pc', 'opcode', 'frames', 'depth')
if len(actual) != len(expected) or any(
        any(got[field] != want[field] for field in fields)
        for got, want in zip(actual, expected)):
    raise SystemExit('Repeated W differs from Python guest trace')
print('PASS second W advances to E0 N2 despite the similar wall view')
