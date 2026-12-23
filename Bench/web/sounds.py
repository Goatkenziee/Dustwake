#!/usr/bin/env python3
"""Packs the game's sound banks for the page: every bank becomes one MP3 with a click at the start, because every browser adds its own
silence in front, plus the list of its takes. main.js turns them back into the .dwpcm files the game reads."""
import json,pathlib,struct,subprocess,sys
import numpy as np
root=pathlib.Path(__file__).resolve().parents[2];out=root/'Saved/Web/page/data';RATE=48000;GAP=1200;LEAD=9600
HEAD={'Wren':3,'Choir':3,'Hunt':2,'Studio':2,'Feel':2,'Weather':1,'Works':2,'Switchyard':2,'Resonance':2,'Foundry':3}  # whole numbers in front of the takes
WHERE={'Wren':'Content/Performances/Wren.dwpcm'}
def takes(b,head):
    at=head*4;o=[]
    while at<len(b):n,=struct.unpack_from('<I',b,at);at+=4;o.append(np.frombuffer(b,'<i2',n*2,at).reshape(n,2));at+=n*4
    assert at==len(b);return o
def pack(name,rate):
    want=root/WHERE.get(name,f'Content/FieldTakes/{name}.dwpcm');f=next(p for p in (want,root/f'Saved/Banks/{name}.dwpcm') if p.exists() and p.stat().st_size>2000);b=f.read_bytes();h=HEAD[name];T=takes(b,h)
    lead=np.zeros((LEAD,2),'<i2');lead[4800:4803]=(24000,24000);parts=[lead];lens=[]
    for t in T:parts+=[t,np.zeros((GAP,2),'<i2')];lens.append(len(t))
    raw=np.concatenate(parts).tobytes();p=out/f'{name}.mp3';subprocess.run(['ffmpeg','-v','error','-y','-f','s16le','-ar',str(RATE),'-ac','2','-i','-','-c:a','libmp3lame','-b:a',f'{rate}k','-joint_stereo','1',str(p)],input=raw,check=True)
    return {'name':name,'file':WHERE.get(name,f'Content/FieldTakes/{name}.dwpcm'),'head':list(struct.unpack_from(f'<{h}I',b)),'takes':lens,'gap':GAP,'lead':LEAD,'click':4800,'bytes':p.stat().st_size}
names=sys.argv[1:] or ['Wren','Choir','Hunt','Studio','Feel','Weather','Works','Switchyard','Resonance']
J=out/'sounds.json';old={b['name']:b for b in json.loads(J.read_text())} if J.exists() else {}
for n in names:old[n]=pack(n,80 if n in ('Weather','Choir') else 96);print(n,len(old[n]['takes']),'takes',old[n]['bytes']>>10,'kB')
J.write_text(json.dumps(list(old.values()),separators=(',',':')));print(sum(b['bytes'] for b in old.values())>>10,'kB in all')
