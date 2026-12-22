"""Retain finger weights and original uniform UVs. Shaped carrier with
pleated canvas, floating yoke buckles and padded drop pouches."""
from pathlib import Path
here=Path(__file__).resolve().parent
scope={'__file__':str(here.parent/'Handling/tailoring.py')}
exec(Path(scope['__file__']).read_text('utf-8-sig').split("d.save('RiggerFit')")[0],scope)
globals().update({k:v for k,v in scope.items() if not k.startswith('__')})
# Sew continuous reflective tape rather than letting whole faces choose
# between tape and cloth at the cuffs. Reuse every edge crossing and its
# interpolated skin weights. This also places the three diagonal intake
# bars directly into the upper arm patch on both sleeves.
def tape():
 import struct
 attributes=[struct.unpack('<11f8B',item) for item in d.verts]
 def coord(i,f):
  x,y,z=attributes[i][:3]
  if f==0:return z-.43*(abs(x)-44)-.45*(y-12)
  if f==1:return z-.40*(abs(x)-33)
  return y-.48*(z-131)
 def interp(i,j,t):
  a,b=attributes[i],attributes[j]
  attrs=[(1-t)*u+t*v for u,v in zip(a[:11],b[:11])]
  weights={}
  for vs,factor in [(a,1-t),(b,t)]:
   for joint,w in zip(vs[11:15],vs[15:19]):
    if w:weights[d.joints[joint]]=weights.get(d.joints[joint],0)+w*factor
  h=d.point(attrs[:3],attrs[3:6],attrs[6:9],attrs[9:11],weights)
  attributes.append(struct.unpack('<11f8B',d.verts[h]))
  return h
 cuts={}
 def bisect(poly,f,value):
  lo=[];hi=[]
  for i,j in zip(poly,poly[1:]+poly[:1]):
   a=coord(i,f)-value;b=coord(j,f)-value
   if a<=0:lo.append(i)
   if a>=0:hi.append(i)
   if a*b<0:
    k=min(i,j),max(i,j),f,value
    if k not in cuts:cuts[k]=interp(i,j,a/(a-b))
    lo.append(cuts[k]);hi.append(cuts[k])
  return lo,hi
 def strip(poly,f,bounds):
  pending=poly
  for level in bounds:
   if len(pending)<3:return
   part,pending=bisect(pending,f,level)
   if len(part)>=3:yield part
  if len(pending)>=3:yield pending
 def centre(poly,k):return sum(coord(i,k)for i in poly)/len(poly)
 def emit(poly,m):
  for j in range(1,len(poly)-1):d.tri([poly[0],poly[j],poly[j+1]],m)
 prev=d.tris;d.tris=[]
 for item in prev:
  i,j,k,m=struct.unpack('<4i',item)
  P=[i,j,k]
  x,y,z=[sum(attributes[h][l]for h in P)/3 for l in [0,1,2]]
  if m==3 and 24<abs(x)<40 and 123<z<142:
   # Dark edging, a burnt orange field and a woven patrol service mark.
   for part in strip(P,1,[127.5,129.2,134.,135.3]):
    h=centre(part,1)
    if 129.2<=h<134:
     for sub in strip(part,2,[-3.37,-2.24,-1.18,-.05,1.01,2.14]):
      q=centre(sub,2)
      emit(sub,2 if -3.37<q<-2.24 or -1.18<q<-.05 or 1.01<q<2.14 else 11)
    else:emit(part,11 if 127.5<h<135.3 else 1)
  elif m in (0,1,2) and abs(x)>32 and 101<z<123 and y>-6:
   for part in strip(P,0,[109.85,110.43,112.4,113.14,114.08,114.67]):
    h=centre(part,0)
    emit(part,2 if 110.43<h<112.4 else 3 if 113.14<h<114.08 else 1 if 109.85<h<114.67 else 0 if m==2 else m)
  elif m==2 and z>125:emit(P,0)
  else:d.tris.append(item)
tape()
def wrap(x,y,z,rx,ry,h,m,e=.4,lean=0,k=.03,leg=0,sub=24):
 def pt(th,t):
  st=sin(th);c=cos(th)
  q=np.interp(t,[0,.025,.081,.25,.8,.924,.966,1],[.06,.82,.953,1,1,.95,.8,.06])
  r=q*(1+k*(sin(7*th+2*t)+.54*cos(13*t-5*th)+.27*sin(19*th)))*1.
  return (x+rx*r*np.sign(c)*abs(c)**e,y+lean*(t-.5)+ry*r*np.sign(st)*abs(st)**e,z+(t-.5)*h+.75*k*sin(4*th+t*4)*h)
 def weights(x,y,z,t):
  if leg:
   tag='_l' if leg==1 else '_r'
   w=blend(bone('calf'+tag),bone('thigh'+tag),smooth(42,59,z))
   return blend(w,bone('pelvis'),smooth(83,101,z))
  return spine(z)
 ring([0,.025,.081,.16,.26,.49,.74,.84,.924,.966,1.],pt,weights,lambda th,t:m if type(m)==int else m(th,t),sub,1.65)
# Belt and two-part reinforced kidney support.
wrap(0,1.4,98,23.76,16.21,9,lambda th,t:7 if .12<t<.89 else 9,.9,k=.012,sub=48)
wrap(0,1.3,98,24.13,16.68,4.2,6,.9,k=.009,sub=48)
wrap(0,17.39,98,5.56,1.94,6.8,8,k=0)
wrap(0,19.09,98,4.34,.51,4.76,9,k=0)
wrap(0,19.44,98,1.52,.4,2.78,3,k=0)
for s in [-1,1]:
 # Tool packs and weather flaps on belt.
 for x,y,z in [(s*20,-8,94),(s*14.3,13,96)]:
  sign=1 if y>0 else -1
  wrap(x,y,z,5.65,4.32,14.6,5,k=.044)
  wrap(x,y,z+3.97,5.89,4.76,6.86,7,k=.026)
  wrap(x,y+sign*4.58,z+.28,1.44,.51,10.36,9)
  wrap(x,y+sign*5.06,z-1,1.79,.51,2.21,8,k=0)
 # Sternum straps follow the existing tapered suspender.
 wrap(12.6*s,17.2,127,3.81,1.42,6.16,8,k=0)
 wrap(12.6*s,18.42,127,3.15,1.15,4.88,1,k=0)
 wrap(12.6*s,19.38,127,2.5,.47,2.84,7,k=0)
 wrap(11.92*s,16.91,136,3.4,1.33,4,2,lean=-1.1)
 wrap(11.92*s,17.05,136,3.5,1.44,1.51,3,lean=-.37)
 wrap(5.75*s,17.38,121.43,7.44,1.08,3.89,6)
 # Leg straps and knees. Keep these on the same weights as the pants.
 for z in (61,74):
  wrap(10.46*s,1.3,z,9.62,11.5,3.96,1,.93,k=.017,leg=s)
 wrap(19.16*s,1.67,68,4.4,7.44,16.5,5,leg=s)
 wrap(19.55*s,1.75,72.72,4.84,7.71,6.4,6,leg=s)
 for y in (-1.57,5.12):
  wrap(23.72*s,y,68.5,.97,1.45,9.56,7,leg=s)
  wrap(24.36*s,y,67,.59,1.61,2.17,8,k=.002,leg=s)
 wrap(10.52*s,9.73,50,7.17,3.48,17.1,9,.72,leg=s)
 wrap(10.52*s,12.21,50,6.5,2.12,14.3,5,.72,leg=s)
 for z in (47.32,50,52.68):wrap(10.52*s,14.01,z,4.54,.74,1.33,1,.55,k=.006,leg=s)
wrap(0,18.84,121.4,3,1.23,4.46,8,k=0)
wrap(0,19.98,121.4,2.17,.52,3.21,9,k=0)
d.save('Tender')
