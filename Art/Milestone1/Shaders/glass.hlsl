// Old factory glazing. Each pane sits at its own slight angle, some are out, all are dirty towards the edges.
struct FKit{float Hash(float2 p){float3 q=frac(float3(p.xyx)*.1031);q+=dot(q,q.yzx+33.33);return frac((q.x+q.y)*q.z);}};
FKit Kit;
float3 N0=normalize(VN),T0=normalize(T-N0*dot(T,N0)),B0=cross(N0,T0);
float2 uv=float2(dot(WP,T0),dot(WP,B0));
float2 id=floor(uv/Pane.xy),q=uv/Pane.xy-id;
float h=Kit.Hash(id+11.3),h2=Kit.Hash(id.yx*1.7+3.1);
float4 W1=Texture2DSample(Noise,NoiseSampler,uv/520+h),W2=Texture2DSample(Noise,NoiseSampler,uv.yx/131+h2);
float run=Texture2DSample(Noise,NoiseSampler,float2(uv.x/210,uv.y/900)+h).g;
float2 e=min(q,1-q)*Pane.xy;
float Rim=exp(-min(e.x,e.y)/9);
float Dirt=saturate(.16+W1.r*.42+W2.r*.26+run*.34+Rim*.45-Pane.w*.6);
// a missing pane has a ragged edge of glass left in the putty
float Gone=step(h,Pane.z)*smoothstep(0,.6,min(e.x,e.y)-(6+34*W2.b));
float Lead=1-smoothstep(1.6,2.4,min(e.x,e.y));
float3 col=lerp(Tint,Dust*(.35+.45*W2.b),Dirt*.78);
col=lerp(col,float3(.006,.0065,.007),Gone);
col=lerp(col,float3(.045,.036,.030),Lead);
float2 tilt=(float2(h,h2)-.5)*.055+(W1.ab-.5)*.020;
NormalW=normalize(N0+T0*tilt.x+B0*tilt.y);
Rough=lerp(lerp(.07,.62,Dirt),.9,max(Gone,Lead));
Metal=(1-Dirt)*.42*(1-Gone)*(1-Lead);
Occ=lerp(1,.4,Gone);
return saturate(col);
