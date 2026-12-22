"""Edit four distinct weapons from the licensed Free Firearm Sound Library.
All source material is preserved as stereo where available. No synthetic tone.
"""
from pathlib import Path
import subprocess as sp,struct,functools,numpy as np
a=Path(__file__).resolve().parent
@functools.lru_cache(8)
def read(k):
 return np.frombuffer(sp.check_output(['ffmpeg','-loglevel','error','-i',a/'Sound'/(k+'P.wav'),'-ac','2','-ar','48000','-f','f32le','-']),'<f4').reshape(-1,2)
def voice(k,ms,seconds,pitch,lo,hi,body,air,fade):
 x=read(k)
 at=int(ms*48)
 m=abs(x[at-340:at+360]).max(1)
 start=at-340+np.argmax(m>.118*m.max())-28
 f=int(seconds*48000)
 t=np.arange(f)*pitch
 raw=x[start:start+int(t[-1])+3].astype(float)
 y=np.stack([np.interp(t,np.arange(len(raw)),v,right=0) for v in raw.T],1)
 y*=np.minimum(1,np.arange(f)[::-1,None]/(fade*48))
 # The guard band keeps late energy from wrapping around into the attack.
 n=1<<int(np.ceil(np.log2(f+4096)))
 hz=np.fft.rfftfreq(n,1/48000)+.01
 bell=lambda freq,width:np.exp(-.5*(np.log2(hz/freq)/width)**2)
 eq=(1+bell(127,.74)*body)*(1+bell(4800,.8)*air)/(1+.23*bell(750,.63))
 eq/=np.sqrt((1+(lo/hz)**6)*(1+(hz/hi)**8))
 y=np.fft.irfft(np.fft.rfft(y,n,axis=0)*eq[:,None],n,axis=0)[:f]
 y*=np.clip(np.arange(f)[:,None]/12,0,1)
 return y/max(.001,np.max(abs(y)))
def printmix(x,knee=1.25):
 x=np.tanh(x*knee)
 y=x/abs(x).max()*.94
 assert np.isfinite(y).all() and 650<len(y)<=96000
 return y
def combine(x,y,db,delay):
 n=min(len(y),len(x)-delay)
 x[delay:delay+n]+=y[:n]*10**(db/20)
 return x
# Lift the quiet outdoor reflections between the report and the falling tail.
# Derive gain from the stereo envelope without normalising the decay to flat noise.
def release(x,db,rate):
 t=np.arange(len(x))/48000.
 h=np.clip((t-.008)/.029,0,1)
 env=np.exp(-rate*np.maximum(0,t-.124))*(h*h*(3-2*h))
 return x*(1+(10**(db/20)-1)*env[:,None])
def space(x,j,level,delay,speed):
 tail=voice('P_30',[968,4387,8242,11421][j%4],1.16,speed,55,8400,.85,-.1,450)[2340:]
 tail*=np.minimum(1,np.arange(len(tail))[:,None]/580)
 tail/=max(.0001,abs(tail).max())
 return combine(x,tail,level,delay)
tones=[]
# TIMMY II. Use wavefronts from two other automatic sessions. Link on the
# sound clock only while another shot happens. The first shot retains its tail.
for k,markers in [('G_35',[253,356,456,558,659,759,861,962]),('P_18',[1230,1303,3661,3712,7536,7586,11720,11768])]:
 for j,t in enumerate(markers):
  length=.073 if k=='G_35' else .054
  x=voice(k,t,length,.84 if k=='G_35' else .78,61,14800,1.35,.04,13)
  tones.append(printmix(x,1.47))
for k,t in [('P_30',968),('G_20',347),('P_30',4387),('G_20',5266),('P_30',8242),('P_30',11421),('P_30',15090),('P_16',13109)]:
 x=voice(k,t,1.27,.845,47,14300,1.6,.07,380)
 tones.append(printmix(release(x,14.,1.94),1.63))
for k,t in [('N_30',1696),('N_30',4961),('K_22',842),('K_22',7445),('U_14',3577),('U_14',6755),('N_26',786),('U_14',16777)]:
 tones.append(printmix(voice(k,t,.148,.775,41,530,1.3,0,68),1.20))
# Eight edited variations on each tool. Different sources, envelopes and EQ.
sets=[
 [('C_31',356),('C_31',4419),('C_27',1100),('C_27',6019),('U_19',2614),('U_19',8016),('U_19',12786),('U_14',10210)],
 [('N_30',1696),('N_30',4961),('K_22',842),('K_22',7445),('N_26',786),('N_26',4775),('N_26',8148),('K_22',7445)],
 [('W_29',577),('W_29',5664),('E_25',523),('E_25',4030),('U_14',3577),('U_14',6755),('U_14',13291),('U_14',16777)]]
# Replace a non-final attack with an isolated tail from a second file.
sets[0][3]=('U_14',13291)
for kind,group in enumerate(sets):
 for j,(k,t) in enumerate(group):
  if kind==0:
   y=voice(k,t,.58,1.023,76,15800,.48,.13,210)
   y=combine(y,tones[24+(j+5)%8],-9.,72)
  elif kind==1:
   y=voice(k,t,1.26,.855 if j!=7 else .788,40,10500,1.72,-.22,420)
   y=combine(y,voice('G_35',[253,356,456,558][j%4],.076,.788,70,6600,.5,0,29),-8.5,199)
  else:
   y=voice(k,t,1.93,.917,46,16100,1.04,.18,643)
   y=combine(y,tones[24+j],-6.6,122)
  if kind==0:y=release(y,3.7,3.8)
  if kind==1:y=space(release(y,14.,1.73),j,-9.4,1280,.695)
  if kind==2:y=space(release(y,16.5,1.05),j+2,-10.9,1480,.967)
  tones.append(printmix(y,[1.29,1.66,1.53][kind]))
# Recorded decays only. No additional attacks on trigger release.
for t in [968,4387,8242,11421]:
 y=voice('P_30',t,.842,.884,65,9700,.67,0,310)[1590:]
 y*=np.minimum(1,np.arange(len(y))[:,None]/230)
 tones.append(printmix(y,.86))
out=a.parents[1]/'Content/FieldTakes/Works.dwpcm'
assert len(tones)==60
with out.open('wb') as f:
 f.write(struct.pack('<4sI',b'WRK1',len(tones)))
 for x in tones:f.write(struct.pack('<I',len(x)));f.write(np.rint(32767*x).astype('<i2').tobytes())
print(out,out.stat().st_size,flush=True)

