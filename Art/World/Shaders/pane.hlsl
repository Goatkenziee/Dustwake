// Old window glass: rain streaks, dust in the corners, a milky film that catches the light on either side of it (pane_give.hlsl).
float3 W=frac(Id*float3(7.31,3.77,5.13))*3000;
float2 q=UV/1.7+W.xy*.0021;
float4 a=Texture2DSample(Cloud,CloudSampler,q),b=Texture2DSample(Cloud,CloudSampler,float2(UV.x*2.4+UV.y*2.4,W.z*.0011)),c=Texture2DSample(Cloud,CloudSampler,UV/.33);
Film=saturate(.16+(a.r-.4)*.9+(b.g-.5)*.55+(1-V.r)*.55+V.b*.35+(c.b-.5)*.22)*Dirt;
Rough_=lerp(.06,.7,Film);
float edge=.04+.96*pow(max(0,1-abs(dot(normalize(N),Eye))),5);
return clamp(lerp(.06,.62,Film)+edge*.8,0,.94);
