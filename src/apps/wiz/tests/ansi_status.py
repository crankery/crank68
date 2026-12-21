"""Read W68A's position code from a captured redraw."""

from pathlib import Path
import re
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'scripts'))
from maze_position import decode_position


def location(redraw):
    token = re.search(rb'\x1b\[25;41H(@[0-9A-F]{6}) ', redraw)
    return decode_position(token[1].decode()) if token else None
