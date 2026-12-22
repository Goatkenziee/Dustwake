// Old window glass: rain streaks, dust in the corners, a milky film that catches the daylight behind it.
float2 q=UV/1.7+Where.xy*.0021;
float4 a=Texture2DSample(Cloud,CloudSampler,q),b=Texture2DSample(Cloud,CloudSampler,float2(UV.x*2.4+UV.y*2.4,Where.z*.0011)),c=Texture2DSample(Cloud,CloudSampler,UV/.33);
float film=saturate(.16+(a.r-.4)*.9+(b.g-.5)*.55+(1-V.r)*.55+V.b*.35+(c.b-.5)*.22);
Fade=saturate(lerp(.10,.86,film)*Dirt);
Glow=Back.rgb*film*Back.w;
Rough_=lerp(.06,.7,film);
return lerp(float3(.03,.04,.035),float3(.20,.19,.16),film);
