#!/usr/bin/env python3
"""Experimental Wizardry Apple Pascal executor. No disk writes."""
import argparse
from collections import Counter
from pathlib import Path
import sys
import wizdis as dis
import wizdisk

def keys_for(text):
    return text.replace('~','\r').replace('^','\x1b')

class Stop(Exception):
    pass

def signed(x):
    return (x+32768)%65536-32768

def frame(key,base,parent,pc,depth):
    return dict(key=key,base=base,parent=parent,pc=pc,depth=depth)

class Machine:
    def __init__(self,path,keys='',trace=None):
        _,files=wizdisk.read_disk(path)
        raw=path.read_bytes()
        self.disk=b''.join(raw[t+s*256:t+s*256+256] for t in range(0,len(raw),4096)
                           for s in wizdisk.ORDER)
        self.procs,self.names=dis.read(files['WIZARDRY.CODE'])
        self.ram=bytearray(65536)
        self.stack=[0,0]
        self.frames=[]
        self.system=frame(None,256,None,0,0)
        self.top=0xf000
        self.keys=keys or ""
        self.interactive=keys is None
        self.seed=0x12345678
        self.trace=trace
        self.count=Counter()
        self.reads=[]
        self.literals={}
        self.pool=0x4000
        self.screen=[[' ']*40 for _ in range(24)]
        self.x=self.y=0
        self.where='startup'
        self.call((1,1),self.system)
        self.glob=self.frames[0]['base']
        self.ram[1145]=10  # Apple text page $0479, expected window coordinate

    def get(self,p):
        return dis.word(self.ram,p)

    def put(self,p,x):
        if not 0<=p<65535: raise Stop('invalid word address')
        self.ram[p]=x&255
        self.ram[p+1]=(x>>8)&255

    def copy(self,p,b):
        if p<0 or p+len(b)>65536: raise Stop('invalid memory write')
        self.ram[p:p+len(b)]=b

    def string(self,p):
        return bytes(self.ram[p+1:p+1+self.ram[p]])

    def assign(self,p,b):
        self.copy(p,bytes([len(b)])+b)

    def take(self,n):
        if not n: return []
        if len(self.stack)<n: raise Stop('stack underflow')
        values=self.stack[-n:]
        del self.stack[-n:]
        return values

    def push(self,v):
        self.stack.append(v&65535)

    def call(self,key,parent):
        d,a,_=self.procs[key]
        if not d[a]:
            return self.native(key)
        params=dis.word(d,a-6)
        size=params+dis.word(d,a-8)
        base=self.top-size
        if base<self.pool: raise Stop('frame space exhausted')
        args=self.take(params//2)
        self.copy(base,bytes(size))
        for i,x in enumerate(reversed(args)): self.put(base+2*i,x)
        f=frame(key,base,parent,dis.back(d,a-2),len(self.stack))
        f['saved']=self.top
        f['exit']=dis.back(d,a-4)
        self.frames.append(f)
        self.top=base-12

    def castle(self):
        # Independent test entry. Supply the scenario globals normally set by SPECIALS.
        b=self.disk.index(b'\x0dSCENARIO.DATA',1024,3072)
        block=dis.word(self.disk,b-6)
        self.copy(self.glob+697*2,self.disk[block*512:block*512+504])
        for i,x in [(5,block),(7,2000),(10,2)]:
            self.put(self.glob+2*(i-1),x)
        self.frames[0]['pc']=0x076a
        print('[Castle test entry, synthetic startup state]',file=sys.stderr)

    def write(self,s):
        for c in s:
            if self.y>=24 and c!='\f':
                self.screen.pop(0)
                self.screen.append([' ']*40)
                self.y=23
            if c=='\f':
                self.screen=[[' ']*40 for _ in range(24)]
                self.x=self.y=0
            elif c=='\x0b':
                self.screen[self.y][self.x:]=[' ']*(40-self.x)
                for i in range(self.y+1,24): self.screen[i]=[' ']*40
            elif c=='\x1d':
                self.screen[self.y][self.x:]=[' ']*(40-self.x)
            elif c=='\b': self.x=max(0,self.x-1)
            elif c in '\r\n':
                self.x=0
                self.y+=1
            else:
                if self.x>=40:
                    self.x=0
                    self.y+=1
                if self.y>=24:
                    self.screen.pop(0)
                    self.screen.append([' ']*40)
                    self.y=23
                self.screen[self.y][self.x]=c if c.isprintable() else '?'
                self.x+=1

    def display(self):
        return '\n'.join(''.join(row).rstrip() for row in self.screen).rstrip()

    def key(self):
        if self.interactive and not self.keys:
            print(self.display())
            try: self.keys=keys_for(input('key> ').upper()) or '\r'
            except EOFError: raise Stop('end of input')
        if not self.keys: raise Stop('waiting for input')
        c,self.keys=self.keys[0],self.keys[1:]
        return ord(c)&127

    def native(self,key):
        if key==(1,28):
            # Eight shift/feedback rounds from the native routine at $0CC0.
            self.take(2)
            for _ in range(8):
                x=(self.seed<<1)&0xffffffff
                self.seed=x|(((x>>31)^(x>>7))&1)
            self.push(((self.seed&255)>>1)*256+((self.seed>>16)&255))
            return
        if key==(1,31):
            x,y=self.take(2)
            if x in (40,50,80): return
            if x<40:
                self.ram[1145]=x
                self.ram[1401]=y
                return
            raise Stop(f'native P31 selector {x} (Apple II hardware)')
        if key==(1,30):
            self.take(4)  # window, text-only approximation
            return
        raise Stop(f'native {self.names[key]}')

    def runtime(self,n):
        if n in (13,17,19):
            _,v,width=self.take(3)
            s={13:lambda:str(signed(v)),17:lambda:chr(v&127),
               19:lambda:self.string(v).decode('latin1')}[n]()
            self.write(s.rjust(min(width,80)))
        elif n==29:
            x,y=self.take(2)
            if x<40 and y<24: self.x,self.y=x,y
        elif n==11:
            self.take(3)
            self.push(0)
        elif n==21:
            self.take(1)
            while self.key()!=13: pass
        elif n==22:
            self.take(1)
            self.write('\n')
        elif n==16:
            _,p=self.take(2)
            self.put(p,self.key())
        elif n==25:
            src,dst,i,size=self.take(4)
            self.assign(dst,self.string(src)[i-1:i-1+size])
        elif n==23:
            dest,src,limit=self.take(3)
            self.assign(dest,(self.string(dest)+self.string(src))[:limit])
        else: raise Stop(f'segment 0 procedure {n}')

    def csp(self,n):
        if n==33: self.heap=self.get(self.stack.pop())
        elif n==34: self.push(0)
        elif n==2:
            src,i,dst,j,size=self.take(5)
            self.copy(dst+j,self.ram[src+i:src+i+size])
        elif n==10:
            p,i,size,c=self.take(4)
            self.copy(p+i,bytes([c&255])*size)
        elif n==4:
            key=tuple(self.take(2))
            while self.frames and self.frames[-1]['key']!=key:
                self.top=self.frames.pop()['saved']
            if not self.frames: raise Stop(f'inactive EXIT target {key}')
            f=self.frames[-1]
            del self.stack[f['depth']:]
            f['pc']=f['exit']
        elif n==5:
            unit,p,i,size,block,mode=self.take(6)
            if unit==2 and size==1: data=bytes([self.key()])
            elif unit==4:
                self.reads.append((block,size))
                data=self.disk[block*512:block*512+size]
                if len(data)!=size: raise Stop('read beyond disk')
            else: raise Stop(f'UNITREAD {unit} size {size}')
            self.copy(p+i,data)
        elif n==6:
            unit,p,i,size,block,mode=self.take(6)
            start=512*block
            if unit!=4 or start+size>len(self.disk) or p+i+size>65536:
                raise Stop("invalid UNITWRITE")
            # Private in-memory image only. Never write to the source file.
            self.disk=self.disk[:start]+self.ram[p+i:p+i+size]+self.disk[start+size:]
        elif n==38: self.take(1)
        else: raise Stop(f'CSP {n}')

    def step(self):
        f=self.frames[-1]
        sid,j=f['key']
        d,a,_=self.procs[sid,j]
        pc=f['pc']
        q,m,v,t,k=dis.decode(d,sid,a,pc,self.names)
        self.where=f"{self.names[sid,j]} ${pc:04X} {m} {v}".splitlines()[0]
        if self.trace: print(self.where,self.stack[-8:],file=self.trace)
        self.count[m]+=1
        f['pc']=q
        pop=self.stack.pop
        push=self.push
        if m=='NOP': return
        if m in ('SLDC','LDCI'): push(v)
        elif m=='LSA':
            b=d[pc+1:q]
            if b not in self.literals:
                if self.pool+len(b)>self.top: raise Stop('literal pool full')
                self.copy(self.pool,b)
                self.literals[b]=self.pool
                self.pool+=(len(b)+1)&~1
            push(self.literals[b])
        elif m in ('LDL','SLDL','SLDO','LDO','SRO','STL','LLA','LAO','LOD','STR','LDA'):
            base=f['base']
            if m in ('SLDO','LDO','SRO','LAO'): base=self.glob
            if m in ('LOD','STR','LDA'):
                levels,v=map(int,v.split(','))
                scope=f
                for _ in range(levels): scope=scope['parent']
                base=scope['base']
            p=base+2*(v-1)
            if m in ('SRO','STL','STR'): self.put(p,pop())
            elif m in ('LLA','LAO','LDA'): push(p)
            else: push(self.get(p))
        elif m in ('IND','SIND'): push(self.get(pop()+2*v))
        elif m=='INC': push(pop()+2*v)
        elif m=='IXA':
            p,i=self.take(2)
            push(p+2*v*signed(i))
        elif m=='IXP':
            per,bits=map(int,v.split(','))
            p,i=self.take(2)
            push(p+2*(i//per))
            push(bits)
            push(bits*(i%per))
        elif m in ('LDP','STP'):
            if m=='STP': x=pop()
            p,bits,shift=self.take(3)
            mask=(1<<bits)-1
            if m=='LDP': push((self.get(p)>>shift)&mask)
            else: self.put(p,(self.get(p)&~(mask<<shift))|((x&mask)<<shift))
        elif m=='STO': self.put(*self.take(2))
        elif m=='LDB':
            p,i=self.take(2)
            push(self.ram[p+signed(i)])
        elif m=='STB':
            p,i,x=self.take(3)
            self.ram[p+signed(i)]=x&255
        elif m=='MOV':
            dst,src=self.take(2)
            self.copy(dst,self.ram[src:src+2*v])
        elif m=='SAS':
            dst,src=self.take(2)
            self.assign(dst,(bytes([src]) if src<256 else self.string(src))[:v])
        elif m in ('NGI','LNOT','ABI'):
            x=signed(pop())
            push({'NGI':-x,'LNOT':~x,'ABI':abs(x)}[m])
        elif m in ('EQU','NEQ'):
            x,y=self.take(2)
            if v!=4: raise Stop('unsupported comparison type')
            push((self.string(x)==self.string(y))==(m=='EQU'))
        elif m in ('ADI','SBI','MPI','LAND','LOR','DVI','MODI','EQUI','NEQI','GRTI','GEQI','LESI','LEQI'):
            x,y=map(signed,self.take(2))
            if m in ('DVI','MODI'):
                div=int(x/y)
                push(div if m=='DVI' else x-div*y)
            else:
                push(dict(ADI=x+y,SBI=x-y,MPI=x*y,LAND=x&y,LOR=x|y,
                    EQUI=x==y,NEQI=x!=y,GRTI=x>y,GEQI=x>=y,LESI=x<y,LEQI=x<=y)[m])
        elif m=='FJP':
            if not pop()&1: f['pc']=t[0]
        elif m=='UJP': f['pc']=t[0]
        elif m=='XJP':
            lo=int(v.split('..')[0])
            i=signed(pop())-lo
            f['pc']=t[i+2] if 0<=i<len(t)-2 else t[0]
        elif m=='CSP': self.csp(v)
        elif k:
            if k[0]==0: self.runtime(k[1])
            else:
                parent=f if m in ('CLP', 'CXP') else self.frames[0]
                if m=='CIP':
                    data,attr,_=self.procs[k]
                    parent=f
                    for _ in range(d[a+1]-data[attr+1]+1): parent=parent['parent']
                self.call(k,parent)
        elif m in ('RNP','RBP'):
            if len(self.stack)!=f['depth']: raise Stop('unbalanced return')
            for i in reversed(range(v)): push(self.get(f['base']+2*i))
            self.frames.pop()
            self.top=f['saved']
        else: raise Stop(m)

    def run(self,limit):
        for _ in range(limit):
            if not self.frames: return 'returned'
            try: self.step()
            except Stop as e: return str(e)
        return 'step limit'

def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('scenario',type=Path)
    ap.add_argument('--castle',action='store_true')
    ap.add_argument('--keys',help='scripted keys, ~ for RETURN, ^ for ESC')
    ap.add_argument('--trace',action='store_true')
    ap.add_argument('--limit',type=int,default=200000)
    args=ap.parse_args()
    vm=Machine(args.scenario,None if args.keys is None else keys_for(args.keys),
               sys.stderr if args.trace else None)
    if args.castle: vm.castle()
    reason=vm.run(args.limit)
    print(vm.display())
    print(reason,vm.where,sum(vm.count.values()),'steps',file=sys.stderr)

if __name__=='__main__': main()
