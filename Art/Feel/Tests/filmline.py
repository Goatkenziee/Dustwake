from pathlib import Path
from hashlib import sha256
import sys,re,subprocess as sp,shutil,wave
w=Path(__file__).resolve().parents[4]/'Production'
base=w.parent.parent/'outputs/Dustwake Playtest'
out=base/'Review'
out.mkdir(exist_ok=True)
for arg in sys.argv[1:]:
 before=arg=='before'
 side=arg=='hands'
 log=(w/(('feellinebefore' if before else 'cutlinehands' if side else arg+'line')+'film.log')).read_text('utf8',errors='replace')
 raw='Prior' if before else 'Tracking' if side else 'Field'
 name='Before' if before else 'Hands' if side else 'After'
 n=int(re.search(r'LINE end .*frames=(\d+)',log)[1])
 saved=base/'Dustwake/Saved'
 frames=saved/'Screenshots/Windows'
 master=saved/('BouncedWavFiles/'+raw+'.wav')
 assert n>400 and all((frames/(raw+'_%06d.png'%k)).exists()for k in range(1,n+1))
 with wave.open(str(master))as src:
  assert src.getframerate()==48000 and src.getnchannels()==2 and abs(src.getnframes()/48000.-n/30)<.12
 shutil.copy2(master,out/(name+'.wav'))
 file=out/(name+'.mp4')
 sp.run(['ffmpeg','-hide_banner','-loglevel','error','-y','-framerate','30','-start_number','1','-i',frames/(raw+'_%06d.png'),'-i',master,'-t',str(n/30),'-c:v','libx264','-preset','fast','-pix_fmt','yuv420p','-crf','14','-threads','3','-c:a','aac','-b:a','320k','-movflags','+faststart',file],check=True)
 sp.run(['ffprobe','-v','error','-show_entries','stream=codec_name,nb_frames,duration,width,height','-of','csv',file],check=True)
 print(name,n,sha256(master.read_bytes()).hexdigest())

