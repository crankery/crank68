"""25 x 25, 16 ANSI backgrounds. python3 dance.py [left-column [top-row]]
python3 dance.py build   exports packed sprite data and 6800 include.
"""
import sys,time,shutil
# 0 black, 1 maroon, 3 ochre, 4 blue, 7 silver, 8 charcoal,
# 9 scarlet, B gold, C cornflower, F ivory. Dots are transparent.
def sprite(leg,arm,flip=False):
    pixels=[[0]*25 for _ in range(25)]
    def draw(x,y,rows,mirror=False):
        for j,row in enumerate(rows):
            for i,c in enumerate(row):
                if c=='.': continue
                u=24-x-i if mirror else x+i
                assert 0<=u<25 and 0<=y+j<25,(leg,arm,x,y,i,j)
                pixels[y+j][u]=int(c,16)
    def mid(y,*rows):
        for j,row in enumerate(rows): draw((25-len(row))//2,y+j,[row])
    h=dict(stand=0,bend=2,sit=5,knee=4,kick=4,up=3,jump=0,step=1)[leg]
    # Baggy breeches and turned-up boots
    if leg in ('stand','bend','jump','step'):
        for side in (False,True):
            if leg=='stand' or (leg=='step' and side):
                draw(7,15,['..4444','.4CC44','.4CC44','.44444','..444','..BBB','..878','..878','.8888','87788'],side)
            elif leg=='bend' or leg=='step':
                draw(5,16,['....4444','..4CCC44','.4CCC444','.444444','..4444','..BBB','..878','.8888','87788'],side)
            else:
                draw(2,15,['.....444444','..44CCCC444','.4CCCC4444','B444444','8BB44','878','.888','.8788'],side)
    else:
        for side in (True,False):
            if side or leg=='sit':
                draw(4,19,['...444444','.4CCC4444','4CCC44444','44444BBB','..448878','..877888'],side)
            elif leg=='knee':
                draw(3,18,['..4CCC44','..4CCC44444','...44444444','...BBB44','...878','..8888','.87788'])
            elif leg=='kick':
                draw(0,18,['88','878...4CCC444','88888B4CCC444','88888B4444444','.....B44444'])
            elif leg=='up':
                draw(0,15,['88','87','.878','.8888B44','..888BCCC4444','....B44CC4444','.......44444'])
    # Shoulders and arms
    for side in (False,True):
        if arm=='wide':
            draw(0,h+8,['.BB','BBB.F9','..BF99999','...F199999','......1111'],side)
        if arm=='raise':
            draw(0,h+5,['.BB','BBB','.BBF','..FF99','...999999','....199999','......1111'],side)
        if arm=='high':
            draw(1,h+2,['.BB','BBB','.BB','..FF','..999','...999','....999','....19999','......199'],side)
        if arm=='hip':
            draw(3,h+9,['....9999','..999999','.99911','1991','.FFBB','...BB'],side)
    mid(h+8,'1199BBB9911','99999F99999','19999B99991','19999F99991','19999B99991',
        '88008BB8008','11999999911','9B9B9B9B9B9')
    if arm=='fold':
        mid(h+9,'9999999F9999999','199911111119991','1999FFBBBBB9991','11999999999FFB1','..11111111111..')
    # Tall winter hat, embroidered band, eyebrows, whiskers
    mid(h,'.888888888.','88788888888','88888988888','1119BBB9111',
        '83BBBBBBB38','3B00BBB00B3' if leg!='sit' else '3B88BBB88B3',
        'BB0BB3BB0BB','B0000B0000B','.0BBFFFBB0.')
    if leg=='sit': mid(h+8,'B0BBB0BBB0B')
    if flip: pixels=[r[::-1] for r in pixels]
    return bytes(sum(pixels,[]))

def frames():
    # Four sixteenth-note poses per beat, eight beats per loop
    for arms in [('fold','fold','fold','fold'),('wide','raise','raise','hip')]:
        for side in [False,True]:
            for pose,a in zip(('knee','kick','up','sit'),arms):
                yield sprite(pose,a,side)
    for side in [False,True]:
        for pose,a in [('bend','hip'),('step','wide'),('stand','raise'),('jump','high'),
                       ('stand','raise'),('bend','wide'),('sit','fold'),('bend','hip')]:
            yield sprite(pose,a,side)
def runs(frame,prev):
    for y in range(25):
        x=0
        while x<25:
            p=y*25+x
            if frame[p]==prev[p]:
                x+=1
                continue
            c=frame[p]
            end=x+1
            while end<25 and frame[y*25+end]==c: end+=1
            yield x,y,c,end-x
            x=end
def ansi(frame,prev,left,top):
    out=[]
    for x,y,c,n in runs(frame,prev):
        bg=40+c if c<8 else 92+c
        out.append(f'\033[{y+top};{x+left}H\033[{bg}m'+' '*n)
    return ''.join(out)
def build():
    import pathlib
    unique=list(dict.fromkeys(frames()))
    data=bytearray()
    indices=[unique.index(f) for f in frames()]
    asm=['* DANCE 25x25. One pose per 4 music ticks at 60 Hz.',
         '* DSEQ = zero-based frame IDs. Loop after 32 entries.',
         '* DFRM = 313 bytes/frame. Row-major continuous nibbles.',
         '* High nibble first. Ignore final low padding nibble.',
         '* ANSI backgrounds 0..7 = 40..47, 8..15 = 100..107.',
         '* Start on black. Compare previous pose before drawing.',
         'DSEQ    EQU     *']
    def emit(b):
        for i in range(0,len(b),12):
            asm.append('        FCB     '+','.join('$%02X'%v for v in b[i:i+12]))
    emit(indices)
    asm.append('DFRM    EQU     *')
    for i,f in enumerate(unique):
        asm.append('* Pose %d'%i)
        packed=bytes(a*16+b for a,b in zip(f[::2],(f+b'\0')[1::2]))
        data.extend(packed)
        emit(packed)
    pathlib.Path('DANCE.ASM').write_text('\n'.join(asm)+'\n')
    pathlib.Path('DANCE.BIN').write_bytes(bytes(indices)+data)
if __name__=='__main__':
    if sys.argv[1:]==['build']: build()
    else:
        cols,rows=shutil.get_terminal_size()
        left=int(sys.argv[1]) if len(sys.argv)>1 else max(1,(cols-25)//2+1)
        top=int(sys.argv[2]) if len(sys.argv)>2 else max(1,(rows-25)//2+1)
        if left<1 or top<1 or left+24>cols or top+24>rows:
            sys.exit('Need 25 columns and 25 rows at this position.')
        show=lambda s: print(s,end='',flush=True)
        prev=bytes([255])*625
        poses=list(frames())
        try:
            show('\033[?1049h\033[?25l\033[?7l')
            t=time.monotonic()
            while True:
                k=int((time.monotonic()-t)*15)
                f=poses[k%len(poses)]
                show(ansi(f,prev,left,top))
                prev=f
                time.sleep(max(0,t+(k+1)/15-time.monotonic()))
        except KeyboardInterrupt: pass
        finally: show('\033[0m\033[?7h\033[?25h\033[?1049l')
