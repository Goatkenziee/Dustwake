from pathlib import Path
import numpy as np,subprocess as sp,struct,wave,shutil
from functools import lru_cache
p=Path(__file__).resolve().parent
art=p.parent
src=art/'Production/Cuts'
hz=48000
def t(v):return round(hz*v)
def norm(a):return a/max(1.e-7,abs(a).max())
@lru_cache(None)
def raw(key):
 if key=='breath':f=p/'Breathing Tired.wav'
 elif isinstance(key,int):f=next((art/('Field/Masters' if key>=34 else 'Wren Session')).glob(f'{key:03} *.wav'if key>=34 else f'{key:02} *.wav'))
 else:f=src/(key+'.wav')
 with wave.open(str(f),'rb')as r:
  if r.getsampwidth()==2 and r.getframerate()==hz:
   return np.frombuffer(r.readframes(r.getnframes()),'<i2').reshape(-1,r.getnchannels()).mean(1)/32768.
 return np.frombuffer(sp.check_output(['ffmpeg','-loglevel','error','-i',str(f),'-ac','1','-ar','48000','-f','f32le','-']),'<f4')
def cut(key,start,duration,pitch=1,lo=50,hi=15500,trim=False):
 a=raw(key)[t(start):]
 if trim:a=a[max(0,np.argmax(abs(a)>abs(a).max()*.11)-50):]
 y=np.interp(np.arange(t(duration))*pitch,np.arange(len(a)),a,right=0)
 n=1<<int(np.ceil(np.log2(len(y)+256)))
 f=np.fft.rfftfreq(n,1/hz)+.01
 y=np.fft.irfft(np.fft.rfft(y,n)/np.sqrt((1+(lo/f)**4)*(1+(f/hi)**6)),n)[:len(y)]
 return norm(y)*np.minimum(1,np.arange(len(y))/24)*np.minimum(1,np.arange(len(y))[::-1]/min(3700,len(y)*.29))
bank=[]
def mix(*events):
 n=max(t(time)+len(a)for time,a,level in events)
 y=np.zeros((n,2))
 for i,(time,a,level) in enumerate(events):
  delay=0 if not i else 17
  for c in [0,1]:
   k=t(time)+delay*c
   if k<n:y[k:k+len(a),c]+=level*a[:n-k]
 y=.855*norm(np.tanh(y*1.06));assert np.isfinite(y).all() and abs(y).max()>.45
 bank.append(y)
for j,(start,d) in enumerate([(.026,.58),(.65,.545),(1.33,.53),(1.94,.47),(2.42,.663),(.11,.83)]):
 mix((0,cut('breath',start,d,.947+.015*(j%3),112,6500),.82))
for j in range(4):mix((0,cut('Canvas'+str(j%3),0,.261,.91+.042*j,230,9800,True),1),(.057,cut('Cargo'+str([0,1,3,0][j]),0,.144,1.06,740,8500,True),.21))
for j in range(4):mix((0,cut(169+j,0,.34,.69+.048*j,79,6470,True),1),(.076,cut(174-j,0,.315,.87,255,7800,True),.69))
for j in range(4):mix((0,cut(157+j,0,.268,.74+.046*j,39,340,True),.97),(.007,cut(163+j,0,.237,.94,116,11500,True),.75),(.04,cut('Cargo1',0,.22,.73,420,8300,True),.197))
for j in range(4):mix((0,cut(28+j,0,.112,.85+.064*j,491,15500,True),1),(.031,cut('Seat'+str(j%3),0,.132,1.44,280,7200,True),.41))
field=['field_G_31_310','field_N_30_1697','field_M_26_1138','field_C_28_611']
for j,key in enumerate(field):mix((0,cut(key,0,.158,[.85,.81,.92,.80][j],44,248),.93),(.0019,cut(field[(j+2)%4],0,.089,.97,103,717),.44))
for j,key in enumerate(field):mix((0,cut(key,.036,.77,.82,67,7700),.82),(.078,cut(field[(j+3)%4],.069,.49,.93,127,5800),.36))
for j,key in enumerate(['Plate_light','Metal_medium','Tin_medium','Metal_heavy']):mix((0,cut('fximpact'+key,0,.26,1.24-.077*j,1320,12600,True),.94),(.065,cut(28+j,0,.13,1.03,2190,10500,True),.32))
for j,key in enumerate(field):mix((0,cut(key,0,.128,.94+.025*j,105,17600),1),(.001,cut(field[(j+1)%4],0,.075,.88,82,2130),.43))
for j in range(4):mix((0,cut('Seat'+str(j%3),0,.235,.92+.047*j,100,12200,True),.87),(.019,cut(28+(j+2)%4,0,.12,1.11,258,12200,True),.51),(.071,cut('fximpactMetal_light',0,.124,.91,145,5500,True),.24))
assert len(bank)==42
out=art.parent/'Content/FieldTakes/Feel.dwpcm'
with out.open('wb') as f:
 f.write(struct.pack('<4sI',b'FEEL',len(bank)))
 for a in bank:f.write(struct.pack('<I',len(a)));f.write((a*32767).round().astype('<i2').tobytes())
print(out,len(bank),out.stat().st_size)


