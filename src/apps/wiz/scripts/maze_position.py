"""Decode the location token displayed by W68A."""

import argparse


def decode_position(token):
    """Return east, north, dungeon level, and heading."""
    digits = token.removeprefix('@')
    if len(digits) != 6:
        raise ValueError('expected six hexadecimal digits, optionally prefixed by @')
    north, level_heading, east = bytes.fromhex(digits)
    level_heading ^= 0xA9
    return east ^ 0xB7, north ^ 0x6D, level_heading >> 2, level_heading & 3


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('token', help='the @ token from the bottom-right display')
    args = parser.parse_args()
    try:
        east, north, level, heading = decode_position(args.token)
    except ValueError:
        parser.error('expected six hexadecimal digits, optionally prefixed by @')
    print(f'E{east} N{north} L{level} H{heading} ({("north", "east", "south", "west")[heading]})')


if __name__ == '__main__':
    main()
