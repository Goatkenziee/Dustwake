// Photo-scanned furniture: its own pictures, plus the dust and damp of this building so it belongs to the room. Every copy is a little different.
// Up: height above the thing's own feet, cm. The browser preview draws the same (Bench/web/page/glsl.js, propF).
float3 C=Texture2DSample(Base,BaseSampler,UV).rgb*Tone.rgb*(.86+.26*Id),A=Texture2DSample(Arm,ArmSampler,UV).rgb;
float4 k1=Texture2DSample(Cloud,CloudSampler,Where.xy/187+Id*5),k2=Texture2DSample(Cloud,CloudSampler,(Where.xz+Where.yx)/61+Id*9);
float dust=saturate(N.z*1.5-.5)*saturate(.18+k1.r*.75+(k2.g-.5)*.6)*Dust;
float soil=saturate((1-smoothstep(0,26,Up.z))*(.25+k2.r*.7))*step(abs(N.z),.8)*Dust;
C=lerp(C,float3(.17,.150,.118),dust*.50);C=lerp(C,C*float3(.45,.40,.34),soil*.7);
Rough_=clamp(lerp(A.g,.88,max(dust*.8,soil*.5)),.06,1);
Metal=A.b*(1-dust*.8);
Occ=A.r;
Glow=Lit>0?Texture2DSample(Light,LightSampler,UV).rgb*GlowTone.rgb*Lit:0;
return saturate(C);
