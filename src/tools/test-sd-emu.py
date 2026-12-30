#!/usr/bin/env python3
"""Boot FLEX with only the expansion RTC and SD interface attached."""
import argparse
from datetime import date
import os
from pathlib import Path
import select
import shutil
import subprocess
import tempfile
import time
from session_flex import flex_sectors

parser = argparse.ArgumentParser()
parser.add_argument('--drive-layout', choices=('sram-first', 'sd-first'), required=True)
parser.add_argument('--bios', action='store_true', help='boot C68 BIOS instead of MIKBUG')
args = parser.parse_args()
root = Path(__file__).resolve().parents[1]
drive = 2 if args.drive_layout == 'sram-first' else 0
disk_name = b'C68DATA' if drive == 2 else b'C68SYS'
sram_drive = 0 if drive == 2 else 1
rom = root / ('hw/roms/c68bios/c68.rom' if args.bios else 'build/system/mikbug2.rom')

with tempfile.TemporaryDirectory(prefix='crank68-sd-emu-') as directory:
    work = Path(directory)
    shutil.copyfile(root / 'build/system/flex2.dsk', work / 'sram.dsk')
    shutil.copyfile(root / 'build/system/FLEX.DSK', work / 'sd.dsk')
    command = [str(root / 'build/system/emu'),
               '--load', str(rom) + '@E000',
               '--sram-image', str(work / 'sram.dsk'),
               '--i2c-sd-image', str(work / 'sd.dsk')]
    days = [date.today()]
    with (work / 'stderr.log').open('wb') as errors:
        process = subprocess.Popen(command, cwd=work, stdin=subprocess.PIPE,
                                   stdout=subprocess.PIPE, stderr=errors)
        output = bytearray()

        def until(*markers):
            deadline = time.monotonic() + 90
            while not any(marker in output for marker in markers):
                if process.poll() is not None:
                    raise RuntimeError(f'Emulator exited {process.returncode}: '
                                       f'{output[-600:]!r}, {(work / "stderr.log").read_text()}')
                remaining = deadline - time.monotonic()
                if remaining <= 0:
                    raise TimeoutError(f'Waiting for {markers!r}: {output[-600:]!r}')
                readable, _, _ = select.select([process.stdout], [], [], min(remaining, 0.5))
                if readable:
                    output.extend(os.read(process.stdout.fileno(), 4096))
            return next(marker for marker in markers if marker in output)

        try:
            if not args.bios:
                until(b'MIKBUG 2/C68')
                process.stdin.write(b'f\r')
                process.stdin.flush()
            if until(b'DATE (MM,DD,YY)?', b'+++') == b'DATE (MM,DD,YY)?':
                raise RuntimeError('FLEX prompted for a date with the DS1307 enabled')
            days.append(date.today())
            output.clear()
            process.stdin.write(f'cat {drive}\r'.encode())
            process.stdin.flush()
            until(f'CATALOG OF DRIVE NUMBER {drive}'.encode())
            until(disk_name)
            until(b'+++')
            output.clear()
            process.stdin.write(f'copy {sram_drive}.boop.cmd {drive}.i2ctest.cmd\r'.encode())
            process.stdin.flush()
            until(b'+++')
        finally:
            if process.poll() is None:
                process.stdin.write(b'\x1d')
                process.stdin.flush()
                try:
                    process.wait(timeout=5)
                except subprocess.TimeoutExpired:
                    process.kill()
                    process.wait()

    assert process.returncode == 0
    date_bytes = (work / 'emu_memorydump.bin').read_bytes()[0xac0e:0xac11]
    assert date_bytes in {bytes((day.month, day.day, day.year % 100)) for day in days}, date_bytes
    source = (work / 'sram.dsk').read_bytes()[:512 * 1024]
    target = (work / 'sd.dsk').read_bytes()
    assert len(target) == 1048576
    expected = flex_sectors(source, 16, b'BOOP', b'CMD')
    written = flex_sectors(target, 32, b'I2CTEST', b'CMD')
    assert expected and written
    assert [source[at+4:at+256] for at in expected] == [target[at+4:at+256] for at in written]

print(f'{rom.name}: FLEX read the DS1307 date and cataloged and wrote drive {drive} over I²C.')
