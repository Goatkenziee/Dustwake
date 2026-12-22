// The district floor. Worn asphalt under blown dust and broken aggregate, with wheel tracks, crazing, patches,
// painted lines that have mostly gone, and a little standing water round the drains.
#define TX(t,uvs) Texture2DSampleBias(t,t##Sampler,uvs,View.MaterialTextureMipBias)
float2 p=WP.xy;
float4 W0=Texture2DSample(Noise,NoiseSampler,p/6100+.13),W1=Texture2DSample(Noise,NoiseSampler,p.yx/1430+.37),W2=Texture2DSample(Noise,NoiseSampler,p/293);
float4 K=TX(Cracks,p/1710);
float Away=abs(p.y+(W1.r-.5)*310),Cross=abs(abs(p.x)-1900+(W1.a-.5)*260);
float Lane=1-smoothstep(330,790,Away),Side=1-smoothstep(230,560,Cross);
float Used=max(Lane,Side*.8);
float Meander=(W1.a-.5)*74+sin(p.x*.0011)*46;
float Yw=abs(p.y+Meander);
float Track=max(exp(-pow((Yw-104)/33,2)),exp(-pow((Yw-292)/36,2)))*Lane*smoothstep(.2,.55,W1.g*.5+W2.r*.5);
float3 rc=TX(RoadC,p/268).rgb,sc=TX(SandC,p/335).rgb,gc=TX(GravelC,p.yx/292).rgb;
float4 rs=TX(RoadS,p/268),ss=TX(SandS,p/335),gs=TX(GravelS,p.yx/292);
// asphalt
float Craze=K.g*smoothstep(.52,.74,W0.a*.6+W1.r*.45);
float Crack=saturate(max(K.r,Craze*.85));
float Patch=smoothstep(.3,.6,K.b)*smoothstep(.35,.6,W0.r+.12);
float3 col=rc*lerp(.50,1.02,W1.r)*Road;
col=lerp(col,rc*.46*Road,Patch*.75);
col=lerp(col,col*.63,Track*.7);
// painted lines
float2 q=float2(abs(frac((p.x+10900)/570+.5)-.5)*570,abs(p.y));
float Line=(1-smoothstep(117,121,q.x))*(1-smoothstep(8,9.5,q.y))*step(abs(p.x),11019);
float2 e=float2(abs(frac((p.x+11100)/460+.5)-.5)*460,abs(abs(p.y)-680));
Line=max(Line,(1-smoothstep(209,212,e.x))*(1-smoothstep(5.5,7,e.y))*step(abs(p.x),11110));
float2 f=float2(abs(frac((p.y+11100)/460+.5)-.5)*460,abs(abs(p.x)-1900));
Line=max(Line,(1-smoothstep(208,211,f.x))*(1-smoothstep(5.5,7,f.y))*step(abs(p.y),11110));
float Kept=smoothstep(.40,.60,W2.b*.42+W1.r*.36+rs.a*.34-Track*.22-Crack*.5);
Line*=Kept;
col=lerp(col,Mark*(.62+.5*W2.r),Line*.88);
col*=1-.80*Crack;
float rough=lerp(rs.b,.62,Patch*.4)-Track*.10;rough=lerp(rough,.60,Line*.7);
float2 nt=(rs.xy*2-1)*1.05;
// loose layers settle by height
float Sand=W0.r*.52+W1.a*.52+W2.r*.20-Used*.36-Track*.40+Drift+.10*Crack;
Sand=smoothstep(.40,.66,Sand+(ss.a-rs.a)*.26);
float Stone=W1.r*.52+W2.b*.24+W0.a*.38-Used*.30-Track*.3+Loose;
Stone=smoothstep(.56,.74,Stone+(gs.a-.5)*.42);
float3 st=gc*lerp(.62,1.,W1.a)*Gravel,sd=sc*lerp(.74,1.06,W1.r)*Dust;
col=lerp(col,st,Stone);rough=lerp(rough,gs.b,Stone);nt=lerp(nt,(gs.xy*2-1)*1.25,Stone);
col=lerp(col,sd,Sand*.94);rough=lerp(rough,.94,Sand);nt=lerp(nt,(ss.xy*2-1)*.95,Sand);
// thin film of dust everywhere
col=lerp(col,sd*.92,.13+.12*W2.a);
// water
float Basin=K.a*.62+W1.r*.30+W2.r*.12-Sand*.10-Stone*.16+Track*.07;
float Reach=Wet*max(Used,.25);
float Damp=smoothstep(1.02-Reach-.17,1.02-Reach,Basin),Pool=smoothstep(1.02-Reach+.015,1.02-Reach+.055,Basin);
col*=lerp(1,.44,Damp);rough=lerp(rough,.42,Damp*.8);
col=lerp(col,col*.38+float3(.006,.006,.005),Pool);rough=lerp(rough,.055,Pool);nt*=1-Pool*.97;
NormalW=normalize(float3(nt.x,nt.y,max(sqrt(saturate(1-dot(nt,nt))),.35)));
Rough=saturate(rough);
Occ=saturate((.62+.38*lerp(rs.a,lerp(gs.a,ss.a,Sand),max(Sand,Stone)))*(1-.5*Crack*(1-Sand)));
return saturate(col);
#undef TX
