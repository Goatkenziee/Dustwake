"""Writes Source/Dustwake/ForgedMarks.inl: where every moving part of a gun sits, what it moves along and how far.
The numbers come from the data sheets the workshop leaves beside its models (Saved/Forge/<set>/info.json).
A part that sits on the gun more than once, like the vents of the OXIDE, gets a line for every seat.
Bench/later.txt gets the names of all the models, so that the bench and the browser know what the PC will have.
    python3 Art/Milestone1/forged.py"""
import json,pathlib,sys
sys.path.insert(0,str(pathlib.Path(__file__).resolve().parent));import tailor
root=pathlib.Path(__file__).resolve().parents[2]
SETS=['cinder','vespers','knell','timmy','wren','rush','oxide','shrike','tocsin','litany','prism','vigil','harrow','compline','arms','meds']     # arms: the winch on the forearm. Its chain leaves at Eject. meds: what is in the satchel
def quat(x,y,z):
    """Axes to a quaternion, x y z w."""
    m=[[x[0],y[0],z[0]],[x[1],y[1],z[1]],[x[2],y[2],z[2]]];t=m[0][0]+m[1][1]+m[2][2]
    if t>0:s=.5/(t+1)**.5;q=[(m[2][1]-m[1][2])*s,(m[0][2]-m[2][0])*s,(m[1][0]-m[0][1])*s,.25/s]
    else:
        i=max(range(3),key=lambda k:m[k][k]);j=(i+1)%3;k=(i+2)%3;s=2*(1+m[i][i]-m[j][j]-m[k][k])**.5;q=[0]*4;q[i]=.25*s;q[j]=(m[j][i]+m[i][j])/s;q[k]=(m[k][i]+m[i][k])/s;q[3]=(m[k][j]-m[j][k])/s
    return q
n=lambda v:('%.4f'%v).rstrip('0').rstrip('.').replace('-0.','-.').lstrip('0') or '0'
f=lambda v:','.join('0' if abs(a)<5e-5 else n(a) for a in v)
out=['// Written by Art/Milestone1/forged.py from the data sheets of the workshop. Change the gun, not this table.'];rows=[]
for s in SETS:
    p=root/'Saved/Forge'/s/'info.json'
    if not p.exists():continue
    d=json.loads(p.read_text());name=s.capitalize();parts=[]
    for k,a in d['parts'].items():
        if s=='arms' and k in ('claw','talon'):a=dict(a,at=d['cradle' if k=='claw' else 'hinge'],seats=None)      # made beside the arm, used at the winch
        for q in a.get('seats') or [a]:parts.append('{TEXT("%s"),FVector(%s),FQuat(%s),FVector(%s),%sf,%sf}'%(k.capitalize(),f(q['at']),f(quat(q['x'],q['y'],q['z'])),f(a['axis']),'%.3f'%a['travel'],'%.2f'%a['angle']))
    out.append('static const FPart %sParts[]={\n    %s};'%(name,',\n    '.join(parts)))
    rows.append('{TEXT("%s"),FLinearColor(%sf),FVector(%s),FVector(%s),FVector(%s),%sParts,%d}'%(name,'f,'.join('%.3f'%c for c in d.get('flame',[1,.4,.07])),f(d.get('eject_at') or d['mouth']),f(d.get('eject_toward') or [1,0,0]),f(d.get('bolt_knob') or [0,0,0]),name,len(parts)))
out.append('static const FSet Sets[]={\n    %s};\n'%',\n    '.join(rows));(root/'Source/Dustwake/ForgedMarks.inl').write_text('\n'.join(out),'utf-8',newline='\n');print(len(rows),'sets')
tailor.cut('courier')                                         # one body out of the workshop, ten parts in the game
import seats;seats.write()                                    # where a badge is worn on them
later=root/'Bench/later.txt';keep=[l for l in later.read_text('utf-8').splitlines() if not l.startswith('World/Forge/')]
for s in SETS+['courier','plates','host','stoker','vielle','kettle','diapason']:         # people are all cloth: nothing in them moves by itself. The machines hang themselves together
    p=root/'Saved/Forge'/s/'info.json'
    if not p.exists():continue
    for k,a in json.loads(p.read_text())['parts'].items():
        keep.append('World/Forge/%s_%s_%s'%('SK' if (p.parent/(k+'_0.fms')).exists() else 'SM',s.capitalize(),k.capitalize()))
        if s=='vielle':keep.append(keep[-1]+'_L')               # what she has on both sides, she has twice
keep+=['World/Forge/IES_Torch','World/Forge/M_Badge']         # the reflector of the shoulder lamp and the enamel of the badges, forge.py makes both
later.write_text('\n'.join(keep)+'\n','utf-8',newline='\n')
