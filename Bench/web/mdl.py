"""The models of the page: guns and machines from the Atelier (.mdl), people with joints."""
import re,struct
import numpy as np
SLOTS=19
def read(p):
    b=p.read_bytes();_,n,m,bones=struct.unpack_from('<4i',b);at=16;names=[]
    for i in range(bones):names.append(b[at:at+32].split(b'\0')[0].decode());at+=32
    v=np.frombuffer(b,np.dtype([('p','<f4',3),('n','<f4',3),('c','<f4',4),('b','<i4',4),('w','<f4',4)]),n,at);at+=n*72;t=np.frombuffer(b,'<i4',m*4,at).reshape(m,4);return v,t,names
def joints(root):
    """Joint names in the order of the stand-in's skeleton."""
    import subprocess,tempfile,os
    exe=root/'Saved/Web/joints';src='#include "%s"\n#include <cstdio>\nint main(){for(auto& j:Own::joints())puts(j.name.c_str());}'%(root/'Bench/bones.inl');subprocess.run(['g++','-std=c++20','-x','c++','-','-o',str(exe)],input=src.encode(),check=True);return subprocess.run([str(exe)],capture_output=True,text=True).stdout.split()
NAMES={'courier':'SK_Courier','sleeves':'SK_Sleeves','host':'SK_Host','stoker':'SK_Stoker','gun_bolt':'SM_GunBolt','gun_relay':'SM_GunRelay','gun_jewel':'SM_GunJewel'}
def title(n):
    if n in NAMES:return NAMES[n]
    return 'SM_'+''.join(w[:1].upper()+w[1:] for w in n.split('_'))
def pack(root,saved,out,Pool,pieces,fold,box16,tight,split):
    pool=Pool();o={};order={n:i for i,n in enumerate(joints(root))};D=np.dtype([('p','<u2',3),('s','u1',2),('n','i1',4),('c','u1',4),('b','u1',4),('w','u1',4)])
    found=sorted({re.sub(r'_[012]$','',p.stem) for p in (saved/'Atelier').glob('*_[012].mdl')})
    # the guns of the first art stay at home as soon as the forge has made new ones
    if all((saved/'Forge'/s/'E.png').exists() for s in ('cinder','vespers','knell','timmy','wren','rush','oxide')):found=[n for n in found if not re.match(r'mag_|gun_(cinder|vespers|knell|timmy|wren|rush|oxide|bolt|jewel|relay)$',n)]
    for name in found:
        files=[p for p in (saved/'Atelier'/f'{name}_{k}.mdl' for k in range(3)) if p.exists()];lv=[read(p) for p in files];P=np.concatenate([a[0]['p'] for a in lv]);lo,hi=P.min(0),P.max(0);L=[]
        for v,t,names in lv:
            ink=t[:,3]//16 if t[:,3].max()>=SLOTS else t[:,3]
            v,s,I=split(v,t,ink);order2,I=tight(I,len(v));v=v[order2];s=s[order2];V=np.zeros(len(v),D);V['p']=box16(v['p'],lo,hi);V['s'][:,0]=s;V['n']=fold(v['n']);V['c']=np.clip(np.round(v['c']*255),0,255).astype('u1')
            if names:
                m=np.array([order.get(n,0) for n in names]+[0]);V['b']=m[np.clip(v['b'],0,len(names))];w=v['w']/np.maximum(v['w'].sum(1,keepdims=True),1e-6);q=np.round(w*255).astype(int);q[:,0]+=255-q.sum(1);V['w']=np.clip(q,0,255)
            I=I[np.argsort(s[I[:,0]],kind='stable')];a=pool.add(V,I);L.append([a[0],a[1],int(I.size)])
        o[title(name)]={'lo':[round(float(x),3) for x in lo],'hi':[round(float(x),3) for x in hi],'lod':L,'skin':bool(lv[0][2]),'slots':sorted({int(x) for x in np.unique(lv[0][1][:,3])})}
    print('models',pool.save('models')>>10,'kB raw,',len(o),'models');return o
