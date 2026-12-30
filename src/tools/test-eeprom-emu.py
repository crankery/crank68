#!/usr/bin/env python3
"""Exercise EEPROM boot and the three-drive layout through the real emulator."""
from contextlib import contextmanager
import os
from pathlib import Path
import select
import subprocess
import sys
import tempfile
import time

from session_flex import flex_sectors


ROOT = Path(__file__).resolve().parents[1]
FACTORY = ROOT / 'build/eeprom'
EMU = ROOT / 'emu/build/bin/emu'
BIOS = ROOT / 'hw/roms/c68bios/c68.rom'
MIKBUG = ROOT / 'hw/roms/mikbug2/mikbug2.rom'
sys.path.insert(0, str(ROOT / 'os/flex2/tools'))
from mkimage import format_volume


@contextmanager
def session(args, cwd):
    with subprocess.Popen(args, cwd=cwd, stdin=subprocess.PIPE,
                          stdout=subprocess.PIPE, stderr=subprocess.STDOUT) as child:
        def until(marker, command=b''):
            if command:
                child.stdin.write(command + b'\r')
                child.stdin.flush()
            output = bytearray()
            deadline = time.monotonic() + 10
            while marker not in output and time.monotonic() < deadline:
                if select.select([child.stdout], [], [], 0.1)[0]:
                    chunk = os.read(child.stdout.fileno(), 8192)
                    if not chunk:
                        break
                    output.extend(chunk)
            assert marker in output, bytes(output[-2000:])
            return bytes(output)

        try:
            yield until
            child.stdin.write(b'\x1d')
            child.stdin.flush()
            assert child.wait(timeout=5) == 0
        finally:
            if child.poll() is None:
                child.kill()
                child.wait()


def payload(disk, sectors_per_track, name, extension):
    offsets = flex_sectors(disk, sectors_per_track, name, extension)
    assert offsets, name
    return b''.join(disk[at+4:at+256] for at in offsets)


def main():
    chip_images = [FACTORY / f'chip{chip}.bin' for chip in range(4)]
    eeprom = (FACTORY / 'system.dsk').read_bytes()
    assert b''.join(path.read_bytes() for path in chip_images) == eeprom
    with tempfile.TemporaryDirectory(prefix='crank68-eeprom-') as directory:
        work = Path(directory)
        sd = work / 'FLEX.DSK'
        scratch = work / 'scratch.dsk'
        launch = [sys.executable, str(ROOT / 'tools/run-eeprom.py'),
                  '--apps-image', str(sd), '--scratch-image', str(scratch)]
        with session(launch, work) as wait:
            assert b'DATE (MM,DD,YY)' not in wait(b'+++')
            assert b'C68SYS' in wait(b'+++', b'cat 0')
            assert b'SECTORS LEFT = 2032' in wait(b'+++', b'cat 1')
            apps = wait(b'+++', b'cat 2')
            assert b'C68APPS' in apps and b'ROGUE' in apps and b'RFL01' in apps
            assert b'DISK ERROR' not in wait(b'+++', b'2.boop')
            wait(b'+++', b'copy 2.boop.cmd 1.scratch.cmd')
            wait(b'+++', b'copy 2.boop.cmd 2.sdcopy.cmd')
            assert b'DISK ERROR #11' in wait(b'+++', b'copy 2.boop.cmd 0.forbid.cmd')
        assert b''.join(path.read_bytes() for path in chip_images) == eeprom
        expected = payload(sd.read_bytes(), 32, b'BOOP', b'CMD')
        assert payload(scratch.read_bytes()[:524288], 16, b'SCRATCH', b'CMD') == expected
        assert payload(sd.read_bytes(), 32, b'SDCOPY', b'CMD') == expected
        with session(launch, work) as wait:
            wait(b'+++')
            assert b'SCRATCH .CMD' in wait(b'+++', b'cat 1')
            assert b'SDCOPY  .CMD' in wait(b'+++', b'cat 2')

        other = bytearray((FACTORY / 'apps-factory.dsk').read_bytes())
        other[2 * 256 + 16:2 * 256 + 23] = b'GAMES  '
        (work / 'games.dsk').write_bytes(other)
        (work / 'bad.dsk').write_bytes(bytes(len(other)))
        with session(launch, work) as wait:
            wait(b'+++')
            wait(b'\r\n:', b'mon')
            listing = wait(b'\r\n:', b'sd')
            assert b'Mounted: FLEX.DSK' in listing and b'GAMES.DSK' in listing
            assert b'BAD.DSK' not in listing and b'SCRATCH.DSK' not in listing
            assert b'Mounted: GAMES.DSK' in wait(b'\r\n:', b'sd games.dsk')
            assert b'SD command failed' in wait(b'\r\n:', b'sd bad.dsk')
            assert b'Mounted: GAMES.DSK' in wait(b'\r\n:', b'sd')
            wait(b'+++', b'f')
            assert b'DISK: GAMES' in wait(b'+++', b'cat 2')
            wait(b'+++', b'copy 2.boop.cmd 2.swapped.cmd')
        assert payload((work / 'games.dsk').read_bytes(), 32, b'SWAPPED', b'CMD') == expected
        assert flex_sectors(sd.read_bytes(), 32, b'SWAPPED', b'CMD') is None

        # Put FLEX2.SYS across the boundary between the third and fourth
        # EEPROMs to exercise chip selection both during boot and after it.
        files = [('PADDING.BIN', bytes(736 * 252))]
        files += [(f'{name.decode()}.{ext.decode()}', payload(eeprom, 16, name, ext))
                  for name, ext in ((b'FLEX2', b'SYS'), (b'CAT', b'CMD'), (b'ERRORS', b'SYS'))]
        spanning, _, _ = format_volume(files, 'C68SYS', 64, 16, eeprom[:256])
        assert spanning[5] == 47
        monitor = [str(EMU), '--load', str(MIKBUG) + '@E000']
        for chip in range(4):
            part = work / f'spanning{chip}.bin'
            part.write_bytes(spanning[chip * 65536:(chip + 1) * 65536])
            monitor += ['--eeprom-image', str(part)]
        with session(monitor, work) as wait:
            wait(b'MIKBUG 2/C68')
            wait(b'+++', b'f')
            assert b'C68SYS' in wait(b'+++', b'cat 0')
        with session(monitor[:-2], work) as wait:
            wait(b'MIKBUG 2/C68')
            wait(b'EEPROM FLEX boot failed', b'f')

    print('EEPROM boot, SD list and remount, chip-boundary reads, and persistent writes passed.')


if __name__ == '__main__':
    main()
