#!/usr/bin/env python3
"""Build a 1 MiB FLEX disk with build provenance and link its RAM boot sector."""
import argparse
from pathlib import Path
import json
import hashlib
import os
import subprocess
import sys
from datetime import datetime, timezone
import runpy
from stories import story_files
from disk_layout import DRIVES, TRACKS, DRIVE_BYTES, LABELS, file_drive

distribution_files = runpy.run_path(str(Path(__file__).with_name("source-disk.py")))["distribution_files"]
floor_files = runpy.run_path(str(Path(__file__).resolve().parents[3] / "apps/rogue" / "generate_floors.py"))["floor_files"]

APPS_DIR = Path(__file__).resolve().parents[3] / 'apps'
APP_COMMANDS = {
    'CHESS.CMD': APPS_DIR / 'chess68/CHESS.CMD',
    'CRIB.CMD': APPS_DIR / 'crib/CRIB.CMD',
    'FT.CMD': APPS_DIR / 'ft/FT.CMD',
    'SCW.CMD': APPS_DIR / 'scw/SCW.CMD',
}

SECTOR = 256


def binary_records(data, address, entry):
    """FLEX binary records: 02 addr-hi addr-lo count data; 16 entry-hi entry-lo."""
    result = bytearray()
    for offset in range(0, len(data), 255):
        part = data[offset:offset + 255]
        result.extend(b'\x02' + (address + offset).to_bytes(2, 'big') + bytes([len(part)]) + part)
    result.extend(b'\x16' + entry.to_bytes(2, 'big'))
    return bytes(result)


def build_info(root, files):
    """Stamp each packaged image; content ID excludes the stamp itself."""
    digest = hashlib.sha256()
    for name, payload in sorted(files + [('BOOT.BIN', (root / 'boot.bin').read_bytes())]):
        digest.update(name.encode('ascii') + b'\0')
        digest.update(hashlib.sha256(payload).digest())
    epoch = os.environ.get('SOURCE_DATE_EPOCH')
    now = datetime.fromtimestamp(int(epoch), timezone.utc) if epoch else datetime.now(timezone.utc)
    revision, dirty = 'unavailable', None
    try:
        source = Path(__file__).resolve().parents[3]
        revision = subprocess.check_output(['git', 'rev-parse', '--short=12', 'HEAD'],
                                           cwd=source, stderr=subprocess.DEVNULL, text=True).strip()
        dirty = bool(subprocess.check_output(['git', 'status', '--porcelain', '--untracked-files=normal', '--', '.'],
                                             cwd=source, stderr=subprocess.DEVNULL, text=True))
    except (OSError, subprocess.CalledProcessError):
        pass
    info = dict(built_utc=now.strftime('%Y-%m-%d %H:%M:%S UTC'), revision=revision,
                dirty=dirty, content_id=digest.hexdigest()[:16],
                z68_sha256=hashlib.sha256((root / 'z68.bin').read_bytes()).hexdigest())
    lines = ['C68 FLEX image build',
             'Built: ' + info['built_utc'],
             'Content ID: ' + info['content_id'],
             'Git: ' + revision + (' (modified)' if dirty else ''),
             'Z68 SHA256: ' + info['z68_sha256'][:16],
             'Drives: 0 system/BASIC, 1 games/my files',
             'Read this file: LIST 0.BUILD.TXT']
    # FLEX text uses CR line endings; sector padding is supplied by make_drive.
    return info, ('\r'.join(lines) + '\r').encode('ascii')


def wizardry_files(root, edition):
    scripts = APPS_DIR / 'wiz/scripts'
    sys.path.insert(0, str(scripts))
    try:
        package = runpy.run_path(str(scripts / 'package.py'))
        files = package['packaged_files'](root, edition)
    except (OSError, ValueError, KeyError) as error:
        raise SystemExit(f'Cannot package W68: {error}') from error
    finally:
        sys.path.remove(str(scripts))
    return [(name, data) for name, data in files if name == 'W68A.CMD' or name.endswith('.DAT')]


def make_image(edition):
    root = Path('build')
    z68 = (root / 'z68.bin').read_bytes()
    assert 0 < len(z68) <= 0x7E00 - 0x0300, 'Z68 overlaps its reserved stack or FLEX'
    vera = (root / 'vera.bin').read_bytes()
    assert 0 < len(vera) <= 0x7E00 - 0x0300, 'VERA exceeds FLEX application RAM'
    boop = (root / 'boop.bin').read_bytes()
    assert 0 < len(boop) <= 0x7E00 - 0x0300, 'BOOP exceeds FLEX application RAM'
    rogue = (root / 'rogue.bin').read_bytes()
    assert 0 < len(rogue) <= 0x7E00 - 0x0300, 'ROGUE exceeds FLEX application RAM'
    ladder = (root / 'ladder.bin').read_bytes()
    assert 0 < len(ladder) <= 0x7E00 - 0x0300, 'LADDER exceeds FLEX application RAM'
    files = [
        ('Z68.CMD', binary_records(z68, 0x0300, 0x0300)),
        ('VERA.CMD', binary_records(vera, 0x0300, 0x0300)),
        ('BOOP.CMD', binary_records(boop, 0x0300, 0x0300)),
        ('ROGUE.CMD', binary_records(rogue, 0x0300, 0x0300)),
        ('LADDER.CMD', binary_records(ladder, 0x0300, 0x0300)),
        ('FLEX2.SYS', binary_records((root / 'c68flex.bin').read_bytes(), 0xA100, 0xAD00)),
        ('MSBASIC.CMD', binary_records((root / 'msbasic.bin').read_bytes(), 0, 0)),
    ]
    files.extend((name, path.read_bytes()) for name, path in APP_COMMANDS.items())
    wizardry = wizardry_files(root, edition)
    files.extend(distribution_files())
    files.extend(floor_files())
    stories = story_files()
    fixtures = [(name, (root / name).read_bytes()) for name in
                ('CZECH.DAT', 'VMBOOT.DAT', 'VMFAIL.DAT', 'VMLIMIT.DAT')]
    info, stamp = build_info(root, files + stories + fixtures + wizardry)
    info['wizardry'] = edition
    files.append(('BUILD.TXT', stamp))
    image = bytearray()
    drives = []
    for drive in range(DRIVES):
        selected = [(name, payload) for name, payload in files if file_drive(name) == drive]
        if drive == 0:
            selected.extend(wizardry)
        if drive == 1:
            selected.extend(stories)
            for name in ('CZECH.DAT', 'VMBOOT.DAT', 'VMFAIL.DAT', 'VMLIMIT.DAT'):
                assert name not in dict(stories), f'Local story name reserved for acceptance tests: {name}'
                selected.append((name, (root / name).read_bytes()))
        disk, manifest, free = make_drive(root, drive, selected)
        image.extend(disk)
        drives.append(dict(drive=drive, label=LABELS[drive], offset=drive * DRIVE_BYTES,
                           files=manifest, free_sectors=free))
    (root / 'flex2.dsk').write_bytes(image)
    (root / 'image.json').write_text(json.dumps(dict(
        build=info, geometry=dict(drives=DRIVES, tracks_per_drive=TRACKS,
                      sectors_per_track=16, sector_bytes=256), drives=drives), indent=2) + '\n')
    print(f'Created {len(image):,}-byte SRAM image with {DRIVES} drives: ' +
          ', '.join(f"{d['drive']}: {len(d['files'])} files, {d['free_sectors']} free" for d in drives))


def make_drive(root, drive, files):
    boot = (root / 'boot.bin').read_bytes() if drive == 0 else b''
    volume = format_volume(files, LABELS[drive], TRACKS, 16, boot)
    for name, payload in files:
        (root / name).write_bytes(payload)
    return volume


def format_volume(files, label, tracks, sectors_per_track, boot=b''):
    """Build a standalone raw FLEX volume using the supplied geometry."""
    def ts(index):
        track, sector = divmod(index, sectors_per_track)
        return bytes((track, sector + 1))

    sectors = tracks * sectors_per_track
    if len(files) > (sectors_per_track - 4) * 10:
        raise ValueError(f'{label} directory capacity exceeded')
    if len(boot) > SECTOR:
        raise ValueError(f'{label} bootstrap exceeds one sector')
    image = bytearray(sectors * SECTOR)
    image[:len(boot)] = boot
    # Track 0: boot sectors 1/2, SIR 3, reserved 4, directory from sector 5.
    for index in range(4, sectors_per_track - 1):
        image[index * SECTOR:index * SECTOR + 2] = ts(index + 1)
    next_free = sectors_per_track
    manifest = []
    for number, (name, payload) in enumerate(files):
        count = (len(payload) + 251) // 252
        if not count or next_free + count >= sectors:
            raise ValueError(f'{label} cannot fit {name}')
        start = next_free
        for seq in range(count):
            index = start + seq
            offset = index * SECTOR
            if seq + 1 < count:
                image[offset:offset + 2] = ts(index + 1)
            image[offset + 2:offset + 4] = (seq + 1).to_bytes(2, 'big')
            chunk = payload[seq * 252:(seq + 1) * 252]
            image[offset + 4:offset + 4 + len(chunk)] = chunk
        entry = bytearray(24)
        stem, ext = name.split('.')
        entry[:len(stem)] = stem.encode('ascii')
        entry[8:8 + len(ext)] = ext.encode('ascii')
        entry[13:15] = ts(start)
        entry[15:17] = ts(start + count - 1)
        entry[17:19] = count.to_bytes(2, 'big')
        entry[21:24] = bytes([11, 1, 26])
        offset = (4 + number // 10) * SECTOR + 16 + (number % 10) * 24
        image[offset:offset + 24] = entry
        manifest.append(dict(name=name, start=list(ts(start)), sectors=count, bytes=len(payload)))
        if name == 'FLEX2.SYS':
            image[5:7] = ts(start)  # LINK's boot-sector convention.
        next_free += count
    for index in range(next_free, sectors - 1):
        image[index * SECTOR:index * SECTOR + 2] = ts(index + 1)
    sir = bytearray(24)
    label = label.encode('ascii')
    sir[:len(label)] = label
    sir[13:15] = ts(next_free)
    sir[15:17] = ts(sectors - 1)
    sir[17:19] = (sectors - next_free).to_bytes(2, 'big')
    sir[19:22] = bytes([11, 1, 26])
    sir[22:24] = bytes([tracks - 1, sectors_per_track])
    image[2 * SECTOR + 16:2 * SECTOR + 40] = sir
    return image, manifest, sectors - next_free

if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--wizardry', type=int, choices=(0, 1, 2), default=0)
    make_image(parser.parse_args().wizardry)
