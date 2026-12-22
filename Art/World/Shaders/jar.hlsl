// A voice jar: thick amber glass, dark at the rim, with something alive burning slowly in the middle.
float f=saturate(dot(normalize(Eye),normalize(N)));
float id=frac(sin(dot(floor(Where/31.7),float3(12.99,78.23,37.72)))*43758.5);
float4 c=Texture2DSample(Cloud,CloudSampler,UV/.21+float2(Time*.013*(id-.5),Time*.021+id*7));
float live=.62+.38*sin(Time*(.7+id*1.9)+id*40)*sin(Time*.31+id*9);
float core=pow(f,2.6)*(.45+1.1*c.r*c.g*2);
float off=step(id,Dead);
Glow=(Core.rgb*core*live*2.6+Rim.rgb*pow(1-f,2.2)*.35)*Power*(1-off);
Rough_=.09+.35*V.b;
return lerp(float3(.055,.022,.006),float3(.035,.034,.030),off);
