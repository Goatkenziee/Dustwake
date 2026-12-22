"""Original shot edits. Uses the same licensed source sessions as Works, at 48 kHz stereo."""
from pathlib import Path
here=Path(__file__).resolve().parent
prev=here.parent/'Works'/'reports.py'
ns={'__file__':str(prev)}
exec(prev.read_text('utf-8-sig').split('tones=[]')[0],ns)
globals().update({k:v for k,v in ns.items()if not k.startswith('_')})
takes=[]
# A cut edge layered over a broad, shorter low-mid report. No duplicate attack on release.
for j,ms in enumerate([1230,1303,3661,3712,7536,7586,11720,11768]):
 y=voice('P_18',ms,.050,.885,93,15700,.55,.08,11)
 k,t=[('P_30',968),('G_20',347),('P_30',4387),('G_20',5266),('P_30',8242),('P_30',11421),('P_30',15090),('P_16',13109)][j]
 x=voice(k,t,.535,.91,52,3500,1.41,.03,245)
 takes.append(printmix(combine(release(x,5.,4.7)*.83,y,-1.2,6),1.38))
# OXIDE has a single unhurried report and a broad, asymmetric outdoor return.
for j,(k,t) in enumerate([('U_14',3577),('W_29',5664),('E_25',523),('E_25',4030),('U_14',10210),('U_14',6755),('U_14',13291),('W_29',577)]):
 x=voice(k,t,1.46,.786,48,12400,1.23,-.09,570)
 thud=voice('N_30',[1696,4961][j%2],.126,.74,47,840,.95,0,60)
 x=combine(x,thud,-7.7,204)
 x=space(release(x,10.5,1.71),j,-11.7,2480,.803)
 takes.append(printmix(x,1.49))
out=here.parents[1]/'Content/FieldTakes/Switchyard.dwpcm'
with out.open('wb') as f:
 f.write(struct.pack('<4sI',b'WRK1',len(takes)))
 for x in takes:f.write(struct.pack('<I',len(x)));f.write(np.rint(32767*x).astype('<i2').tobytes())
print(len(takes),out.stat().st_size)
