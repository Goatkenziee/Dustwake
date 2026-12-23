// Everything the workshop builds: doors, windows, rails, racks. UV in metres along the part. V: R open, G edge wear, B grime, A palette number.
// Tone rgb, w = 1 takes the colour from the palette. Coat: roughness, metal of the coat, roughness, metal of what is under it.
// Under rgb: tint of the layer below, w how strongly it breaks through. Look: size of the detail in metres, its strength, wood grain, grime.
static const float3 P[16]={float3(.62,.57,.44),float3(.20,.30,.20),float3(.27,.29,.30),float3(.03,.03,.033),float3(.36,.04,.03),float3(.50,.32,.07),float3(.05,.08,.15),float3(.68,.68,.65),float3(.22,.08,.05),float3(.36,.46,.52),float3(.17,.18,.09),float3(.04,.10,.07),float3(.55,.20,.04),float3(.55,.50,.40),float3(.09,.095,.10),float3(.08,.24,.25)};
float2 d=UV/Look.x,r=UV/1.1+Where.xy*.0031;
float4 S=Texture2DSample(D_S,D_SSampler,d),Us=Texture2DSample(U_S,U_SSampler,r);
float3 Uc=Texture2DSample(U_C,U_CSampler,r).rgb;
float4 c1=Texture2DSample(Cloud,CloudSampler,UV/3.1+Where.yz*.0047),c2=Texture2DSample(Cloud,CloudSampler,UV.yx/.62+Where.xz*.0083);
float3 T=Tone.w>.5?P[(int)clamp(V.a*15+.5,0,15)]:Tone.rgb;
float2 n=(S.xy*2-1)*Look.y;
// Old paint is never one colour: chalky, sun-bleached, patched.
T*=.82+.36*c1.r;T=lerp(T,dot(T,float3(.3,.6,.1)),.10+.16*c1.g);
float R=Coat.x*(.72+.56*c2.r)+(S.z-.6)*.35*Look.y;
if(Look.z>.5){
    // Wood: long fibres, darker late rings, open pores.
    float4 f=Texture2DSample(Cloud,CloudSampler,float2(UV.x*.16+Where.x*.01,UV.y*3.7+c1.r*.35)),h=Texture2DSample(Cloud,CloudSampler,float2(UV.x*.9,UV.y*21));
    float ring=saturate(f.r*1.6-.3);
    T*=lerp(.55,1.28,ring)*lerp(.80,1.12,h.g);R+=(.5-h.g)*.22;n+=float2(0,(h.g-.5)*.32);
}
float rust=saturate((Uc.r-Uc.b)*5);
float edge=V.g,open=V.r;
float m=saturate((edge*.95*Under.w+(1-open)*.10+(c2.g-.5)*.55+(c1.b-.5)*.45+(rust-.5)*.24-.60)*7)*step(.01,Under.w);
float deep=saturate((edge*Under.w+(c2.g-.5)*.4-.86)*8);
float3 U=lerp(Uc*Under.rgb*2.2,float3(.33,.31,.29),deep*Coat.w);
float3 C=lerp(T,U,m);
n=lerp(n,(Us.xy*2-1)*.8,m);
float2 ux=ddx(UV),uy=ddy(UV);float mx=ddx(m),my=ddy(m),D=ux.x*uy.y-ux.y*uy.x;
n+=clamp(float2(mx*uy.y-my*ux.y,my*ux.x-mx*uy.x)/(abs(D)>1e-9?D:1e-9)*.0012,-.7,.7)*saturate(1-(length(ux)+length(uy))*300);
R=lerp(R,lerp(Coat.z,.38,deep*Coat.w),m);
float M=lerp(Coat.y,deep*Coat.w,m);
float g=saturate((V.b*.9+(1-open)*.55+(c1.g-.5)*.7+(c2.b-.5)*.35-.34)*1.25)*Look.w;
// Dust lies on what faces up.
float dust=saturate(N.z*1.5-.55)*saturate(.30+c2.r*.9)*Look.w;
C=lerp(C,float3(.052,.042,.031),g*.68);C=lerp(C,float3(.17,.150,.118),dust*.52);
R=lerp(R,.86,saturate(g*.72+dust*.7));M*=1-saturate(g*.55+dust*.75);
C*=lerp(.50,1,open);
// White stone is snow: bright, a little blue in the hollows, soft grain, nothing else on it.
if(Look.z>.2&&Look.z<.5&&Tone.w>.5&&abs(V.a*15-7)<.4){float g1=Texture2DSample(Cloud,CloudSampler,UV/.34).r,g2=Texture2DSample(Cloud,CloudSampler,UV.yx/.09).g;C=float3(.76,.80,.84)*lerp(.80,1.04,g1)*lerp(.94,1.04,g2);C=lerp(C,float3(.52,.60,.70),(1-open)*.35);n=(float2(g1,g2)-.5)*.7;R=.70+.2*g2;M=0;}
Rough_=clamp(R,.05,1);Metal=saturate(M);
Normal=normalize(float3(n,1));
Occ=lerp(.35,1,open);
return saturate(C);
