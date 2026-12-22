from pathlib import Path
import hashlib,sys,subprocess as sp,re,math,wave,json,csv,os
from collections import Counter
w=Path(__file__).resolve().parent
if w.name=='Tests': w=w.parents[3]/'Production'
play=w.parent.parent/'outputs/Dustwake Playtest'
out=play/'Review'
def read(tag):return (w/(tag+'.log')).read_text('utf8',errors='replace')
def log(tag):
 a=read(tag)
 assert 'Log file closed' in a and 'Fatal error:' not in a,tag
 return a
def sha(f):
 with f.open('rb') as h:return hashlib.file_digest(h,'sha256').hexdigest()
lines=[]
def put(t=''):lines.append(t)
put('DUSTWAKE     /     CHOIR DISTRICT     /     FIELD NOTES')
put('Unreal Engine 5.8.3    |    Windows development    |    Radeon RX 6500 XT')
put()
put('LIVE TIMING     /     No screenshots, uncapped, 1280 x 720, D3D11 offscreen')
put('Run             FPS     p95 ms   worst ms   shots   reports   buffer underruns')
for tag,label in [('feellinebefore','Lab'),('cutline','Playtest 1'),('cutlinerepeat','Playtest 2'),('cutlineshield','Shield check'),('lensline','Earlier test')]:
 a=log(tag)
 fps,p95,peak=re.search('LINE samples=\\d+ fps=(\\S+) p95ms=(\\S+) worst=(\\S+)',a).groups()
 shot,voice=re.search('LINE end shots=(\\d+) sounds=(\\d+) mag=30 frames=0',a).groups()
 assert shot==voice
 put(f"{label:13} {fps:>6} {p95:>9} {peak:>10} {shot:>7} {voice:>9} {a.count('Audio Buffer Underrun'):>12}")
put('Shield check deliberately fires the shield effect during both bursts and reload.')
stress=log('cutlineshield')
assert stress.count('STRESS shield')==3 and stress.count('CHOIR cue Fracture')>=3 and 'CHOIR Niagara burst' not in stress
put('Earlier test is an intermediate build. Its 525 ms stall came two frames')
put('after an enemy broke the local shield. The new build keeps the light, HUD')
put('and fragments there and reserves the additional Niagara plume for observers.')
put('Separate earlier runs after the audio change but before the shield change')
put('averaged 46.75, 49.52 and 51.11 fps. All three missed the shield event.')
put('The scripted trigger lasts a fixed time, so live shot counts can differ by')
put('a round or two across frame rates. The p95 column is the frame time at')
put('the 95th percentile. Long frames can still be felt at the controls.')
put('One baseline run and a few short trials cannot establish a lasting speedup.')
put('Earlier discarded test builds recorded stalls of up to 1,301 ms and audio')
put('buffer starvation. A warning-free short test cannot rule out recurrence.')
put()
put('UNCUT ENGINE CAPTURES     /     Fixed 30 Hz simulation, separate from live tests')
put('Clip           frames    video s   stereo s    shots   reports   reloaded')
hashes=[]
for tag,clip,raw in [('feellinebeforefilm','Before','Prior'),('cutlinefilm','After','Field'),('cutlinehandsfilm','Hands','Tracking')]:
 a=log(tag)
 n,m,mag,frames=map(int,re.search(r'LINE end shots=(\d+) sounds=(\d+) mag=(\d+) frames=(\d+)',a).groups())
 assert n==m and mag==30 and frames==437
 vf=out/(clip+'.mp4'); af=out/(clip+'.wav')
 assert sha(af)==sha(play/('Dustwake/Saved/BouncedWavFiles/'+raw+'.wav'))
 z=json.loads(sp.check_output(['ffprobe','-v','error','-show_streams','-of','json',str(vf)]))
 v,sd=z['streams']
 assert int(v['nb_frames'])==frames and v['width']==1280 and v['height']==720 and sd['channels']==2
 with wave.open(str(af))as au:
  assert au.getnchannels()==2 and au.getframerate()==48000
  dur=au.getnframes()/48000
 assert abs(frames/30-dur)<.1
 sp.run(['ffmpeg','-v','error','-xerror','-i',str(vf),'-f','null','-'],check=True)
 put(f"{clip:12} {frames:>7} {frames/30:>10.3f} {dur:>10.3f} {n:>8} {m:>9} {mag:>10}")
 for f in [vf,af]:hashes.append(sha(f)+'  '+f.name)
 info=[]
 for l in a.splitlines():
  if 'LogTemp: Display:' not in l:continue
  msg=l.split('LogTemp: Display: ',1)[-1]
  if msg.startswith(('CONTACT ','LINE ','WREN fired ','ANIMAL stamp=')):info.append(msg)
 (out/(clip+' events.txt')).write_text('\n'.join(info)+'\n','utf8')
put('No audio edits, post-mix, cuts or interpolation. Music was off for all runs.')
put('Raw WAVs are bit-for-bit copies of each run’s Unreal master output.')
put('The renderer and mixer use different block sizes. The last audio block can')
put('end slightly before the video. The event logs use simulation time, starting')
put('about 0.85 seconds before frame one. The Hands test stays outside the body.')
a=log('cutlinefilm')
hits=Counter(map(int,re.findall('CONTACT shot tool=3 surface=(\\d+)',a)))
steps=re.findall('CONTACT at=\\S+ step=\\d+ mode=(\\d+) material=(-?\\d+) take=(\\d+)',a)
assert len(steps)>6 and all(x[2]!=y[2] for x,y in zip(steps,steps[1:]))
assert 'CONTACT land' in a and 'CONTACT flux seated=1' in a
put(f"After logged {len(steps)} steps with no adjacent repeat of the leading boot take.")
put(f"Hits in After were {hits[1]} grit, {hits[2]} metal and {hits[3]} machine. This tests surface sound.")
put('Reload accents occurred at '+', '.join(re.findall('CONTACT reload phase=(\\S+)',a))+' s after reload began.')
put()
put('OTHER CHECKS')
put('Four-weapon reload and Animal checks ran while fixed-step video was')
put('rendering separately. They are excluded from live timing figures above.')
for l in re.findall(r'GUNPASS tool=.*',log('cutweapons')):put(l)
for l in re.findall('CADENCE mag=.*',log('cutpeak60')):put('Animal + Flux     '+l)
for tag in ['cutweapons','cutpeak60','cutlinefilm','cutlinehandsfilm']:put(tag+'    buffer underruns '+str(log(tag).count('Audio Buffer Underrun')))
for size in [2,3,4]:
 a=log(f'squad{size}-1')
 joins=a.count('Join succeeded:')
 active=max(map(int,re.findall('entered, active couriers (\\d+)',a)))
 rescue=re.search('CHOIR rescue test down=0.0 spent=1 active=1 hp=58',a)
 assert joins==size-1 and active==size and rescue
 put(f'Loopback    {active} couriers    {joins} clients joined    host revived to 58 HP')
put(re.search('DUSTWAKE route completed.*',log('cutroute'))[0])
put('Headless squad tests used a scripted down and moved a rescuer into range.')
put('Extraction was a separate headless solo run. No WAN or gamepad test.')
put('XInput returned no usable device state for indices 0 through 3 in this session.')
put('This does not establish whether a physical controller is connected.')
put('Windows restricted service monitoring and machine preference writes in the')
put('test environment. Input settings and deprecated SSGI warnings remain.')
put('Source, test limits and cue references are in FieldTest.md and CREDITS.txt.')
(out/'Results.txt').write_text('\n'.join(lines)+'\n','utf8')
(out/'Captures.sha256').write_text('\n'.join(hashes)+'\n','ascii')
print('\n'.join(lines[3:10]+lines[17:21]+lines[-13:]))

