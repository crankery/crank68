"""Trace a deterministic Castle-to-maze route with ASCII graphics callouts.

This runs the existing Python reference, without changing its frozen files.
The Castle entry is its documented synthetic startup fixture.
"""
import argparse
import csv
from pathlib import Path
import sys

from maze_view import lookahead_cell, render_cells

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'W68'))
from w68 import Machine, Stop, keys_for, signed  # noqa: E402

ROOT = Path(__file__).resolve().parents[1]
ROUTE = 'ETDAVE~Y~~AA++++++++^AY*ROSTER~L~GADAVE~~~EMLN'
FIELDS = 'step segment procedure pc opcode frames depth tos'.split()


class Probe(Machine):
    def __init__(self, path, keys):
        self.serial_text = []
        self.events = []
        super().__init__(path, keys)
        self.resources = []
        self.lines = []
        self.maze_window = (0, 81)

    def emit_resource(self, marker):
        self.resources.append(marker)
        self.events.append(marker)

    def call(self, key, parent):
        if key == (1, 23) and self.stack:
            text = self.string(self.stack[-1]).decode('latin1')
            if text.strip():
                self.serial_text.append(text)
                self.events.append(text)
        return super().call(key, parent)

    def site(self):
        f = self.frames[-1]
        site_pc = int(self.where.split()[1][1:], 16)
        return f'{f["key"][0]}:{f["key"][1]}:{site_pc:04X}'

    def csp(self, n):
        if n in (5, 6) and len(self.stack) >= 6:
            unit, _, _, size, block, mode = self.stack[-6:]
            if unit == 4:
                file = ('WIZARDRY.CODE' if 6 <= block < 149 else
                        'SCENARIO.DATA' if 149 <= block < 265 else
                        'SCENARIO.MESGS' if 265 <= block < 280 else 'UNKNOWN')
                first = {'WIZARDRY.CODE': 6, 'SCENARIO.DATA': 149,
                         'SCENARIO.MESGS': 265}.get(file, 0)
                action = 'read' if n == 5 else 'write'
                self.emit_resource(
                    f'[RESOURCE disk.{action} file={file} block={block} '
                    f'file_block={block-first} bytes={size} mode={mode} '
                    f'site={self.site()}]')
        return super().csp(n)

    def native(self, key):
        if key in ((1, 26), (1, 27), (1, 32)):
            count = {26: 4, 27: 5, 32: 1}[key[1]]
            args = self.take(count)
            site = self.site()
            identity = f'WIZARDRY_P{key[1]:02}'
            values = (f'ptr=${args[0]:04X}' if key == (1, 32) else
                      'args=' + ','.join(str(signed(x)) for x in args))
            self.emit_resource(f'[RESOURCE graphics.{identity} site={site} {values}]')
            if key == (1, 26) and site == '20:2:04BE':
                self.maze_window = (args[0], args[2])
                if self.maze_window == (0, 81):
                    self.lines.clear()
            if key == (1, 27) and site.startswith('20:'):
                self.lines.append((*map(signed, args), *self.maze_window))
            return
        if key in ((1, 30), (1, 31)):
            args = self.stack[-(4 if key == (1, 30) else 2):]
            self.emit_resource(
                f'[RESOURCE device.WIZARDRY_P{key[1]:02} site={self.site()} '
                f'args={",".join(str(signed(x)) for x in args)}]')
        return super().native(key)


def ascii_maze(lines):
    grid = [[' '] * 40 for _ in range(20)]
    for x, y, dx, dy, count, left, right in lines:
        char = '|' if dx == 0 else '-' if dy == 0 else '\\' if dx == dy else '/'
        for n in range(count + 1):
            pixel_x = x + n * dx
            col, row = pixel_x // 4, (y + n * dy) // 4
            if left <= pixel_x <= right and 0 <= row < 20:
                old = grid[row][col]
                grid[row][col] = char if old in (' ', char) else '+'
    return '\n'.join(''.join(row).rstrip() for row in grid).rstrip()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--keys', default=ROUTE, help='Castle fixture key stream')
    parser.add_argument('--move', default='', help='append one dungeon command')
    parser.add_argument('--any-wait', action='store_true', help='allow an encounter or other non-RUNNER wait')
    parser.add_argument('--out', type=Path, default=ROOT / 'build/dungeon')
    args = parser.parse_args()
    args.out.mkdir(parents=True, exist_ok=True)
    vm = Probe(ROOT / 'W68/disks/Scenario.dsk', keys_for(args.keys + args.move))
    vm.castle()
    cells = []
    with (args.out / 'trace.csv').open('w', newline='') as stream:
        writer = csv.writer(stream, lineterminator='\n')
        writer.writerow(FIELDS)
        for step in range(1, 100001):
            f = vm.frames[-1]
            seg, proc = f['key']
            pc = f['pc']
            if (seg, proc) == (20, 2):
                if pc == 0x0424:
                    cells.clear()
                elif pc == 0x04C6:
                    left = vm.stack[-1]
                    flank_left = flank_right = 0
                elif pc == 0x04D7:
                    flank_left = vm.stack[-1]
                elif pc == 0x04ED:
                    right = vm.stack[-1]
                elif pc == 0x04FD:
                    flank_right = vm.stack[-1]
                elif pc == 0x0512:
                    front = vm.stack[-1]
                    cells.append((left, right, front, flank_left, flank_right))
                    if not front and vm.get(f['base'] + 24) == 1:
                        floor = f['parent']['base'] + 6
                        extra = lookahead_cell(vm.ram[floor:floor + 894],
                                               vm.get(f['base'] + 22), vm.get(f['base'] + 20),
                                               vm.get(vm.glob + 44))
                        if extra:
                            cells.append(extra)
            op = vm.procs[f['key']][0][pc]
            tos = f'{vm.stack[-1]:04X}' if vm.stack else ''
            writer.writerow((step, seg, proc, f'{pc:04X}', f'{op:02X}',
                             len(vm.frames), len(vm.stack), tos))
            try:
                vm.step()
            except Stop as stop:
                reason = str(stop)
                break
        else:
            raise SystemExit('100,000 step limit')
    if reason != 'waiting for input' or (not args.any_wait and
            not any(f['key'][0] == 20 for f in vm.frames)):
        raise SystemExit(f'Did not reach RUNNER input: {reason} at {vm.where}')
    maze = ascii_maze(vm.lines)
    (args.out / 'maze.txt').write_text(maze + '\n')
    (args.out / 'cell-maze.txt').write_text('\n'.join(render_cells(cells)) + '\n')
    (args.out / 'resources.txt').write_text('\n'.join(vm.resources) + '\n')
    (args.out / 'screen.txt').write_text(vm.display() + '\n')
    (args.out / 'serial.txt').write_text('\n'.join(vm.events) + '\n' + maze + '\n')
    print(f'{step} guest steps; {len(vm.lines)} maze lines; '
          f'{len(vm.resources)} resource calls; {vm.where}')
    print(maze)


if __name__ == '__main__':
    main()
