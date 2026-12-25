"""Which sounds of our bank does the game never play? The tests heard_guns, heard_hands, heard_machines and heard_ways (Bench/tests/heard.cpp)
write down every take that began; this puts the lists together: python3 Bench/heard.py"""
import pathlib,re,sys
root=pathlib.Path(__file__).resolve().parents[1]
sets=[(n,int(a),int(c)) for n,a,c in re.findall(r'constexpr FSet (\w+)\{(\d+),(\d+)\}',(root/'Source/Dustwake/Takes.h').read_text())]
times={}
files=sorted((root/'Saved/Bench/heard').glob('*.txt'))
if len(files)<4:sys.exit('run the tests heard_guns, heard_hands, heard_machines and heard_ways first')
for f in files:
    for line in f.read_text().split('\n'):
        if line:i,n=map(int,line.split());times[i]=times.get(i,0)+n
code=' '.join(p.read_text(errors='ignore') for p in (root/'Source/Dustwake').glob('*') if p.suffix in('.cpp','.h','.inl') and p.name!='Takes.h')
mute=[(n,bool(re.search(rf'\b{n}\b',code))) for n,a,c in sets if not any(times.get(i) for i in range(a,a+c))]
total=sum(c for _,_,c in sets)
print(f'{len(sets)} groups, {total} takes; begun in the tests: {len(sets)-len(mute)} groups, {sum(1 for i in range(total) if times.get(i))} takes')
print('named in the code, but not heard here:',' '.join(n for n,known in mute if known) or 'none')
print('the game never asks for:',' '.join(n for n,known in mute if not known) or 'none')
