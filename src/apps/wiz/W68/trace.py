"""Generate a pre-instruction reference trace or compare a target trace."""
import argparse
import csv
import itertools
from pathlib import Path
from w68 import Machine, Stop, keys_for

ROOT = Path(__file__).resolve().parent
CASES = {'prompt': (False, ''), 'boot': (False, '~'), 'market': (True, ''),
         'training': (True, 'ET'), 'fighter': (True, 'ETDAVE~Y~~AA++++++++^AY*ROSTER~')}
FIELDS = 'step segment procedure pc opcode frames depth tos'.split()

def record(case, folder):
    castle, keys = CASES[case]
    vm = Machine(ROOT/'disks/Scenario.dsk', keys_for(keys))
    if castle:
        vm.castle()
    folder.mkdir(exist_ok=True, parents=True)
    with (folder/f'{case}.csv').open('w', newline='') as out:
        writer = csv.writer(out, lineterminator='\n')
        writer.writerow(FIELDS)
        for step in range(1, 50001):
            f = vm.frames[-1]
            seg, proc = f['key']
            pc = f['pc']
            op = vm.procs[f['key']][0][pc]
            tos = f'{vm.stack[-1]:04X}' if vm.stack else ''
            writer.writerow([step, seg, proc, f'{pc:04X}', f'{op:02X}',
                             len(vm.frames), len(vm.stack), tos])
            try:
                vm.step()
            except Stop as stop:
                reason = str(stop)
                break
        else:
            raise RuntimeError('step limit reached')
    (folder/f'{case}.txt').write_text(vm.display()+'\n',encoding='utf8')
    print(case, step, vm.where, reason)
    if reason != ('native P31 selector 60 (Apple II hardware)' if case=='boot' else 'waiting for input'):
        raise RuntimeError(reason)

def compare(reference, actual, strict):
    with reference.open(newline='') as left, actual.open(newline='') as right:
        a, b = csv.DictReader(left), csv.DictReader(right)
        fields = FIELDS if strict else FIELDS[:-1]
        for reader in (a,b):
            if not set(fields).issubset(reader.fieldnames or []):
                raise SystemExit('Missing columns. Expected '+','.join(fields))
        count = 0
        for count,(x,y) in enumerate(itertools.zip_longest(a,b),1):
            if x is None or y is None or any(x[k]!=y[k] for k in fields):
                raise SystemExit(f'First mismatch at row {count}\nPython {x}\nTarget {y}')
        if not count:
            raise SystemExit('Empty trace')
        print(f'PASS {count} steps')

if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('case',choices=CASES)
    parser.add_argument('--out',type=Path,default=Path('build'))
    parser.add_argument('--compare',type=Path)
    parser.add_argument('--strict',action='store_true',help='also compare the raw top word')
    args=parser.parse_args()
    if args.compare:
        compare(ROOT/'reference'/f'{args.case}.csv',args.compare,args.strict)
    else:
        record(args.case,args.out)
