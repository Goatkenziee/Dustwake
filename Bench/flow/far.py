"""How far on foot: python3 Bench/flow/far.py NAME=x,y[,z] ...   gates and ways out against each other, over the squares of Saved/Flow/shape.txt"""
import heapq,math,pathlib,sys
root=pathlib.Path(__file__).resolve().parents[2];N=[];G={};X={};C=[]
for l in open(root/'Saved/Flow/shape.txt'):
    p=l.split()
    if p[0]=='N':N.append(tuple(map(float,p[1:4])))
    if p[0]=='T' and p[2]=='0':G[int(p[1])]=tuple(map(float,p[3:6]))
    if p[0]=='X':X['way'+p[1]]=tuple(map(float,p[2:5]))
    if p[0]=='C':C.append(tuple(map(float,p[1:4])))
grid={}
for i,(x,y,z) in enumerate(N):grid.setdefault((math.floor(x/50),math.floor(y/50)),[]).append(i)
def near(p):
    b=None
    for a in range(-8,9):
        for c in range(-8,9):
            for i in grid.get((math.floor(p[0]/50)+a,math.floor(p[1]/50)+c),()):
                d=math.hypot(N[i][0]-p[0],N[i][1]-p[1])+3*abs(N[i][2]-p[2])
                if b is None or d<b[0]:b=(d,i)
    return b[1] if b else None
def flood(s):
    D=[1e18]*len(N);D[s]=0;q=[(0,s)]
    while q:
        d,i=heapq.heappop(q)
        if d>D[i]:continue
        x,y,z=N[i];gx,gy=math.floor(x/50),math.floor(y/50)
        for a in (-1,0,1):
            for c in (-1,0,1):
                if a or c:
                    for j in grid.get((gx+a,gy+c),()):
                        if abs(N[j][2]-z)<52:
                            e=d+math.hypot(math.hypot(N[j][0]-x,N[j][1]-y),N[j][2]-z)
                            if e<D[j]:D[j]=e;heapq.heappush(q,(e,j))
    return D
names=['Bay','Cell 7','Ward 3','Chapel','Dock','CoalYard'];cand=dict(X)
if __name__=='__main__':
    for a in sys.argv[1:]:
        n,p=a.split('=');v=list(map(float,p.split(',')));cand[n]=tuple(v+[0]*(3-len(v)))
    F={};print(f"{'metres on foot':16}"+''.join(f'{n:>10}' for n in names)+'   nearest gate | to the others')
    for n,p in cand.items():
        i=near(p)
        if i is None:print(n,'no square there');continue
        F[n]=flood(i)
        d=[F[n][near(G[g])]/100 for g in range(6)];print(f'{n:16}'+''.join(f'{x:10.0f}' for x in d)+f'   {min(d):4.0f} | '+' '.join(f"{m}:{F[n][near(q)]/100:.0f}" for m,q in cand.items() if m!=n))
