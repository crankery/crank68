"""Check the private inputs, run smoke tests and reproduce the frozen traces."""
import hashlib
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory
from trace import CASES, record, compare

root=Path(__file__).resolve().parent
if not __debug__:
    raise SystemExit('Run without -O so smoke assertions are active')
for path in ('Boot','Scenario'):
    file=root/'disks'/f'{path}.dsk'
    expected={'Boot':'99a982c2a711adc545d6e17a71df7350ff9b2336c3013e131f3b4bdc741d0229',
              'Scenario':'527d6f43ae0b51a19a8323d12ac303324a3c0770326d654211e2bf0bd3fe63aa'}
    if hashlib.sha256(file.read_bytes()).hexdigest()!=expected[path]:
        raise SystemExit(f'Unexpected image {file}')
with TemporaryDirectory() as tmp:
    out=Path(tmp)
    def run(name,*args):
        return subprocess.check_output([sys.executable,str(root/name),*args],cwd=out)
    print(run('smoke.py',root/'disks/Scenario.dsk').decode())
    run('extract.py', root/'disks/Boot.dsk',root/'disks/Scenario.dsk')
    for file in (root/'extracted').iterdir():
        if file.read_bytes()!=(out/'extracted'/file.name).read_bytes():
            raise SystemExit(f'Extraction mismatch {file}')
    listing=run('wizdis.py','extracted/WIZARDRY.CODE')
    if listing.splitlines()!=(root/'reference/Wizardry.lst').read_bytes().splitlines():
        raise SystemExit('Listing mismatch')
    for case in CASES:
        record(case,out)
        compare(root/'reference'/f'{case}.csv',out/f'{case}.csv',True)
        if (out/f'{case}.txt').read_text()!=(root/'reference'/f'{case}.txt').read_text():
            raise SystemExit('Screen mismatch '+case)
print('All checks passed')
