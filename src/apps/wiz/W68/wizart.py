#!/usr/bin/env python3
"""Wizardry WS V2.1 portrait reader. Accepts the scenario DSK or SCENARIO.DATA."""
import argparse
from pathlib import Path
import struct

def read(path):
    d = path.read_bytes()
    if len(d) == 143360:
        # Reorder DOS sectors into Pascal blocks, then use the volume directory.
        order = [0, *range(14, 0, -1), 15]
        disk = b''.join(d[t+s*256:t+s*256+256]
                        for t in range(0,len(d),4096) for s in order)
        for i in range(1, 1+disk[1040]):
            p = 1024+26*i
            if disk[p+6:p+20] == b'\rSCENARIO.DATA':
                start,end = struct.unpack_from('<HH',disk,p)
                d = disk[start*512:end*512]
                break
    if len(d)!=59392 or d[1:16]!=b'PROVING GROUNDS':
        raise ValueError('Expected WS V2.1 Scenario.dsk or extracted SCENARIO.DATA')
    return d

def portraits(d):
    starts = struct.unpack_from('<8H',d,90)
    names = [[] for _ in range(20)]
    for i in range(101):
        p = starts[2]*512 + (i//6)*1024 + (i%6)*158
        number = struct.unpack_from('<H',d,p+64)[0]
        name = d[p+33:p+33+d[p+32]].decode('ascii')
        if name not in names[number]:
            names[number].append(name)
    for i in range(20):
        p = (starts[6]+i)*512
        yield i, names[i], d[p:p+512]

def pixels(block):
    # CINIT_P02 copies 50 rows of ten bytes each. Bit seven is phase.
    return [[(block[10*y+x//7] >> (x%7)) & 1 for x in range(70)]
            for y in range(50)]

def render(block,mode='compact'):
    """Return a fixed-width string suitable for writing into a terminal window."""
    rows = pixels(block)
    lines = []
    for y in range(0,50,4 if mode=='compact' else 2):
        line = ''
        for x in range(0,70,2):
            pair = [2*r[x+1]+r[x] for r in rows[y:y+4]]
            if mode=='compact':
                # Alternating pixels represent solid colour on the Apple II.
                n = sum((0,1,1,2)[a] for a in pair)
                line += ' .:+*oO#@'[n]
            elif mode=='ascii':
                line += " '\\^,|/P.\\|Y_ub#"[pair[0]+4*pair[1]]
            else:
                line += ' ▘▝▀▖▌▞▛▗▚▐▜▄▙▟█'[pair[0]+4*pair[1]]
        lines.append(line)
    return '\n'.join(lines)

# Palette indices 0=black, 1=white, then phase 0/1 x even/odd.
RGB = [(0,0,0),(255,255,255),(195,73,255),(53,235,57),(29,158,255),(255,119,21)]

def colour_pixels(block):
    """Approximate HGR in six colours, retaining the game's screen parity."""
    result = []
    for y, bits in enumerate(pixels(block)):
        line = [0]*70
        for x,on in enumerate(bits):
            if not on:
                continue
            if (x and bits[x-1]) or (x<69 and bits[x+1]):
                line[x] = 1
            else:
                # CINIT_P02 starts each scanline at $2001 + HGR row offset.
                phase = block[10*y+x//7] >> 7
                line[x] = 2 + phase*2 + ((x+7)&1)
        # Merge alternating dots of the same hue into solid colour.
        for x in range(1,69):
            if not bits[x] and line[x-1]>=2 and line[x-1]==line[x+1]:
                line[x] = line[x-1]
        result.append(line)
    return result

def ansi(block, truecolor=False):
    """35x13 ASCII with basic SGR, or 70x25 UTF-8 with RGB half blocks."""
    rows = colour_pixels(block)
    out = []
    if truecolor:
        for top,bottom in zip(rows[::2],rows[1::2]):
            prev = None
            line = ''
            for pair in zip(top,bottom):
                if pair != prev:
                    fg,bg = (';'.join(map(str, RGB[i])) for i in pair)
                    line += f'\033[38;2;{fg};48;2;{bg}m'
                    prev = pair
                line += '▀'
            out.append(line+'\033[0m')
    else:
        codes = (30,37,35,32,34,33)
        for y in range(0,50,4):
            prev = None
            line = '\033[0;1;40m'
            for x in range(0,70,2):
                cell = [c for r in rows[y:y+4] for c in r[x:x+2] if c]
                if cell:
                    c = max(cell,key=cell.count)
                    if c != prev:
                        line += f'\033[{codes[c]}m'
                        prev = c
                line += ' .:+*oO#@'[len(cell)]
            out.append(line+'\033[0m')
    return '\n'.join(out)

def png(block, scale=1, colour=False):
    """Return a PNG using the original bitplane or approximate HGR colour."""
    return encode_png(colour_pixels(block) if colour else pixels(block),scale,colour)

def encode_png(rows, scale=1, colour=True):
    import zlib

    def chunk(kind, payload):
        return (struct.pack('>I', len(payload)) + kind + payload
                + struct.pack('>I', zlib.crc32(kind + payload)))

    if not 1 <= scale <= 32:
        raise ValueError('scale must be between 1 and 32')
    header = struct.pack('>IIBBBBB', len(rows[0])*scale, len(rows)*scale, 8, 2 if colour else 0, 0, 0, 0)
    scanlines = bytearray()
    for row in rows:
        # Each unfiltered scanline starts with filter byte zero.
        line = b"".join((bytes(RGB[i]) if colour else bytes([255*i]))*scale for i in row)
        scanlines.extend((b'\x00' + line) * scale)
    return (b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', header)
            + chunk(b'IDAT', zlib.compress(scanlines)) + chunk(b'IEND', b''))

def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('file',type=Path)
    ap.add_argument('id',nargs='?',type=int,choices=range(20))
    ap.add_argument('--mode',choices=['compact','ascii','blocks','png','colour','color','ansi','rgb'],default='compact')
    ap.add_argument('--list',action='store_true')
    ap.add_argument('--extract',type=Path,help='new directory for raw 512-byte records and text or PNG')
    ap.add_argument('--scale', type=int, default=1, help='PNG integer magnification (1-32)')
    args=ap.parse_args()
    if not 1 <= args.scale <= 32: ap.error('--scale must be 1 to 32')
    if args.scale != 1 and args.mode not in ('png','colour','color'): ap.error('--scale requires --mode png or colour')
    d=read(args.file)
    if args.extract:
        if args.list: ap.error('--list and --extract are mutually exclusive')
        args.extract.mkdir()
    for i,names,block in portraits(d):
        if args.id is not None and args.id!=i: continue
        title=f"{i:02}  "+(', '.join(names) or 'TREASURE CHEST')
        print(title)
        if args.list: continue
        if args.mode in ('png','colour','color'):
            path = (args.extract or Path('.')) / f'{i:02}.png'
            if args.extract:
                (args.extract/f'{i:02}.bin').write_bytes(block)
            with path.open('xb') as out:
                out.write(png(block, args.scale, args.mode!='png'))
            continue
        if args.mode in ('ansi','rgb'):
            art=ansi(block,args.mode=='rgb')
            if args.extract:
                (args.extract/f'{i:02}.ans').write_bytes((art+'\n').replace('\n','\r\n').encode('utf8'))
            else:
                print(art)
            continue
        art=render(block,args.mode)
        print(art+'\n')
        if args.extract:
            (args.extract/f'{i:02}.bin').write_bytes(block)
            (args.extract/f'{i:02}.txt').write_text(title+'\n'+art+'\n',encoding='utf8')

if __name__=='__main__': main()
