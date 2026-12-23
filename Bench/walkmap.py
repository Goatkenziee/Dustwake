#!/usr/bin/env python3
"""Bench: draws the walk map the hospital test leaves in Saved/Bench/walk.txt. Green is connected ground, red is cut off."""
import pathlib,re,sys
from PIL import Image,ImageDraw
root=pathlib.Path(__file__).resolve().parents[1]
marks=(root/'Source/Dustwake/CeciliaMarks.inl').read_text()
def table(n):
    a=marks.index(n+'[]');return [list(map(float,x.split(','))) for x in re.findall(r'\{(-?[\d.,\- ]+)\}',marks[a:marks.index('};',a)])]
S=.1;X0,Y0,X1,Y1=-10600,-4800,10600,5700
for name,lo,hi in (('ground',-100,300),('upper',300,1000)):
    im=Image.new('RGB',(int((X1-X0)*S),int((Y1-Y0)*S)),(14,16,20));d=ImageDraw.Draw(im)
    for l in open(root/'Saved/Bench/walk.txt'):
        x,y,z,m,f,r=map(int,l.split())
        if not lo<=z<hi:continue
        a,b=(x-X0)*S,(y-Y0)*S;c=(40+min(90,f),110+min(120,f*2),90) if m else (150,40,34);d.rectangle((a-2,b-2,a+2,b+2),fill=c)
    for n,c,s in (('Starts',(255,230,90),5),('Ways',(90,200,255),9),('Relays',(230,120,255),7),('Caches',(255,255,255),4),('Guards',(255,110,40),5)):
        for x,y,z,*_ in table(n):
            if lo<=z<hi:a,b=(x-X0)*S,(y-Y0)*S;d.ellipse((a-s,b-s,a+s,b+s),outline=c,width=2)
    im.save(root/f'Saved/Bench/walk_{name}.png')
