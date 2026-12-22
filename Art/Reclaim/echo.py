"""Spliced stereo recordings for the launch cup and overhead pop. No synthesized notes."""
from pathlib import Path
here=Path(__file__).resolve().parent
prev=here.parent/'Works'/'reports.py'
ns={'__file__':str(prev)}
exec(prev.read_text('utf-8-sig').split('tones=[]')[0],ns)
globals().update({k:v for k,v in ns.items()if not k.startswith('_')})
takes=[]
for j,(k,t) in enumerate([('N_30',1696),('K_22',842),('N_26',786),('N_30',4961)]):
 # A short low pressure release followed by a click from the firing mechanism.
 cup=voice(k,t,.44,.683+j*.017,55,1650,1.68,-.12,217)
 strike=voice('P_18',[1230,3661,7536,11720][j],.042,1.03,330,9300,-.16,.16,12)
 takes.append(printmix(combine(release(cup,3.,4.),strike,-6.8,112),1.05))
for j,(k,t) in enumerate([('C_31',356),('U_19',2614),('C_27',1100),('U_19',8016)]):
 crack=voice(k,t,.19,1.17-j*.024,190,13800,-.31,.13,115)
 air=voice('P_30',[968,4387,8242,11421][j],1.58,.794,87,7600,.56,-.06,650)
 body=voice('U_14',[3577,6755,10210,13291][j],.24,.847,74,1380,.79,-.31,143)
 x=np.zeros_like(air)
 x=combine(x,crack,0,0)
 x=combine(x,body,-2.55,213)
 x=combine(x,release(air,14,1.83),-14.5,3070+j*103)
 x=space(x,j,-9.3,5550-j*117,.826)
 takes.append(printmix(x,1.25))
out=here.parents[1]/'Content/FieldTakes/Resonance.dwpcm'
with out.open('wb') as f:
 f.write(struct.pack('<4sI',b'WRK1',len(takes)))
 for x in takes:f.write(struct.pack('<I',len(x)));f.write(np.rint(32767*x).astype('<i2').tobytes())
print(len(takes),out.stat().st_size)
