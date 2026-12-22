"""Format message prose in the local FLEX package without moving guest code."""

from collections import defaultdict
import re

from extract_display_text import PROPER_NAMES, message_records, pcode_entries, scenario_entries


# These procedures supply prose for the combat, reward, Camp, or town log.
# Procedures that also supply prompts use individual literal addresses below.
MESSAGE_PROCEDURES = {
    'CUTIL_P13', 'CUTIL_P19', 'CUTIL_P29', 'CUTIL_P34',
    'REWARDS_P05', 'REWARDS_P11', 'REWARDS_P12', 'REWARDS_P13',
    'REWARDS_P24', 'REWARDS_P30', 'REWARDS_P31', 'REWARDS_P38', 'REWARDS_P39',
    'CAMP_P09', 'CAMP_P10', 'CAMP_P11', 'CAMP_P13', 'CAMP_P14', 'CAMP_P15', 'CAMP_P16',
    'CAMP_P21', 'SHOPS_P19',
}
MESSAGE_LITERALS = {
    'CAMP_P06': {0x0903, 0x090D},
    'CAMP_P08': {0x02E5},
    'CAMP_P17': {0x09CD, 0x09F3},
    'CAMP_P19': {0x0ABB, 0x0AD7, 0x0B37},
    'CAMP_P25': {0x0C6F, 0x0C8F},
    'CAMP_P26': {0x0D33, 0x0D4F, 0x0D6D},
    'CASTLE_P09': {0x0517, 0x0541, 0x0571, 0x05BF, 0x0603},
    'REWARDS_P21': {0x0779},
    'SHOPS_P05': {0x0131, 0x0165, 0x0181, 0x0197},
    'SHOPS_P15': {0x06CB, 0x06F7, 0x072F, 0x07A7, 0x0849, 0x085D},
}


class MessageText:
    def __init__(self, code, scenario):
        rows = list(pcode_entries(code))
        spells = {row['original'].lstrip('*') for row in scenario_entries(scenario)
                  if row['kind'] == 'spell'}
        comparisons = {row['original'] for row in rows if row['kind'] == 'guest comparison'}
        keep_uppercase = spells | comparisons | {
            'AC', 'EP', 'GP', 'HP', 'I.Q.', 'OK', 'XP', 'MAPIRO MAHAMA DIROMAT',
        }
        self.forms = {form.encode('ascii').upper(): form.encode('ascii')
                      for form in (*PROPER_NAMES, *keep_uppercase) if form.isascii()}
        alternatives = sorted(self.forms, key=lambda value: (-len(value), value))
        self.protected = re.compile(rb'(?<![A-Za-z0-9])(?:' +
                                    b'|'.join(map(re.escape, alternatives)) + rb')(?![A-Za-z0-9])')
        self.patches = defaultdict(list)
        for row in rows:
            if row['kind'] != 'p-code string':
                continue
            _, procedure, address = row['id'].split(':')
            segment = procedure.rsplit('_P', 1)[0]
            pc = int(address, 16)
            if (segment not in ('CASTASPE', 'SWINGASW') and procedure not in MESSAGE_PROCEDURES
                    and pc not in MESSAGE_LITERALS.get(procedure, ())):
                continue
            if procedure == 'CASTASPE_P14' and pc == 0x08B3:
                continue  # This prefix combines with HAMAN to display MAHAMAN.
            address_in_code = int(row['source'].rsplit('$', 1)[1], 16)
            length = code[address_in_code + 1]
            original = code[address_in_code + 2:address_in_code + 2 + length]
            replacement = self.lowercase(original)
            if replacement != original:
                self.patches[segment].append((pc + 2, original, replacement))

    def lowercase(self, data):
        result = bytearray(data.lower())
        for span in self.protected.finditer(data):
            result[span.start():span.end()] = self.forms[span.group()]
        return bytes(result)

    def segment(self, name, data):
        patched = bytearray(data)
        for offset, original, replacement in self.patches.get(name, ()):
            end = offset + len(original)
            if data[offset:end] != original:
                raise ValueError(f'{name} segment differs from WIZARDRY.CODE at ${offset:04X}')
            patched[offset:end] = replacement
        return bytes(patched)

    def rooms(self, data):
        patched = bytearray(data)
        for _, offset, length, _ in message_records(data):
            start, end = offset + 1, offset + 1 + length
            patched[start:end] = self.lowercase(data[start:end])
        return bytes(patched)
