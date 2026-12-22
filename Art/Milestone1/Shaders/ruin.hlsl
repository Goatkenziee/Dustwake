// Distant blocks. Floors and openings at true size, burnt and missing cladding, rain staining. Built to read through haze.
struct FKit{float Hash(float2 p){float3 q=frac(float3(p.xyx)*.1031);q+=dot(q,q.yzx+33.33);return frac((q.x+q.y)*q.z);}};
FKit Kit;
float3 N0=normalize(VN),T0=normalize(T-N0*dot(T,N0)),B0=cross(N0,T0);
float Wall=saturate(1.2-abs(N0.z)*2);
float2 uv=float2(dot(WP,T0),dot(WP,B0));
float2 gx=ddx(uv),gy=ddy(uv);
float Foot=max(max(length(gx),length(gy)),.05);
float3 c=Texture2DSampleGrad(Base,BaseSampler,uv/780,gx/780,gy/780).rgb;
float4 W1=Texture2DSample(Noise,NoiseSampler,uv/5200+Seed),W2=Texture2DSample(Noise,NoiseSampler,uv.yx/1500+Seed*3);
float run=Texture2DSample(Noise,NoiseSampler,float2(uv.x/2600,uv.y/9000)+Seed).g;
float2 id=floor(uv/Bay.xy),q=(uv/Bay.xy-id)*Bay.xy;
float2 lo=Bay.xy*float2(.5-Bay.z*.5,.24),hi=Bay.xy*float2(.5+Bay.z*.5,.80);
float2 in2=saturate(min(q-lo,hi-q)/Foot+.5);
float Open=in2.x*in2.y*Wall*saturate(Bay.x*.35/Foot);
float h1=Kit.Hash(id+floor(Seed*31)),h2=Kit.Hash(id.yx*1.7+9.1);
float Burnt=smoothstep(.50,.72,W1.r*.6+W2.r*.5);
float Bare=step(.80-Burnt*.3,h1);                       // cladding gone, slab edge showing
float Slab=(1-smoothstep(13,13+Foot,min(q.y,Bay.y-q.y)))*Wall;
float3 col=c*Tint*lerp(.72,1.16,W1.a);
col*=lerp(1,.45,saturate(run*1.4-.35)*Wall);
col=lerp(col,col*float3(.33,.29,.27),Burnt*.7);
float3 room=lerp(float3(.020,.021,.023),float3(.052,.047,.040),h2);
float Shade=saturate((q.y-lo.y)/(hi.y-lo.y));           // light reaches the lower part of each opening
room*=.45+1.2*Shade;
float Blind=step(.62,h2)*step(q.y,lerp(lo.y,hi.y,frac(h2*7.3)));
room=lerp(room,col*.62,Blind*.8);
col=lerp(col,room,Open);
col=lerp(col,room*.8,Bare*(1-Slab)*Wall*.92);
col=lerp(col,c*Tint*1.12,Slab*Bare);
float up=saturate(N0.z*2-.6);col=lerp(col,Dust*.8,up*.7);
NormalW=N0;
Rough=lerp(.92,.34,Open*(1-Blind)*step(h1,.55));
return saturate(col);
