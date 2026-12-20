"""Recover the final static Wizardry title from a WBV2.1 boot .dsk or WT."""
import sys,struct
from pathlib import Path
from wizart import encode_png

def decode(data):
    offsets=struct.unpack_from('<33H',data)
    screen=[bytearray(40) for _ in range(192)]
    def draw(i):
        p=offsets[i]
        while data[p]<253:
            tag=data[p]
            if tag<192:
                mask=int.from_bytes(data[p+1:p+6],'little')
                p+=6
                for x in range(40):
                    if mask>>x&1:
                        screen[tag][x]=data[p]
                        p+=1
            else:
                screen[data[p+1]][tag-192]=data[p+2]
                p+=3
        if i<32 and p+1!=offsets[i+1]:
            raise ValueError('Bad WT record boundary')
    for i in range(33): draw(i)  # Validate all record boundaries before playback.
    screen=[bytearray(40) for _ in range(192)]
    draw(0)
    phase=0
    def flicker(n):
        nonlocal phase
        for _ in range(n):
            phase=phase%3+1
            draw(phase)
    flicker(20)
    for i in range(24):
        flicker(2)
        draw(5+i%3)
    draw(8)
    flicker(1)
    for i in range(9,33):
        flicker(2 if i<24 else 4)
        draw(i)
    flicker(40)
    return screen

def colour(row):
    bits=[(b>>i)&1 for b in row for i in range(7)]
    line=[0]*280
    for x,on in enumerate(bits):
        if on:
            adjacent=(x and bits[x-1]) or (x<279 and bits[x+1])
            line[x]=1 if adjacent else 2+2*(row[x//7]>>7)+x%2
    for x in range(1,279):
        if not bits[x] and line[x-1]>=2 and line[x-1]==line[x+1]:
            line[x]=line[x-1]
    return line

if __name__=='__main__':
    path=Path(sys.argv[1])
    if path.suffix.lower()=='.dsk':
        from wizdisk import read_disk
        data=read_disk(path)[1]['WT']
    else:
        data=path.read_bytes()
    screen=decode(data)
    Path('Wizardry-Title.png').write_bytes(encode_png(list(map(colour,screen)),3))
