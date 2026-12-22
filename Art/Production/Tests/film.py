import subprocess as sp,sys,re,hashlib,shutil
from pathlib import Path
w=(Path(__file__).resolve().parents[4]/"Production")
lab=w.parent.parent/'outputs/Dustwake Lab'
out=lab/'Review'
out.mkdir(exist_ok=True)
def show(new,run):
 base=lab if new else w.parent/'Pack9/Windows'
 saved=base/'Dustwake/Saved'
 log=(w if new else w.parent/'Shift9')/(('last' if new else 'g')+('reelrun' if run else 'signature')+'.log')
 frames='Motion' if run else 'Battle'
 n=int(re.search(r'CROWN complete .*frames=(\d+)',log.read_text('utf8',errors='replace'))[1])
 sound=saved/'BouncedWavFiles'/(frames+'8.wav')
 shots=saved/'Screenshots/Windows'
 assert n>100 and sound.stat().st_size>500000
 assert all((shots/(frames+'_%06d.png'%i)).exists()for i in range(1,n+1))
 name=('Lab' if new else 'Before')+frames
 print('render',name,n,flush=True)
 shutil.copyfile(sound,out/(name+'.wav'))
 file=out/(name+'.mp4')
 sp.run(['ffmpeg','-hide_banner','-loglevel','error','-y','-framerate','30','-start_number','1','-i',shots/(frames+'_%06d.png'),'-i',sound,'-t',str(n/30),'-c:v','libx264','-preset','veryfast','-pix_fmt','yuv420p','-crf','15','-threads','3','-c:a','aac','-b:a','256k','-movflags','+faststart',file],check=True)
 sp.run(['ffprobe','-v','error','-show_entries','stream=codec_name,nb_frames,duration,width,height','-of','csv',file],check=True)
for item in sys.argv[1:]:show(item.startswith('lab'),item.endswith('run'))

