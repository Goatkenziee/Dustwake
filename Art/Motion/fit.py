from motion import *
# Convert Y-up, +Z-forward glTF to the courier mesh's local +Y forward, +Z up basis.
basis=np.eye(3)[[0,2,1]]
bones=['pelvis','spine_01','spine_02','spine_03','neck_01','Head']
for side in 'lr':bones.extend([a+'_'+side for a in ('clavicle','upperarm','lowerarm','hand','thigh','calf','foot','ball')])
ref=sample(None,0)
def quat(M):
 # robust near 180 degrees
 e=np.array([[M[0,0]-M[1,1]-M[2,2],M[0,1]+M[1,0], M[0,2]+M[2,0], M[2,1]-M[1,2]],[0,M[1,1]-M[0,0]-M[2,2],M[1,2]+M[2,1],M[0,2]-M[2,0]],[0,0,M[2,2]-M[0,0]-M[1,1],M[1,0]-M[0,1]],[0,0,0,M.trace()]])
 return np.linalg.eigh(e,UPLO='U')[1][:,-1]
def rot(p):
 r=p[:3,:3];return r/np.linalg.norm(r,axis=0)
def frame(p):
 return [*np.rint(basis@p['pelvis'][:3,3]*1000).astype(int),*[int(round(32000*c)) for k in bones for c in quat(basis@rot(p[k])@rot(ref[k]).T@basis.T)]]
t=['// Quaternius Universal Animation Library, CC0. 48 intervals per clip.','// First three values in millimetres, followed by XYZW quaternion offsets.','#pragma once','namespace CrownClips {','static const FName Names[]={'+','.join('TEXT("'+n.lower()+'")' for n in bones)+'};']
for name,n in [('Tumble','Roll'),('Run','Sprint_Loop'),('Low','Crouch_Fwd_Loop'),('Hold','Crouch_Idle_Loop')]:
 t.append('static constexpr int16 '+name+'[49][91]={')
 for i in range(49):t.append('{'+','.join(str(v)for v in frame(sample(n,i/48)))+'},')
 t.append('};')
t.append('}')
(w.parents[1]/'Source/Dustwake/CrownClips.inl').write_text('\n'.join(t))

