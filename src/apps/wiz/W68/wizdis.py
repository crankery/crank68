#!/usr/bin/env python3
"""Disassemble Wizardry Apple Pascal WIZARDRY.CODE to stdout (Python 3.8+).
Addresses are hexadecimal segment offsets. Integer operands are decimal.
Reference: Apple II Pascal 1.1 P-code Interpreter, dispatch table at D000.
"""
import argparse
from collections import Counter, defaultdict
from pathlib import Path
import struct
import sys

OPS = """ABI ABR ADI ADR LAND DIF DVI DVR CHK FLO FLT INN INT LOR MODI MPI
MPR NGI NGR LNOT SRS SBI SBR SGS SQI SQR STO IXS UNI LDE CSP LDCN
ADJ FJP INC IND IXA LAO LSA LAE MOV LDO SAS SRO XJP RNP CIP EQU
GEQ GRT LDA LDC LEQ LES LOD NEQ STR UJP LDP STP LDM STM LDB STB
IXP RBP CBP EQUI GEQI GRTI LLA LDCI LEQI LESI LDL NEQI STL CXP CLP CGP
LPA STE NOP EFJ NFJ BPT XIT NOP""".split()

def word(d, p):
    if p < 0:
        raise ValueError('negative word offset')
    return struct.unpack_from('<H', d, p)[0]

def back(d,p):
    return p-word(d,p)

def label(p):
    return f'L{p:04X}'

def decode(d,sid,a,p,names):
    start=p
    def byte():
        nonlocal p
        p+=1
        return d[p-1]
    def big():
        b=byte()
        return ((b&127)<<8 | byte()) if b>=128 else b
    def jump():
        b=byte()
        return p+b if b<128 else back(d,a+b-256)
    op=byte()
    arg=''
    targets=[]
    call=None
    if op<128:
        m,arg='SLDC',op
    elif op>=248:
        m,arg='SIND',op-248
    elif op>=232:
        m,arg='SLDO',op-231
    elif op>=216:
        m,arg='SLDL',op-215
    else:
        m=OPS[op-128]
        if m in ('FJP','UJP','EFJ','NFJ'):
            targets=[jump()]
            arg=label(targets[0])
        elif m=='XJP':
            p+=p%2
            lo,hi=struct.unpack_from('<hh',d,p)
            p+=4
            default_pc=p
            if byte()!=0xb9 or hi<lo:
                raise ValueError(f'bad case at {start:04X}')
            targets=[default_pc, jump()]
            arg=f'{lo}..{hi}, default {label(default_pc)}'
            for i in range(lo,hi+1):
                targets.append(back(d,p))
                p+=2
                arg+=f'\n                         {i:6} -> {label(targets[-1])}'
        elif m in ('LSA','LPA'):
            n=byte()
            arg=repr(d[p:p+n].decode('latin1'))
            p+=n
        elif m=='LDCI':
            arg=struct.unpack_from('<h',d,p)[0]
            p+=2
        elif m=='LDC':
            n=byte()
            p+=p%2
            arg=', '.join(f'${word(d,p+2*i):04X}' for i in range(n))
            p+=2*n
        elif m in ('CXP','CLP','CGP','CIP','CBP'):
            seg=byte() if m=='CXP' else (1 if m=='CBP' else sid)
            call=(seg,byte())
            arg=names.get(call,f'SEG{seg}_P{call[1]:02}')
        elif m in ('INC','IND','IXA','LAO','MOV','LDO','SRO','LLA','LDL','STL','BPT'):
            arg=big()
        elif m in ('LDE','LAE','STE','LDA','LOD','STR'):
            arg=f'{byte()}, {big()}'
        elif m=='IXP':
            arg=f'{byte()}, {byte()}'
        elif m in ('EQU','GEQ','GRT','LEQ','LES','NEQ'):
            arg=byte()
            if arg in (10,12):
                arg=f'{arg}, {big()}'
        elif m in ('ADJ','CSP','SAS','RNP','RBP','LDM','STM'):
            arg=byte()
    return p,m,arg,targets,call

def read(code):
    procs={}
    names={}
    for i in range(16):
        blk,size=struct.unpack_from('<HH',code,i*4)
        if not size:
            continue
        name=code[64+i*8:72+i*8].decode('ascii').strip()
        d=code[blk*512:blk*512+size]
        sid,n=d[-2:]
        for j in range(1,n+1):
            pos=size-2-j*2
            a=back(d,pos)
            if not 0<a<pos or d[a] not in (0,j):
                raise ValueError('invalid procedure dictionary')
            names[sid,j]=f'{name}_P{j:02}'
            procs[sid,j]=(d,a,blk*512)
    return procs,names

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('code',type=Path)
    parser.add_argument('-s','--segment',type=int)
    parser.add_argument('-p','--procedure',type=int)
    args=parser.parse_args()
    procs,names=read(args.code.read_bytes())
    counts=Counter()
    callers=defaultdict(set)
    listings={}
    for key,(d,a,base) in procs.items():
        sid,j=key
        lines=[]
        listings[key]=lines
        if not d[a]:
            lines.append(f'    ; native routine, attribute at ${a:04X}, no P-code')
            continue
        p=back(d,a-2)
        exitpc=back(d,a-4)
        lines.append(f'    ; segment {sid}, file ${base+p:05X}, exit ${exitpc:04X}, locals {word(d,a-8)} bytes, parameters {word(d,a-6)} bytes')
        rows={}
        labels=set()
        while p<=exitpc+1:
            q,m,arg,targets,call=decode(d,sid,a,p,names)
            if call:
                callers[call].add(names[key])
            counts[m]+=1
            labels.update(targets)
            raw=d[p:q].hex(' ').upper()
            if len(raw)>17:
                raw=raw[:14]+'...'
            if m=='XJP':
                default, dest=targets[:2]
                raw=d[p:default].hex(' ').upper()
                arg, cases=arg.split('\n',1)
                branch=d[default:default+2].hex(' ').upper()
            rows[p]=f'  {p:04X}  {raw:17}  {m:5} {arg}'.rstrip()
            if m=='XJP':
                rows[default]=f'  {default:04X}  {branch:17}  UJP   {label(dest)}\n{cases}'
                counts['UJP']+=1
            if p>=exitpc:
                break
            p=q
        if p!=exitpc or m not in ('RNP','RBP','XIT') or labels-rows.keys() or q>a-8:
            raise ValueError(f'failed exit or branch check in {names[key]}')
        for pc,line in rows.items():
            if pc in labels:
                lines.append(label(pc)+':')
            lines.append(line)
    print('; Apple Pascal / segment-relative hex addresses / decimal operands / local labels')
    for key,lines in listings.items():
        if args.segment not in (None,key[0]) or args.procedure not in (None,key[1]):
            continue
        print('\n'+names[key]+':')
        if callers[key]:
            print('    ; called by '+', '.join(sorted(callers[key])))
        print(*lines,sep='\n')
    external=callers.keys()-names.keys()
    if any(seg for seg,proc in external):
        raise ValueError(f'unresolved game call: {external}')
    if not any(args.segment in (None,s) and args.procedure in (None,j) for s,j in names):
        parser.error('no matching procedure')
    print('\n; Whole file instruction counts (includes CASE default jumps)')
    for m,n in counts.most_common():
        print(f'; {m:5} {n:6}')
    print(f'; {sum(counts.values())} instructions, {len(counts)} mnemonics')
    print('; External segment 0 procedures:',sorted(j for s,j in external))

if __name__=='__main__':
    main()
