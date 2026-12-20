"""Run with python3 extract.py Boot.dsk Scenario.dsk in a fresh directory. Specific to WB/WS V2.1."""
import sys, struct, hashlib, re
from pathlib import Path
out = Path("extracted")
out.mkdir(exist_ok=True)
copies = []
for filename in sys.argv[1:]:
    raw = Path(filename).read_bytes()
    assert len(raw)==143360
    disk = b''.join(raw[t+s*256:t+s*256+256] for t in range(0,len(raw),4096)
                    for s in [0,*range(14,0,-1),15])
    directory = disk[1024:3072]
    print(directory[7:13])
    for i in range(1,1+directory[16]):
        entry = directory[i*26:i*26+26]
        start,end = struct.unpack_from('<HH',entry)
        name = entry[7:7+entry[6]].decode()
        if name in ('WIZARDRY.CODE','SCENARIO.DATA','SCENARIO.MESGS'):
            data = disk[start*512:(end-1)*512+int.from_bytes(entry[22:24],'little')]
            print(name,len(data),hashlib.sha256(data).hexdigest())
            if name=='WIZARDRY.CODE':
                copies.append(data)
            (out/name).write_bytes(data)
assert len(copies)==2 and copies[0]==copies[1]
code = copies[0]
for i in range(15):
    block,size = struct.unpack_from('<HH',code,4*i)
    name = code[64+i*8:72+i*8].decode().strip()
    seg = code[512*block:512*block+size]
    print(i,name,size,seg[-2:],list(map(int,seg[-2:])))
    assert len(seg)==size and re.fullmatch('[A-Z]+',name)
    sid,count=seg[-2:]
    stem=f'{sid:02}_{name}'
    (out/(stem+'.bin')).write_bytes(seg)
    with (out/'procedures.csv').open('w' if i==0 else 'a') as f:
        if not i: print('segment,slot,attribute_offset,marker,pcode_start',file=f)
        for slot in range(1,count+1):
            pos=size-2-2*slot
            delta=struct.unpack_from('<H',seg,pos)[0]
            if delta:
                attr=pos-delta
                assert 0<=attr<pos and seg[attr] in (0,slot)
                start=attr-2-struct.unpack_from('<H',seg,attr-2)[0] if seg[attr] else ''
                assert start=='' or 0<=start<attr
                print(stem,slot,attr,seg[attr],start,sep=',',file=f)
            else:
                print(f'{stem},{slot},,',file=f)
    with (out/'strings.txt').open('w' if i==0 else 'a') as f:
        for match in re.finditer(rb'[ -~]{5,}',seg):
            print(stem,hex(match.start()),match.group().decode(),file=f)
