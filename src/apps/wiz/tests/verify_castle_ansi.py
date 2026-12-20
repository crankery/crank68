"""Check that the Castle redraw does not retain the dungeon maze or keys."""
from pathlib import Path


serial = (Path(__file__).resolve().parents[1] / 'build/explore-ansi-output.bin').read_bytes()
tail = serial[serial.rfind(b'\x1b[2J'):]
if b'! CASTLE' not in tail or b'L0 H0' not in tail:
    raise SystemExit('Castle redraw missing')
if b'\x1b[1;41H' in tail or b'F/W forward' in tail:
    raise SystemExit('Dungeon maze or movement controls remain at the Castle')
if b'Prompt at left' not in tail:
    raise SystemExit('Castle guidance missing')
print('PASS Castle redraw clears the maze pane and movement controls')
