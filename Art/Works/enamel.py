"""Build a PBR trim sheet with screen-printed original instrument markings.
The plate source remains untouched. The 4x4 page layout is used by fittings.py."""
from pathlib import Path
from PIL import Image,ImageDraw,ImageFont
import numpy as np,struct
a=Path(__file__).resolve().parent
def stock(name):
 return np.asarray(Image.open(a.parent/'Handling'/('metal_plate_02_'+name+'.jpg')).convert('RGB').resize((2048,2048),Image.Resampling.LANCZOS),dtype=float)
raw=stock('Diffuse');nm=stock('nor_dx');arm=stock('arm')
base=raw.mean(2)
ink=['253337','999284','131A1C','915A36','256364','D08836','C5B994','862E24','172D2B','231F1B','17232B','541D1F','203538','2C2520','173332','92422A']
def col(s):return np.array(list(bytes.fromhex(s)))
g=np.random.default_rng(671)
paint=np.zeros_like(raw);spec=np.zeros_like(raw)
fl='C:/Windows/Fonts/'
def font(s):
 for name in ['bahnschrift.ttf','arialbd.ttf','segoeuib.ttf','arial.ttf']:
  if Path(fl+name).exists():return ImageFont.truetype(fl+name,s)
 raise FileNotFoundError
def label(i):
 img=Image.new('L',(512,512));dr=ImageDraw.Draw(img)
 def printat(text,px,py,size):dr.text((px,py),text,font=font(size),fill=248,anchor='mm')
 def line(points,width=5):dr.line(points,fill=235,width=width)
 if i<12:
  j=i-8
  names=['CINDER','KNELL','VESPERS','TIMMY II']
  mark=['C7','K9','V8','A2'][j]
  for y in [38,456]:line([(21,y),(492,y)],12)
  printat(names[j],253,198,89 if j!=2 else 77)
  printat('YARD  /  '+mark+'     07',257,362,51)
  for k in range(11):line([(40+k*43,60),(40+k*43,94 if k%5==0 else 75)],7)
 else:
  j=i-12
  if j==3:
   line([(40,312),(178,81),(237,81),(108,312),(40,312)],18)
   line([(201,312),(292,161),(431,312),(201,312)],21)
   printat('RELAY   07',255,400,67)
  else:
   printat(['C7','K9','V8'][j],252,242,215)
   line([(48,376),(449,376)],13)
   for z in range(12):line([(56+z*35,425),(71+z*35,395)],11)
   for z in range(3):line([(80+z*128,71),(144+z*128,71)],20)
 return np.asarray(img,dtype=float)/255
for i in range(16):
 sl=np.s_[i//4*512:(i//4+1)*512,i%4*512:(i%4+1)*512]
 tex=base[sl]
 y,x=np.indices(tex.shape)
 tone=(tex-tex.mean())/max(1,tex.std())
 # Microchips collect in the deep troughs of the photographed surface.
 speck=g.normal(size=tex.shape)
 flake=np.clip((-tone+.23*speck-1.98)*.76,0,.85)
 scratch=Image.new('L',(512,512));d=ImageDraw.Draw(scratch)
 for _ in range(170):
  u,v=g.integers(512,size=2);d.line((u,v,u+int(g.normal()*12),v+int(g.normal()*4)),fill=int(g.integers(30,193)))
 flake=np.maximum(flake,np.asarray(scratch)/255)
 if i==2:flake*=.08
 exposed=(flake*.92+.013)[...,None]
 out=col(ink[i])*(np.clip(1+.117*tone+.025*speck,.47,1.52))[...,None]*(1-exposed)+col('BEB6A1')*exposed
 if i>=8:
  mask=label(i)*np.clip(.98-1.5*flake,.0,1)
  out=out*(1-mask[...,None])+col('F0E4BA')*mask[...,None]
 paint[sl]=out
 nm[sl][:,:,:2]=128+(nm[sl][:,:,:2]-128)*(.40 if i==2 else .72)
 spec[sl][...,0]=(25 if i==2 else 205 if i in (0,1,3) else 80)+80*flake
 spec[sl][...,1]=(189 if i==2 else 113 if i in (0,1,3) else 147)+22*tone+3*speck
 spec[sl][...,2]=arm[sl][...,0]
with (a.parents[1]/'Content/Wardrobe/Enamel.dws').open('wb') as out:
 out.write(b'ENM1')
 for name,z in [('EnamelColor',paint),('EnamelNormal',nm),('EnamelMRA',spec)]:
  m=Image.fromarray(np.uint8(np.clip(z,0,255)))
  m.save(a/(name+'.png'))
  for size in [2048,1024,512,256,128,64,32,16,8,4,2,1]:
   out.write(m.resize((size,size),Image.Resampling.LANCZOS).convert('RGBA').tobytes('raw','BGRA'))

