from pathlib import Path
import numpy as np,struct,json
w=Path(__file__).resolve().parent
with (w/'UAL.glb').open('rb')as f:
 f.seek(12); l,k=struct.unpack('<II',f.read(8)); g=json.loads(f.read(l));f.read(8);raw=f.read()
names=[i['name'] for i in g['nodes']]
def data(idx):
 a=g['accessors'][idx]
 if 'bufferView' not in a:return np.zeros((a['count'],3))
 v=g['bufferViews'][a['bufferView']]
 return np.frombuffer(raw,offset=v.get('byteOffset',0)+a.get('byteOffset',0),count=a['count']*int(a['type'][-1] if a['type']!='SCALAR' else 1),dtype='<f4').reshape(a['count'],-1).astype(float)
def m(q):
 x,y,z,s=q/np.linalg.norm(q)
 return np.array([[1-2*(y*y+z*z),2*(x*y-z*s),2*(x*z+y*s)],[2*(x*y+z*s),1-2*(x*x+z*z),2*(y*z-x*s)],[2*(x*z-y*s),2*(y*z+x*s),1-2*(x*x+y*y)]])
def sample(n,t):
 keys={}
 if n:
  a=next(i for i in g['animations'] if i['name']==n)
  dur=max(g['accessors'][s['input']]['max'][0] for s in a['samplers'])
  for c in a['channels']:
   s=a['samplers'][c['sampler']]
   x=data(s['input']).flatten();v=data(s['output'])
   j=np.clip(np.searchsorted(x,t*dur),1,len(x)-1)
   if len(x)==1:value=v[0]
   else:
    r=np.clip((t*dur-x[j-1])/(x[j]-x[j-1]),0,1)
    b=v[j]
    if len(b)==4 and np.dot(b,v[j-1])<0:b=-b
    value=(1-r)*v[j-1]+r*b
   keys[c['target']['node'],c['target']['path']]=value
 out={}
 def visit(i,P):
  node=g['nodes'][i]
  def get(k,d):return keys.get((i,k),node.get(k,d))
  x=np.eye(4);x[:3,:3]=m(get('rotation',[0,0,0,1]))@np.diag(get('scale',[1,1,1]));x[:3,3]=get('translation',[0,0,0])
  G=P@x;out[node['name']]=G
  for j in node.get('children',[]):visit(j,G)
 for i in g['scenes'][0]['nodes']:visit(i,np.eye(4))
 return out
if __name__=='__main__':
 for n in [None,'A_TPose','Roll','Sprint_Loop','Crouch_Idle_Loop']:
  p=sample(n,0)
  print(n, {k:p[k][:3,3].round(2).tolist() for k in ['pelvis','Head','foot_l','ball_l','hand_l','upperarm_l']})
 for t in np.arange(0,1.01,.08):
  p=sample('Roll',t)
  print(t, *[p[k][:3,3].round(2) for k in ['pelvis','Head','foot_r']])


