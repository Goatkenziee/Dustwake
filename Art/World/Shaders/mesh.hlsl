// Steel grating: bearing bars every 34 mm, cross rods every 100 mm. Far away it becomes an even veil instead of a shimmer.
float2 w=fwidth(UV)*1.2;
float2 s=abs(frac(UV/float2(.100,.034))-.5)*float2(.100,.034);
float bar=1-saturate((s.y-.0026)/max(w.y,1e-5)+.5),rod=1-saturate((s.x-.0032)/max(w.x,1e-5)+.5);
float solid=max(bar,rod),far=saturate(max(w.y/.012,w.x/.03)-.6);
Mask=lerp(solid,.30,far);
float4 c=Texture2DSample(Cloud,CloudSampler,UV/1.3+Where.xy*.004);
float r=saturate((c.r+c.g*.6-.72)*3);
Rough_=lerp(.45,.86,r);Metal=1-r;
return lerp(float3(.21,.205,.20),float3(.105,.052,.030),r);
