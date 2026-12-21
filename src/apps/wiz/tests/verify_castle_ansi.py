"""Check that the Castle redraw does not retain the dungeon maze or keys."""
from pathlib import Path

from ansi_status import location

serial = (Path(__file__).resolve().parents[1] / 'build/explore-ansi-output.bin').read_bytes()
tail = serial[serial.rfind(b'\x1b[2J'):]
if b'! CASTLE' not in tail or location(tail) is not None or b'\x1b[25;41HKey E' not in tail:
    raise SystemExit('Castle redraw missing')
if b'\x1b[1;41H' in tail or b'?) Help' in tail:
    raise SystemExit('Dungeon maze or movement controls remain at the Castle')
if b'Prompt at left' in tail or b'\x1b[25;1H' in tail:
    raise SystemExit('Castle redraw retained a redundant control hint')
print('PASS Castle redraw clears the maze pane and movement controls')
