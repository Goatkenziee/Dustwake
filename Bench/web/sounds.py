#!/usr/bin/env python3
"""Packs the game's sounds for the page: python3 Bench/web/sounds.py [kbit/s]
The bank (Content/FieldTakes/Foundry.dwpcm, built by Art/Milestone1/Sound/build.sh all) becomes a few MP3 files of about a minute, because a browser
that decodes eleven minutes in one go needs 260 MB for it. Each piece starts with a click: every browser adds its own silence in front, and the click
tells how much. sound.js puts the takes back together in the form the game reads."""
import json,pathlib,struct,subprocess,sys
import numpy as np
root=pathlib.Path(__file__).resolve().parents[2];out=root/'Saved/Web/page/data';RATE=48000;GAP=1200;LEAD=9600;CLICK=4800;PIECE=60*RATE
kbit=int(sys.argv[1]) if len(sys.argv)>1 else 96
b=(root/'Content/FieldTakes/Foundry.dwpcm').read_bytes();magic,rate,count=struct.unpack_from('<3I',b);assert magic==0x31594446 and rate==RATE,'not the bank this was written for'
at=12;T=[]
for _ in range(count):n,=struct.unpack_from('<I',b,at);at+=4;T.append(np.frombuffer(b,'<i2',n*2,at).reshape(n,2));at+=n*4
assert at==len(b)
for f in out.glob('*.mp3'):f.unlink()
lead=np.zeros((LEAD,2),'<i2');lead[CLICK:CLICK+3]=24000;parts=[];first=0
while first<count:
    chunk=[lead];n=first;size=0
    while n<count and (size==0 or size+len(T[n])<PIECE):chunk+=[T[n],np.zeros((GAP,2),'<i2')];size+=len(T[n])+GAP;n+=1
    name=f'takes{len(parts)}.mp3';subprocess.run(['ffmpeg','-v','error','-y','-f','s16le','-ar',str(RATE),'-ac','2','-i','-','-c:a','libmp3lame','-b:a',f'{kbit}k','-joint_stereo','1',str(out/name)],input=np.concatenate(chunk).tobytes(),check=True)
    parts.append({'file':name,'first':first,'count':n-first,'bytes':(out/name).stat().st_size});first=n
(out/'sounds.json').write_text(json.dumps({'rate':RATE,'gap':GAP,'lead':LEAD,'click':CLICK,'takes':[len(t) for t in T],'parts':parts},separators=(',',':')))
print(f'{count} takes, {sum(map(len,T))/RATE:.0f} s in {len(parts)} pieces, {sum(p["bytes"] for p in parts)>>10} kB')
