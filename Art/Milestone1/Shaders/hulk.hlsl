// Ruined blocks from Kit/ruins.py. Vertex colour carries the albedo in gamma space, alpha is baked openness.
struct FKit{float Hash(float2 p){float3 q=frac(float3(p.xyx)*.1031);q+=dot(q,q.yzx+33.33);return frac((q.x+q.y)*q.z);}};
FKit Kit;
float3 N0=normalize(VN),T0=normalize(T-N0*dot(T,N0)),B0=cross(N0,T0);
float3 Key=pow(saturate(Paint),2.2);
float Open=saturate(Shade);
float Wall=saturate(1.2-abs(N0.z)*2);
float2 uv=float2(dot(WP,T0),dot(WP,B0));
float Hole=1-smoothstep(.012,.024,dot(Key,float3(.3,.6,.1)));
float3 c=Texture2DSample(Base,BaseSampler,uv/Grain).rgb;
float4 W1=Texture2DSample(Noise,NoiseSampler,uv/(Grain*6.2)+Seed),W2=Texture2DSample(Noise,NoiseSampler,uv.yx/(Grain*1.32)+Seed*3);
float run=Texture2DSample(Noise,NoiseSampler,float2(uv.x/(Grain*2.5),uv.y/(Grain*11))+Seed).g;
float g=dot(Key,float3(.3,.6,.1));
float3 col=lerp(g*float3(1.06,1,.92),Key,Fade)*lerp(1,dot(c,float3(.33,.34,.33))/.27,.85);
col*=lerp(.70,1.14,W1.a)*lerp(1,.58,saturate(run*1.35-.30)*Wall);
col=lerp(col,col*float3(.62,.56,.50),smoothstep(.55,.85,W1.r*.6+W2.r*.45));
float up=saturate(N0.z*2-.6);
col=lerp(col,Dust*(.75+.4*W2.b),max(up*.72,saturate(exp(-max(WP.z,0)/420)*(.4+W2.r))*Wall*.8));
col*=lerp(.24,1,Open);
// glazing and open rooms
float2 cell=floor(uv/165);
float h=Kit.Hash(cell+floor(Seed*53));
float Pane=Hole*step(.0072,Key.g);
NormalW=normalize(N0+(T0*(h-.5)+B0*(frac(h*7.7)-.5))*.075*Pane);
col=lerp(col,Key*lerp(.3,1,Open),Hole);
Rough=lerp(.92,lerp(.9,.16+.4*W2.r,Pane),Hole);
Occ=lerp(.35,1,Open);
return saturate(col);
