"""A recorded raid as a film on the bare building: python3 Bench/flow/film.py Saved/Flow/raid_1.txt OUT.mp4 [seconds of film] [still T out.png]
Six crews in six colours, machines in red, shots as lines. Labelled as what it is: a bench recording with couriers of the computer, not Unreal."""
import math,multiprocessing,pathlib,subprocess,sys
sys.path.insert(0,str(pathlib.Path(__file__).parent))
from tape import Tape,ROOMS,room,root
from PIL import Image,ImageDraw,ImageFont
BELLS=1080-9;W,H=1920,1080;PX=.088;TILT=math.radians(58);SY,CZ=math.sin(TILT),math.cos(TILT);X0,Y0=-10700,-4950;LOW,CUT=-60,215;TOPZ=(CUT-LOW)*PX*CZ;OX,OY=14,150
at=lambda x,y,z=0:(OX+(x-X0)*PX,OY+TOPZ+(y-Y0)*PX*SY-(z-LOW)*PX*CZ)
CREW={1:(240,176,76),2:(92,214,170),3:(110,170,255),4:(255,122,150),5:(196,146,255),6:(236,236,226)}
NAMES={1:'AMBER',2:'GREEN',3:'BLUE',4:'ROSE',5:'VIOLET',6:'BONE'}
NICE={'NorthUp':'the upper corridor','NorthWay':'the north corridor','SouthWay':'the south corridor','Throat':'the Throat','Stacks':'the Stacks','Sorting':'the Sorting Hall','Boiler':'the boiler house','CoalYard':'the coal yard','DayRoom':'the day room','SouthUp':'the upper south corridor','Chapel':'the chapel','Dock':'the dock','Bay':'the ambulance bay','Court':'the courtyard','LiftLobby':'the lift lobby','MiddleUp':'the bridge','Kitchen':'the kitchen','Laundry':'the laundry','Theatre':'the theatre','Nursery':'the nursery','Mortuary':'the mortuary','Porters':"the porters' lodge",'Records':'Records','LinkN':'the north link','LinkS':'the south link'}
nice=lambda r:NICE.get(r,r)
def font(n,s,_c={}):
    k=(n,s)
    if k not in _c:_c[k]=ImageFont.truetype(str(root/f'Content/Type/{n}.ttf'),s)
    return _c[k]
B,M,T='BarlowCondensed-SemiBold','BarlowCondensed-Medium','CourierPrime-Regular'
def ground():
    p=root/'Saved/Flow/ground.ppm';im=Image.open(p).convert('RGB');base=Image.new('RGB',(W,H),(76,80,81));base.paste(im,(OX,OY));d=ImageDraw.Draw(base)
    d.rectangle((0,0,W,132),fill=(24,26,27));d.rectangle((0,H-92,W,H),fill=(24,26,27));return base
def lines(t):
    """What happened, in words."""
    out=[];seen=set()
    who=lambda a:NAMES[t.men[int(a[1:])]['crew']] if a[0]=='m' and a[1:]!='-1' else 'A machine'
    for f in __import__('tape').fights(t):
        c=sorted(f['crews']);out.append((f['at'],f"{NAMES[c[0]]} and {NAMES[c[1]]} meet in {nice(f['where'])}, {f['gaps'][0]/100:.0f} m apart",(255,210,120)))
    for s,a in t.of('down'):out.append((s,f"{who(a[0])} loses one to {who(a[1]).replace('A machine','a machine')} in {nice(room(*map(float,a[3:6])))}",(255,150,130)))
    for s,a in t.of('out'):out.append((s,f"{who(a[0])}: one gets out by the {t.ways[int(a[1])]['name']} with {a[2]} scrip",(150,235,190)))
    for s,a in t.of('dead'):out.append((s,f"{who(a[0])}: one is gone for good",(235,90,70)))
    for s,a in t.of('peace'):out.append((s,f"{who(a[0])} keeps the peace with another crew",(150,235,190)))
    for at_ in sorted({w['wakes'] for w in t.ways.values() if not w['quiet']}):out.append((at_,' and '.join(w['name'] for w in t.ways.values() if not w['quiet'] and w['wakes']==at_)+': power',(240,240,230)))
    for s,a in t.of('flee'):out.append((s,f"{NAMES[int(a[0][1:])]} is losing, breaks off and runs",(255,238,170)))
    if t.p[-1][0]>BELLS:out.append((BELLS,'The bells ring',(240,240,230)));out.sort(key=lambda q:q[0]);return out
def prepare(path):
    t=Tape(path);t.said=lines(t);t.fate={}
    for s,a in t.of('out'):t.fate[int(a[0][1:])]=('out',s)
    for s,a in t.of('dead'):t.fate[int(a[0][1:])]=('dead',s,tuple(map(float,a[2:5])))
    t.shots=[(s,int(a[0][1:]),tuple(map(float,a[1:4])),tuple(map(float,a[4:7]))) for s,a in t.of('shot')];t.hooks=[(s,int(a[0][1:]),tuple(map(float,a[1:4])),tuple(map(float,a[4:7]))) for s,a in t.of('hook')];t.search=[(s,tuple(map(float,a[1:4]))) for s,a in t.of('search')];return t
def between(track,s):
    i=min(max(int(s*2),0),len(track)-1);a=track[i];b=track[min(i+1,len(track)-1)];k=min(1,max(0,(s-a[0])/max(.01,b[0]-a[0])));out={}
    for n,v in a[1].items():
        w=b[1].get(n,v);out[n]=tuple(v[j]+(w[j]-v[j])*k for j in range(3))+tuple(v[3:])
    return out
def frame(t,base,s,sub):
    im=base.copy();d=ImageDraw.Draw(im,'RGBA');P=between(t.p,s);Q=between(t.q,s)
    # ways out
    for w in t.ways.values():
        u,v=at(*w['at']);quiet=w['quiet'];need=0 if quiet else w['wakes']-s
        col=(150,235,190) if quiet or need<=0 else (150,152,150);r=11 if quiet else 25
        d.ellipse((u-r*1.18,v-r,u+r*1.18,v+r),outline=col+(255,),width=3);txt=w['name'].upper()+('' if quiet or need<=0 else f'  {int(need)//60}:{int(need)%60:02d}');f=font(B,17);l=d.textlength(txt,font=f);d.rectangle((u-l/2-5,v+r+3,u+l/2+5,v+r+24),fill=(20,22,23,205));d.text((u-l/2,v+r+3),txt,font=f,fill=col)
    for a,p in t.search:
        k=s-a
        if 0<=k<5:u,v=at(*p);r=5+k*2;d.rectangle((u-r,v-r,u+r,v+r),outline=(240,176,76,int(200*(1-k/5))),width=2)
    # where they came from, the last twenty seconds
    for n,v in P.items():
        c=CREW[t.men[n]['crew']];pts=[]
        for j in range(0,40):
            i=int(s*2)-j
            if i<0 or i>=len(t.p) or n not in t.p[i][1]:break
            q=t.p[i][1][n];pts.append(at(q[0],q[1],q[2]-90))
        for j in range(len(pts)-1):d.line((pts[j],pts[j+1]),fill=c+(int(170*(1-j/40)),),width=3)
    for n,v in Q.items():
        u,w=at(*v[:3]);g=t.guards[n]['grade'];r=(5,6,9,13,12,8,8)[g];c=(235,58,34) if v[3] else (122,40,32);d.polygon(((u,w-r-3),(u+r,w-3),(u,w+r-3),(u-r,w-3)),fill=c+(255,),outline=(18,10,8,255))
    for a,n,p,q in t.shots:
        k=s-a
        if 0<=k<.55:d.line((at(*p),at(*q)),fill=CREW[t.men[n]['crew']]+(int(235*(1-k/.55)),),width=2)
    for a,n,p,q in t.hooks:
        k=s-a
        if 0<=k<1.2:d.line((at(*p),at(*q)),fill=(255,40,24,int(255*(1-k/1.2))),width=4)
    for n,f in t.fate.items():
        if f[0]=='dead' and s>=f[1]:
            u,v=at(f[2][0],f[2][1],f[2][2]-90);k=min(1,(s-f[1])/30);c=CREW[t.men[n]['crew']]+(int(255-150*k),);r=8
            for q in (-1,1):d.line((u-r,v-r*q,u+r,v+r*q),fill=(16,12,12,int(255-120*k)),width=7)
            for q in (-1,1):d.line((u-r,v-r*q,u+r,v+r*q),fill=c,width=3)
    for n,v in sorted(P.items(),key=lambda q:q[1][1]):
        c=CREW[t.men[n]['crew']];u,w=at(v[0],v[1],v[2]-90);down=v[4]==8;up=v[2]>430
        if down:
            if int(s*3)%2:d.ellipse((u-13,w-9,u+13,w+9),outline=(255,70,50,255),width=3)
            d.ellipse((u-8,w-4,u+8,w+4),fill=c+(255,),outline=(16,16,16,255),width=2);continue
        a=math.radians(v[3]);d.line((u,w-8,u+math.cos(a)*15,w-8+math.sin(a)*15*SY),fill=(16,16,16,255),width=4)
        if v[4]==9:d.ellipse((u-15,w-23,u+15,w+7),outline=(255,238,170,255),width=2)      # this one runs
        d.rounded_rectangle((u-6,w-19,u+6,w+2),radius=6,fill=((36,38,39) if up else c)+(255,),outline=(c if up else (16,16,16))+(255,),width=3 if up else 2)
    # words and numbers
    d.text((24,14),'DUSTWAKE',font=font(B,44),fill=(237,230,214));l=d.textlength('DUSTWAKE',font=font(B,44));d.text((24+l+16,14),'GREYBOX FLOW',font=font(M,44),fill=(240,176,76));d.text((26,70),sub,font=font(T,21),fill=(163,167,158))
    age=s+9;clock=f'{int(age)//60:02d}:{int(age)%60:02d}';f=font(B,74);l=d.textlength(clock,font=f);d.text((W-28-l,8),clock,font=f,fill=(237,230,214));n=sum(1 for q in P.values());txt=f'{n} INSIDE   {sum(1 for q in t.fate.values() if q[0]=="out" and s>=q[1])} OUT   {sum(1 for q in t.fate.values() if q[0]=="dead" and s>=q[1])} LOST   {len(Q)} MACHINES';d.text((W-28-d.textlength(txt,font=font(B,22)),92),txt,font=font(B,22),fill=(200,196,184))
    x=26
    for c in range(1,7):
        col=CREW[c];d.text((x,H-80),NAMES[c],font=font(B,24),fill=col);k=0
        for n,m in t.men.items():
            if m['crew']!=c:continue
            u,v=x+10+k*26,H-34;k+=1;f=t.fate.get(n)
            if f and s>=f[1]:
                if f[0]=='out':d.polygon(((u-8,v+7),(u,v-9),(u+8,v+7)),fill=(150,235,190))
                else:
                    for q in (-1,1):d.line((u-7,v-7*q,u+7,v+7*q),fill=(235,90,70),width=4)
            else:d.ellipse((u-8,v-8,u+8,v+8),fill=col if n in P and P[n][4]!=8 else (90,40,36),outline=col,width=2)
        x+=142
    said=[q for q in t.said if q[0]<=s][-3:]
    for j,(a,w,c) in enumerate(reversed(said)):
        k=max(.35,1-(s-a)/40);d.text((900,H-84+j*27),f'{int(a+9)//60:02d}:{int(a+9)%60:02d}  {w}',font=font(M,24),fill=tuple(int(q*k) for q in c))
    return im
def job(a):
    s=a;return frame(TAPE,BASE,s,SUB).tobytes()
def main():
    global TAPE,BASE,SUB
    TAPE=prepare(sys.argv[1]);BASE=ground()
    SUB=f'{len(TAPE.men)} couriers of the computer in six crews, real game rules, no protection for anybody. Bench test, not Unreal.'
    if len(sys.argv)>4 and sys.argv[3]=='still':frame(TAPE,BASE,float(sys.argv[4]),SUB).save(sys.argv[2]);return
    long=float(sys.argv[3]) if len(sys.argv)>3 else 60;fps=30;n=int(long*fps);end=TAPE.p[-1][0]
    ff=subprocess.Popen(['ffmpeg','-nostdin','-v','error','-y','-f','rawvideo','-pix_fmt','rgb24','-s',f'{W}x{H}','-r',str(fps),'-i','-','-c:v','libx264','-preset','medium','-crf','21','-pix_fmt','yuv420p','-movflags','+faststart',sys.argv[2]],stdin=subprocess.PIPE)
    with multiprocessing.get_context('fork').Pool(4) as pool:
        for b in pool.imap(job,[end*i/n for i in range(n)],chunksize=8):ff.stdin.write(b)
    ff.stdin.close();ff.wait();print('film',sys.argv[2],n,'pictures',pathlib.Path(sys.argv[2]).stat().st_size>>10,'kB')
if __name__=='__main__':main()
