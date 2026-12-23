"""Generate 6800 FCB data and a mono preview. Run python3 korob_duet.py --clock 4000000
Use --reverse only for raw writes to reversed wiring with no reversal in the driver.
"""
import argparse, wave, struct, math
from itertools import repeat
from pathlib import Path
ap=argparse.ArgumentParser(description=__doc__)
ap.add_argument('--clock',type=int,default=4000000,help='SN76489AN input clock in Hz')
ap.add_argument('--reverse',action='store_true')
ap.add_argument('--vasm', type=Path, metavar='PATH',
                help='write FT sequencer data in native PSG order, without a WAV preview')
args=ap.parse_args()
if args.vasm and args.reverse:
    ap.error('--vasm expects native PSG order')
clk=args.clock
# Traditional Korobushka, Am, after John Chambers' Russian folk tune transcription
# https://abcnotation.com/tunePage?a=trillian.mit.edu%2F~jc%2Fmusic%2Fabc%2FRussia%2FKorobushka_B%2F0000
# Lowercase = octave 3, uppercase = octave 4, s = G#3. Each bar = 4 eighths.
low='e3s1 b2s1e1 a3b1 C2b1a1 b3C1 D2E1D1 C2a2 a4'
high='E2b1C1 D2C1b1 a2a1C1 E2D1C1 b2b1C1 D2E2 C2a2 a4'
reply='D3F1 A2G1F1 E3C1 E2D1C1 b3C1 D2E1D1 C2a2 a4'
notes=dict(zip('esabCDEFGA',[52,56,57,59,60,62,64,65,67,69]))
def bus(n):
    return int(f'{n:08b}'[::-1],2) if args.reverse else n
def hx(n): return f'${n:02X}'
def name(c): return 'G#3' if c=='s' else c.upper()+('3' if c.islower() else '4')
def packet(c):
    f=440*2**((notes[c]-69)/12)
    n=round(clk/(32*f))
    if not 1<=n<=1023: raise ValueError('Clock out of range for '+name(c))
    return bus(128|(n&15)),bus(n>>4)
out=['* Korobeiniki / A minor / SN76489AN two voices / 6800',
     f'* Clock {clk} Hz. Bytes are '+('bit reversed.' if args.reverse else 'in logical PSG order.'),
     '* Record = duration in 60 Hz ticks, latch byte, data byte.',
     '* Zero duration ends each phrase. Order KHIGH, KANS, KLOW, KANS, then BTAIL alone.',
     '* Write latch then data then KON through a timing-safe PSG routine.',
     '* Write KOFF for the last tick of each note. Mute on exit.',
     '* Tone 1 melody. 8 ticks per eighth = 225/2 BPM.',
     'KON     EQU     '+hx(bus(0x94)),'KOFF    EQU     '+hx(bus(0x9f))]
melody={}
for label,part in [('KLOW',low),('KHIGH',high),('KANS',reply)]:
    melody[label]=[]
    out.append(label+' '*(8-len(label))+'EQU     *')
    for i,bar in enumerate(part.split(),1):
        assert sum(map(int,bar[1::2]))==4
        for c,t in zip(bar[::2],bar[1::2]):
            ticks=8*int(t)
            a,b=packet(c)
            melody[label].append((ticks,a,b))
            out.append(f'        FCB     {ticks:2d},{hx(a)},{hx(b)}   ; {name(c)}  bar {i}')
    out.append('        FCB     0')
# One pair of bars per chord. On this clock A2 and B2 are below range.
# Am alternates E3 and C3 on the strong beats, with A3 on the offbeats.
patterns={'E7':'ebes ebes','Am':'eaca eaca','Dm':'dafa dafa','end':'eaca caea'}
notes.update(c=48,d=50,f=53)
def bass_packet(c):
    a,b=packet(c)
    return bus(bus(a)|0x20),b
out.extend(['* Tone 2. Start the corresponding bass table with each melody phrase.',
            '* KHIGH/KLOW -> BCALL, KANS -> BANS. Both last 256 ticks.',
            '* Play BTAIL for 64 ticks with tone 1 muted, then restart KHIGH and BCALL.',
            '* Read 2 bytes every 8 ticks, starting at tick 0. Zero latch ends.',
            '* Write latch, data, volume in that order. Use the same PSG delay.',
            '* Even notes 0,2,... BOOM for 6 ticks. Odd notes BPAH for 3 ticks.',
            '* Send BOFF for the remaining ticks. Mute both voices on exit.'])
for lab,v in [('BOOM',0xb6),('BPAH',0xb8),('BOFF',0xbf)]:
    out.append(f'{lab:<8}EQU     {hx(bus(v))}')
bass={}
for label,first in [('BCALL','E7'),('BANS','Dm')]:
    out.append(f'{label:<8}EQU     *')
    bass[label]=[]
    for chord in [first,'Am','E7','end']:
        for bar in patterns[chord].split():
            pairs=[bass_packet(c) for c in bar]
            bass[label].extend(pairs)
            data=','.join(hx(x) for pair in pairs for x in pair)
            out.append('        FCB     '+data+'   ; '+' '.join(map(name,bar)))
    out.append('        FCB     0')
bass_tail = bass['BANS'][-8:]
out.append('BTAIL   EQU     *')
for i in range(0, len(bass_tail), 4):
    data = ','.join(hx(x) for pair in bass_tail[i:i+4] for x in pair)
    out.append('        FCB     ' + data)
out.append('        FCB     0')

# Approximate mix of square waves, 2 dB per attenuation step.
sr=48000
def render(events,ch):
    phase=0.0
    for ticks,a,b,gate,atten in events:
        if a is None:
            yield from repeat(0, ticks*(sr//60))
            continue
        latch,data=bus(a),bus(b)
        assert latch&240==128+32*ch and 0<=data<64
        period=(latch&15)+16*data
        step=clk/(32*period*sr)
        level=6500*10**((4-atten)/10)
        for j in range(ticks*(sr//60)):
            phase=(phase+step)%1
            yield (level if phase<.5 else -level) if j<gate*(sr//60) else 0
lead,back=[],[]
for phrase in ('KHIGH','KANS','KLOW','KANS'):
    part=bass['BANS' if phrase=='KANS' else 'BCALL']
    assert sum(t for t,a,b in melody[phrase])==8*len(part)==256
    lead.extend((t,a,b,t-1,4) for t,a,b in melody[phrase])
    back.extend((8,a,b,3 if i%2 else 6,8 if i%2 else 6) for i,(a,b) in enumerate(part))

tail_events = back[-len(bass_tail):]
back.extend(tail_events)
lead.append((sum(event[0] for event in tail_events), None, None, 0, 0))
loop_ticks = sum(event[0] for event in lead)
assert loop_ticks == sum(event[0] for event in back)

def write_vasm(path, tracks):
    """Merge voice changes into packets with a delay to the next change."""
    changes = {}
    length = None
    for voice, track in enumerate(tracks):
        volume = 0x90 + 0x20 * voice
        tick = 0
        for duration, latch, data, gate, attenuation in track:
            if latch is None:
                changes.setdefault(tick, []).append(volume | 15)
            else:
                changes.setdefault(tick, []).extend((latch, data, volume | attenuation))
                if gate < duration:
                    changes.setdefault(tick + gate, []).append(volume | 15)
            tick += duration
        if length is None:
            length = tick
        elif tick != length:
            raise ValueError('Duet voices must have equal lengths')

    result = ['; Generated by korob_duet.py. Delay, byte count, native PSG writes.',
              'duet_loop:']
    ticks = sorted(changes)
    for tick, next_tick in zip(ticks, ticks[1:] + [length]):
        writes = changes[tick]
        delay = next_tick - tick
        if not 1 <= delay <= 255 or len(writes) > 255:
            raise ValueError('PSG packet does not fit the FT sequencer')
        result.append('        .byte ' + ','.join(
            str(value) for value in (delay, len(writes), *writes)))
    result.append('        .byte 0')
    path.write_text('\n'.join(result) + '\n', encoding='ascii')

if args.vasm:
    write_vasm(args.vasm, (lead, back))
    raise SystemExit(0)

Path('KDUET.ASM').write_text('\n'.join(out)+'\n',encoding='ascii')
pcm=bytearray()
y=0
for x,z in zip(render(lead,0),render(back,1)):
    y+=.33*(x+z-y)
    pcm.extend(struct.pack('<h',round(y)))
assert len(pcm)==2*loop_ticks*sr//60
with wave.open('Korobeiniki-duet.wav','wb') as w:
    w.setparams((1,2,sr,0,'NONE','NONE'))
    w.writeframes(pcm)
