from pathlib import Path
import numpy as np, subprocess as sp,struct,wave,shutil
from functools import lru_cache
a=Path(__file__).resolve().parent
if a.name=='Production':a=a.parent/'Dustwake/Art/Weather'
src=a.parent/'Production/Cuts'
w=a.parents[2]
(a/'Sources').mkdir(exist_ok=True)
hz=48000
def t(x):return round(x*hz)
def decode(f):
 return np.frombuffer(sp.check_output(['ffmpeg','-v','error','-i',f,'-ar','48000','-ac','2','-f','f32le','-']),'<f4').reshape(-1,2)
@lru_cache(None)
def raw(key):
 if isinstance(key,int):return decode(a/(str(key)+'.mp3'))
 if (src/(key+'.wav')).exists():return decode(src/(key+'.wav'))
 if (a/'Sources'/(key+'P.wav')).exists():return decode(a/'Sources'/(key+'P.wav'))
 f=next((w/'library/recorded').rglob(key+'P.wav'))
 shutil.copy2(f,a/'Sources'/f.name)
 return decode(f)
def part(key,start,duration,rate=1,lo=42,hi=16000,snap=False,fade=.015):
 x=raw(key)
 st=t(start)
 if snap:
  k=max(0,st-t(.006))
  z=abs(x[k:st+t(.029)]).max(axis=1)
  st=max(0,k+np.argmax(z>.115*z.max())-13)
 n=t(duration);r=np.arange(n)*rate
 x=x[st:st+int(r[-1])+4]
 y=np.stack([np.interp(r,np.arange(len(x)),c,right=0)for c in x.T],axis=1)
 m=1<<int(np.ceil(np.log2(n+480)))
 f=np.fft.rfftfreq(m,1/hz)+.001
 filt=1/np.sqrt((1+(lo/f)**6)*(1+(f/hi)**6))
 y=np.fft.irfft(np.fft.rfft(y,m,axis=0)*filt[:,None],m,axis=0)[:n]
 y*=np.minimum(1,np.arange(n)[::-1,None]/t(fade))*np.minimum(1,np.arange(n)[:,None]/16)
 return y/max(abs(y).max(),1e-6)
bank=[]
def mix(*e):
 n=max(t(delay)+len(x)for delay,x,amp in e)
 y=np.zeros((n,2))
 for time,x,gain in e:y[t(time):t(time)+len(x)]+=x*gain
 assert np.isfinite(y).all() and abs(y).max()>.05
 y=y/max(abs(y).max(),1e-5)
 bank.append(np.tanh(1.39*y)*1.015)
shots=[('C_29',1.065),('G_33',.39),('C_29',5.61),('G_33',4.355),('C_29',1.25),('G_33',8.105),('C_29',5.7),('G_33',.29)]
heavy=[('M_21',1.03),('X_39',1.405),('H_21',.46),('M_21',5.015),('B_24',1.305),('H_21',3.075),('X_39',6.44),('M_21',9.155)]
for j,(key,st)in enumerate(shots):
 mix((0,part(key,st,.087,.87+.013*(j%4),88,12700,True,.021),1),(.003,part(*heavy[(j+3)%8],.104,.94,160,2400,True,.043),.38))
for j,(key,st)in enumerate(heavy):
 mix((0,part(key,st,.173,.752+.015*(j%3),44,1050,True,.098),1),(.0035,part(*heavy[(j+3)%8],.138,.89,53,300,True,.079),.43))
for i in range(4):
 k,s=heavy[i]
 mix((0,part(k,s+.042,1.36,.885,75,7280,False,.4),1),(.082,part('X_39',10.76,1.48,.8,100,4700,False,.4),.52))
for i in range(4):
 mix((0,part(['fximpactMining','fximpactMetal_medium','fximpactMetal_heavy','fximpactPlate_heavy'][i],0,.124,.87,200,3700,False,.058),.7),(.011,part(str(169+i),0,.35,1.04,370,8650,False,.118),.84))
for i in range(4):
 mix((0,part(['fximpactMetal_medium','fximpactMetal_heavy','fximpactPlate_heavy','fximpactTin_medium'][i],0,.2,.87,107,11600,False,.123),.78),(.026,part('bed4',.62+.02*i,.32,.97,440,9000,False,.15),.36))
for i in range(4):
 y=part(565140,.8+7.26*i,9.6,.98,64,9200,False,1.21)*.65+part(454358,9.15+i*12.81,9.6,1.,72,12000,False,1.21)*.76
 y+=part(667755,2+i*18.35,9.6,.883,112,7600,False,1.21)*.23
 y*=np.minimum(1,np.arange(len(y))[:,None]/t(1.21))
 mix((0,y,1))
for i in range(4):
 mix((0,part('bed4',.692,.36,.65+i*.076,95,6800,False,.20),.46 if i!=1 else .08),
     (.027,part('bed0',[1.27,.12,1.38,1.69][i],1.17,.78+i*.045,68,5600,False,.39),.60),
     (.108,part('h_Burn',.042,.74,.51+.06*i,44,2350,True,.36),.86 if i!=1 else .57))
for k,s in [('X_39',10.66),('M_21',14.135),('H_21',3.075),('B_24',6.73)]:
 mix((0,part(k,s,.43,.95,50,14800,True,.25),1))
out=a.parent.parent/'Content/FieldTakes/Weather.dwpcm'
assert len(bank)==40
with out.open('wb')as dst:
 dst.write(b'WND1')
 for y in bank:
  dst.write(struct.pack('<I',len(y)));dst.write((y*32767).round().astype('<i2').tobytes())
print(out,out.stat().st_size)

