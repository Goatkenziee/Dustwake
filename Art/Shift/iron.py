from pathlib import Path
import numpy as np, wave,struct,subprocess
w=Path(__file__).resolve().parent
crown=w/'Recorded'
target=w.parent.parent/'Content/FieldTakes/Hunt.dwpcm'
def source(n):
 path=crown/'Sound'/(n+'.wav')
 with wave.open(str(path),'rb')as f:
  assert f.getframerate()==48000 and f.getnchannels()==1
  return np.frombuffer(f.readframes(f.getnframes()),'<i2')/32768.
def speed(x,rate):
 return np.interp(np.arange(0,len(x)-1,rate),np.arange(len(x)),x)
def pack(x):
 # Short wall returns make the distance legible without a second leading transient.
 out=np.array([x.copy(),x.copy()]).T
 for i,delta in enumerate((1367,1803)):
  out[delta:,i]+=x[:-delta]*.148
  out[delta*2:,i]-=x[:-2*delta]*.07
 out*=.904/max(abs(out).max(),1.e-6)
 assert len(out)<288001
 return struct.pack('<I',len(out))+np.rint(out*32767).astype('<i2').tobytes()
cues=[('Bellmother',.89),('Scent',1),('Ignition',.79),('Burn',.84),('Flight',.66),('Flight',1.05),('Tumble',1),('Scrape',.96)]
data=[pack(speed(source(n),rate))for n,rate in cues]
def metal(n):
 return np.frombuffer(subprocess.check_output(['ffmpeg','-v','error','-i',str(crown/(str(n)+'.mp3')),'-ar','48000','-ac','1','-f','f32le','-']),'<f4').astype(float)
door=metal(767058); gate=metal(184935)
for i in range(4):
 def cut(arr,t,pitch,tail):
  a=int(t*48000)
  a+=abs(arr[a:a+4200]).argmax()
  y=speed(arr[a-128:a+25000],pitch)[:15900]
  return y*np.exp(-np.arange(len(y))/tail)*np.minimum(1,np.arange(len(y))/98)
 a=cut(door,4.122+i*.011,1.23-i*.109,1850)
 b=cut(gate,.29+i*.38,1.41-i*.095,3400)
 y=a/max(abs(a))+.49*b/max(abs(b))
 data.append(pack(y))
target.write_bytes(b'HNT9'+struct.pack('<I',len(data))+b''.join(data))
print(target,target.stat().st_size)
