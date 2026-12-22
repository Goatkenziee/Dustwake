from pathlib import Path
import numpy as np,subprocess as sp,struct,wave,shutil,json,hashlib
from functools import lru_cache
p=Path(__file__).resolve().parent
work=p.parent
dest=work/'Dustwake/Art/Production'
if p.name=='Production' and p.parent.name=='Art':dest=p
dest.mkdir(parents=True,exist_ok=True)
src=dest/'Cuts';src.mkdir(exist_ok=True)
hz=48000
def t(v):return round(hz*v)
def unit(y):return y/(max(abs(y).max(),1.e-7))
def fit(y,d):
 z=np.zeros(t(d));z[:min(len(y),len(z))]=y[:len(z)];return z
@lru_cache(None)
def get(n):
 output=src/(str(n)+'.wav')
 if output.exists():
  with wave.open(str(output),'rb')as r:return np.frombuffer(r.readframes(r.getnframes()),'<i2')/32768.
 if type(n)==int:f=next((work/'Stage8/Masters').glob(f'{n:03} *.wav'))
 elif n.startswith('fx'):f=work/'library/impact/Audio'/(n[2:]+'_000.ogg')
 elif n.startswith('bed'):f=work/'Night/Field'/(n[3:]+'.mp3')
 elif n.startswith('rec'):f=work/'Crown'/(n[3:]+'.mp3')
 elif n.startswith('tg'):f=work/'Stage8/Sources'/(n[2:]+'.mp3')
 elif n.startswith('h_'):f=work/'Crown/Sound'/(n[2:]+'.wav')
 else:f=work/'Audio04/Waves'/(n+'.wav')
 assert f.exists(),f
 if f.suffix=='.wav':
  with wave.open(str(f),'rb')as r:
   assert r.getsampwidth()==2 and r.getframerate()==hz
   x=np.frombuffer(r.readframes(r.getnframes()),'<i2').reshape(-1,r.getnchannels()).mean(1)/32768.
 else:x=np.frombuffer(sp.check_output(['ffmpeg','-loglevel','error','-i',str(f),'-t','36','-ar','48000','-ac','1','-f','f32le','-']),'<f4').astype(float)
 with wave.open(str(output),'wb')as f:
  f.setparams((1,2,hz,0,'NONE','NONE'));f.writeframes(np.rint(x.clip(-1,.99996)*32768).astype('<i2').tobytes())
 return np.rint(x.clip(-1,.99996)*32768)/32768.
def band(y,lo,hi):
 n=2**int(np.ceil(np.log2(len(y)+1024)));freq=np.fft.rfftfreq(n,1/hz)+.001
 return np.fft.irfft(np.fft.rfft(y,n)/np.sqrt((1+(lo/freq)**4)*(1+(freq/hi)**6)),n)[:len(y)]
def clip(s,d=.45,rate=1,lo=46,hi=15200,off=0,trim=False):
 x=get(s)[t(off):]
 if trim or str(s).startswith('fx'):x=x[max(0,np.argmax(abs(x)>.025)-57):]
 y=np.interp(np.arange(t(d))*rate,np.arange(len(x)),x,right=0)
 a=unit(band(y,lo,hi))
 return a*np.clip(np.arange(len(a))/16,0,1)*np.minimum(1,np.arange(len(a))[::-1]/min(t(.17),len(a)*.32))
def mix(d,*parts):
 y=np.zeros(t(d))
 for at,x,vol in parts:
  a=t(at)
  y[a:]+=fit(x,(len(y)-a)/hz)*vol
 return y
def finish(y,level=.81,amb=False):
 if amb:y=y*np.minimum(1,np.arange(len(y))/t(.56))*np.minimum(1,np.arange(len(y))[::-1]/t(.56))
 z=np.stack([y+np.roll(y,i)*v for i,v in [(497,.081),(773,.105)]],axis=1)
 z[:800]=y[:800,None]
 z=level*unit(z);assert abs(z).max()>.05
 return z
bank={};tags=[]
def add(k,x,g=.81,amb=False):
 assert k not in bank
 bank[k]=finish(x,g,amb)
def stamp(key,d=.27,k=1):return clip('fximpact'+key,d,k)
metal=['Metal_heavy','Plate_light','Glass_heavy','Metal_medium','Tin_medium','Mining']
# The archive has the original two-mic pressure transients. Keep the first
# reflection and timed release instead of trying to synthesize a sub oscillator.
@lru_cache(None)
def source(key):
 f=next((work/'library/recorded').rglob(key+'P.wav'))
 return np.frombuffer(sp.check_output(['ffmpeg','-loglevel','error','-i',str(f),'-ar','48000','-f','f32le','-']),'<f4').reshape(-1,2).astype(float)
@lru_cache(None)
def transient(key,time):
 name='field_'+key+'_'+str(round(time*1000))
 path=src/(name+'.wav')
 if not path.exists():
  x=source(key)[t(time-.02):t(time+.83)]
  amp=abs(x).max(1)
  peak=np.argmax(amp[:t(.08)]>.12*amp[:t(.08)].max())
  x=x[max(0,peak-45):][:t(.68)]
  y=unit(.80*x[:,0]+.2*x[:,1])
  with wave.open(str(path),'wb')as o:
   o.setparams((1,2,hz,len(y),'NONE','not compressed'));o.writeframes((y*32767).round().astype('<i2').tobytes())
 return name
openers=[('G_31',[.310,3.501,6.728]),('C_28',[.611,3.257,6.021,9.156]),('D_32',[.704,5.647]),('N_30',[1.697,4.961]),('M_26',[1.138,6.105,10.743]),('U_19',[2.614,8.016,12.786])]
# Each family has an independent attack source, lower register and tail.
for j,(head,body,rate,grit,low,ref) in enumerate([(34,71,.89,.63,.81,59),(71,138,.81,.39,1.04,96),(108,74,1.08,.78,.50,133),(62,103,.95,.66,.83,60),(115,64,.77,.38,.95,97),(78,134,.90,.71,.77,98)]):
 def shot(i,animal=False):
  a=head+i%3 if head in [34,71,108,62] else head+(i%3 if head!=115 else i%5)
  d=.22 if not i else .092
  archive,spots=openers[j]
  original=transient(archive,spots[i%len(spots)])
  tape=[1.,.874,1.058,.967,.776,1.014][j]*(.955 if animal else 1.)*(1+.012*((i*5)%7-3))
  cut=clip(original,d,tape,64,[14600,14200,18000,11100,6260,16300][j])
  air=clip(a,d,rate*(1+.015*((i*5)%7-3)),450,15000 if j!=4 else 6400)
  meat=clip(body,d,rate*(.86 if animal else 1.02),56,302 if j!=2 else 600)
  gate=clip(original,d,tape*.955,51,176)
  lock=stamp(metal[j],.041,1.35+.05*(i%4))
  return np.tanh(mix(d,(0,cut,1.16),(.0012,air,grit*.74),(.0027,meat,low*.69),(.0048,gate,.70 if animal else .36),(.017+j*.001,lock,.084 if j!=3 else .20))*1.19)
 add(206+j,shot(0),.91)
 base=260+11*j
 for i in range(7):add(base+i,shot(1+i),.85)
 add(base+7,clip(ref,1.34,.91,46,9800),.77)
 add(base+8,clip([60,97,134,61,98,135][j],.65,.84,77,8800))
 add(base+9,mix(1.2,(0,clip(body,.27,.88,97,3400),.82),(.034,clip(ref,1.14,.9,100,2400),.62)))
 add(base+10,shot(0,True),.94)
 for i in range(4):
  n=[145,151,157,163,169,175][j]+i
  foot=clip(n,.36,1 if j!=4 else .97)
  layer=clip(['Canvas1','Cargo1','fxfootstep_wood','Canvas0','fxfootstep_grass','Cargo3'][j],.24,.87+i*.032)
  add(212+j if i==0 else 326+3*j+i-1,mix(.39,(0,foot,1),(.036,layer,[.06,.17,.25,.18,.42,.34][j])))
  shell=stamp(metal[j],.31,[.84,1.45,.61,1.02,1.23,.69][j]+.043*i)
  frag=stamp(['Plate_heavy','Metal_light','Glass_light','Plate_medium','Mining','Tin_medium'][j],.23,1.12+i*.048)
  add(254+j if i==0 else 344+3*j+i-1,mix(.43,(0,shell,.95),(.019+j*.017,frag,.68),(.004,clip(71+i,.071,.70,60,300),.41)))
 crack=stamp(['Glass_heavy','Plate_heavy','Bell_heavy','Glass_medium','Mining','Metal_heavy'][j],.59,.68+.114*j)
 add(218+j,mix(.93,(0,clip('Fracture'+str(j%3),.62,.95),.49),(.003,crack,.98),(.071+j*.015,stamp(metal[j],.48,1.54),.48),(.011,clip(71+j%4,.12,.63,49,185),.57)))
 rocket=clip('tg750684',1.58,[1.06,.84,1.39,.73,1.14,.99][j],460,12600,.16)
 part=clip('tg750690',.48,[.97,.65,1.28,.87,.57,1.19][j],54,15600,[.30,1.79,2.71,2.0,3.22,4.57][j])
 add(224+j,mix(1.78,(0,part,1),(.022,clip([71,108,34,62,64,111][j],.134,.8),.51),(.05+j*.016,rocket,.28+.044*j),(.14,clip('h_Ignition',.49,.91),.31 if j in [1,3,5]else 0)))
 pop=clip(188+2*(j%3),1.42,[1,.95,1,.84,1.19,.69][j])
 add(230+j,mix(1.83,(0,pop,1),([.03,.076,.24,.124,.33,.205][j],part,[.19,.33,.61,.94,.84,.89][j]),(.25,stamp(metal[j],.45,.83),.24 if j>2 else 0)))
 siren=clip(['h_Bellmother','h_Scent','rec832414','rec184935','rec769552','rec767058'][j],2.74,[.89,.81,.64,.66,.53,.51][j],53,8500,[0,0,0,.19,10.1,4.125][j])
 add(236+j,mix(3.25,(0,siren,1),([.66,.26,.44,.72,.35,.19][j],clip(['h_Flight','h_Ignition','h_Scent','h_Bellmother','h_Flight','h_Burn'][j],2.2,.86),.49)))
 add(242+j,mix(.62,(0,clip(['Canvas0','Cargo0','Seat0','Canvas2','Cargo3','Seat1'][j],.49,1.03),1),(.028+j*.012,stamp(metal[j],.19,1.76),.10 if j<3 else .36)))
 air=clip(['bedfactory','bed8','bedfactory','bed4','bed8','bedfactory'][j],7.25,[.96,.87,1.11,.69,.95,.83][j],58,7200,[.1,4,11,.28,20,19][j])
 wash=clip(['bed8','bedfactory','bed0','bedfactory','h_Burn','h_Flight'][j],6.9,[.73,.59,.63,.78,.59,.63][j],60,3810)
 add(248+j,mix(7.25,(0,air,1),(.18,wash,[.12,.31,.38,.62,.36,.47][j])),.72,True)
for j in range(4):
 add(362+j,mix(.79,(0,stamp(['Plate_light','Metal_medium','Glass_light','Bell_heavy'][j],.42,[.94,.82,1.55,1.26][j]),.88),(.043,clip(['Seat1','Seat2','Cargo0','h_Ignition'][j],.56,1.17),.71),(.097,stamp('Metal_light',.29,1.54),.35)))
assert set(bank)==set(range(206,366))
out=dest.parent.parent/'Content/FieldTakes';out.mkdir(exist_ok=True,parents=True)
with (out/'Studio.dwpcm').open('wb')as f:
 f.write(struct.pack('<4sI',b'STD1',len(bank)))
 for k in sorted(bank):
  a=bank[k];f.write(struct.pack('<I',len(a)));f.write((a*32767).round().astype('<i2').tobytes())
print('bank',len(bank),(out/'Studio.dwpcm').stat().st_size)
if p!=dest:shutil.copy2(__file__,dest/'session.py')
