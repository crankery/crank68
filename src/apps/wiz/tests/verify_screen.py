"""Check the plain serial screen produced by the emulator."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[1]
case = sys.argv[1] if len(sys.argv) > 1 else 'prompt'
data = (ROOT / f'build/{case}-output.bin').read_bytes()
marker = b'W68 SCREEN\r\n'
if marker not in data:
    raise SystemExit('Missing W68 screen marker')
screen = data.rsplit(marker, 1)[1].split(b'\r\n')[:24]
if len(screen) != 24 or any(len(row) != 40 for row in screen):
    raise SystemExit('Expected 24 serial rows of 40 columns')
actual = '\n'.join(row.decode('ascii').rstrip() for row in screen).rstrip() + '\n'
expected = (ROOT / f'W68/reference/{case}.txt').read_text()
if actual != expected:
    raise SystemExit(f'Screen mismatch\nExpected: {expected!r}\nActual:   {actual!r}')
print(f'PASS {case} screen')
