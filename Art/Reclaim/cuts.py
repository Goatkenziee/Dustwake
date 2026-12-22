"""Encode actual fixed-step Unreal frames in order. No trimming within the run,
compositing, overlays, retiming or replacement audio. Copy native WAV unchanged."""
import subprocess as sp,sys,time,shutil,re,wave
from pathlib import Path
a=Path(__file__).resolve().parent
w=a if a.name=='Production' else a.parents[2]/'Production'
base=w.parents[1]/'outputs/Dustwake Reclaim'
review=base/'Review';review.mkdir(exist_ok=True)
saved=base/'Dustwake/Saved'
for scene,name,data in [('linefilm','After','Field'),('linehandsfilm','Hands','Tracking'),('linemindfinefilm','Borrowed','Reclaim')]:
 if len(sys.argv)>2 and name not in sys.argv[2:]:continue
 path=w/(sys.argv[1]+scene+'.log')
 for j in range(900):
  if path.exists():
   log=path.read_text('utf8',errors='replace')
   if 'Log file closed' in log:break
  time.sleep(1)
 else:raise TimeoutError(scene)
 n=int(re.search(r'LINE end .*frames=(\d+)',log)[1])
 assert n==437 and 'RESONANCE sampler=1' in log
 frame=saved/'Screenshots/Windows'
 assert all((frame/(data+'_%06d.png'%k)).exists()for k in range(1,n+1))
 wav=saved/('BouncedWavFiles/'+data+'.wav')
 with wave.open(str(wav)) as src:
  assert src.getframerate()==48000 and src.getnchannels()==2 and abs(src.getnframes()/48000-n/30)<.12
 shutil.copy2(wav,review/(name+'.wav'))
 dest=review/(name+'.mp4')
 sp.run(['ffmpeg','-hide_banner','-loglevel','error','-y','-framerate','30','-start_number','1','-i',frame/(data+'_%06d.png'),'-i',wav,'-t',str(n/30),'-c:v','libx264','-preset','fast','-pix_fmt','yuv420p','-crf','14','-threads','3','-c:a','aac','-b:a','320k','-movflags','+faststart',dest],check=True)
 print(name,n,flush=True)

