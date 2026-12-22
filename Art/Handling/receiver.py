"""48 kHz stereo sampler edits. Times in milliseconds in the CC0 source WAVs.
The four layer ranges are short link transients, full reports, low resonance
and the other three tools. No pitched oscillators or generated noise.
"""
from pathlib import Path
import struct,subprocess as sp, functools, numpy as np
a=Path(__file__).resolve().parent
rate=48000
@functools.lru_cache(None)
def wav(k):
 path=a/(k+'P.wav')
 if not path.exists():path=a.parent/'Weather/Sources'/path.name
 return np.frombuffer(sp.check_output(['ffmpeg','-loglevel','error','-i',path,'-ac','2','-ar',str(rate),'-f','f32le','-']),'<f4').reshape(-1,2)
def take(k,ms,dur,rate=1.,lo=42,hi=15000,tail=20,thick=0):
 x=wav(k)
 # Start just before the first wavefront, not at its maximum.
 p=int(ms*48)
 snap=np.max(abs(x[p-720:p+380]),axis=1)
 start=max(p-720+int(np.argmax(snap>.132*snap.max()))-17,0)
 x=x[start:start+int(48*dur*rate)+3]
 t=np.arange(round(48*dur))*rate
 y=np.stack([np.interp(t,np.arange(len(x)),u,right=0)for u in x.T],axis=1)
 length=1<<int(np.ceil(np.log2(len(t)+500)))
 hz=np.fft.rfftfreq(length,1/48000)+.001
 # Weight the low midrange of the recording without introducing a synthetic sub.
 eq=(1.+thick*np.exp(-.5*(np.log2(hz/153)/.88)**2))/(1+.36*np.exp(-.5*(np.log2(hz/3100)/.82)**2))
 filt=eq/np.sqrt((1+(lo/hz)**6)*(1+(hz/hi)**6))
 y=np.fft.irfft(np.fft.rfft(y,length,axis=0)*filt[:,None],length,axis=0)[:len(t)]
 y*=np.minimum(1,np.arange(len(y))[::-1,None]/(tail*48))*np.minimum(1,np.arange(len(y))[:,None]/12)
 return y/max(abs(y).max(),.001)
def mix(*s):
 n=max(len(x)+i for x,i,g in s)
 y=np.zeros((n,2))
 for x,i,g in s:y[i:i+len(x)]+=x*g
 y/=np.max(abs(y))
 y=np.tanh(1.57*y)/np.tanh(1.57)
 assert np.isfinite(y).all()
 return y*.956
bank=[]
for k,points in [('P_22',[1145,1196,1247,1296,1343,1390,1439,1489]),('P_34',[806,854,902,951,993,1042,1088,1137])]:
 for j,ms in enumerate(points):
  bank.append(mix((take(k,ms,55,.782+.007*(j%3),86,13200,11,1.42),0,1.)))
for k,ms in [('G_31',310),('C_28',3257),('G_31',3501),('C_28',611),('G_31',6727),('C_28',6020),('D_32',5647),('C_28',9156)]:
 bank.append(mix((take(k,ms,1570,.81,65,11300,510,1.37),0,1.)))
for k,ms in [('M_26',1137),('T_27',950),('M_26',6104),('O_21',431),('M_26',10742),('O_21',3465),('T_27',4968),('M_21',1034)]:
 bank.append(mix((take(k,ms,165,.694,42,710,107,1.05),0,1.)))
for j,shots in enumerate([[('C_28',611),('C_28',6020),('D_32',703)],[('O_21',3465),('O_21',431),('M_21',5019)],[('T_27',950),('T_27',4968),('M_26',6104)]]):
 for i,(k,ms) in enumerate(shots):
  bank.append(mix((take(k,ms,[754,1220,1660][j],[.936,.755,.83][j],49,14600,319,1.),0,1.),(bank[24+i+j*2],45,[.42,.87,.52][j])))
out=a.parents[1]/'Content/FieldTakes/Handling.dwpcm'
assert len(bank)==41
with out.open('wb')as f:
 f.write(struct.pack('<4sI',b'ACT1',len(bank)))
 for y in bank:f.write(struct.pack('<I',len(y)));f.write((y*32767).round().astype('<i2').tobytes())
print(out,out.stat().st_size)

