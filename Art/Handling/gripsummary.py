from pathlib import Path
import sys,re,numpy as np
from collections import defaultdict
w=Path(__file__).resolve().parents[3]/"Production"
def grip(file):
 txt=(w/(file+'.log')).read_text('utf8',errors='replace')
 out=defaultdict(list)
 for f,side,err,aim,load,roll in re.findall(r'\[\s*(\d+)\]LogTemp: Display: BIND side=(\d) error=([\d.]+) aim=([\d.]+) load=([\d.]+) roll=([\d.]+)',txt):
  f=int(f)
  if not 26<=f<=462:continue
  state=('roll' if float(roll)>0 else 'reload' if float(load)>0 else 'ads' if float(aim)>.5 else 'clip' if 335<=f<=357 else 'slide' if 135<=f<163 else 'rest')
  out[state,side].append((float(err),f))
 return out
if __name__=='__main__':
 for (state,side),lst in sorted(grip(sys.argv[1]).items()):print(state,side,len(lst),max(lst),sum(x>.1 for x,t in lst))

