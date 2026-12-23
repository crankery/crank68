"""Dmitri 10. python3 dance10.py [column row] or python3 dance10.py build.
Four 60 Hz music ticks per frame. Only background SGR, CUP and spaces in renderer.
"""
import sys,time,shutil,itertools
from pathlib import Path

# Each symbol fills one cell. Dot is black. Colours are ANSI palette indices.
colors={'.':0,'h':8,'r':1,'R':9,'Y':11,'b':4,'B':12,'w':15}
def sprite(legs,arms,flip=False):
    hat=['...hhhh...','..rrYYrr..','..Y.YY.Y..','..YhwwhY..']
    torso={
      'fold':['..RRRRRR..','..rYwwYr..','...rYYr...'],
      'side':['YYRRRRRRYY','...RRRR...','...rYYr...'],
      'hip' :['..RRRRRR..','..YRRRRY..','...rYYr...'],
      'lift':['.RRRRRRRR.','...RRRR...','...rYYr...'],
      'high':['.RRRRRRRR.','...RRRR...','...rYYr...'],
    }[arms]
    if arms in ('lift','high'):
        hat[3]='RRYhwwhYRR'
        hat[2]='Y.Y.YY.Y.Y' if arms=='lift' else 'R.Y.YY.Y.R'
    if arms=='high': hat[1]='Y.rrYYrr.Y'
    boots={
      'down':['..BbbbbB..','..bb..bb..','..hh..hh..'],
      'in':['..BBbbb...','..h..bb...','.....hhh..'],
      'out':['...bbbb...','hhbbb.bb..','.....hhh..'],
      'kick':['hhBbbbb...','.....bb...','.....hhh..'],
      'straight':['...bbbb...','...b..b...','..hh..hh..'],
      'spring':['..BbbbbB..','.hh....hh.','..........'],
      'air':['hhBBbbBBhh','..........','..........'],
      'land':['..BbbbbB..','.hh....hh.','..........'],
    }[legs]
    if legs=='kick':
        torso[-1]='h..rYYr...'

    if legs in ('spring','air','land'):
        # Lift his face and torso as the legs leave the floor.
        torso.pop(1)
        boots=['...bbbb...']+boots

    if legs=='down':
        hat=['..........']+hat
        torso.pop(1)
    rows=hat+torso+boots
    assert len(rows)==10 and all(len(s)==10 for s in rows)
    return bytes(colors[c] for row in rows for c in (row[::-1] if flip else row))

def frames():
    for arms in [('fold',)*4,('hip','side','lift','side')]:
        for mirror in (False,True):
            for leg,arm in zip(('in','out','kick','out'),arms):
                yield sprite(leg,arm,mirror)
    for mirror in (False,True):
        for leg,arm in [('down','hip'),('straight','side'),('spring','lift'),
                        ('air','high'),('air','high'),('land','lift'),
                        ('straight','side'),('down','hip')]:
            yield sprite(leg,arm,mirror)
POSES=tuple(frames())
def runs(f,prev):
    for y in range(10):
        x=0
        while x<10:
            p=10*y+x
            if f[p]==prev[p]:
                x+=1
                continue
            end=x+1
            while end<10 and f[10*y+end]==f[p]: end+=1
            yield x,y,f[p],end-x
            x=end
def ansi(f,prev,left,top):
    buf=[]
    for col,group in itertools.groupby(sorted(runs(f,prev),key=lambda r:r[2]),key=lambda r:r[2]):
        buf.append('\033[%dm'%((40 if col<8 else 92)+col))
        for x,y,c,n in group:
            buf.append('\033[%d;%dH'%(top+y,left+x)+' '*n)
    return ''.join(buf)
def build():
    unique=list(dict.fromkeys(POSES))
    seq=bytes(unique.index(f) for f in POSES)
    data=[seq]+[bytes(a*16+b for a,b in zip(f[::2],f[1::2])) for f in unique]
    Path('DANCE10.BIN').write_bytes(b''.join(data))
    lines=['* DMITRI 10 x 10 / 4 music ticks per frame at 60 Hz',
           '* DSEQ 0..15 dance, 16..23 jump, 24..31 second jump (symmetric).',
           '* DFRM + 50 * pose ID. Five bytes per row, high nibble first.',
           '* ANSI backgrounds 0..7 = 40..47, 8..15 = 100..107.',
           'DSEQ    EQU     *']
    for i,chunk in enumerate(data):
        if i==1: lines.append('DFRM    EQU     *')
        if i: lines.append('* Pose %d'%(i-1))
        for k in range(0,len(chunk),10):
            lines.append('        FCB     '+','.join('$%02X'%c for c in chunk[k:k+10]))
    Path('DANCE10.ASM').write_text('\n'.join(lines)+'\n',encoding='ascii')
if __name__=='__main__':
    if sys.argv[1:]==['build']: build()
    else:
        w,h=shutil.get_terminal_size()
        x,y=map(int,sys.argv[1:]) if len(sys.argv)==3 else ((w-10)//2+1,(h-10)//2+1)
        if not (0<x<=w-9 and 0<y<=h-9): sys.exit('Need a 10x10 rectangle.')
        show=lambda s: print(s,end='',flush=True)
        prev=bytes([255])*100
        demo=list(range(16))*3+list(range(16,24))+list(range(8,16))
        try:
            show('\033[?1049h\033[?25l\033[?7l')
            start=time.monotonic()
            while True:
                t=int((time.monotonic()-start)*15)
                f=POSES[demo[t%len(demo)]]
                show(ansi(f,prev,x,y))
                prev=f
                time.sleep(max(0,start+(t+1)/15-time.monotonic()))
        except KeyboardInterrupt: pass
        finally: show('\033[0m\033[?7h\033[?25h\033[?1049l')
