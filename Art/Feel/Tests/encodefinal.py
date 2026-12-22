from pathlib import Path
import shutil,subprocess as sp,sys,re,wave,hashlib,struct,math,time
w=Path(__file__).resolve().parents[4]/'Production'
base=w.parent.parent/'outputs/Dustwake Playtest'
out=base/'Review'
saved=base/'Dustwake/Saved'
def log(stem):
 f=w/(stem+'.log')
 return f.read_text('utf8',errors='ignore') if f.is_file()else ''
def waitfile(stem):
 for i in range(1150):
  txt=log(stem)
  if 'Log file closed' in txt:
   assert 'LINE end' in txt and 'Fatal error' not in txt
   return txt
  time.sleep(1)
 raise TimeoutError(stem)
if 'follow' in sys.argv:
 waitfile('cutlinefilm')
 sp.run([sys.executable,str(Path(__file__).with_name('filmline.py')),'cut'],check=True)
 waitfile('cutlinehandsfilm')
 sp.run([sys.executable,str(Path(__file__).with_name('filmline.py')),'hands'],check=True)
for f in sorted(out.glob('*.mp4')):
 print(f.name)
 y=sp.check_output(['ffmpeg','-loglevel','error','-i',str(f),'-map','0:a','-ac','1','-ar','12000','-f','s16le','-'])
 assert len(y)>340000
for name in ['feellinebefore','cutlineshield','cutline','cutlinerepeat','feellinebeforefilm','cutlinefilm','cutlinehandsfilm']:
 txt=log(name)
 print(name, re.findall(r'LINE (?:samples|end).*',txt), 'underruns',txt.count('Buffer Underrun'))


