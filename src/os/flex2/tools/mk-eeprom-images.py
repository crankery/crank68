#!/usr/bin/env python3
"""Package the EEPROM system, SD apps and blank SRAM scratch disks."""
import json
from pathlib import Path

from disk_layout import BASIC_FILES, DRIVE_BYTES
from mkimage import APP_COMMANDS, format_volume


APP_FILES = BASIC_FILES | APP_COMMANDS.keys() | {
    'Z68.CMD', 'VERA.CMD', 'BOOP.CMD', 'ROGUE.CMD', 'LADDER.CMD',
    'RENUMX.CMD', 'W68A.CMD',
}


def main():
    build = Path('build')
    if (build / 'image-config').read_text().split()[0] != 'eeprom-first':
        raise SystemExit('Build with DRIVE_LAYOUT=eeprom-first for the EEPROM boot image.')
    output = Path('../../build/eeprom')
    output.mkdir(parents=True, exist_ok=True)
    source = json.loads((build / 'image.json').read_text())
    system, apps = [], []
    for drive in source['drives']:
        for entry in drive['files']:
            name = entry['name']
            volume = apps if name in APP_FILES or name.endswith(('.DAT', '.BAS')) else system
            volume.append((name, (build / name).read_bytes()))

    boot = (build / 'boot-eeprom.bin').read_bytes()
    eeprom, system_files, _ = format_volume(system, 'C68SYS', 64, 16, boot)
    sd, app_files, _ = format_volume(apps, 'C68APPS', 128, 32)
    scratch, _, _ = format_volume([], 'SCRATCH', 128, 16)
    (output / 'system.dsk').write_bytes(eeprom)
    for chip in range(4):
        start = chip * 65536
        (output / f'chip{chip}.bin').write_bytes(eeprom[start:start + 65536])
    (output / 'apps-factory.dsk').write_bytes(sd)
    (output / 'scratch-factory.dsk').write_bytes(scratch + bytes(DRIVE_BYTES))
    print(f'EEPROM system has {len(system_files)} files, SD apps has {len(app_files)}, SRAM is blank.')


if __name__ == '__main__':
    main()
