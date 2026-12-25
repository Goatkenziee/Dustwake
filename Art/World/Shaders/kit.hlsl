// Everything the workshop builds: doors, windows, rails, racks. UV in metres along the part. V: R open, G edge wear, B grime, A palette number.
// Tone rgb, w = 1 takes the colour from the palette. Coat: roughness, metal of the coat, roughness, metal of what is under it.
// Under rgb: tint of the layer below, w how strongly it breaks through. Look: size of the detail in metres, its strength, wood grain, grime.
// Real: the scan the thing is made of: metres (below 0: its grain runs the other way), how strongly it shows, how much of its own colour, 1 = there is one.
// Mean: average brightness and roughness of that scan, average of the scratches and of the smears. Id: a number for every copy.
// The browser preview draws the same (Bench/web/page/glsl.js, kitF).
static const float3 P[16]={float3(.62,.57,.44),float3(.20,.30,.20),float3(.27,.29,.30),float3(.03,.03,.033),float3(.36,.04,.03),float3(.50,.32,.07),float3(.05,.08,.15),float3(.68,.68,.65),float3(.22,.08,.05),float3(.36,.46,.52),float3(.17,.18,.09),float3(.04,.10,.07),float3(.55,.20,.04),float3(.55,.50,.40),float3(.09,.095,.10),float3(.08,.24,.25)};
float3 L=float3(.3,.6,.1),W=frac(Id*float3(7.31,3.77,5.13))*3000;
float2 d=UV/Look.x,r=UV/1.1+W.xy*.0031;
float4 S=Texture2DSample(D_S,D_SSampler,d),Us=Texture2DSample(U_S,U_SSampler,r);
float3 Uc=Texture2DSample(U_C,U_CSampler,r).rgb;
float4 c1=Texture2DSample(Cloud,CloudSampler,UV/3.1+W.yz*.0047),c2=Texture2DSample(Cloud,CloudSampler,UV.yx/.62+W.xz*.0083);
float3 T=Tone.w>.5?P[(int)clamp(V.a*15+.5,0,15)]:Tone.rgb;
float2 n=(S.xy*2-1)*Look.y;
// The photographed steel, brass, oak or linen under it all.
bool across=Real.x<0;float2 q=(across?UV.yx:UV)/max(abs(Real.x),.01)+float2(Id*7.31,Id*3.77);
float3 Q=Texture2DSample(Q_S,Q_SSampler,q).rgb,qc=Texture2DSample(Q_C,Q_CSampler,q).rgb;float grain=0;
if(Real.w>.5){float l=dot(qc,L)/Mean.x;float2 qn=Q.xy*2-1;if(across)qn=qn.yx;n=lerp(n,qn*1.1,.85);T=lerp(T*lerp(1,l,Real.y),qc*dot(T,L)/Mean.x,Real.z);grain=Q.z-Mean.y;}
// Old paint is never one colour: chalky, sun-bleached, patched.
T*=.82+.36*c1.r;T=lerp(T,dot(T,L),.10+.16*c1.g);
float R=Coat.x*(.76+.48*c2.r)+(S.z-.6)*.35*Look.y*(Real.w>.5?.2:1)+grain*.9;
// What shines shows how it was handled: fine scratches and wiped-off dirt.
float3 cuts=Texture2DSample(Cuts,CutsSampler,UV/.62+W.yx*.013).rgb,smears=Texture2DSample(Smears,SmearsSampler,UV.yx/.45+W.zx*.011).rgb;
if(Coat.x<.55){float cut=saturate((cuts.z-Mean.z)*2.2);R+=(smears.z-Mean.w)*.55+cut*.18;n+=(cuts.xy*2-1)*.5;T*=1+cut*.10;}
if(Look.z>.5&&Real.w<.5){
    // Wood without a photograph: long fibres, darker late rings, open pores.
    float4 f=Texture2DSample(Cloud,CloudSampler,float2(UV.x*.16+W.x*.01,UV.y*3.7+c1.r*.35)),h=Texture2DSample(Cloud,CloudSampler,float2(UV.x*.9,UV.y*21));
    float ring=saturate(f.r*1.6-.3);
    T*=lerp(.55,1.28,ring)*lerp(.80,1.12,h.g);R+=(.5-h.g)*.22;n+=float2(0,(h.g-.5)*.32);
}
float rust=saturate((Uc.r-Uc.b)*5);
float edge=V.g,open=V.r;
float m=saturate((edge*.95*Under.w+(1-open)*.10+(c2.g-.5)*.55+(c1.b-.5)*.45+(rust-.5)*.24-.60)*7)*step(.01,Under.w);
float deep=saturate((edge*Under.w+(c2.g-.5)*.4-.86)*8);
float3 U=lerp(Uc*Under.rgb*1.5,float3(.33,.31,.29),deep*Coat.w);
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
// White stone is snow: runs out in single grains where it lies thin (V.g: 1 = four centimetres deep), a little blue in the hollows, and what blew in with it.
Hold=1;
if(Look.z>.2&&Look.z<.5&&Tone.w>.5&&abs(V.a*15-7)<.4){
    float g0=Texture2DSample(Cloud,CloudSampler,UV/1.43+.2).g,g1=Texture2DSample(Cloud,CloudSampler,UV/.31).r,g2=Texture2DSample(Cloud,CloudSampler,UV.yx/.09).g;
    float lie=V.g*4-.35-1.9*(g0-.42)-1.7*(g1-.42),lies=step(.5,V.b);
    float dirt=lerp(clamp((g0-.5)*.6,0,.2),clamp(.16+(g0-.40)*.9,0,.45)+saturate(1-lie/2.6)*.42,lies);
    C=float3(.72,.75,.79)*lerp(.82,1.04,g1)*lerp(.94,1.04,g2)*lerp(float3(.62,.72,.86),1,saturate(open*1.1));C*=lerp(1,float3(.42,.38,.33),dirt*(.55+.9*g1));
    n=(float2(g1,g2)-.5)*.7;R=.62+.2*g2;M=0;Hold=1-lies*step(lie,1.5*(g2-.5));
}
Rough_=clamp(R,.05,1);Metal=saturate(M);
Normal=normalize(float3(n,1));
Occ=open;
return saturate(C);
