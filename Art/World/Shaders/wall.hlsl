// Floors, walls and ceilings. Layer A is the skin (tile, paint), layer B what shows where it has come off.
// UV in metres. V: R wear, G grime, B wet, A shade. ToneA/ToneB: average colour the layer ends up with, w = how much of the scan's own colour stays.
// Mean: brightness of A and B, their width in metres. Turn swaps u and v of A. S: normal x, normal y, roughness; H: height. The browser preview draws the same (Bench/web/page/glsl.js, roomF).
float2 a=(Turn>.5?UV.yx:UV)/Mean.z,b=UV/Mean.w+float2(.37,.11);
float4 As=float4(Texture2DSample(A_S,A_SSampler,a).rgb,Texture2DSample(A_H,A_HSampler,a).r),Bs=float4(Texture2DSample(B_S,B_SSampler,b).rgb,Texture2DSample(B_H,B_HSampler,b).r);
float3 Ac=Texture2DSample(A_C,A_CSampler,a).rgb,Bc=Texture2DSample(B_C,B_CSampler,b).rgb;
float4 big=Texture2DSample(Cloud,CloudSampler,UV/9.3),mid=Texture2DSample(Cloud,CloudSampler,UV.yx/2.3+.31);
float e=(big.r-.5)*.85+(mid.g-.5)*.55;
float3 W=float3(.3,.6,.1);
float lA=dot(Ac,W),lB=dot(Bc,W);
Ac=lerp(ToneA.rgb*(lA/Mean.x),Ac*(dot(ToneA.rgb,W)/Mean.x),ToneA.w);
Bc=lerp(ToneB.rgb*(lB/Mean.y),Bc*(dot(ToneB.rgb,W)/Mean.y),ToneB.w);
// Where the skin is gone. It lets go first where the scan is already low.
float k=saturate((V.r+e+(.5-As.w)*.34-.62)*9);
float2 nA=As.xy*2-1,nB=Bs.xy*2-1;
if(Turn>.5)nA=nA.yx;
float2 n=lerp(nA,nB,k);
// The broken edge of paint or tile is a real step, about three millimetres deep.
float2 ux=ddx(UV),uy=ddy(UV);
float kx=ddx(k),ky=ddy(k),D=ux.x*uy.y-ux.y*uy.x;
float2 g=float2(kx*uy.y-ky*ux.y,ky*ux.x-kx*uy.x)/(abs(D)>1e-9?D:1e-9);
float Px=length(ux)+length(uy);
n+=clamp(g*.004,-.9,.9)*saturate(1-Px*160);
float3 C=lerp(Ac,Bc,k)*(1-.35*saturate(4*k*(1-k)));
float R=lerp(saturate(As.z*Rough),max(Bs.z,.62),k);
float low=lerp(As.w,Bs.w,k);
// Grime runs down walls, sits in joints and hides the colour.
float dirt=saturate((V.g+e*.8+(.5-low)*.42-.15)*.9);
C=lerp(C,float3(.060,.048,.034)*(.75+.5*mid.b),dirt*.74);
C*=.88+.24*big.b;
R=lerp(R,.84,dirt*.75);
// Water: dark and shiny, standing in the low spots of a floor.
float up=saturate((N.z-.7)*4),wet=saturate((V.b+e*.6+(.5-low)*.25*up-.30)*2.6);
C*=lerp(1,.50,wet);
float pool=up*saturate((wet-.55)*3);
R=lerp(R,.07,wet*lerp(.55,1,up));
n*=lerp(1,.06,pool);
R=lerp(R,.035,pool);
Rough_=clamp(R+saturate(Px*18-.06)*.25,.03,1);
Normal=normalize(float3(n,sqrt(saturate(1-dot(n,n)))+.001));
Spec=lerp(.5,.36,k)*lerp(.55,1,V.a);
Occ=lerp(.6,1,V.a);
return saturate(C);
