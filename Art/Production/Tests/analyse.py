from pathlib import Path
import re,sys
for f in (Path(__file__).resolve().parents[4]/"Production").glob(sys.argv[1]+'.log'):
 text=f.read_text('utf-8',errors='replace').splitlines()
 rows=[]
 for l in text:
  a=re.search(r'(\d\d)\.(\d\d):(\d\d\d)\]\[\s*(\d+)\]',l)
  if not a:continue
  m,s,q,id=map(int,a.groups())
  rows.append((m*60000+1000*s+q,id,l[29:90]))
 print(f.stem,'largest pauses')
 for r in sorted([(j[0]-i[0],i[1],j[1],i[2],j[2])for i,j in zip(rows,rows[1:])if i[1]>3 and j[1]-i[1] in range(0,8)],reverse=True)[:3]:print(r)
 mags=[]
 for l in text:
  a=re.search(r'fired time=(\d+\.\d+) mag=(\d+)',l)
  if a:
   if int(a[2])==29:mags.append([])
   if mags:mags[-1].append(float(a[1]))
 for m in mags:
  if len(m)>1:print(len(m),round((len(m)-1)*60/(m[-1]-m[0])),round(max(j-i for i,j in zip(m,m[1:])),4))

