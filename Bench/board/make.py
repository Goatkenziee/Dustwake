"""Puts the proof board together: python3 Bench/board/make.py   -> Saved/Board/ (index.html, film, pictures, logs)
Every number comes out of a file that a test has written: Saved/Flow (raids), Saved/Bench/frozen_dmg and Saved/Bench/reach (shots). What is said in words stands in words.json."""
import json,pathlib,re,shutil,sys
root=pathlib.Path(__file__).resolve().parents[2];sys.path.insert(0,str(root/'Bench/flow'))
from tape import Tape,numbers,ROOMS
from PIL import Image
out=root/'Saved/Board';out.mkdir(exist_ok=True);flow=root/'Saved/Flow';words=json.loads((root/'Bench/board/words.json').read_text())
def raids(folder):
    T=[Tape(f) for f in sorted(folder.glob('raid_*.txt'))];return [t for t in T if t.p]
def clock(s):return '-' if s is None else f'{int(s+9)//60}:{int(s+9)%60:02d}'
now=numbers(raids(flow));before=numbers(raids(flow/'before')) if (flow/'before').is_dir() else None
def pct(x):return f'{100*x:.0f} %'
def num(key,show,what,good):
    v=now[key];b=before[key] if before else None;return [show(v),what,'good' if good(v) else 'bad',show(b) if before and show(b)!=show(v) else '']
k=lambda n,who:n['killed_by'].get(who,0)
D=dict(words)
D['nums']=[num('extract_rate',pct,'of all couriers get out alive. Wanted: 45 to 60 %',lambda v:.45<=round(v,2)<=.6),
    num('first_shot_between_crews',clock,'first shots between two crews, minutes into the raid',lambda v:v and v>=140),
    num('died_at',clock,'when half of the losses have happened, of 26 minutes',lambda v:v and v>=480),
    [f"{k(now,'a courier')} / {k(now,'a machine')}",'lost to other crews / lost to machines','',f"{k(before,'a courier')} / {k(before,'a machine')}" if before else ''],
    num('spawn_deaths',pct,'die within 90 seconds near their own gate. Wanted: below 2 %',lambda v:v<.02),
    [str(len(now['never'])),f'of {len(ROOMS)} rooms nobody ever entered','good' if len(now['never'])<4 else 'bad',str(len(before['never'])) if before else ''],
    num('camping',pct,'of the time spent waiting near a way out. Wanted: below 5 %',lambda v:v<.05),
    num('fight_metres',lambda v:'-' if v is None else f'{v:.0f} m','usual distance of a hit between two people',lambda v:True)]
top=max(max(now['inside_by_minute']),max(before['inside_by_minute']) if before else 0)
D['inside']=[[f'{m}:00',(before or now)['inside_by_minute'].get(m,0),now['inside_by_minute'].get(m,0) if before else None] for m in range(0,top+1,2)]
fill=dict(raids=now['raids'],men=now['couriers'],rate=pct(now['extract_rate']),was=pct(before['extract_rate']) if before else '',never=', '.join(now['never']))
for key in ('head','lead','filmsay','heatsay','lanesay','dmgsay','cost'):D[key]=D[key].format(**fill)
# the damage gate
res=root/'Saved/Bench/frozen_dmg';rows=[];ttk=[]
label={'T1':'T1 alone','T1 shoulder':'T1 over the shoulder','T2 server':'T2 server, two clients','T3 +150 ms':'T3 at +150 ms','T4 walks':'T4 target walks, +150 ms','T4 runs':'T4 target runs, +150 ms','T4 both':'T4 both strafe, +150 ms'}
for f in sorted(res.glob('reach_t*.txt')):
    for line in f.read_text(errors='ignore').splitlines():
        m=re.match(r'(T1 shoulder|T1|T2 server|T3 \+150 ms|T4 walks|T4 runs|T4 both)\s+([A-Z0-9 -]+?)\s*\|(.*)',line.strip())
        if m:
            cell={}
            for c in m[3].split('|'):
                q=re.search(r'(\d+) m: chest\s+(\d+)/10 head\s+(\d+)/10',c)
                if q:cell[int(q[1])]=f'{q[2]}/10 and {q[3]}/10' if int(q[2])+int(q[3]) else 'out of reach'
            rows.append([label[m[1]],m[2]]+[cell.get(d,'out of reach') for d in (10,50,100,200)])
        m=re.match(r'T8\s+([A-Z0-9 -]+?)\s*\|(.*)',line.strip())
        if m:
            c=[re.sub(r'^\d+ m\s*','',x.strip()) for x in m[2].split('|')];c=[re.sub(r'still standing after (\d+)',r'not with \1 rounds',re.sub(r'(\d+) of \d+',r'\1 rounds',x)) for x in c];ttk.append([m[1]]+c[:4])
order={k:i for i,k in enumerate(label.values())};rows.sort(key=lambda r:(order[r[0]],r[1]!='RIPSAW-9',r[1]));D['gatezero']=rows
pris=root/'Saved/Bench/frozen_dmg/prism_against_every_plate.txt'
ttk.sort(key=lambda r:(r[0]!='RIPSAW-9',r[0]));D['ttk']=ttk
logs=[('T1 alone, RIPSAW-9','T1c_RIPSAW-9.log'),('T1 alone, KNELL','T1b_KNELL.log'),('T2 server and two clients, TIMMY II','T2_server_TIMMY_II.log'),('T3 at +150 ms, RIPSAW-9','T3_+150_ms_RIPSAW-9.log'),('T4 both strafe at +150 ms, TIMMY II','T4_both_TIMMY_II.log')]
D['logs']=[]
for i,(name,file) in enumerate(logs):
    p=root/'Saved/Bench/reach'/file
    if p.exists():(out/f'log{i}.txt').write_text(p.read_text(errors='ignore'));D['logs'].append([name,f'log{i}.txt'])
# pictures and film
show=root/'Saved/Show/proof'
for src,dst in ((sys.argv[1] if len(sys.argv)>1 else 'greybox_before.mp4','film.mp4'),):shutil.copy(show/src,out/dst)
for src,dst in ((sys.argv[2] if len(sys.argv)>2 else 'heat_before.png','heat.jpg'),('lanes.png','lanes.jpg'),('poster.png','poster.jpg')):
    if (show/src).exists():Image.open(show/src).convert('RGB').save(out/dst,quality=88)
if (root/'Docs/places.jpg').exists():shutil.copy(root/'Docs/places.jpg',out/'places.jpg');D['places']='places.jpg'
if (show/'gameplay.mp4').exists():
    shutil.copy(show/'gameplay.mp4',out/'gameplay.mp4');D['gamefilm']='gameplay.mp4'
    if (show/'gameplay.png').exists():Image.open(show/'gameplay.png').convert('RGB').save(out/'gameplay.jpg',quality=88)
page=(root/'Bench/board/page.html').read_text().replace('DATA_HERE',json.dumps(D,ensure_ascii=False).replace('</','<\\/'));(out/'index.html').write_text(page)
print(len(rows),'rows',len(ttk),'guns',len(D['logs']),'logs',sum(f.stat().st_size for f in out.iterdir())>>10,'kB')
