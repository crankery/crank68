"""Exercise the cheat party through real FLEX and the door encounter."""
import csv
import os
from pathlib import Path
import re
import subprocess
import sys
from tempfile import TemporaryDirectory

from ansi_status import location
from maze_view import map_cells, render_cells

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'scripts'))
from cheat_party import PARTY, RECORD_SIZE, change_party, record_offset
from package import make_drive
from pack_spell_translations import picker_translation
from session import (DRIVE_BYTES, SECTOR, carry_party_choice, carry_scenario_state,
                     file_data, file_sectors, prepare_party, put_file_data)

original = (ROOT / 'build/wiz-test.dsk').read_bytes()
gallery = [path.read_bytes().splitlines()
           for path in sorted((ROOT / 'assets/W68-Gallery').glob('[0-9][0-9]-*.txt'))]
assert len(gallery) == 28
assert file_data(original, 'W68ART.DAT') == b''.join(
    b''.join(rows).ljust(SECTOR - 4, b' ') for rows in gallery)


def shows_portrait(redraw, portrait_id):
    return (
        b'\x1b[25;65H*' in redraw and redraw.endswith(b'\x1b[25;65H ')
        and all(f'\x1b[{row};53H'.encode() + pixels in redraw
                for row, pixels in enumerate(gallery[portrait_id], start=6))
    )


party_disk, assigned = change_party(original)
assert [name for name, _ in assigned] == [character.name for character in PARTY]
assert change_party(party_disk)[0] == party_disk

sectors = file_sectors(original, 'W68SCEN.DAT')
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
with TemporaryDirectory(dir=ROOT / 'build') as temporary:
    for files in ([('SCEN.DAT', injured_roster)],
                  [('SCEN.DAT', injured_roster), ('PARTY.DAT', selection)]):
        old_drive, _, _ = make_drive(Path(temporary), 1, files)
        older_session = original[:DRIVE_BYTES] + old_drive
        migrated = bytearray(original)
        carry_scenario_state(migrated, older_session)
        carry_party_choice(migrated, older_session)
        assert file_data(migrated, 'W68SCEN.DAT') == injured_roster
        expected = selection if len(files) == 2 else file_data(original, 'W68PARTY.DAT')[:7]
        assert file_data(migrated, 'W68PARTY.DAT')[:7] == expected

put_file_data(injured_disk, 'W68SCEN.DAT', injured_roster)
put_file_data(injured_disk, 'W68PARTY.DAT', selection)
assert prepare_party(injured_disk, original, recover=True) == ['SHADE', 'BRONN', 'DAVE']
assert file_data(injured_disk, 'W68PARTY.DAT')[:7] == selection
assert file_data(injured_disk, 'W68SCEN.DAT') == healthy_roster
startup = file_data(injured_disk, 'W680.DAT')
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
if file_data(saved, 'W68PARTY.DAT')[:7] != bytes((6, 0, 1, 2, 3, 4, 5)):
    raise SystemExit('Tavern did not save the ordered party')

subprocess.run([str(ROOT / 'build/prompt-test'), 'explore', keys + 'R6', str(disk)],
               cwd=ROOT, check=True, capture_output=True)
removed = (ROOT / 'build/explore-disk.dsk').read_bytes()
if file_data(removed, 'W68PARTY.DAT')[:6] != bytes((5, 0, 1, 2, 3, 4)):
    raise SystemExit('Removing a Tavern member did not update the saved party')

subprocess.run([str(ROOT / 'build/prompt-test'), 'explore-ansi', keys + '~EMR612345',
                str(disk)], cwd=ROOT, check=True, capture_output=True)
reordered = (ROOT / 'build/explore-ansi-disk.dsk').read_bytes()
if file_data(reordered, 'W68PARTY.DAT')[:7] != bytes((6, 5, 0, 1, 2, 3, 4)):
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
    before_combat, redraw = serial.rsplit(b'\x1b[2J', 1)
    preparation = before_combat.rsplit(b'\x1b[2J', 1)[1]
    banner = b'\x1b[10;54HAN ENCOUNTER!'
    clear_pane = b''.join(f'\x1b[{row};41H\x1b[K'.encode()
                          for row in range(20, 0, -1))
    if preparation.count(clear_pane + banner) != 1 or banner in redraw:
        raise SystemExit(f'{label}: encounter setup did not replace the maze before combat')
    if (b'\x1b[9;1HCOMBAT' not in redraw or
            b'\x1b[22;1HDAVE' not in redraw or
            not re.search(rb'\x1b\[24;1H +R\)UN +U\)SE', redraw) or
            b'\x1b[2;1H1 DAVE' not in redraw or
            not shows_portrait(redraw, 2) or
            b'UNDEAD KOBOLD' not in redraw or b'CAMP' in redraw):
        raise SystemExit(f'{label}: enemy, portrait, party, or combat view is missing')

use = keys + '~EMLN' + 'W' * 8 + 'R' + 'W' * 3 + 'R' + 'W' * 4 + 'KU'
result = subprocess.run([str(ROOT / 'build/prompt-test'), 'explore-ansi', use,
                         str(disk)], cwd=ROOT, check=True, capture_output=True, text=True)
redraw = (ROOT / 'build/explore-ansi-output.bin').read_bytes().rsplit(b'\x1b[2J', 1)[1]
if 'caller 12:2' not in result.stdout or b'\x1b[22;1HDAVE' not in redraw or b'Key U' not in redraw:
    raise SystemExit('Use key did not return to a visible combat wait')

fight = keys + '~EMLN' + 'W' * 8 + 'R' + 'W' * 3 + 'R' + 'W' * 4 + 'KF'
result = subprocess.run([str(ROOT / 'build/prompt-test'), 'explore-ansi', fight,
                         str(disk)], cwd=ROOT, check=True, capture_output=True, text=True)
redraw = (ROOT / 'build/explore-ansi-output.bin').read_bytes().rsplit(b'\x1b[2J', 1)[1]
if ('caller 12:2' not in result.stdout or b'\x1b[22;1HBRONN' not in redraw or
        b'Key F' not in redraw or b'\x1b[21;1HDAVE: FIGHT' not in redraw or
        redraw.find(b'\x1b[21;1HDAVE: FIGHT') > redraw.find(b'\x1b[22;1HBRONN')):
    raise SystemExit('Fight key did not advance to the next character')

def play_ansi(sequence, image=disk):
    subprocess.run([str(ROOT / 'build/prompt-test'), 'explore-ansi', sequence, str(image)],
                   cwd=ROOT, check=True, capture_output=True)
    return (ROOT / 'build/explore-ansi-output.bin').read_bytes()


with TemporaryDirectory(dir=ROOT / 'build') as temporary:
    surprise_disk = Path(temporary) / 'surprise.dsk'
    surprise_party = bytearray(party_disk)
    prepare_party(surprise_party, original)
    surprise_disk.write_bytes(surprise_party)
    surprise_route = 'EMLN' + 'W' * 8 + 'R' + 'W' * 3 + 'R'
    subprocess.run([str(ROOT / 'build/prompt-test'), 'explore-ansi', surprise_route,
                    str(surprise_disk)], cwd=ROOT, capture_output=True, check=True,
                   env={**os.environ, 'W68_TEST_SEED': '0xbd636e9'})
    serial = (ROOT / 'build/explore-ansi-output.bin').read_bytes()
    setup, surprise, command = serial.rsplit(b'\x1b[2J', 3)[1:]
    if (b'AN ENCOUNTER!' not in setup or b'\x1b[9;1HCOMBAT' not in surprise or
            surprise.count(b'\x1b[13;1H') < 3 or b'F)IGHT' in surprise or
            not 0 <= surprise.find(b'the monsters surprised you!') <
            surprise.find(b'and misses!') < surprise.find(b'2 damage') or
            b'\x1b[4;27H' not in surprise or b'F)IGHT' not in command):
        raise SystemExit('Surprise attacks and HP updates should appear before the first combat command')

spell = fight + 'FS'
serial = play_ansi(spell + '9~2~2')
picker, target, next_actor = serial.split(b'\x1b[2J')[-3:]
if (b'COMBAT SPELLS FOR MIRA' not in picker or b'1) KALKI - Blessings' not in picker or
        b'2) DIOS - Heal' not in picker or
        b'\x1b[24;41HMage 0/0/0/0/0/0/0 Priest 4/0/0/0/0/0/0' not in picker or
        b'HALITO' in picker or b'Choose a number from the list.' not in picker or
        b'CAST SPELL ON PERSON # ?' not in target or b'\x1b[22;1HSHADE' not in next_actor or
        b'F)IGHT' in next_actor):
    raise SystemExit('Spell picker did not validate the number and take DIOS through targeting')

picker, actor = play_ansi(spell + '1~').rsplit(b'\x1b[2J', 2)[1:]
if b'1) KALKI - Blessings' not in picker or b'\x1b[22;1HSHADE' not in actor:
    raise SystemExit('Choosing the translated KALKI option did not advance combat')

full_book = bytearray(party_disk)
scenario = bytearray(file_data(full_book, 'W68SCEN.DAT'))
mira = record_offset(dict(assigned)['MIRA'] - 1)
scenario[mira + 0x8a:mira + 0x91] = b'\xff' * 7
scenario[mira + 0x92:mira + 0xae] = b'\x01\x00' * 14
put_file_data(full_book, 'W68SCEN.DAT', scenario)
with TemporaryDirectory(dir=ROOT / 'build') as temporary:
    image = Path(temporary) / 'spell-book.dsk'
    image.write_bytes(full_book)
    picker = play_ansi(spell + '99~', image).rsplit(b'\x1b[2J', 1)[1]
with (ROOT / 'assets/spell-translations.csv').open(encoding='ascii', newline='') as stream:
    translations = {row['spell']: row['translation'] for row in csv.DictReader(stream)}
catalog = (ROOT / 'asm/combat-spells.inc').read_text().split('\nspell_catalog:\n', 1)[1]
spells = [name for name in re.findall(r'\.ascii "([A-Z]+)"', catalog)
          if name not in ('DUMAPIC', 'KANDI')]
for index, name in enumerate(spells):
    column, row = divmod(index, 24)
    label = f'{index + 1}) {name} - {picker_translation(translations[name])}'.encode()
    if len(label) > 40 or f'\x1b[{row + 1};{column * 40 + 1}H'.encode() + label not in picker:
        raise SystemExit(f'The spell picker clipped or omitted {name}')
if b'\x1b[25;41H\x1b[KChoose a number from the list.' not in picker:
    raise SystemExit('Invalid selection should redraw only the spell footer prompt')
if b'\x1b[24;41HMage 1/1/1/1/1/1/1 Priest 1/1/1/1/1/1/1' not in picker:
    raise SystemExit('The full spell list should leave room for both schools’ remaining casts')
for label in (b'DIAL - Heal+', b'BADIAL - Hurt+', b'DIALMA - Heal++',
              b'MABADI - Harm+++', b'MAPORFIC - Shield+'):
    if label not in picker:
        raise SystemExit(f'Spell picker omitted the compact label {label!r}')

spent = bytearray(party_disk)
scenario = bytearray(file_data(spent, 'W68SCEN.DAT'))
mira_slot = dict(assigned)['MIRA'] - 1
offset = record_offset(mira_slot) + 0xa0
scenario[offset:offset + 2] = b'\x00\x00'
put_file_data(spent, 'W68SCEN.DAT', scenario)
disk.write_bytes(spent)
try:
    serial = play_ansi(spell + '^')
finally:
    disk.write_bytes(party_disk)
picker, actor = serial.split(b'\x1b[2J')[-2:]
if (b'COMBAT SPELLS FOR MIRA' not in picker or b'No spells available' not in picker or
        b'KALKI' in picker or b'\x1b[22;1HMIRA' not in actor):
    raise SystemExit('Spent spell slots should give an empty picker that can be cancelled')

leave = play_ansi(keys + '~EMLYG1L~EL')
castle, tavern, inspect, _, _, edge, flex = leave.split(b'\x1b[2J')[-7:]
if b'! CASTLE' not in castle or b'TAKE THEM' in castle:
    raise SystemExit('The stairs question remained after returning to the Castle')
if (b'TAVERN' not in tavern or b'DAVE HUMAN N-FIGHTER' not in inspect or
        b'\x1b[1;41H' in inspect or location(inspect) is not None):
    raise SystemExit('Tavern character inspection retained dungeon graphics or level')
if (b'L)EAVE THE GAME' not in edge or b'\x1b[1;41H' in edge or location(edge) is not None or
        b'\x1b[?25h' not in flex or not flex.endswith(b'+++') or b'W68: stopped' in leave):
    raise SystemExit('Edge of Town retained dungeon graphics or did not return cleanly to FLEX')
exited_disk = (ROOT / 'build/explore-ansi-disk.dsk').read_bytes()
if file_data(exited_disk, 'W68PARTY.DAT')[:7] != bytes((6, 0, 1, 2, 3, 4, 5)):
    raise SystemExit('Leaving the game lost the selected party')

inn = bytearray(party_disk)
scenario = bytearray(file_data(inn, 'W68SCEN.DAT'))
dave = record_offset(dict(assigned)['DAVE'] - 1)
hp, poison = 0x86, 0xc8
scenario[dave + hp:dave + hp + 2] = b'\x0a\x00'
scenario[dave + poison:dave + poison + 2] = b'\x01\x00'
put_file_data(inn, 'W68SCEN.DAT', scenario)
prepare_party(inn, original)
with TemporaryDirectory(dir=ROOT / 'build') as temporary:
    image = Path(temporary) / 'inn.dsk'
    image.write_bytes(inn)
    wrong_patient = play_ansi('C3~', image).rsplit(b'\x1b[2J', 1)[1]
    party_patient = play_ansi('CSHADE~', image).rsplit(b'\x1b[2J', 1)[1]
    next_key = play_ansi('CSHADE~~', image).rsplit(b'\x1b[2J', 1)[1]
    if (b'** who? **' not in wrong_patient or
            b'** SHADE is not here **' not in party_patient or
            b'WHO ARE YOU HELPING ? >' not in party_patient or
            b'MARKET' not in next_key or b'SHADE is not here' not in next_key or
            b'WHO ARE YOU HELPING ? >' in next_key):
        raise SystemExit('The Temple prompt should close on return to the Castle while its notice stays in the log')
    serial = play_ansi('A1B~', image)
inn_room_menu = serial.rsplit(b'\x1b[2J', 1)[1]
record = (ROOT / 'build/explore-ansi-globals.bin').read_bytes()[146:146 + RECORD_SIZE]
if (b'WELCOME DAVE' not in inn_room_menu or
        record[hp:hp + 2] != b'\x20\x00' or record[poison:poison + 2] != b'\x01\x00'):
    raise SystemExit('Inn stay did not heal DAVE and return to the room menu with poison intact')

choices = fight + 'FFPPP'
result = subprocess.run([str(ROOT / 'build/prompt-test'), 'explore-ansi', choices,
                         str(disk)], cwd=ROOT, check=True, capture_output=True, text=True)
serial = (ROOT / 'build/explore-ansi-output.bin').read_bytes()
redraw = serial.rsplit(b'\x1b[2J', 1)[1]
confirmation_prompt = b'\x1b[22;1HPRESS RETURN TO FIGHT'
confirmation_back = b'\x1b[23;1HB)ACK TO REDO OPTIONS'
last_choice = b'\x1b[21;1HSAGE: PARRY'
if ('caller 12:2' not in result.stdout or b'DAVE: FIGHT' not in redraw or
        confirmation_back not in redraw or
        not 0 <= redraw.find(last_choice) < redraw.find(confirmation_prompt)):
    raise SystemExit('The final combat choice should scroll above the round confirmation')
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
        b'\x1b[22;1HDAVE' not in redraw or
        b'and hits' not in redraw or b'damage!' not in redraw or
        b'Resolving combat round...' not in serial):
    raise SystemExit('Return did not show the round result and reach DAVE again')

live_log = serial.split(b'Resolving combat round...', 1)[1].split(b'\x1b[2J', 1)[0]
if (live_log.count(b'\x1b[13;1H') < 2 or
        b'and misses!' not in live_log or b'damage!' not in live_log):
    raise SystemExit('Recent Actions did not scroll during the round')

third_round = choices + '~FFFPPP~FFFPPP~'
result = subprocess.run([str(ROOT / 'build/prompt-test'), 'explore-ansi', third_round,
                         str(disk)], cwd=ROOT, check=True, capture_output=True, text=True)
serial = (ROOT / 'build/explore-ansi-output.bin').read_bytes()
redraw = serial.rsplit(b'\x1b[2J', 1)[1]
confirmations = [frame.partition(b'Resolving combat round...')[0]
                 for frame in serial.split(b'\x1b[2J') if confirmation_prompt in frame]
if (len(confirmations) != 3 or
        any(not 0 <= frame.find(last_choice) < frame.find(confirmation_prompt)
            for frame in confirmations)):
    raise SystemExit('The final combat choice should stay visible with a full message log')
if ('after 543896 guest steps' not in result.stdout or
        'caller 19:8' not in result.stdout or
        b'ENCOUNTER / REWARDS' not in redraw or
        b'each survivor gets 191' not in redraw or
        b'\x1b[10;1H            A CHEST! YOU MAY:' not in redraw or
        not shows_portrait(redraw, 18)):
    raise SystemExit('Third combat round did not show experience and chest choices')

subprocess.run([str(ROOT / 'build/prompt-test'), 'explore', third_round, str(disk)],
               cwd=ROOT, check=True, capture_output=True)
plain = (ROOT / 'build/explore-output.bin').read_bytes()
if b'[RESOURCE disk.read file=W68SCEN.DAT block=0107 ' not in plain:
    raise SystemExit('Combat reward did not report the high scenario block in plain mode')

second_round = serial.split(b'Resolving combat round...')[2].split(b'\x1b[2J', 1)[0]
kill_redraw = second_round.partition(b'DAVE kills one!')[2].split(b'\x1b[13;1H', 1)[0]
if b'\x1b[1;56H2' not in kill_redraw:
    raise SystemExit('Enemy count did not drop from three to two with the kill message')

result = subprocess.run([str(ROOT / 'build/prompt-test'), 'explore-ansi', third_round + 'O4',
                         str(disk)], cwd=ROOT, check=True, capture_output=True, text=True)
redraw = (ROOT / 'build/explore-ansi-output.bin').read_bytes().rsplit(b'\x1b[2J', 1)[1]
if ('caller 20:14' not in result.stdout or
        b'each survivor gets 191' not in redraw or
        b'each share is worth 6 GP!' not in redraw or
        b'\x1b[1;1H1 DAVE' not in redraw or b'\x1b[6;1H6 SAGE' not in redraw or
        b'\x1b[25;1H?) Help' not in redraw):
    raise SystemExit('Opening the chest did not show the party, XP, and gold at the maze prompt')
maze = re.findall(rb'\x1b\[\d+;41H([ -~]{40})', redraw)
expect = render_cells(map_cells(file_data(original, 'W68SCEN.DAT'), 3, 3, 1, 2))
if maze != [row.encode() for row in expect]:
    raise SystemExit('First maze frame after the chest still contains combat graphics')

camp_result = play_ansi(third_round + 'O4C3S2~LLC').rsplit(b'\x1b[2J', 8)[1:]
camp_after_combat, inspected, picker, _, cast, camp_menu, maze_again, next_camp = camp_result
if (b'MIRA GNOME G-PRIEST' not in inspected or
        b'\x1b[20;1H        R)EAD SPELL BOOKS, CAST S)PELLS,' not in inspected or
        any(b'K)ICK     I)NSPECT' in frame for frame in (camp_after_combat, inspected))):
    raise SystemExit('The maze hints carried over from combat and obscured the camp menus')
reward = b'each share is worth 6 GP!'
if (b'CAMP SPELLS FOR MIRA' not in picker or
        any(reward in frame for frame in (camp_after_combat, inspected, cast, camp_menu, next_camp)) or
        any(b'\x1b[24;41H** done! **' not in frame for frame in (cast, camp_menu)) or
        reward not in maze_again or b'?) Help' not in maze_again or
        b'CAMP' not in next_camp or b'** done! **' in next_camp):
    raise SystemExit('Camp should show its own notices for the current visit and preserve the maze log')

item_disk = bytearray(party_disk)
scenario = bytearray(file_data(item_disk, 'W68SCEN.DAT'))
# Treasure record 10 is the fifth 168-byte record at Apple block 62.
# Guarantee its existing equipment entry while keeping the gold roll.
item_chance = 62 * 512 + 4 * 168 + 24
assert scenario[item_chance:item_chance + 2] == b'\x0a\x00'
scenario[item_chance:item_chance + 2] = b'\x64\x00'
put_file_data(item_disk, 'W68SCEN.DAT', scenario)
with TemporaryDirectory(dir=ROOT / 'build') as temporary:
    image = Path(temporary) / 'item-chest.dsk'
    image.write_bytes(item_disk)
    item_serial = play_ansi(third_round + 'O4', image)
live_reward, final_reward = item_serial.rsplit(b'\x1b[2J', 2)[1:]
item_notice = b'LYRA found - KNOBBED STICK'
party = (ROOT / 'build/explore-ansi-globals.bin').read_bytes()
lyra = 146 + 4 * RECORD_SIZE
if (item_notice not in live_reward or final_reward.count(item_notice) != 1 or
        not 0 <= final_reward.find(b'each survivor gets 191') <
        final_reward.find(item_notice) < final_reward.find(b'each share is worth 6 GP!') or
        party[lyra + 58:lyra + 60] != b'\x03\x00' or
        party[lyra + 82:lyra + 84] != b'\x03\x00'):
    raise SystemExit('The chest item should be announced, added to Lyra’s inventory and listed once on return')

for command, messages in (
    ('I4I4', (b'trapless chest', b'you already looked!')),
    ('C3', (b'CALFO unavailable for that character.',)),
    ('D4', (b'ENCOUNTER / REWARDS', b'WHAT TRAP >')),
    ('D4POISON NEEDLE~', (b'the chest was not trapped', b'each share is worth 6 GP!')),
):
    redraw = play_ansi(third_round + command).rsplit(b'\x1b[2J', 1)[1]
    if any(message not in redraw for message in messages):
        raise SystemExit(f'Chest action {command!r} lost its prompt or result')

for typed in ('POISON NEEDLE', 'POISON NEEDLE@'):
    redraw = play_ansi(third_round + 'D4' + typed).rsplit(b'\x1b[2J', 1)[1]
    prompt = re.search(rb'\x1b\[10;1H *WHAT TRAP >([^\x1b]*)', redraw)
    if not prompt or prompt[1].rstrip() != typed.encode():
        raise SystemExit('The trap prompt should show exactly the typed characters')

calfo_disk = bytearray(party_disk)
scenario = bytearray(file_data(calfo_disk, 'W68SCEN.DAT'))
priest = record_offset(mira_slot)
scenario[priest + 0x8d] |= 0x10  # CALFO is spell 28
scenario[priest + 0xa2:priest + 0xa4] = b'\x01\x00'
put_file_data(calfo_disk, 'W68SCEN.DAT', scenario)
with TemporaryDirectory(dir=ROOT / 'build') as temporary:
    image = Path(temporary) / 'calfo.dsk'
    image.write_bytes(calfo_disk)
    redraw = play_ansi(third_round + 'C3', image).rsplit(b'\x1b[2J', 1)[1]
if b'trapless chest' not in redraw:
    raise SystemExit('CALFO did not leave its trap reading in the chest message area')

inspecting, opened, moved, cleared = play_ansi(third_round + 'O4W~').rsplit(b'\x1b[2J', 4)[1:]
if (b'WHO (#) WILL OPEN?' not in inspecting or b'WHO (#) WILL OPEN?' in opened or
        any(frame.count(b'each share is worth 6 GP!') != 1 for frame in (opened, moved)) or
        b'each share is worth 6 GP!' in cleared or location(moved) != location(cleared)):
    raise SystemExit('Only the chest prompt should disappear until Return clears the message stream')

back_to_castle = 'RRKWWWWLWWWLWWWWWWWWY'
castle = play_ansi(third_round + 'O4' + back_to_castle).rsplit(b'\x1b[2J', 1)[1]
if (b'! CASTLE                        MARKET !' not in castle or
        b'YOU MAY GO TO:' not in castle or not shows_portrait(castle, 23) or
        any(line in castle for line in (b'for killing the monsters',
                                        b'experience points', b'each share is worth')) or
        re.search(rb'\x1b\[(?:21|22|23|24);41H', castle) or
        b'\x1b[25;41HKey Y' not in castle):
    raise SystemExit('The Castle Market should open without the dungeon combat or loot messages')

training = keys + '~ET*ROSTER~L~'
subprocess.run([str(ROOT / 'build/prompt-test'), 'explore-ansi', training, str(disk)],
               cwd=ROOT, check=True, capture_output=True)
globals_after = (ROOT / 'build/explore-ansi-globals.bin').read_bytes()
if globals_after[4] != 6:
    raise SystemExit('Training Grounds cleared the active party')
saved = (ROOT / 'build/explore-ansi-disk.dsk').read_bytes()
if file_data(saved, 'W68PARTY.DAT')[:7] != bytes((6, 0, 1, 2, 3, 4, 5)):
    raise SystemExit('Training Grounds cleared the saved party')
restart = bytearray(saved)
assert [character.name for character in PARTY] == prepare_party(restart, original)
restart_disk = ROOT / 'build/party-restart-test.dsk'
restart_disk.write_bytes(restart)
for route in ('ET~', 'ET*ROSTER~L~'):
    redraws = play_ansi(route, restart_disk).split(b'\x1b[2J')
    first, returned = redraws[3], redraws[-1]
    party_rows = rb'\x1b\[(?:[6-9]|1[01]);1H( [1-6] [ -~]{37})'
    before = re.findall(party_rows, first)
    after = re.findall(party_rows, returned)
    if b'MARKET' not in returned or len(before) != 6 or before != after:
        raise SystemExit(f'{route}: the first Castle redraw after Training Grounds lost the party')
result = subprocess.run([str(ROOT / 'build/prompt-test'), 'explore-ansi', 'EMLN',
                         str(restart_disk)], cwd=ROOT, check=True, capture_output=True, text=True)
if 'caller 20:14' not in result.stdout or (ROOT / 'build/explore-ansi-globals.bin').read_bytes()[4] != 6:
    raise SystemExit('Restart did not take the saved party into the maze')

parry_round = 'EMLN' + 'W' * 8 + 'R' + 'W' * 3 + 'R' + 'W' * 4 + 'KPPPPPP~'
injured = bytearray(restart)
scenario = bytearray(file_data(injured, 'W68SCEN.DAT'))
mira_hp = record_offset(dict(assigned)['MIRA'] - 1) + hp
scenario[mira_hp:mira_hp + 2] = b'\x01\x00'
put_file_data(injured, 'W68SCEN.DAT', scenario)
prepare_party(injured, original)
with TemporaryDirectory(dir=ROOT / 'build') as temporary:
    injured_image = Path(temporary) / 'injured.dsk'
    injured_image.write_bytes(injured)
    for image, expected in ((restart_disk, b'   20   25    '),
                            (injured_image, b'    0 DEAD    ')):
        before, cue, after = play_ansi(parry_round, image).partition(b'Resolving combat round...')
        confirmation = before.rsplit(b'\x1b[2J', 1)[1]
        _, prompt, processing = confirmation.partition(confirmation_back)
        live = after.split(b'\x1b[2J', 1)[0]
        stats = re.findall(rb'\x1b\[([2-7]);27H([ -~]{14})', live)
        if (not cue or not prompt or
                any(f'\x1b[{row};1H'.encode() + b' ' * 40 not in processing
                    for row in (22, 23, 25))):
            raise SystemExit('Combat confirmation remained visible during round resolution')
        if stats != [(b'4', expected)] or b'5 damage' not in live:
            raise SystemExit(f'Combat did not update only MIRA’s changed stats during the round: {stats}')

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
if b'\x1b[6;53H' in redraw:
    raise SystemExit('Camp art remained after leaving camp')

roster_disk = bytearray(party_disk)
scenario = bytearray(file_data(roster_disk, 'W68SCEN.DAT'))
slots = dict(assigned)
bronn = record_offset(slots['BRONN'] - 1)
scenario[bronn:bronn + 16] = b'\x0fBRONN IRONHEART'
scenario[bronn + 0x86:bronn + 0x8a] = b'\x39\x30\xa0\x5b'  # 12345/23456
mira = record_offset(slots['MIRA'] - 1)
scenario[mira + 0x28:mira + 0x2a] = b'\x05\x00'
shade = record_offset(slots['SHADE'] - 1)
scenario[shade + 0xc8:shade + 0xca] = b'\x01\x00'
put_file_data(roster_disk, 'W68SCEN.DAT', scenario)
prepare_party(roster_disk, original)
with TemporaryDirectory(dir=ROOT / 'build') as temporary:
    image = Path(temporary) / 'roster.dsk'
    image.write_bytes(roster_disk)
    roster = play_ansi('EMLN', image).rsplit(b'\x1b[2J', 1)[1]
lines = re.findall(rb'\x1b\[[1-6];1H([^\x1b]*)', roster)
if (len(lines) != 6 or any(len(line) != 40 for line in lines) or
        not lines[1].startswith(b'2 BRONN IRON ') or
        not lines[1].rstrip().endswith(b'12345/23456 OK') or
        not re.search(rb'^\d MIRA .* 0/25 DEAD\s*$', b'\n'.join(lines), re.M) or
        not re.search(rb'^\d SHADE .* \d+/20 POISON$', b'\n'.join(lines), re.M)):
    raise SystemExit('Maze roster should fit current/max HP and status in 40 columns')

inspect, camp, stairs = play_ansi('EMLNC3LL', restart_disk).rsplit(b'\x1b[2J', 3)[1:]
if (b'MIRA GNOME G-PRIEST' not in inspect or b'CAST S)PELLS' not in inspect or
        b'TAKE THEM' in inspect or b'TAKE THEM' in camp or
        b'TAKE THEM (Y/N)?' not in stairs):
    raise SystemExit('The stairs question should appear at the stairs, never over the camp menus')
cast = play_ansi('EMLNC3S99~2~S2~S^', restart_disk)
camp_menu = cast.rsplit(b'\x1b[2J', 1)[1]
priest_counts = re.findall(rb'\x1b\[24;41HMage 0/0/0/0/0/0/0 Priest ([234])/0/0/0/0/0/0', cast)
if (b'CAMP SPELLS FOR MIRA' not in cast or b'1) DIOS - Heal' not in cast or
        b'2) MILWA - Light' not in cast or b'KALKI - Blessings' in cast or
        priest_counts != [b'4', b'3', b'2'] or
        b'Choose a number from the list.' not in cast or
        b'CAST S)PELLS' not in camp_menu or
        b'\x1b[23;41H** done! **' not in camp_menu or
        b'\x1b[24;41H** done! **' not in camp_menu):
    raise SystemExit('Camp should list applicable spells and keep consecutive results below the portrait')
cancelled = play_ansi('EMLNC3S^', restart_disk).rsplit(b'\x1b[2J', 1)[1]
if b'CAST S)PELLS' not in cancelled or b'what?' in cancelled or b'done!' in cancelled:
    raise SystemExit('Cancelling a camp spell should return to inspection without casting')
mage_picker = play_ansi('EMLNC5S', restart_disk).rsplit(b'\x1b[2J', 1)[1]
if b'CAMP SPELLS FOR LYRA' not in mage_picker or b'1) DUMAPIC - Clarity' not in mage_picker:
    raise SystemExit('The camp picker omitted a spell exclusive to camp')
dark_route = 'EMLN' + 'W' * 8 + 'R' + 'W' * 8 + 'KL' + 'W' * 5
serial = play_ansi(dark_route, restart_disk)
sign, redraw = serial.rsplit(b'\x1b[2J', 2)[1:]
if (location(sign) != (9, 12, 1, 0) or b'corridor out of limits' not in sign or
        b'turn back!' not in sign or b'turn back!' not in redraw or
        location(redraw) != (9, 13, 1, 0) or b'\x1b[25;1H?) Help' not in redraw):
    raise SystemExit('The dungeon sign should stay in the stream after moving on')
dark_rows = re.findall(rb'\x1b\[\d+;41H([ -~]{40})', redraw)
if (b'DARK' in sign or len(dark_rows) != 20 or
        [row.strip() for row in dark_rows if row.strip()] != [b'DARK']):
    raise SystemExit('DARK should label the hidden maze only after entering darkness')

redraw = play_ansi(dark_route + 'RRW', restart_disk).rsplit(b'\x1b[2J', 1)[1]
rows = re.findall(rb'\x1b\[\d+;41H([ -~]{40})', redraw)
if location(redraw) != (9, 12, 1, 2) or b'DARK' in redraw or not any(row.strip() for row in rows):
    raise SystemExit('Leaving darkness did not restore the maze view')

light_disk = bytearray(party_disk)
light_scenario = bytearray(file_data(light_disk, 'W68SCEN.DAT'))
priest = record_offset(mira_slot)
light_scenario[priest + 0x8d] |= 0x80  # LOMILWA, priest spell level 3
light_scenario[priest + 0xa4:priest + 0xa6] = b'\x01\x00'
light_scenario[priest + 0x8e] |= 0x40  # MAPORFIC, priest spell level 4
light_scenario[priest + 0xa6:priest + 0xa8] = b'\x01\x00'
# Put a door exactly five squares beyond the first step into the fixture hall.
wall = 6 * 512 + 3 * 120 + 6 // 4
shift = (6 % 4) * 2
light_scenario[wall] = (light_scenario[wall] & ~(3 << shift)) | (2 << shift)
put_file_data(light_disk, 'W68SCEN.DAT', light_scenario)
prepare_party(light_disk, original)
with TemporaryDirectory(dir=ROOT / 'build') as temporary:
    image = Path(temporary) / 'light.dsk'
    image.write_bytes(light_disk)
    unlit = play_ansi('EMLNWV', image).rsplit(b'\x1b[2J', 1)[1]
    perspective, overhead, restored, _, quick = play_ansi(
        'EMLNC3S3~LLNWVVVQ', image).rsplit(b'\x1b[2J', 5)[1:]
    protected = play_ansi('EMLNC3S4~LLNWV', image).rsplit(b'\x1b[2J', 1)[1]
    both = play_ansi('EMLNC3S3~S3~LLNW', image).rsplit(b'\x1b[2J', 1)[1]
    light_frames = play_ansi('EMLNC3S2~LLN' + 'R' * 32, image).split(b'\x1b[2J')[-33:]
    before_expiry, expired = light_frames[0], light_frames[-1]
if (len(re.findall(rb'\x1b\[\d+;56H', unlit)) != 6 or
        len(re.findall(rb'\x1b\[\d+;56H', overhead)) != 12 or
        len(re.findall(rb'\x1b\[\d+;56H', quick)) != 8 or
        b'\x1b[8;56H####D####' not in overhead or
        b'\x1b[19;56H#...^...#' not in overhead or
        b'####D####' in unlit or b'####D####' in quick or
        re.findall(rb'\x1b\[\d+;41H([ -~]{40})', perspective) !=
        [row.encode() for row in render_cells(map_cells(light_scenario, 0, 1, 1, 0, depth=5))] or
        restored != perspective or location(overhead) != location(perspective) or
        b'Key W' not in overhead):
    raise SystemExit('Maze view toggle or light-dependent draw range is incorrect')
print('PASS both maze views show the far door only at full spell-lit range')
footer_text = b'\x1b[25;1H?) Help  V) View'
if (footer_text + b'  LIGHT\x1b' not in perspective or
        footer_text + b'  LIGHT\x1b' not in overhead or
        footer_text + b'  PROTECT\x1b' not in protected or
        footer_text + b'  LIGHT  PROTECT\x1b' not in both or
        footer_text + b'  LIGHT\x1b' not in before_expiry or
        any(footer_text + b'\x1b' not in frame for frame in (unlit, expired))):
    raise SystemExit('Maze footer should reflect active and expired light and protection')
print('PASS light and protection indicators follow the active spell effects')

stairs_route = 'EMLN' + 'W' * 8 + 'R' + 'W' * 8 + 'KLWWL' + 'W' * 9
demons_route = stairs_route + 'YNWRWWWWLWWWRK'
fled, restored = play_ansi(demons_route + '?W', restart_disk).rsplit(b'\x1b[2J', 2)[1:]
demon_lines = (b'as the party enters this room, a',
               b'silvery fog descends from the ceiling.',
               b'suddenly, images of terrible demons',
               b'seem to form all around them.  the',
               b'party members flee the room in terror.')
if (b'Press Return to continue' in fled or
        b'\x1b[25;1H?) Help' not in fled or
        b'\x1b[25;1H?) Help' not in restored or
        any(line not in fled or line not in restored for line in demon_lines) or
        b'\x1b[13;1H' not in restored or b'\x1b[24;1H' not in restored or
        location(fled) != location(restored)):
    raise SystemExit('The level 2 demon room should show its whole message without an intermediate wait')

down, up, back = play_ansi(stairs_route + 'YY', restart_disk).rsplit(b'\x1b[2J', 3)[1:]
level_two_view = render_cells(map_cells(file_data(original, 'W68SCEN.DAT'), 12, 7, 2, 3))
if (b'STAIRS GOING DOWN' not in down or location(down) != (0, 10, 1, 3) or
        b'STAIRS GOING UP' not in up or location(up) != (12, 7, 2, 3) or
        re.findall(rb'\x1b\[\d+;41H([ -~]{40})', up) !=
        [row.encode() for row in level_two_view] or
        b'STAIRS GOING DOWN' not in back or location(back) != (0, 10, 1, 3) or
        b'4 SHADE' not in back):
    raise SystemExit('The E0 N10 stairs did not take the saved party down and back up')

corner_disk = bytearray(party_disk)
scenario = bytearray(file_data(corner_disk, 'W68SCEN.DAT'))
# Open the north edge of E6 N10 for a shorter route to the test cell.
# Leave the wall geometry at E6 N11 untouched.
wall = 6 * 512 + 3 * 120 + 6 * 6 + 10 // 4
scenario[wall] &= ~(3 << (2 * (10 % 4)))
put_file_data(corner_disk, 'W68SCEN.DAT', scenario)
prepare_party(corner_disk, original)
with TemporaryDirectory(dir=ROOT / 'build') as temporary:
    image = Path(temporary) / 'corner.dsk'
    image.write_bytes(corner_disk)
    route = 'EMLN' + 'W' * 8 + 'R' + 'W' * 8 + 'KLWWLWWWRWFFFPPP~LL'
    corner = play_ansi(route, image).rsplit(b'\x1b[2J', 1)[1]
rows = re.findall(rb'\x1b\[\d+;41H([ -~]{40})', corner)
expect = render_cells(map_cells(scenario, 6, 11, 1, 3))
if (location(corner) != (6, 11, 1, 3) or rows != [row.encode() for row in expect] or
        rows[3][11:] != b'+' + b'-' * 28 or rows[9][11:12] != b'|' or b'|' in rows[9][12:]):
    raise SystemExit('The front wall at E6 N11 should reach the right edge from the left corner')
print('PASS front wall continues right at E6 N11')
print('PASS party management, combat display, rewards, and party restart')
