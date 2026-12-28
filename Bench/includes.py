#!/usr/bin/env python3
"""Bench: every .cpp must reach, through its own includes, the header of every engine type it uses.
Dustwake builds without unity files, so a missing include compiles nowhere else first. headers.txt says which header brings what."""
import re,sys,pathlib
here=pathlib.Path(__file__).parent;src=pathlib.Path(sys.argv[1]);brings={};leads={};home={}
for l in (here/'headers.txt').read_text().splitlines():
    l=l.split('#')[0].strip()
    if not l:continue
    f,r=[x.strip() for x in l.split('=')];r,_,more=r.partition('>');brings[f]=set(r.split());leads[f]=set(more.split())
for f,t in brings.items():
    for x in t:home.setdefault(x,set()).add(f)
# What the engine's own base headers already pull in for a class that is only pointed at or for simple structs.
FREE={'CoreMinimal.h'}|{'Engine/EngineTypes.h'}
def clean(p):
    t=p.read_text(encoding='utf-8-sig');t=re.sub(r'/\*.*?\*/','',t,flags=re.S);return re.sub(r'//[^\n]*','',t)
text={p.name:clean(p) for p in src.iterdir() if p.suffix in('.h','.cpp','.inl')}
def reach(f,seen):
    if f in seen:return
    seen.add(f)
    for g in re.findall(r'#include\s+"([^"]+)"',text[f]) if f in text else leads.get(f,()):reach(g,seen)
REACHED={'GetPlayerState':'APlayerState'}
bad=[]
for f in sorted(text):
    for g in re.findall(r'#include\s+"([^"]+)"',text[f]):
        if g not in text and g not in brings and not g.endswith('.generated.h'):bad.append(f'{f}: {g} is not in headers.txt. Is it a real engine header?')
for f in sorted(x for x in text if x.endswith('.cpp')):
    seen=set();reach(f,seen);used='\n'.join(text[g] for g in seen if g in text)
    # A class only named with a star behind it, or declared ahead, needs no header.
    for t,h in sorted(home.items()):
        if h&(seen|FREE):continue
        hits=[m for m in re.finditer(rf'\b{re.escape(t)}\b',used) if not re.search(r'\b(class|struct)\s*$',used[:m.start()][-12:])]
        need=[m for m in hits if not re.match(r'\s*\*\s*(const\s*)?[\w,;)=>{]',used[m.end():m.end()+24]) or re.match(r'\s*\*\s*>?\s*\w*\s*=\s*(NewObject|Cast|LoadObject)',used[m.end():m.end()+60])]
        need=[m for m in need if not re.match(r'\s*[,>]',used[m.end():m.end()+4]) or 'NewObject<' in used[m.start()-12:m.start()] or 'Cast<' in used[m.start()-8:m.start()] or 'LoadObject<' in used[m.start()-14:m.start()] or 'TActorIterator<' in used[m.start()-18:m.start()]]
        # Announced ahead (struct T;), it can also be handed on by reference.
        if re.search(rf'\b(class|struct)\s+{re.escape(t)}\s*;',used):need=[m for m in need if not re.match(r'\s*&',used[m.end():m.end()+3])]
        if need:bad.append(f'{f}: uses {t} but never includes {" or ".join(sorted(h))}')
    # Classes the engine only announces, reached through a function: the name of the class stands nowhere in our text.
    for call,t in REACHED.items():
        if not home.get(t,set())&seen and re.search(rf'\b{call}\s*(<[^>]*>)?\(\)\s*->',used):bad.append(f'{f}: reaches into {t} through {call}() but never includes {" or ".join(sorted(home[t]))}')
for b in bad:print('INCLUDE',b)
print(f'includes: {len([x for x in text if x.endswith(".cpp")])} files, {len(bad)} missing');sys.exit(bool(bad))
