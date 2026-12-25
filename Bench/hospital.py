#!/usr/bin/env python3
"""Bench: packs the hospital as its generator built it, so that the tests can walk through the real walls, stairs and furniture.
Reads Saved/World/cecilia.json, the rooms in Saved/World/shell and the pieces in Saved/Kit. Writes Saved/Bench/cecilia.soup.
Rooms and pieces collide with their own triangles, as they do in the Unreal map (Art/World/world.py). Scanned furniture takes the middle one of the
three levels the page draws (Bench/web/scans.py); without the scans a box stands there."""
import array,json,pathlib,re,struct,sys
root=pathlib.Path(__file__).resolve().parents[1];saved=root/'Saved';out=saved/'Bench/cecilia.soup'
level=saved/'World/cecilia.json'
if not level.exists():sys.exit('no hospital here: run  bash Art/World/Cecilia/cecilia.sh export  and  build  first')
text=(root/'Art/World/world.py').read_text('utf-8')
def names(k):
    a=text.index(f'\n{k} = (')+len(k)+4;b=text.index('\n',a);return eval(text[a:b])
soft,small=names('SOFT'),names('SMALL')
def mesh(path,stride):
    b=path.read_bytes();_,points,faces,_=struct.unpack_from('<4i',b);f=array.array('f');f.frombytes(b[16:16+points*stride*4]);t=array.array('i');t.frombytes(b[16+points*stride*4:16+points*stride*4+faces*16])
    return f,t,stride,faces
def triangles(m,s=(1,1,1)):
    f,t,k,n=m;o=array.array('f')
    for i in range(n):
        for c in range(3):
            p=t[i*4+c]*k;o.extend((f[p]*s[0],f[p+1]*s[1],f[p+2]*s[2]))
    return o
def box(b,s=(1,1,1)):
    lo,hi=b[:3],b[3:];c=[[(hi if i>>a&1 else lo)[a]*s[a] for a in range(3)] for i in range(8)];o=array.array('f')
    for q in ((0,1,3,2),(4,6,7,5),(0,4,5,1),(2,3,7,6),(0,2,6,4),(1,5,7,3)):
        for a,b_,d in ((0,1,2),(0,2,3)):
            for v in (q[a],q[b_],q[d]):o.extend(c[v])
    return o
d=json.loads(level.read_text('utf-8'));boxes=json.loads((root/'Art/World/Cecilia/scan_boxes.json').read_text('utf-8'))
meshes=[];index={};stand=[];missing={}
for r in d['rooms']:
    meshes.append((r['name'],triangles(mesh(saved/'World/shell'/f"{r['name']}.room",14))));stand.append((len(meshes)-1,1,(0,0,0),(0,0,0,1)))
cache={};real=json.loads((saved/'World/scan/pieces.json').read_text('utf-8')) if (saved/'World/scan/pieces.json').exists() else {}
for s in d['spots']:
    piece,at,q,scale,on=s[0],s[2:5],s[5:9],tuple(round(v,3) for v in s[9:12]),s[12]
    key=(piece,scale)
    if key not in index:
        scan=saved/'Web/slim'/f'{piece}_1.kit';kit=[scan] if scan.exists() and piece in real else [p for p in (saved/'Kit'/f'{piece}_{k}.kit' for k in range(3)) if p.exists()]
        if kit:
            if piece not in cache:cache[piece]=mesh(kit[min(1,len(kit)-1)],12)
            t=triangles(cache[piece],scale)
        elif piece in boxes:t=box(boxes[piece],scale)
        else:missing[piece]=missing.get(piece,0)+1;index[key]=-1;continue
        index[key]=len(meshes);meshes.append((piece,t))
    if index[key]<0:missing[piece]=missing.get(piece,0)+1;continue
    solid=not piece.startswith(soft) and piece not in small
    stand.append((index[key],(1 if solid else 0)|(2 if on==2 else 0),at,q))
with open(out,'wb') as f:
    f.write(struct.pack('<4i',0x50554F53,len(meshes),len(stand),len(d['lights'])))
    for n,t in meshes:
        b=n.encode();f.write(struct.pack('<i',len(b)));f.write(b);f.write(struct.pack('<i',len(t)//9));f.write(t.tobytes())
    for m,k,at,q in stand:f.write(struct.pack('<2i7d',m,k,*at,*q))
    for l in d['lights']:f.write(struct.pack('<i5d',int(l[16]),*l[2:5],l[14],l[15]))
print(f'{len(meshes)} shapes, {len(stand)} pieces, {sum(len(t)//9 for _,t in meshes)} triangles, not modelled yet: {sum(missing.values())} pieces of {len(missing)} kinds')
