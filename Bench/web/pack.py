#!/usr/bin/env python3
"""Packs what the page downloads: the hospital's rooms and pieces with their baked light, and the models of people, guns and machines.
Reads Saved/World, Saved/Kit, Saved/Atelier and Saved/Forge. Writes Saved/Web/page/data. See Bench/README.md."""
import base64,gzip,json,pathlib,struct,sys
import numpy as np
from PIL import Image
root=pathlib.Path(__file__).resolve().parents[2];saved=root/'Saved';out=saved/'Web/page/data';out.mkdir(parents=True,exist_ok=True)
sys.path.insert(0,str(root/'Bench/web'))
def keep(name,b):
    # plain text, because a web host may refuse files of an unknown kind
    (out/f'{name}.txt').write_text(base64.b64encode(gzip.compress(b,9,mtime=0)).decode())
# The typefaces of the screen, in the order Press.h counts them.
for i,f in enumerate(('BarlowCondensed-Regular','BarlowCondensed-Medium','BarlowCondensed-SemiBold','BarlowCondensed-Bold','CourierPrime-Regular','CourierPrime-Bold')):keep(f'type{i}',(root/'Content'/'Type'/f'{f}.ttf').read_bytes())
keep('kitbag',(root/'Content/Wardrobe/Kitbag.dwm').read_bytes())        # the parts the game itself unpacks
if 'type' in sys.argv:sys.exit()
def raw(p,stride):
    b=p.read_bytes();_,n,m,x=struct.unpack_from('<4i',b);v=np.frombuffer(b,'<f4',n*stride,16).reshape(n,stride);t=np.frombuffer(b,'<i4',m*4,16+n*stride*4).reshape(m,4);return v,t,x
class Pool:
    """Vertices of 20 or 24 bytes and 32-bit triangles, one after the other."""
    def __init__(s):s.v=[];s.i=[];s.nv=s.ni=0
    def add(s,V,I):
        a=(s.nv,s.ni);s.v.append(V.tobytes());s.i.append((I+s.nv).astype('<u4').tobytes());s.nv+=len(V);s.ni+=I.size;return a
    def save(s,name):
        # delta coded per byte plane: a third smaller after gzip
        v=b''.join(s.v);i=b''.join(s.i);keep(name,struct.pack('<4I',s.nv,s.ni,len(v),len(i))+planes(v,len(v)//max(1,s.nv))+planes(delta(i),4));return len(v)+len(i)
def delta(b):
    a=np.frombuffer(b,'<u4').astype(np.int64);d=np.diff(a,prepend=0);z=np.where(d<0,-2*d-1,2*d).astype('<u4');return z.tobytes()
def planes(b,stride):
    a=np.frombuffer(b,'u1').reshape(-1,stride).T.copy();d=np.diff(a,axis=1,prepend=np.zeros((stride,1),'u1')).astype('u1');return d.tobytes()
def fold(n):
    n=n/np.maximum(np.linalg.norm(n,axis=1,keepdims=True),1e-9);q=np.clip(np.round(n*127),-127,127).astype('i1');return np.concatenate([q,np.zeros((len(q),1),'i1')],1)
def split(v,t,key):
    """One vertex per (vertex, key of its triangle)."""
    c=np.stack([t[:,:3].reshape(-1),np.repeat(key,3)],1);u,inv=np.unique(c,axis=0,return_inverse=True);return v[u[:,0]],u[:,1],inv.reshape(-1,3)
def tight(I,n):
    """Vertices in the order the triangles use them: gzip and the graphics card both like it."""
    flat=I.reshape(-1);first=np.full(n,2**31,np.int64);np.minimum.at(first,flat,np.arange(len(flat)));order=np.argsort(first,kind='stable');back=np.empty(n,np.int64);back[order]=np.arange(n);return order,back[I]
def box16(p,lo,hi):return np.clip(np.round((p-lo)/np.maximum(hi-lo,1e-3)*65535),0,65535).astype('<u2')
def pieces(v,slot,I,lo,hi):
    order,I=tight(I,len(v));v=v[order];slot=slot[order]
    V=np.zeros(len(v),[('p','<u2',3),('s','u1',2),('n','i1',4),('c','u1',4),('u','<i2',2)])
    V['p']=box16(v[:,:3],lo,hi);V['s'][:,0]=slot;V['n']=fold(v[:,3:6]);V['c']=np.clip(np.round(v[:,6:10]*255),0,255).astype('u1');V['u']=np.clip(np.round(v[:,10:12]*1000),-32767,32767);return V,I
world={'rooms':[],'kinds':{},'spots':[],'lights':[],'models':{}}
d=json.loads((saved/'World/cecilia.json').read_text('utf-8'))
sees=[l.split() for l in (saved/'World/web/sees.txt').read_text().splitlines()] if (saved/'World/web/sees.txt').exists() else []
pool=Pool()
for k,r in enumerate(d['rooms']):
    v,t,size=raw(saved/'World/shell'/f"{r['name']}.room",14);v,s,I=split(v,t,t[:,3]);order,I=tight(I,len(v));v=v[order];s=s[order];lo,hi=v[:,:3].min(0),v[:,:3].max(0);span=max(1.,float(np.abs(v[:,10:12]).max()))
    V=np.zeros(len(v),[('p','<u2',3),('s','u1',2),('n','i1',4),('c','u1',4),('u','<i2',2),('m','<u2',2)])
    V['p']=box16(v[:,:3],lo,hi);V['s'][:,0]=s;V['n']=fold(v[:,3:6]);V['c']=np.clip(np.round(v[:,6:10]*255),0,255).astype('u1');V['u']=np.round(v[:,10:12]/span*32767);V['m']=np.clip(np.round(v[:,12:14]*65535),0,65535)
    # triangles by surface, so that glassy and plain ones can be told apart
    I=I[np.argsort(s[I[:,0]],kind='stable')];a=pool.add(V,I)
    world['rooms'].append({'name':r['name'],'lo':r['lo'],'hi':r['hi'],'open':r['open'],'a':[round(float(x),2) for x in lo],'b':[round(float(x),2) for x in hi],'uv':round(span,4),'v':a[0],'i':a[1],'n':int(I.size),'sees':[int(x) for x in sees[k]] if k<len(sees) else []})
    p=saved/'World/web'/f"{r['name']}.ppm"
    if p.exists():
        im=Image.open(p).convert('RGB');im.save(out/f"light_{r['name']}.webp",quality=91,method=5);world['rooms'][-1]['light']=im.width
print('rooms',pool.save('rooms')>>10,'kB raw')
pool=Pool();boxes=json.loads((root/'Art/World/Cecilia/scan_boxes.json').read_text('utf-8'));used=sorted({s[0] for s in d['spots']});number={}
# Our own furniture (Art/World/Kit/own_props.cpp) stands in for the photo scans, which are not in Git. Loot cases and bags are only needed here.
def source(n):
    n='s_rack_end_1' if n=='s_rack_end' else n;return n if (saved/'Kit'/f'{n}_0.kit').exists() else 'w_'+n
extra=[p.name[:-6] for p in sorted((saved/'Kit').glob('w_SM_*_0.kit'))]
for name in used+extra:
    files=[saved/'Kit'/f'{source(name)}_{k}.kit' for k in range(3)];files=[p for p in files if p.exists()]
    if not files:continue
    lv=[raw(p,12) for p in ([files[1],files[2]] if len(files)>2 else [files[-1],files[-1]])];p=np.concatenate([a[0][:,:3] for a in lv]);lo,hi=p.min(0),p.max(0);L=[]
    for v,t,_ in lv:
        v,s,I=split(v,t,t[:,3]);V,I=pieces(v,s,I,lo,hi);clear=np.isin(s[np.argsort(np.argsort(np.arange(len(s))))],(12,17)) if False else None
        glass=np.isin(V['s'][:,0][I[:,0]],(12,));I=np.concatenate([I[~glass],I[glass]]);a=pool.add(V,I);L.append([a[0],a[1],int((~glass).sum()*3),int(glass.sum()*3)])
    number[name]=len(world['kinds']);world['kinds'][name]={'lo':[round(float(x),2) for x in lo],'hi':[round(float(x),2) for x in hi],'lod':L}
print('pieces',pool.save('pieces')>>10,'kB raw,',len(number),'kinds')
lost={}
for s in d['spots']:
    if s[0] in number:world['spots'].append([number[s[0]],s[1]]+[round(x,2) for x in s[2:5]]+[round(x,4) for x in s[5:9]]+[round(x,3) for x in s[9:12]]+[s[12]])
    else:lost[s[0]]=lost.get(s[0],0)+1
for l in d['lights']:world['lights'].append([l[0],l[1]]+[round(float(x),3) for x in l[2:]])
world['sun']=d['sun'];world['surfaces']=[]
import re
for q in re.finditer(r'\{"(\w+)", "(\w+)", ([\d.]+)f, V\(([^)]*)\), ([\d.]+)f?, (\d), "(\w+)", ([\d.]+)f, V\(([^)]*)\), ([\d.]+)f?,',(root/'Art/World/Cecilia/surfaces.inl').read_text('utf-8')):
    v=lambda t:[float(x.strip().rstrip('f')) for x in t.split(',')];world['surfaces'].append({'name':q[1],'a':q[2],'sa':float(q[3]),'ta':v(q[4]),'ka':float(q[5]),'turn':int(q[6]),'b':q[7],'sb':float(q[8]),'tb':v(q[9]),'kb':float(q[10])})
assert len(world['surfaces'])==26,len(world['surfaces'])
# the project's own pictures: cloth, leather, enamel, wear, clouds, plaster, concrete, iron (Git LFS files; Saved/Maps when the clone has only pointers)
for n,size in (('Plaster_C',1024),('Plaster_S',1024),('Form_C',1024),('Form_S',1024),('Sheet_C',512),('Sheet_S',1024),('Enamel',1024),('Twill',1024),('Hide',1024),('Webbing',1024),('Wear',512),('Cloud',512)):
    p=next(q for q in (root/'Art/Milestone1/Maps'/f'T_{n}.png',saved/'Maps'/f'T_{n}.png') if q.exists() and q.stat().st_size>2000);im=Image.open(p)
    if im.width!=size:im=im.resize((size,size),Image.LANCZOS)
    im.save(out/((n if n.endswith(('_C','_S')) or n in ('Wear','Cloud') else n+'_S')+'.webp'),quality=88 if n.endswith('_C') else 90,method=5,exact=True)
# people, guns, machines: 28 bytes a vertex, with up to four joints by name
import mdl
world['models']=mdl.pack(root,saved,out,Pool,pieces,fold,box16,tight,split)
pr=saved/'World/web/probes.bin'
if pr.exists():
    b=pr.read_bytes();_,n=struct.unpack_from('<2i',b);at=8;parts=[];grid=[]
    for k in range(n):
        x,y,z=struct.unpack_from('<3i',b,at);box=struct.unpack_from('<6f',b,at+12);at+=36;c=x*y*z;q=np.frombuffer(b,'<f4',c*12,at).reshape(c,4,3);at+=c*48;q=np.concatenate([q,np.ones((c,4,1),'f4')],2)
        # one 3D picture per room: the four parts stacked upwards
        parts.append(q.transpose(1,0,2).astype('<f2').tobytes());grid.append([x,y,z]+[round(v,2) for v in box])
    keep('probes',planes(b''.join(parts),2))
    for k,g in enumerate(grid):world['rooms'][k]['grid']=g
keep('world',json.dumps(world,separators=(',',':')).encode())
print('without a model:',sum(lost.values()),'pieces of',len(lost),'kinds');total=sum(p.stat().st_size for p in out.rglob('*') if p.is_file());print(f'{total/1e6:.1f} MB in all')
