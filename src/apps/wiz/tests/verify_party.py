"""Exercise the cheat party through real FLEX and the door encounter."""
from pathlib import Path
import re
import subprocess
import sys
from tempfile import TemporaryDirectory

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'scripts'))
from cheat_party import PARTY, RECORD_SIZE, change_party, record_offset
from session import SECTOR, file_data, file_sectors, prepare_party, put_file_data

original = (ROOT / 'build/wiz-test.dsk').read_bytes()
gallery = [path.read_bytes().splitlines()
           for path in sorted((ROOT / 'W68-Gallery').glob('[0-9][0-9]-*.txt'))]
assert len(gallery) == 28
assert file_data(original, 'ART.DAT') == b''.join(
    b''.join(rows).ljust(SECTOR - 4, b' ') for rows in gallery)


def shows_portrait(redraw, portrait_id):
    marker = f'[RESOURCE asset.ART portrait={portrait_id:02X}]'.encode()
    prefix = b'[RESOURCE asset.ART portrait='
    return (redraw.count(prefix) == 1 and b'\x1b[25;41H' + marker in redraw
            and all(
        f'\x1b[{row};53H'.encode() + pixels in redraw
        for row, pixels in enumerate(gallery[portrait_id], start=6)))


party_disk, assigned = change_party(original)
assert [name for name, _ in assigned] == [character.name for character in PARTY]
assert change_party(party_disk)[0] == party_disk

sectors = file_sectors(original, 'SCEN.DAT')
before = b''.join(original[offset + 4:offset + SECTOR] for offset in sectors)
after = b''.join(party_disk[offset + 4:offset + SECTOR] for offset in sectors)
allowed = {byte for slot in range(6)
           for byte in range(record_offset(slot), record_offset(slot) + RECORD_SIZE)}
assert {i for i, (left, right) in enumerate(zip(before, after)) if left != right} <= allowed
assert len(party_disk) == len(original)

injured_disk = bytearray(party_disk)
injured_roster = bytearray(after)
healthy_roster = bytearray(after)
selected = (3, 1, 0)
for slot, status in enumerate((4, 5, 7, 6, 2, 0)):
    offset = record_offset(slot)
    injured_roster[offset + 0x20] = 1
    injured_roster[offset + 0x28] = status
    injured_roster[offset + 0x86:offset + 0x88] = b'\x01\x00'
    injured_roster[offset + 0xC8:offset + 0xCA] = b'\x03\x00'
    healthy_roster[offset + 0x20] = int(slot in selected)
selection = bytes((len(selected), *selected, 255, 255, 255))
put_file_data(injured_disk, 'SCEN.DAT', injured_roster)
put_file_data(injured_disk, 'PARTY.DAT', selection)
assert prepare_party(injured_disk, original, recover=True) == ['SHADE', 'BRONN', 'DAVE']
assert file_data(injured_disk, 'PARTY.DAT')[:7] == selection
assert file_data(injured_disk, 'SCEN.DAT') == healthy_roster
startup = file_data(injured_disk, 'WIZ0.DAT')
for member, slot in enumerate(selected):
    start = record_offset(slot)
    assert startup[146 + RECORD_SIZE * member:146 + RECORD_SIZE * (member + 1)] == (
        healthy_roster[start:start + RECORD_SIZE])
healed_disk = bytes(injured_disk)
prepare_party(injured_disk, original, recover=True)
assert injured_disk == healed_disk

disk = ROOT / 'build/party-test.dsk'
disk.write_bytes(party_disk)
keys = 'ET*ROSTER~L~GADAVE~~ABRONN~~AMIRA~~ASHADE~~ALYRA~~ASAGE~~'
entry = subprocess.run([str(ROOT / 'build/prompt-test'), 'explore-ansi',
                        keys + '~EMLN', str(disk)],
                       cwd=ROOT, check=True, capture_output=True, text=True)
metrics = re.search(r'cpu=(\d+) fms=(\d+)', entry.stdout)
if ('after 94400 guest steps' not in entry.stdout or not metrics or
        int(metrics[1]) >= 75_000_000 or int(metrics[2]) >= 600_000):
    raise SystemExit(f'Six-character maze entry exceeded its disk work budget: {entry.stdout}')

subprocess.run([str(ROOT / 'build/prompt-test'), 'explore', keys, str(disk)],
               cwd=ROOT, check=True, capture_output=True)
screen = (ROOT / 'build/explore-output.bin').read_bytes().rsplit(b'W68 SCREEN\r\n', 1)[1]
for character in PARTY:
    if character.name.encode() not in screen:
        raise SystemExit(f'Missing {character.name} in Tavern party')
saved = (ROOT / 'build/explore-disk.dsk').read_bytes()
if file_data(saved, 'PARTY.DAT')[:7] != bytes((6, 0, 1, 2, 3, 4, 5)):
    raise SystemExit('Tavern did not save the ordered party')

subprocess.run([str(ROOT / 'build/prompt-test'), 'explore', keys + 'R6', str(disk)],
               cwd=ROOT, check=True, capture_output=True)
removed = (ROOT / 'build/explore-disk.dsk').read_bytes()
if file_data(removed, 'PARTY.DAT')[:6] != bytes((5, 0, 1, 2, 3, 4)):
    raise SystemExit('Removing a Tavern member did not update the saved party')

subprocess.run([str(ROOT / 'build/prompt-test'), 'explore-ansi', keys + '~EMR612345',
                str(disk)], cwd=ROOT, check=True, capture_output=True)
reordered = (ROOT / 'build/explore-ansi-disk.dsk').read_bytes()
if file_data(reordered, 'PARTY.DAT')[:7] != bytes((6, 5, 0, 1, 2, 3, 4)):
    raise SystemExit('Camp reorder did not update the saved party')

for label, route in (
    ('first corridor', 'W' * 8 + 'R' + 'W' * 3 + 'R' + 'W' * 4 + 'K'),
    ('second corridor', 'W' * 8 + 'R' + 'W' * 6 + 'R' + 'W' + 'K'),
):
    door = keys + '~EMLN' + route
    result = subprocess.run([str(ROOT / 'build/prompt-test'), 'explore-ansi', door, str(disk)],
                            cwd=ROOT, check=True, capture_output=True, text=True)
    if 'caller 12:2' not in result.stdout:
        raise SystemExit(f'{label}: did not reach combat: {result.stdout}')
    serial = (ROOT / 'build/explore-ansi-output.bin').read_bytes()
    redraw = serial[serial.rfind(b'\x1b[2J'):]
    if (b'\x1b[9;1HCOMBAT' not in redraw or
            b'\x1b[10;1HDAVE' not in redraw or
            not re.search(rb'\x1b\[12;1H +R\)UN +U\)SE', redraw) or
            b'\x1b[2;1H1 DAVE' not in redraw or
            not shows_portrait(redraw, 2) or
            b'UNDEAD KOBOLD' not in redraw or b'CAMP' in redraw):
        raise SystemExit(f'{label}: enemy, portrait, party, or combat view is missing')

use = keys + '~EMLN' + 'W' * 8 + 'R' + 'W' * 3 + 'R' + 'W' * 4 + 'KU'
result = subprocess.run([str(ROOT / 'build/prompt-test'), 'explore-ansi', use,
                         str(disk)], cwd=ROOT, check=True, capture_output=True, text=True)
redraw = (ROOT / 'build/explore-ansi-output.bin').read_bytes().rsplit(b'\x1b[2J', 1)[1]
if 'caller 12:2' not in result.stdout or b'\x1b[10;1HDAVE' not in redraw or b'Last key: U' not in redraw:
    raise SystemExit('Use key did not return to a visible combat wait')

fight = keys + '~EMLN' + 'W' * 8 + 'R' + 'W' * 3 + 'R' + 'W' * 4 + 'KF'
result = subprocess.run([str(ROOT / 'build/prompt-test'), 'explore-ansi', fight,
                         str(disk)], cwd=ROOT, check=True, capture_output=True, text=True)
redraw = (ROOT / 'build/explore-ansi-output.bin').read_bytes().rsplit(b'\x1b[2J', 1)[1]
if 'caller 12:2' not in result.stdout or b'\x1b[10;1HBRONN' not in redraw or b'Last key: F' not in redraw:
    raise SystemExit('Fight key did not advance to the next character')

def play_ansi(sequence, image=disk):
    subprocess.run([str(ROOT / 'build/prompt-test'), 'explore-ansi', sequence, str(image)],
                   cwd=ROOT, check=True, capture_output=True)
    return (ROOT / 'build/explore-ansi-output.bin').read_bytes()

spell = fight + 'FS'
serial = play_ansi(spell + '9~2~2')
picker, target, next_actor = serial.split(b'\x1b[2J')[-3:]
if (b'COMBAT SPELLS FOR MIRA' not in picker or b'2) DIOS' not in picker or
        b'HALITO' in picker or b'Choose a number from the list.' not in picker or
        b'CAST SPELL ON PERSON # ?' not in target or b'\x1b[10;1HSHADE' not in next_actor or
        b'F)IGHT' in next_actor):
    raise SystemExit('Spell picker did not validate the number and take DIOS through targeting')

spent = bytearray(party_disk)
scenario = bytearray(file_data(spent, 'SCEN.DAT'))
mira_slot = dict(assigned)['MIRA'] - 1
offset = record_offset(mira_slot) + 0xa0
scenario[offset:offset + 2] = b'\x00\x00'
put_file_data(spent, 'SCEN.DAT', scenario)
disk.write_bytes(spent)
try:
    serial = play_ansi(spell + '^')
finally:
    disk.write_bytes(party_disk)
picker, actor = serial.split(b'\x1b[2J')[-2:]
if (b'COMBAT SPELLS FOR MIRA' not in picker or b'No spells available' not in picker or
        b'KALKI' in picker or b'\x1b[10;1HMIRA' not in actor):
    raise SystemExit('Spent spell slots should give an empty picker that can be cancelled')

leave = play_ansi(keys + '~EMLYG1L~EL')
castle, tavern, inspect, _, _, edge, flex = leave.split(b'\x1b[2J')[-7:]
if b'! CASTLE' not in castle or b'TAKE THEM' in castle:
    raise SystemExit('The stairs question remained after returning to the Castle')
if (b'TAVERN' not in tavern or b'DAVE HUMAN N-FIGHTER' not in inspect or
        b'\x1b[1;41H' in inspect or b'E0 N0 L0' not in inspect):
    raise SystemExit('Tavern character inspection retained dungeon graphics or level')
if (b'L)EAVE THE GAME' not in edge or b'\x1b[1;41H' in edge or b'E0 N0 L0' not in edge or
        not flex.endswith(b'+++') or b'W68: stopped' in leave):
    raise SystemExit('Edge of Town retained dungeon graphics or did not return cleanly to FLEX')
exited_disk = (ROOT / 'build/explore-ansi-disk.dsk').read_bytes()
if file_data(exited_disk, 'PARTY.DAT')[:7] != bytes((6, 0, 1, 2, 3, 4, 5)):
    raise SystemExit('Leaving the game lost the selected party')

inn = bytearray(party_disk)
scenario = bytearray(file_data(inn, 'SCEN.DAT'))
dave = record_offset(dict(assigned)['DAVE'] - 1)
hp, poison = 0x86, 0xc8
scenario[dave + hp:dave + hp + 2] = b'\x0a\x00'
scenario[dave + poison:dave + poison + 2] = b'\x01\x00'
put_file_data(inn, 'SCEN.DAT', scenario)
prepare_party(inn, original)
with TemporaryDirectory(dir=ROOT / 'build') as temporary:
    image = Path(temporary) / 'inn.dsk'
    image.write_bytes(inn)
    wrong_patient = play_ansi('C3~', image).rsplit(b'\x1b[2J', 1)[1]
    party_patient = play_ansi('CSHADE~', image).rsplit(b'\x1b[2J', 1)[1]
    next_key = play_ansi('CSHADE~~', image).rsplit(b'\x1b[2J', 1)[1]
    if (b'** WHO? **' not in wrong_patient or
            b'** SHADE IS NOT HERE **' not in party_patient or
            b'WHO ARE YOU HELPING ? >' not in party_patient or
            b'MARKET' not in next_key or b'SHADE IS NOT HERE' in next_key):
        raise SystemExit('Temple did not show the error, accept another key, and return to the Castle')
    serial = play_ansi('A1B~', image)
inn_room_menu = serial.rsplit(b'\x1b[2J', 1)[1]
record = (ROOT / 'build/explore-ansi-globals.bin').read_bytes()[146:146 + RECORD_SIZE]
if (b'[RESOURCE device.WIZARDRY_P29 site=' not in serial or
        b'WELCOME DAVE' not in inn_room_menu or
        record[hp:hp + 2] != b'\x20\x00' or record[poison:poison + 2] != b'\x01\x00'):
    raise SystemExit('Inn stay did not heal DAVE and return to the room menu with poison intact')

choices = fight + 'FFPPP'
result = subprocess.run([str(ROOT / 'build/prompt-test'), 'explore-ansi', choices,
                         str(disk)], cwd=ROOT, check=True, capture_output=True, text=True)
serial = (ROOT / 'build/explore-ansi-output.bin').read_bytes()
redraw = serial.rsplit(b'\x1b[2J', 1)[1]
if ('caller 12:2' not in result.stdout or
        b'PRESS RETURN TO FIGHT' not in redraw or
        b'B)ACK TO REDO OPTIONS' not in redraw or
        b'RETURN fight  B redo options' not in redraw):
    raise SystemExit('Six combat choices did not show the round confirmation')
for cue in (b'Entering Camp; loading FLEX data...',
            b'Leaving Camp; loading FLEX data...',
            b'Entering maze; loading FLEX data...'):
    if cue not in serial:
        raise SystemExit(f'Missing immediate progress cue: {cue!r}')

result = subprocess.run([str(ROOT / 'build/prompt-test'), 'explore-ansi', choices + '~',
                         str(disk)], cwd=ROOT, check=True, capture_output=True, text=True)
serial = (ROOT / 'build/explore-ansi-output.bin').read_bytes()
redraw = serial.rsplit(b'\x1b[2J', 1)[1]
if ('after 304447 guest steps' not in result.stdout or
        b'\x1b[10;1HDAVE' not in redraw or
        b'RECENT ACTIONS' not in redraw or
        b'AND HITS' not in redraw or b'DAMAGE!' not in redraw or
        b'Resolving combat round...' not in serial):
    raise SystemExit('Return did not show the round result and reach DAVE again')

live_log = serial.split(b'Resolving combat round...', 1)[1].split(b'\x1b[2J', 1)[0]
if (live_log.count(b'\x1b[15;1H') < 2 or
        b'AND MISSES!' not in live_log or b'DAMAGE!' not in live_log):
    raise SystemExit('Recent Actions did not scroll during the round')

third_round = choices + '~FFFPPP~FFFPPP~'
result = subprocess.run([str(ROOT / 'build/prompt-test'), 'explore-ansi', third_round,
                         str(disk)], cwd=ROOT, check=True, capture_output=True, text=True)
serial = (ROOT / 'build/explore-ansi-output.bin').read_bytes()
redraw = serial.rsplit(b'\x1b[2J', 1)[1]
if ('after 543896 guest steps' not in result.stdout or
        'caller 19:8' not in result.stdout or
        b'ENCOUNTER / REWARDS' not in redraw or
        b'EACH SURVIVOR GETS 191' not in redraw or
        b'\x1b[15;1H            A CHEST! YOU MAY:' not in redraw or
        not shows_portrait(redraw, 18) or
        b'block=0107' not in serial):
    raise SystemExit('Third combat round did not show experience and chest choices')

second_round = serial.split(b'Resolving combat round...')[2].split(b'\x1b[2J', 1)[0]
kill_redraw = second_round.partition(b'DAVE KILLS ONE!')[2].split(b'\x1b[15;1H', 1)[0]
if b'\x1b[1;56H2' not in kill_redraw:
    raise SystemExit('Enemy count did not drop from three to two with the kill message')

result = subprocess.run([str(ROOT / 'build/prompt-test'), 'explore-ansi', third_round + 'O4',
                         str(disk)], cwd=ROOT, check=True, capture_output=True, text=True)
redraw = (ROOT / 'build/explore-ansi-output.bin').read_bytes().rsplit(b'\x1b[2J', 1)[1]
if ('caller 20:14' not in result.stdout or
        b'LAST REWARD' not in redraw or
        b'EACH SURVIVOR GETS 191' not in redraw or
        b'EACH SHARE IS WORTH 6 GP!' not in redraw or
        b'\x1b[2;1H1 DAVE' not in redraw or b'\x1b[7;1H6 SAGE' not in redraw or
        b'MAZE COMMANDS' not in redraw):
    raise SystemExit('Opening the chest did not show the party, XP, and gold at the maze prompt')
maze = re.findall(rb'\x1b\[\d+;41H([ -~]{40})', redraw)
if (len(maze) != 20 or maze[6].rstrip() != b'------+-------+------' or
        maze[7:14] != [b'      |       |'.ljust(40)] * 7 or
        maze[14] != maze[6] or any(row.strip() for row in maze[:6] + maze[15:])):
    raise SystemExit('First maze frame after the chest still contains combat graphics')

subprocess.run([str(ROOT / 'build/prompt-test'), 'explore-ansi', third_round + 'O4W',
                str(disk)], cwd=ROOT, check=True, capture_output=True)
redraw = (ROOT / 'build/explore-ansi-output.bin').read_bytes().rsplit(b'\x1b[2J', 1)[1]
if b'LAST REWARD' in redraw or b'MAZE COMMANDS' not in redraw:
    raise SystemExit('Reward notice remained after the next maze action')

training = keys + '~ET*ROSTER~L~'
subprocess.run([str(ROOT / 'build/prompt-test'), 'explore-ansi', training, str(disk)],
               cwd=ROOT, check=True, capture_output=True)
globals_after = (ROOT / 'build/explore-ansi-globals.bin').read_bytes()
if globals_after[4] != 6:
    raise SystemExit('Training Grounds cleared the active party')
saved = (ROOT / 'build/explore-ansi-disk.dsk').read_bytes()
if file_data(saved, 'PARTY.DAT')[:7] != bytes((6, 0, 1, 2, 3, 4, 5)):
    raise SystemExit('Training Grounds cleared the saved party')
restart = bytearray(saved)
assert [character.name for character in PARTY] == prepare_party(restart, original)
restart_disk = ROOT / 'build/party-restart-test.dsk'
restart_disk.write_bytes(restart)
result = subprocess.run([str(ROOT / 'build/prompt-test'), 'explore-ansi', 'EMLN',
                         str(restart_disk)], cwd=ROOT, check=True, capture_output=True, text=True)
if 'caller 20:14' not in result.stdout or (ROOT / 'build/explore-ansi-globals.bin').read_bytes()[4] != 6:
    raise SystemExit('Restart did not take the saved party into the maze')

for keys, portrait_id, name in (
    ('A', 20, "Adventurer's Inn"),
    ('C', 21, 'Temple of Cant'),
    ('G', 22, 'Tavern'),
    ('EC', 23, 'Castle'),
    ('E', 24, 'Edge of Town'),
    ('ET', 25, 'Training Grounds'),
    ('EMLNC', 26, 'Camp'),
    ('B', 27, "Boltac's Trading Post entrance"),
    ('B1', 27, "Boltac's Trading Post menu"),
):
    redraw = play_ansi(keys, restart_disk).rsplit(b'\x1b[2J', 1)[1]
    if not shows_portrait(redraw, portrait_id):
        raise SystemExit(f'{name}: location art is missing')

redraw = play_ansi('EMLN', restart_disk).rsplit(b'\x1b[2J', 1)[1]
if b'[RESOURCE asset.ART' in redraw:
    raise SystemExit('Camp art remained after leaving camp')
serial = play_ansi('EMLN' + 'W' * 8 + 'R' + 'W' * 8 + 'KL' + 'W' * 5, restart_disk)
redraw = serial.rsplit(b'\x1b[2J', 1)[1]
if (b'[RESOURCE disk.read file=MESGS.DAT block=0109 bytes=0200]' not in serial or
        b'E9 N13 L1 H0' not in redraw or b'MAZE COMMANDS' not in redraw):
    raise SystemExit('The party could not read the dungeon message at E9 N12 and move past it')
print('PASS party management, combat display, rewards, and party restart')
