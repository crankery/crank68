"""Run with python3 smoke.py path/to/Scenario.dsk"""
import sys
from pathlib import Path
from w68 import Machine,keys_for

path=Path(sys.argv[1])
original=path.read_bytes()
used=set()
for castle,keys,expected in [
    (False,'','SCENARIO MASTER'),
    (False,'~','selector 60'),
    (True,'','MARKET'),
    (True,'ET','TRAINING GROUNDS'),
    (True,'ETDAVE~Y~~AA','POINTS  8'),
    (True,'ETDAVE~Y~~AA++++++++^AY*ROSTER~','DAVE LEVEL 1 HUMAN FIGHTER (OK)'),
    (True,'ETDAVE~Y~~AA++++++++^AY*ROSTER~L~','MARKET'),
    (True,'ET*ROSTER~','NAMES IN USE')]:
    vm=Machine(path,keys_for(keys))
    if castle: vm.castle()
    reason=vm.run(50000)
    used.update(vm.count)
    if keys=='~':
        assert expected in reason and vm.ram[8192:8704]==vm.disk[152*512:153*512]
    else:
        assert reason=='waiting for input' and expected in vm.display(), (reason,vm.display())
    if keys=='ET*ROSTER~': assert 'DAVE' not in vm.display()
    assert path.read_bytes()==original
    print('PASS',sum(vm.count.values()),expected)
print(len(used),'mnemonics exercised')
