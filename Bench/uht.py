#!/usr/bin/env python3
"""Bench: does for the stand-in what Unreal's header tool does for the engine.
Reads the game's headers, writes <Name>.generated.h and one file with the bodies behind the remote calls.
It also refuses what the real tool refuses: a remote call that is neither Reliable nor Unreliable, one that returns a value,
a class body without GENERATED_BODY, a replicated property nobody registers, a generated include that is not the last one."""
import re,sys,pathlib
def put(f,t):
    if not f.exists() or f.read_text()!=t:f.write_text(t)
src,out=map(pathlib.Path,sys.argv[1:3]);out.mkdir(parents=True,exist_ok=True)
bad=[];bodies=['#include "bench.h"'];saves=[]
def strip(t):
    t=re.sub(r'/\*.*?\*/',lambda m:re.sub(r'[^\n]',' ',m.group()),t,flags=re.S)
    return re.sub(r'//[^\n]*',lambda m:' '*len(m.group()),t)
def close(t,i,a='(',b=')'):
    d=0
    while True:
        if t[i]==a:d+=1
        if t[i]==b:
            d-=1
            if not d:return i
        i+=1
def split(a):
    r=[];d=0;c=''
    for ch in a:
        if ch in '<([{':d+=1
        if ch in '>)]}':d-=1
        if ch==',' and not d:r.append(c);c=''
        else:c+=ch
    if c.strip():r.append(c)
    return [x.strip() for x in r]
heads=[h for h in sorted(src.glob('*.h')) if '.generated.h' in h.read_text(encoding='utf-8-sig')]
sources=''.join(strip(p.read_text(encoding='utf-8-sig')) for p in list(src.glob('*.cpp'))+list(src.glob('*.inl')))
for h in heads:
    raw=h.read_text(encoding='utf-8-sig');t=strip(raw);name=h.stem;fid='FID_'+name;lines=[]
    inc=re.findall(r'#include\s+"([^"]+)"',t)
    if inc[-1]!=name+'.generated.h':bad.append(f'{h.name}: {name}.generated.h must be the last include')
    bodies.append(f'#include "{h.name}"')
    for m in re.finditer(r'\bUSTRUCT\s*\(',t):
        e=close(t,t.index('(',m.start()));k=re.search(r'struct\s+(?:\w+_API\s+)?(\w+)\s*(?:final\s*)?(?::[^{]*)?\{',t[e:]);g=t.index('GENERATED',e+k.end());ln=t.count('\n',0,g)+1;lines.append(f'#define {fid}_{ln}_GENERATED_BODY')
    for m in re.finditer(r'\bUCLASS\s*\(',t):
        e=close(t,t.index('(',m.start()));k=re.search(r'class\s+(?:\w+_API\s+)?(\w+)\s*(?:final\s*)?:\s*public\s+(\w+)[^{]*\{',t[e:])
        if not k:bad.append(f'{h.name}: a UCLASS without a class after it');continue
        cls,base=k.group(1),k.group(2);a=e+k.end()-1;b=close(t,a,'{','}');body=t[a:b]
        g=body.find('GENERATED_BODY')
        if g<0:bad.append(f'{cls}: no GENERATED_BODY()');continue
        ln=t.count('\n',0,a+g)+1;decl=[]
        for f in re.finditer(r'\bUFUNCTION\s*\(',body):
            fe=close(body,body.index('(',f.start()));spec=[x.split('=')[0].strip() for x in split(body[body.index('(',f.start())+1:fe])]
            d=re.match(r'\s*((?:virtual\s+|static\s+|FORCEINLINE\s+)*)([\w:<>*&\s,]+?[\s*&])(\w+)\s*\(',body[fe+1:])
            if not d:bad.append(f'{cls}: cannot read the function after UFUNCTION near "{body[fe+1:fe+60].strip()}"');continue
            fn=d.group(3);ret=d.group(2).strip();p0=fe+1+d.end()-1;p1=close(body,p0);args=split(body[p0+1:p1]);kind=[x for x in spec if x in('Server','Client','NetMulticast')]
            if not kind:continue
            if ret!='void':bad.append(f'{cls}::{fn}: a remote call must return void')
            if not({'Reliable','Unreliable'}&set(spec)):bad.append(f'{cls}::{fn}: Reliable or Unreliable is missing')
            clean=[re.sub(r'\s*=.*$','',x) for x in args]
            for x in clean:
                if re.search(r'\b(FString|TArray\s*<[^>]*>)\s+\w+$',x) and '&' not in x:bad.append(f'{cls}::{fn}: pass {x} by const reference')
                if re.search(r'\bTMap|\bTSet',x):bad.append(f'{cls}::{fn}: maps and sets cannot be sent')
                if '&' in x and 'const' not in x:bad.append(f'{cls}::{fn}: {x} would be an out parameter, remote calls have none')
            names=[re.search(r'(\w+)\s*(?:\[[^\]]*\])?$',x).group(1) for x in clean]
            if not re.search(rf'\b{cls}::{fn}_Implementation\s*\(',sources) and f'{fn}_Implementation' not in body:bad.append(f'{cls}::{fn}: no {fn}_Implementation anywhere')
            decl.append(f'virtual void {fn}_Implementation({", ".join(clean)});')
            bodies.append(f'void {cls}::{fn}({", ".join(clean)}){{Bench::Call(this,"{fn}",\'{kind[0][0]}\');{fn}_Implementation({", ".join(names)});}}')
        fields=[];net=[]
        for f in re.finditer(r'\bUPROPERTY\s*\(',body):
            fe=close(body,body.index('(',f.start()));spec=body[body.index('(',f.start())+1:fe];end=fe+1;q=0
            while body[end]!=';' or q:
                q+=body[end] in '{(';q-=body[end] in '})';end+=1
            d=re.sub(r'\{.*\}$|=.*$','',body[fe+1:end],flags=re.S).strip();n=re.search(r'(\w+)\s*(?:\[[^\]]*\])?(?:\s*:\s*\d+)?$',d)
            if not n:bad.append(f'{cls}: cannot read the property "{d[:60]}"');continue
            fields.append(n.group(1))
            if 'Replicated' in spec:net.append(n.group(1))
            u=re.search(r'ReplicatedUsing\s*=\s*(\w+)',spec)
            if u and not re.search(rf'UFUNCTION\s*\([^)]*\)\s*void\s+{u.group(1)}\s*\(',body):bad.append(f'{cls}::{n.group(1)}: {u.group(1)} must be a UFUNCTION')
        reg=re.search(rf'void\s+{cls}::GetLifetimeReplicatedProps\s*\([^)]*\)\s*const\s*\{{(.*?)\n\}}|void\s+{cls}::GetLifetimeReplicatedProps[^\n]*',sources,re.S);regs=set(re.findall(r'DOREPLIFETIME\w*\s*\(\s*\w+\s*,\s*(\w+)',reg.group() if reg else ''))
        regs|=set(x for r in re.findall(rf'#define\s+\w+\(\w+\)\s*DOREPLIFETIME\w*\(\s*{cls}[^\n]*',sources) for x in [])
        mac=re.findall(r'#define\s+(\w+)\((\w+)\)\s*DOREPLIFETIME\w*\s*\(',sources)
        for m2,_ in mac:regs|=set(re.findall(rf'\b{m2}\s*\(\s*(\w+)\s*\)',reg.group() if reg else ''))
        for n in net:
            if n not in regs:bad.append(f'{cls}::{n} is Replicated but never registered with DOREPLIFETIME')
        for n in regs-set(net):bad.append(f'{cls}::{n} is registered but not marked Replicated')
        if net and not re.search(r'GetLifetimeReplicatedProps',body):bad.append(f'{cls}: replicated properties but no GetLifetimeReplicatedProps')
        extra=''
        if base in('UWorldSubsystem','UTickableWorldSubsystem'):bodies.append(f'static Bench::Sub Sub_{cls}([]{{return {cls}::StaticClass();}});')
        if base=='USaveGame':
            extra='void Fields_(Bench::Tags& Ar) override; ';bodies.append(f'void {cls}::Fields_(Bench::Tags& Ar){{'+''.join(f'Ar("{n}",{n});' for n in fields)+'}');saves.append(cls)
        lines.append(f'#define {fid}_{ln}_GENERATED_BODY public: typedef {base} Super; typedef {cls} ThisClass; static UClass* StaticClass(){{static UClass* C=Bench::MakeClass<{cls}>(TEXT("{cls}"),{base}::StaticClass());return C;}} {extra}{" ".join(decl)} private:')
    put(out/f'{name}.generated.h','#pragma once\n#undef CURRENT_FILE_ID\n#define CURRENT_FILE_ID '+fid+'\n'+'\n'.join(lines)+'\n')
bodies.append('UClass* Bench::SaveClass(const TCHAR* N){const FString S(N);'+''.join(f'if(S==TEXT("{c}"))return {c}::StaticClass();' for c in saves)+'return nullptr;}')
put(out/'bodies.cpp','\n'.join(bodies)+'\n')
for b in bad:print('HEADER',b)
sys.exit(bool(bad))
