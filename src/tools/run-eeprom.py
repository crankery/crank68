#!/usr/bin/env python3
"""Launch the emulator with the packaged EEPROM, SD and SRAM disks."""
import argparse
import os
from pathlib import Path
import tempfile


ROOT = Path(__file__).resolve().parents[1]
IMAGES = ROOT / 'build/eeprom'


def seed(factory, target):
    if not target.exists():
        # Link into place only after writing a complete image. A concurrent
        # launch or a user copying in an image takes precedence over this seed.
        with tempfile.NamedTemporaryFile(dir=target.parent) as temp:
            temp.write(factory.read_bytes())
            temp.flush()
            try:
                os.link(temp.name, target)
            except FileExistsError:
                pass
    if target.stat().st_size != 1048576:
        raise ValueError(f'{target} must be exactly 1 MiB')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--apps-image', type=Path, default=IMAGES / 'FLEX.DSK')
    parser.add_argument('--scratch-image', type=Path, default=IMAGES / 'scratch.dsk')
    parser.add_argument('emulator_args', nargs=argparse.REMAINDER)
    args = parser.parse_args()
    try:
        if args.apps_image.resolve() == args.scratch_image.resolve() or (
            args.apps_image.exists() and args.scratch_image.exists()
            and args.apps_image.samefile(args.scratch_image)
        ):
            raise ValueError('Choose separate images for SD apps and SRAM scratch.')
        seed(IMAGES / 'apps-factory.dsk', args.apps_image)
        seed(IMAGES / 'scratch-factory.dsk', args.scratch_image)
    except (OSError, ValueError) as error:
        parser.exit(1, f'{error}\n')
    exe = ROOT / 'emu/build/bin/emu'
    command = [str(exe), '--load', str(ROOT / 'hw/roms/c68bios/c68.rom') + '@E000',
               '--sram-image', str(args.scratch_image), '--i2c-sd-image', str(args.apps_image),
               '--i2c-sd-dir', str(args.apps_image.parent)]
    for chip in range(4):
        command += ['--eeprom-image', str(IMAGES / f'chip{chip}.bin')]
    extra = args.emulator_args
    os.execv(exe, command + (extra[1:] if extra[:1] == ['--'] else extra))


if __name__ == '__main__':
    main()
