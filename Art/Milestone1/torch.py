#!/usr/bin/env python3
"""The reflector of the shoulder lamp as a light profile (IES LM-63), the format lamp makers use: python3 Art/Milestone1/torch.py [OUT]
A small hard core, a halo round it, and a weak wide rest that ends with an edge at 35 degrees; rings from the turned reflector, and a seat of the bulb
that is not quite in the middle, because nothing hand-made is. forge.py calls this and imports the result as /Game/World/Forge/IES_Torch.
The browser preview has the same curve in glsl.js, cone()."""
import math,pathlib,sys

def candela(a,turn=0.):                                     # a in degrees off the axis, turn round it
    a=math.hypot(a+.35*math.cos(math.radians(turn)),.0) if a<9 else a
    q=a*a;s=min(1,max(0,(a-31.8)/(35.5-31.8)));edge=1-s*s*(3-2*s)
    v=.78*math.exp(-q/30)+.172*math.exp(-q/170)+.036*edge+.012*math.exp(-((a-15.5)/1.5)**2)
    return v*(1+.05*math.cos(math.radians(turn*3+20))*min(1,a/12))

def write(out):
    up=[i*.5 for i in range(0,81)]+[45.,60.,90.];round_=[i*22.5 for i in range(17)]
    lines=['IESNA:LM-63-1995','[TEST] DUSTWAKE','[MANUFAC] DUSTWAKE','[LUMINAIRE] shoulder lamp','TILT=NONE',
        '1 1000 1 %d %d 1 2 0.03 0.03 0'%(len(up),len(round_)),'1 1 5']
    def block(v):
        for i in range(0,len(v),10):lines.append(' '.join(v[i:i+10]))
    block(['%g'%a for a in up]);block(['%g'%a for a in round_])
    for t in round_:block(['%.2f'%(1000*candela(a,t)) for a in up])
    pathlib.Path(out).write_text('\n'.join(lines)+'\n','ascii',newline='\r\n');return out

if __name__=='__main__':
    root=pathlib.Path(__file__).resolve().parents[2];print(write(sys.argv[1] if len(sys.argv)>1 else root/'Saved/Forge/Torch.ies'))
