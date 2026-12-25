"""Where people walk, fall and leave, on the bare building: python3 Bench/flow/heat.py OUT.png Saved/Flow/raid_*.txt [--lanes Saved/Flow/shape.txt]"""
import math,pathlib,sys
sys.path.insert(0,str(pathlib.Path(__file__).parent))
import numpy as np
from tape import Tape,ROOMS,OLD,WAYS,room,root
import film
from film import at,font,B,M,T,W,OX,OY,PX,SY
from PIL import Image,ImageDraw,ImageFilter
def blur(a,r):
    im=Image.fromarray(np.clip(a*255/max(1e-6,a.max()),0,255).astype('u1')).filter(ImageFilter.GaussianBlur(r));return np.asarray(im).astype(float)/255
def ramp(k,stops):
    k=np.clip(k,0,1)[...,None];out=np.zeros(k.shape[:-1]+(3,))
    for (a,ca),(b,cb) in zip(stops,stops[1:]):m=(k[...,0]>=a)&(k[...,0]<=b);out[m]=(np.array(ca)+(np.array(cb)-np.array(ca))*((k[m]-a)/(b-a)))
    return out
def main():
    files=[f for f in sys.argv[2:] if f.endswith('.txt') and 'shape' not in f];lanes='--lanes' in sys.argv;T_=[Tape(f) for f in files]
    base=Image.new('RGB',(W,860),(76,80,81));g=Image.open(root/'Saved/Flow/ground.ppm').convert('RGB');base.paste(g,(OX,4));off=OY-4;H=860
    A=np.zeros((H,W));pt=lambda x,y,z=0:(at(x,y,z)[0],at(x,y,z)[1]-off)
    if lanes:
        for l in open(root/'Saved/Flow/shape.txt'):
            if l[0]=='L':_,x,y,z,n=l.split();u,v=pt(float(x),float(y),0);u,v=int(u),int(v);A[max(0,v-2):v+3,max(0,u-2):u+3]+=float(n)
    else:
        for t in T_:
            for s,m in t.p:
                for v in m.values():
                    if v[4]==8:continue
                    u,w=pt(v[0],v[1],0);u,w=int(u),int(w)
                    if 0<=w<H and 0<=u<W:A[max(0,w-2):w+3,max(0,u-2):u+3]+=1
    A=np.minimum(A,np.quantile(A[A>0],.985)) if (A>0).any() else A;A=blur(A**.6,5);k=A/max(1e-6,A.max())
    col=ramp(k,[(0,(40,90,120)),(.25,(60,160,170)),(.5,(236,190,80)),(.78,(236,110,50)),(1,(214,30,24))]);al=np.clip(k*2.2,0,.86)[...,None];im=np.asarray(base).astype(float);im=im*(1-al)+col*al*(.35+.65*im/215)
    out=Image.fromarray(np.clip(im,0,255).astype('u1'));d=ImageDraw.Draw(out,'RGBA')
    if not lanes:
        for t in T_:
            for s,a in t.of('dead'):
                x,y,z=map(float,a[2:5]);u,v=pt(x,y,0)
                for q in (-1,1):d.line((u-6,v-6*q,u+6,v+6*q),fill=(12,10,10,230),width=5)
                for q in (-1,1):d.line((u-6,v-6*q,u+6,v+6*q),fill=(255,255,255,235) if a[1][0]=='m' else (255,70,50,255),width=2)
    if T_:ways=T_[0].ways
    else:ways={int(q[1]):dict(name=WAYS[int(q[1])-1],at=tuple(map(float,q[2:5])),quiet=int(q[1])>4) for q in (l.split() for l in open(root/'Saved/Flow/shape.txt') if l[0]=='X')}
    for w,o in ways.items():
        x,y,z=o['at'];u,v=pt(x,y,0);q=o['quiet'];r=9 if q else 20;d.ellipse((u-r*1.18,v-r,u+r*1.18,v+r),outline=(150,235,190,255),width=3)
        n=sum(1 for t in T_ for s,a in t.of('out') if int(a[1])==w);txt=o['name'].upper()+('' if lanes else f'  {n}');f=font(B,17);l=d.textlength(txt,font=f);d.rectangle((u-l/2-5,v+r+2,u+l/2+5,v+r+23),fill=(20,22,23,215));d.text((u-l/2,v+r+2),txt,font=f,fill=(150,235,190))
    S=[('Bay',-10150,0),('Cell 7',-7070,-2860),('Ward 3',-2060,-3190),('Chapel',-3240,4650),('Dock',4340,-4140),('Coal yard',595,3940)]
    for n,x,y in S:
        u,v=pt(x,y,0);d.polygon(((u,v-11),(u+10,v+7),(u-10,v+7)),fill=(240,240,232,255),outline=(16,16,16,255));f=font(M,16);d.text((u+13,v-10),n,font=f,fill=(16,16,16),stroke_width=3,stroke_fill=(235,235,228))
    out.save(sys.argv[1]);print(sys.argv[1],out.size)
if __name__=='__main__':main()
