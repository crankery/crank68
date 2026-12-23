"""Exercise the Knight of Diamonds package with the supplied veteran roster."""
import os
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory

ROOT = Path(__file__).resolve().parents[1]
BUILD = ROOT / 'build/ii'
sys.path.insert(0, str(ROOT / 'scripts'))
from session import prepare_party  # noqa: E402


def play(keys, disk, *expected):
    subprocess.run(
        [ROOT / 'build/prompt-test', 'explore-ansi', keys, disk],
        cwd=ROOT, check=True,
        env={**os.environ, 'W68_TEST_LISTING': str(BUILD / 'w68.lst'),
             'W68_TEST_SEED': '0x12345678'},
    )
    output = (BUILD / 'explore-ansi-output.bin').read_bytes()
    for fragment in expected:
        if fragment not in output:
            raise SystemExit(f'{keys!r} did not display {fragment!r}')


def main():
    disk = BUILD / 'wiz-test.dsk'
    package = disk.read_bytes()
    play('GATHUG~~AHALIG~~AKELRACH~~AFURY~~~EL', disk,
         b'The Knight of Diamonds', b'WHO WILL JOIN ? >THUG', b'+++')
    party = bytearray((BUILD / 'explore-ansi-disk.dsk').read_bytes())
    if prepare_party(party, package, edition=2) != ['THUG', 'HALIG', 'KELRACH', 'FURY']:
        raise SystemExit('The Tavern selection did not survive a restart')

    with TemporaryDirectory(dir=BUILD) as directory:
        fixture = Path(directory) / 'party.dsk'
        fixture.write_bytes(party)
        play('ET*ROSTER~L~EMLYEL', fixture,
             b'THUG LEVEL', b'STAIRS GOING UP', b'TAKE THEM (Y/N)?', b'+++')
        play('EM2S4~LLNV', fixture, b'CAMP SPELLS FOR HALIG', b'MILWA - Light',
             b'?) Help  V) View  LIGHT', b'#...^...')
        play('EM2S2~DD~Y', fixture, b'PARTY TELEPORT:',
             b'STAIRS GOING UP', b'STAIRS GOING DOWN')
        globals_data = (BUILD / 'explore-ansi-globals.bin').read_bytes()
        if int.from_bytes(globals_data[48:50], 'little') != 2:
            raise SystemExit('MALOR and the stairs did not reach dungeon level 2')
        # With this seed, turning in place produces a repeatable two-group fight.
        play('EMLNRWWLK' + 'L' * 61 + 'F1S20~F1P~', fixture,
             b'1) 5 MEN IN LEATHER (5)', b'2) 5 MAJOR DAIMYOS (5)',
             b'COMBAT SPELLS FOR HALIG', b'20) TILTOWAIT',
             b'HALIG CASTS A SPELL', b'EXPERIENCE POINTS',
             b'EACH SHARE IS WORTH 150 GP!', b'?) Help  V) View')
    print('PASS Wizardry II Castle, saved party, Camp, maze, combat, and rewards')


if __name__ == '__main__':
    main()
