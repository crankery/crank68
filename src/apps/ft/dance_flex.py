"""Compile DANCE10.BIN into ANSI rows for FT's background renderer."""

import argparse
from itertools import groupby
from pathlib import Path

SIZE = 10
TOP = 9
LEFT = 61
FRAME_COUNT = 32
POSE_SIZE = SIZE * SIZE // 2


def emit_bytes(output, values):
    for start in range(0, len(values), 16):
        output.append("        .byte " + ",".join(map(str, values[start:start + 16])))


def compile_dance(data):
    sequence = data[:FRAME_COUNT]
    packed = data[FRAME_COUNT:]
    if (len(sequence) != FRAME_COUNT or len(packed) % POSE_SIZE or
            max(sequence) >= len(packed) // POSE_SIZE):
        raise ValueError("expected a DANCE10.BIN frame sequence and packed 10×10 poses")

    # Reuse identical rows at the same screen position across poses. Include
    # absolute positioning and a style reset so gameplay can interrupt a row.
    row_ids = {}
    poses = []
    for start in range(0, len(packed), POSE_SIZE):
        pixels = bytes(nibble for value in packed[start:start + POSE_SIZE]
                       for nibble in (value >> 4, value & 15))
        pose = []
        for row_number, offset in enumerate(range(0, len(pixels), SIZE), TOP):
            row = pixels[offset:offset + SIZE]
            key = (row_number, row)
            pose.append(row_ids.setdefault(key, len(row_ids)))
        poses.append(pose)

    if len(row_ids) > 255:
        raise ValueError("too many distinct screen rows for the FT dancer")
    output = ["; Generated from DANCE10.BIN.", f"        .equ dancer_height, {SIZE}",
              "dancer_frames:"]
    output.extend(f"        .word dancer_pose_{pose}" for pose in sequence)
    for index, pose in enumerate(poses):
        output.append(f"dancer_pose_{index}:")
        emit_bytes(output, pose)
    output.append("dancer_ansi_rows:")
    output.extend(f"        .word dancer_row_{index}" for index in row_ids.values())
    for (row_number, row), index in row_ids.items():
        ansi = [f"\x1b[{row_number};{LEFT}H"]
        for color, cells in groupby(row):
            spaces = " " * sum(1 for _ in cells)
            ansi.append(f"\x1b[{(40 if color < 8 else 92) + color}m{spaces}")
        ansi.append("\x1b[0m\0")
        output.append(f"dancer_row_{index}:")
        emit_bytes(output, "".join(ansi).encode("ascii"))
    return "\n".join(output) + "\n"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    try:
        output = compile_dance(args.source.read_bytes())
    except ValueError as error:
        parser.error(str(error))
    args.output.write_text(output, encoding="ascii")


if __name__ == "__main__":
    main()
