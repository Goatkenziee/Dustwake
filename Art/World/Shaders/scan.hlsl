// Photo-scanned furniture: its own pictures, plus the dust and damp of this building so it belongs to the room.
float3 C=Texture2DSample(Base,BaseSampler,UV).rgb*Tone.rgb,A=Texture2DSample(Arm,ArmSampler,UV).rgb;
float4 c=Texture2DSample(Cloud,CloudSampler,(Where.xy+Where.z*float2(.7,.3))/210),c2=Texture2DSample(Cloud,CloudSampler,(Where.xz+Where.y*float2(.3,.9))/47);
float d=saturate(N.z*1.6-.45)*saturate(c.r*1.2+c2.g*.6-.42)*Dust;
float g=saturate((c.g+c2.r*.5-.72)*1.6)*Dust*.55;
C=lerp(C,float3(.050,.041,.030),g);C=lerp(C,float3(.17,.150,.118),d*.62);
Rough_=clamp(lerp(A.g,.88,saturate(d*.8+g*.5)),.05,1);
Metal=A.b*(1-saturate(d*.85+g*.5));
Occ=A.r;
Glow=Lit>0?Texture2DSample(Light,LightSampler,UV).rgb*GlowTone.rgb*Lit:0;
return saturate(C);
