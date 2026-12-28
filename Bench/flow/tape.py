"""Reads what Bench/tests/greybox.cpp records and turns it into numbers: python3 Bench/flow/tape.py [Saved/Flow/raid_1.txt ...]
Everything here is measured with couriers of the computer in place of people, in the bench, not in Unreal."""
import collections,json,math,pathlib,sys
root=pathlib.Path(__file__).resolve().parents[2]
GUNS=['CINDER','VESPERS','KNELL','TIMMY II','WREN','RUSH-9','OXIDE','RIPSAW-9','TOCSIN','LITANY','PRISM','VIGIL','HARROW','COMPLINE']
WAYS=['coal hoist','ropeway','paternoster','goods lift','lodge hatch','stacks hatch']
# recordings from before the fourth way out was built
OLD={1:dict(name='coal hoist',at=(-3350,3660,0),wakes=321,quiet=False),2:dict(name='goods lift',at=(9700,-3100,0),wakes=681,quiet=False),3:dict(name='lodge hatch',at=(-6900,1700,0),wakes=0,quiet=True),4:dict(name='stacks hatch',at=(3000,3500,0),wakes=0,quiet=True)}
def rooms():
    out=[]
    for r in json.loads((root/'Saved/World/cecilia.json').read_text())['rooms']:out.append((r['name'],r['lo'],r['hi']))
    return out
ROOMS=rooms()
def room(x,y,z):
    best=None
    for n,lo,hi in ROOMS:
        if lo[0]-25<x<hi[0]+25 and lo[1]-25<y<hi[1]+25 and lo[2]-60<z<hi[2]+25:
            v=(hi[0]-lo[0])*(hi[1]-lo[1])*(hi[2]-lo[2])
            if best is None or v<best[1]:best=(n,v)
    return best[0] if best else '-'
KINDS=('host','stoker','carillon','queen','vielle','kettle','diapason')
class Tape:
    def __init__(s,path):
        s.path=pathlib.Path(path);s.men={};s.guards={};s.p=[];s.q=[];s.e=[];s.end=0;s.kind,s.seed='?',0;s.ways={}
        for line in s.path.read_text().splitlines():
            w=line.split()
            if not w:continue
            k=w[0]
            if k=='H':s.kind,s.seed,s.length=w[1],int(w[2]),float(w[3])
            elif k=='X':s.ways[int(w[1])]=dict(name=WAYS[int(w[1])-1],at=tuple(map(float,w[2:5])),wakes=float(w[5]),quiet=w[6]=='1')
            elif k=='M':s.men[int(w[1])]=dict(crew=int(w[2]),t=float(w[3]),at=tuple(map(float,w[4:7])),guns=(int(w[7]),int(w[8])),skill=float(w[9]),temper=float(w[10]))
            elif k=='G':s.guards[int(w[1])]=dict(grade=int(w[2]),t=float(w[3]),at=tuple(map(float,w[4:7])))
            elif k=='P':s.p.append((float(w[1]),{int(v[0]):tuple(map(float,v[1:])) for v in (q.split(',') for q in w[2:])}))
            elif k=='Q':s.q.append((float(w[1]),{int(v[0]):tuple(map(float,v[1:])) for v in (q.split(',') for q in w[2:])}))
            elif k=='E':s.e.append((float(w[1]),w[2],w[3:]))
            elif k=='Z':s.end=float(w[1])
        s.end=s.end or (s.p[-1][0] if s.p else 0)
        if not s.ways:
            s.ways={k:dict(v) for k,v in OLD.items()};loud=[int(a[1]) for t,k,a in s.e if k=='lift' and int(a[1])<3]
            if loud and loud[0]==2:s.ways[1]['wakes'],s.ways[2]['wakes']=681,321
    def of(s,kind):return [(t,a) for t,k,a in s.e if k==kind]
def fights(t):
    """Crews that hurt each other, with less than twenty seconds between two hits, are one fight."""
    out=[]
    for at,a in t.of('hit'):
        if a[1][0]!='m' or a[1][1:]=='-1':continue
        x,y=t.men[int(a[0][1:])]['crew'],t.men[int(a[1][1:])]['crew']
        if x==y:continue
        pair={x,y}
        for f in reversed(out):
            if at-f['to']<20 and f['crews']&pair:f['to']=at;f['crews']|=pair;f['gaps'].append(float(a[3]));f['pain']+=int(a[2]);break
        else:out.append(dict(at=at,to=at,crews=set(pair),gaps=[float(a[3])],pain=int(a[2]),where=room(*map(float,a[4:7]))))
    return out
def camping(t,exits,near=2500):
    """Seconds spent near a way out without moving more than four metres in twenty seconds, awake, and not in the lift itself."""
    last={};sum_=0;all_=0
    for at,m in t.p:
        for i,v in m.items():
            if v[4]==8:continue
            all_+=.5;h=last.setdefault(i,[]);h.append((at,v[0],v[1]))
            while h and at-h[0][0]>20:h.pop(0)
            if at-h[0][0]>19 and all(math.dist((v[0],v[1]),(q[1],q[2]))<400 for q in h[::8]) and any(520<math.dist((v[0],v[1]),(e[0],e[1]))<near and abs(e[2]-v[2])<300 for e in exits):sum_+=.5
    return sum_,all_
# where the crews arrive. Older recordings had the second one in Cell 12, the third in the kitchen and the dock crew at the other end of the dock: the nearest name counts
GATES=[('Bay',-10150,0),('Cell 7',-7070,-2860),('Ramp',5820,3600),('Ward 3',-2060,-3190),('Chapel',-3240,5325),('Dock',4340,-4140),('Coal yard',595,3940)]
def gate_of(at):return min(GATES,key=lambda g:math.dist(g[1:],at[:2]))[0]
def numbers(tapes):
    n=dict(raids=len(tapes));men=out=lost=0;ways=collections.Counter();when=[];by=collections.Counter();beast=collections.Counter();spawn=0;first=[];first_seen=[];gaps=[];lasts=[];rooms_=collections.Counter();falls=collections.Counter();gate=collections.defaultdict(lambda:[0,0]);worth=[];camp=[0,0];length=[];alive=collections.Counter();many=collections.Counter();third=0;number=0;die=[]
    for t in tapes:
        men+=len(t.men);length.append(t.end);dead={}
        for at,a in t.of('out'):out+=1;ways[t.ways[int(a[1])]['name']]+=1;when.append(at);worth.append(int(a[2]));gate[gate_of(t.men[int(a[0][1:])]['at'])][0]+=1
        for i in t.men.values():gate[gate_of(i['at'])][1]+=1
        for at,a in t.of('dead'):
            lost+=1;die.append(at);k=a[1][0];who='nobody (time ran out)' if at>=t.length-5 else 'a machine' if k=='g' else 'a courier' if a[1][1:]!='-1' else 'nobody';by[who]+=1;beast.update([KINDS[t.guards[int(a[1][1:])]['grade']]] if who=='a machine' and a[1][1:]!='-1' else []);falls[room(*map(float,a[2:5]))]+=1
            i=t.men[int(a[0][1:])]
            if at-i['t']<90 and math.dist(i['at'],tuple(map(float,a[2:5])))<2500:spawn+=1
        hits=[at for at,a in t.of('hit') if a[1][0]=='m' and a[1][1:]!='-1' and t.men[int(a[0][1:])]['crew']!=t.men[int(a[1][1:])]['crew']]
        if hits:first.append(hits[0])
        for f in fights(t):gaps+=f['gaps'];lasts.append(f['to']-f['at']);number+=1;third+=len(f['crews'])>2
        for at,m in t.p[::4]:
            for v in m.values():rooms_[room(v[0],v[1],v[2])]+=2
            if at%60<2:alive[int(at//60)]+=len(m);many[int(at//60)]+=1
        a,b=camping(t,[w['at'] for w in t.ways.values() if not w['quiet']]);camp[0]+=a;camp[1]+=b
    med=lambda x:round(sorted(x)[len(x)//2],1) if x else None
    n.update(couriers=men,extract_rate=round(out/max(1,men),3),out_by=dict(ways.most_common()),out_at=med(when),worth=med(worth),killed_by=dict(by),machines={k:v for k,v in beast.most_common() if v},died_at=med(die),spawn_deaths=round(spawn/max(1,men),3),first_shot_between_crews=med(first),fights_per_raid=round(number/max(1,len(tapes)),1),fight_seconds=med(lasts),fight_metres=med([g/100 for g in gaps]),third_crew_joins=round(third/max(1,number),2),camping=round(camp[0]/max(1,camp[1]),3),length=med(length),
        inside_by_minute={m:round(alive[m]/max(1,len(tapes)),1) for m in sorted(alive)},out_by_gate={c:f'{a}/{b}' for c,(a,b) in sorted(gate.items())},busiest=[(r,round(100*v/max(1,sum(rooms_.values())),1)) for r,v in rooms_.most_common(12)],never=[r for r,_,_ in ROOMS if not rooms_[r]],falls=falls.most_common(12))
    return n
if __name__=='__main__':
    files=sys.argv[1:] or sorted((root/'Saved/Flow').glob('raid_*.txt'));T=[Tape(f) for f in files];T=[t for t in T if t.p]
    for k,v in numbers(T).items():print(f'{k:26s} {v}')
