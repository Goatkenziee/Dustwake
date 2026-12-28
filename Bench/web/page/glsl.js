// Shaders of the browser preview.
const GLSL={};
GLSL.head=`#version 300 es
precision highp float;precision highp int;precision highp sampler3D;precision highp sampler2DArray;
// How far the eye opens: for the middle brightness of what it sees (x), but never so far that the bright parts (y) drown. The same rule as in RoomLight.cpp.
float lid(vec2 m){return min(clamp(.115/max(m.x,1e-4)*pow(max(m.x,1e-4)/.12,.30),.055,3.6),1./max(m.y,1e-4));}
`;
// A lamp with a cone, and the picture of what stands in its way.
GLSL.beam=`uniform mat4 beamPv;uniform highp sampler2DShadow beamMap;uniform int beamOn;
// The reflector: a hard core, a halo, a weak wide rest with an edge. The same curve as in Art/Milestone1/torch.py. Wide cones are walls that shine back, the ones between are soft lamps.
float cone(vec3 l,vec4 D){if(D.w<-1.5)return 1.;float c=dot(-l,D.xyz);if(D.w<.2)return max(c,0.);if(D.w<.74)return smoothstep(D.w,mix(D.w,1.,.7),c);if(c<=.78)return 0.;float q=6566.*(1.-c);return .78*exp(-q/30.)+.172*exp(-q/170.)+.036*(1.-smoothstep(1010.,1260.,q))+.012*exp(-pow((sqrt(q)-15.5)/1.5,2.));}
float shade(vec3 p,vec3 n){vec4 q=beamPv*vec4(p+n*1.4,1.);if(q.w<=4.)return 1.;q=beamPv*vec4(p+n*(1.+q.w*.0035),1.);vec3 s=q.xyz/q.w*.5+.5;if(any(lessThan(s.xy,vec2(.002)))||any(greaterThan(s.xy,vec2(.998))))return 1.;s.z-=8.*(1.2+q.w*.003)/(q.w*q.w);
  float r=1.1/float(textureSize(beamMap,0).x);return .25*(textureLod(beamMap,s+vec3(r,.4*r,0),0.)+textureLod(beamMap,s+vec3(-.4*r,r,0),0.)+textureLod(beamMap,s+vec3(-r,-.4*r,0),0.)+textureLod(beamMap,s+vec3(.4*r,-r,0),0.));}
`;
// What light arrives here: the room's own grid of probes, its reflection, the lamps the game switches on, the fog in between.
GLSL.light=`
uniform sampler3D probe;uniform vec3 gridLo,gridHi;uniform vec4 gridN;
uniform samplerCube env;uniform vec3 envAt,envLo,envHi;uniform float envMean,envOn;
uniform vec3 eye;uniform float time;uniform int lampN;uniform vec4 lampAt[8];uniform vec4 lampC[8];uniform vec4 lampD[8];
`+GLSL.beam+`
struct Air{vec3 a,x,y,z;};
Air air(vec3 p){vec3 g=clamp((p-gridLo)/max(gridHi-gridLo,vec3(1.)),0.,1.)*(gridN.xyz-1.)+.5;vec2 u=g.xy/gridN.xy;float d=1./(4.*gridN.z);Air o;
  o.a=texture(probe,vec3(u,g.z*d)).rgb;o.x=texture(probe,vec3(u,(g.z+gridN.z)*d)).rgb;o.y=texture(probe,vec3(u,(g.z+2.*gridN.z)*d)).rgb;o.z=texture(probe,vec3(u,(g.z+3.*gridN.z)*d)).rgb;return o;}
vec3 from(Air o,vec3 n){return max(o.a+o.x*n.x+o.y*n.y+o.z*n.z,o.a*.12);}
float lum(vec3 c){return dot(c,vec3(.3,.6,.1));}
float hash(vec2 p){vec3 q=fract(vec3(p.xyx)*.1031);q+=dot(q,q.yzx+33.33);return fract((q.x+q.y)*q.z);}
float hash3(vec3 p){p=fract(p*.3183099+.1);p*=17.;return fract(p.x*p.y*p.z*(p.x+p.y+p.z));}
float noise(vec3 x){vec3 i=floor(x),f=fract(x);f=f*f*(3.-2.*f);return mix(mix(mix(hash3(i),hash3(i+vec3(1,0,0)),f.x),mix(hash3(i+vec3(0,1,0)),hash3(i+vec3(1,1,0)),f.x),f.y),mix(mix(hash3(i+vec3(0,0,1)),hash3(i+vec3(1,0,1)),f.x),mix(hash3(i+vec3(0,1,1)),hash3(i+vec3(1,1,1)),f.x),f.y),f.z)*2.-1.;}
vec3 mirror(vec3 p,vec3 n,vec3 v,float rough,vec3 here){if(envOn<.5)return here;vec3 r=reflect(-v,n);vec3 k=1./(r+vec3(1e-5));vec3 a=(envHi-p)*k,b=(envLo-p)*k,t=max(a,b);float d=max(min(t.x,min(t.y,t.z)),0.);vec3 q=p+r*d-envAt;
  vec3 c=textureLod(env,vec3(q.x,q.z,q.y),rough*6.5).rgb;return c*clamp(lum(here)/max(envMean,1e-3),.06,2.2);}
// What one holds is never lost in the dark: a soft light over the left shoulder, as strong as the picture is bright on average.
uniform sampler2D meter0;uniform float fill;uniform vec3 fillL;
// One's own hands: a little light where there is too little of it, and never so much that they drown. The eye is set to the room, not to them.
// Somebody else in far more light than the picture has: bright, never white (Calm in RoomLight.cpp).
vec3 held(vec3 n,vec3 E){if(fill<=0.){float q=dot(E,vec3(.3,.6,.1))/max(texelFetch(meter0,ivec2(0),0).r*14.,1e-4);return E*(inversesqrt(1.+q*q)-1.);}float want=clamp(texelFetch(meter0,ivec2(0),0).r,0.,4.)*fill,have=dot(E,vec3(.3,.6,.1)),q=have/max(want*3.2,1e-4);
  return vec3(1.,.97,.92)*want*(.22+.78*smoothstep(-.35,1.,dot(n,fillL)))*clamp(1.35-have/max(want,1e-4),0.,1.)+E*(inversesqrt(1.+q*q)-1.);}
// The same light as a highlight: without it dark steel is a black shape.
vec3 gleam(vec3 n,vec3 v,vec3 f0,float rough){if(fill<=0.)return vec3(0);vec3 h=normalize(fillL+v);float al=max(rough*rough,.03),nl=max(dot(n,fillL),0.),nh=max(dot(n,h),0.),q=nh*nh*(al*al-1.)+1.,D=al*al/(3.1416*q*q);return vec3(1.,.97,.92)*clamp(texelFetch(meter0,ivec2(0),0).r,0.,4.)*fill*3.1*nl*f0*min(D*.25/max(dot(n,v)*.6+.4,.1),9.);}
vec3 fres(vec3 f0,float c,float rough){return f0+(max(vec3(1.-rough*.85),f0)-f0)*pow(1.-clamp(c,0.,1.),5.);}
vec3 lampHit(int i,vec3 p,vec3 n,vec3 v,vec3 col,vec3 f0,float al,float nv){vec3 d=(lampAt[i].xyz-p)*.01;float l2=dot(d,d),R=lampAt[i].w*.01;vec3 l=d*inversesqrt(l2+1e-6);float w=clamp(1.-l2*l2/(R*R*R*R),0.,1.);float c=max(dot(n,l),0.);vec3 h=normalize(l+v);float nh=max(dot(n,h),0.),q=nh*nh*(al*al-1.)+1.;float D=al*al/(3.1416*q*q);
  return lampC[i].rgb*(cone(l,lampD[i])*w*w*c/(l2+.04))*(col*.3183+f0*min(D*nv,30.));}
vec3 lamps(vec3 p,vec3 n,vec3 v,vec3 col,vec3 f0,float rough){float al=max(rough*rough,.02),nv=.25/max(dot(n,v)*.6+.4,.1);vec3 o=vec3(0);if(beamOn>=0)o=lampHit(0,p,n,v,col,f0,al,nv)*shade(p,n);
  for(int i=beamOn>=0?1:0;i<lampN;i++)o+=lampHit(i,p,n,v,col,f0,al,nv);return o;}
`;
// The frame of the picture on the surface, whichever way round the triangle is.
GLSL.skin=`
uniform sampler2DArray picC,picS;uniform sampler2D cloud;
// Where the surface bends within one pixel it shines more softly: otherwise a bevel catches a window in one pixel and misses it in the next.
float calm(float r,vec3 n){vec3 a=dFdx(n),b=dFdy(n);return sqrt(min(1.,r*r+min(.09,.25*(dot(a,a)+dot(b,b)))));}
mat3 frame(vec3 n,vec3 p,vec2 uv){vec3 a=dFdx(p),b=dFdy(p);vec2 c=dFdx(uv),d=dFdy(uv);vec3 e=cross(b,n),f=cross(n,a);vec3 t=e*c.x+f*d.x,s=e*c.y+f*d.y;float k=inversesqrt(max(dot(t,t),dot(s,s))+1e-20)*(dot(a,e)<0.?-1.:1.);return mat3(t*k,s*k,n);}
vec2 rise(float k,vec2 ux,vec2 uy,float high){float kx=dFdx(k),ky=dFdy(k),D=ux.x*uy.y-ux.y*uy.x;return clamp(vec2(kx*uy.y-ky*ux.y,ky*ux.x-kx*uy.x)/(abs(D)>1e-9?D:1e-9)*high,-.8,.8);}
`;
GLSL.pond=`
uniform sampler2D was;uniform highp sampler2D wasZ;uniform mat4 wasPv;uniform vec2 wasZz;uniform float ssr;
float ign(vec2 p){return fract(52.9829189*fract(dot(p,vec2(.06711056,.00583715))));}
float gap(vec3 q,out vec2 u){vec4 c=wasPv*vec4(q,1.);u=c.xy/c.w*.5+.5;if(c.w<8.||u.x<0.||u.y<0.||u.x>1.||u.y>1.)return -1e9;float z=textureLod(wasZ,u,0.).r;return z>.0402?c.w-wasZz.x/(wasZz.y-z*2.+1.):-1.;}   // how far a point lies behind what the last picture shows there
vec4 pond(vec3 p,vec3 r,float rough){
  float t=7.+9.*ign(gl_FragCoord.xy),a=0.,b=0.;vec2 u;
  for(int i=0;i<24;i++){float e=gap(p+r*t,u);if(e<-1e8)break;if(e>0.&&e<18.+t*.28){b=t;break;}a=t;t*=1.26;}
  if(b<=0.)return vec4(0);
  for(int k=0;k<5;k++){float m=.5*(a+b);if(gap(p+r*m,u)<0.)a=m;else b=m;}
  vec2 q=abs(u*2.-1.);float f=(1.-smoothstep(.72,1.,q.x))*(1.-smoothstep(.78,1.,q.y))*(1.-smoothstep(1400.,2600.,b));vec3 o=textureLod(was,u,clamp(rough*7.*(1.-exp(-b*.004)),0.,6.)).rgb;return vec4(o.r>0.?min(o.r,60.):0.,o.g>0.?min(o.g,60.):0.,o.b>0.?min(o.b,60.):0.,f);}
`;
GLSL.roomV=GLSL.head+`
layout(location=0)in vec3 p;layout(location=1)in vec2 s;layout(location=2)in vec4 n;layout(location=3)in vec4 c;layout(location=4)in vec2 u;layout(location=5)in vec2 m;
uniform mat4 pv;uniform vec3 lo,hi;uniform float span;out vec3 P,N;out vec4 C;out vec2 U,M;flat out int S;
void main(){P=mix(lo,hi,p);N=n.xyz;C=c;U=u*span;M=m;S=int(s.x*255.+.5);gl_Position=pv*vec4(P,1.);}`;
// Floors, walls, ceilings: Art/World/Shaders/wall.hlsl, the shader of the PC version, in the language of the browser.
GLSL.roomF=GLSL.head+GLSL.light+GLSL.skin+GLSL.pond+`
in vec3 P,N;in vec4 C;in vec2 U,M;flat in int S;out vec4 O;uniform sampler2D bake;uniform vec4 Sa[26],Ta[26],Sb[26],Tb[26];uniform vec2 mean[48];uniform float plain;uniform int manN;uniform vec4 man[12];
void main(){
  vec3 n=normalize(N),v=normalize(eye-P);vec3 L=texture(bake,M).rgb;L=(pow(vec3(1501.),L)-1.)/50.;
  vec4 a=Sa[S],b=Sb[S];bool turn=a.z>.5;vec2 ua=(turn?U.yx:U)/a.x,ub=U/b.x+vec2(.37,.11);int la=int(a.y),lb=int(b.y);
  vec4 As=texture(picS,vec3(ua,a.y)),Bs=texture(picS,vec3(ub,b.y));vec3 Ac=texture(picC,vec3(ua,a.y)).rgb,Bc=texture(picC,vec3(ub,b.y)).rgb;Ac*=Ac;Bc*=Bc;
  vec4 big=texture(cloud,U/9.3),mid=texture(cloud,U.yx/2.3+.31);float e=(big.r-.5)*.85+(mid.g-.5)*.55;
  float lA=lum(Ac),lB=lum(Bc);Ac=mix(Ta[S].rgb*(lA/mean[la].x),Ac*(lum(Ta[S].rgb)/mean[la].x),Ta[S].a);Bc=mix(Tb[S].rgb*(lB/mean[lb].x),Bc*(lum(Tb[S].rgb)/mean[lb].x),Tb[S].a);
  float k=clamp((C.r+e+(.5-As.w)*.34-.62)*9.,0.,1.);vec2 nA=As.xy*2.-1.,nB=Bs.xy*2.-1.;if(turn)nA=nA.yx;vec2 m=mix(nA,nB,k);
  vec2 ux=dFdx(U),uy=dFdy(U);float Px=length(ux)+length(uy);m+=rise(k,ux,uy,-.004)*clamp(1.-Px*160.,0.,1.);
  vec3 col=mix(Ac,Bc,k)*(1.-.35*clamp(4.*k*(1.-k),0.,1.));float R=mix(clamp(As.z*a.w,0.,1.),max(Bs.z,.62),k),low=mix(As.w,Bs.w,k);
  float dirt=clamp((C.g+e*.8+(.5-low)*.42-.15)*.9,0.,1.);col=mix(col,vec3(.060,.048,.034)*(.75+.5*mid.b),dirt*.74);col*=.88+.24*big.b;R=mix(R,.84,dirt*.75);
  float up=clamp((n.z-.7)*4.,0.,1.),wet=clamp((C.b+e*.6+(.5-low)*.25*up-.30)*2.6,0.,1.);col*=mix(1.,.50,wet);float pool=up*clamp((wet-.55)*3.,0.,1.);R=mix(R,.07,wet*mix(.55,1.,up));m*=mix(1.,.06,pool);R=mix(R,.035,pool);
  R=clamp(R+clamp(Px*18.-.06,0.,1.)*.25,.03,1.);vec3 nn=normalize(frame(n,P,U)*vec3(m,sqrt(clamp(1.-dot(m,m),0.,1.))+.001));if(dot(nn,v)<0.)nn=normalize(nn+v*(.02-dot(nn,v)));
  // the baked light knows the wall; the bumps tilt it towards where the room is brighter
  Air q=air(P+n*30.);float t=clamp(lum(from(q,nn))/max(lum(from(q,n)),1e-3),.35,1.8);vec3 E=L*t*mix(.6,1.,C.a);
  for(int i=0;i<manN;i++){vec3 d=man[i].xyz-P;float l=length(d),r=man[i].w;E*=1.-clamp(max(dot(n,d/l),0.)*r*r/(l*l+r*r*.3),0.,.85);}
  vec3 f0=vec3(.08*mix(.5,.36,k)*mix(.55,1.,C.a));vec3 sp=vec3(0);if(plain<.5){sp=mirror(P,nn,v,R,E);float g=ssr*(1.-smoothstep(.30,.62,R));if(g>0.&&n.z>.7){vec3 w=normalize(mix(n,nn,.55));vec3 r=reflect(-v,w);if(r.z>.0){vec4 q=pond(P+n*1.5,r,R);sp=mix(sp,q.rgb,q.a*g);}}sp*=fres(f0,dot(nn,v),R);}O=vec4(col*E+sp+lamps(P,nn,v,col,f0,R),1.);
}`;
// Everything the workshop builds, many of each: Art/World/Shaders/kit.hlsl, jar.hlsl, pane.hlsl and mesh.hlsl.
GLSL.kitV=GLSL.head+GLSL.light+`uniform float span;
layout(location=0)in vec3 p;layout(location=1)in vec2 s;layout(location=2)in vec4 n;layout(location=3)in vec4 c;layout(location=4)in vec2 u;layout(location=8)in vec4 i0;layout(location=9)in vec4 i1;layout(location=10)in vec4 i2;
uniform mat4 pv;uniform vec3 lo,hi;out vec3 P,N,W,A0,A1,A2,A3;out vec4 C;out vec2 U;flat out int S;flat out float Id;
void main(){vec4 q=vec4(mix(lo,hi,p),1.);P=vec3(dot(i0,q),dot(i1,q),dot(i2,q));N=normalize(vec3(dot(i0.xyz,n.xyz),dot(i1.xyz,n.xyz),dot(i2.xyz,n.xyz)));C=c;U=u*span;S=int(s.x*255.+.5);W=vec3(i0.w,i1.w,i2.w);Id=fract(sin(dot(floor(P/31.7),vec3(12.99,78.23,37.72)))*43758.5);Air a=air(P+N*22.);A0=a.a;A1=a.x;A2=a.y;A3=a.z;gl_Position=pv*vec4(P,1.);}`;
GLSL.kitF=GLSL.head+GLSL.light+GLSL.skin+`float ign(vec2 p){return fract(52.9829189*fract(dot(p,vec2(.06711056,.00583715))));}
Air q0(vec3 a,vec3 b,vec3 c,vec3 d){return Air(a,b,c,d);}
in vec3 P,N,W,A0,A1,A2,A3;in vec4 C;in vec2 U;flat in int S;flat in float Id;out vec4 O;uniform float plain;uniform vec3 bulb;uniform vec4 Tone[18],Coat[18],Under[18],Look[18];uniform float Fine[18];uniform vec4 Real[18],mark;uniform float span;uniform vec3 dye[16];uniform vec2 mean[48];
void main(){vec3 n=normalize(N),v=normalize(eye-P);if(!gl_FrontFacing)n=-n;Air q=Air(A0,A1,A2,A3);
  if(S==14){int t=int(clamp(C.a*15.+.5,0.,15.));O=vec4(t==4?vec3(3.4,.05,.025):t==12?vec3(7.6,2.3,.36):t==2?bulb*.5:t==3?bulb*vec3(.15,.11,.07):bulb,1.);return;}
  if(S==13){float f=clamp(dot(v,n),0.,1.);vec4 c=texture(cloud,U/.21+vec2(time*.013*(Id-.5),time*.021+Id*7.));float live=.62+.38*sin(time*(.7+Id*1.9)+Id*40.)*sin(time*.31+Id*9.),core=pow(f,2.6)*(.45+1.1*c.r*c.g*2.),off=step(Id,.07);vec3 g=(vec3(1.,.42,.07)*core*live*2.6+vec3(.9,.20,.03)*pow(1.-f,2.2)*.35)*3.2*(1.-off);vec3 E=from(q,n),k=mix(vec3(.055,.022,.006),vec3(.035,.034,.030),off);O=vec4(k*E+g+(plain>.5?vec3(0):mirror(P,n,v,.12,E)*fres(vec3(.04),dot(n,v),.12)),1.);return;}
  if(S==12){vec2 r=U/1.7+W.xy*.0021;vec4 a=texture(cloud,r),b=texture(cloud,vec2(U.x*2.4+U.y*2.4,W.z*.0011)),c=texture(cloud,U/.33);float film=clamp(.16+(a.r-.4)*.9+(b.g-.5)*.55+(1.-C.r)*.55+C.b*.35+(c.b-.5)*.22,0.,1.);vec3 E=max(from(q,-v),from(q,v))*.6+from(q,n)*.4;float R=mix(.06,.7,film),fr=.04+.96*pow(max(0.,1.-abs(dot(n,v))),5.);O=vec4(E*mix(vec3(.10,.12,.11),vec3(.42,.42,.38),film)*film+(plain>.5?E:mirror(P,n,v,R,E))*fr,clamp(mix(.06,.62,film)+fr*.8,0.,.94));return;}
  float mask=1.;vec3 T,col,m;float R,M;float open=C.r;
  if(S==15&&abs(C.a*15.-7.)<.4){ // snow: runs out in single grains where it lies thin, a little blue where it is deep, glints
    float up=P.z-W.z,g0=texture(cloud,P.xy/143.+.2).g,g1=texture(cloud,P.xy/31.).r,g2=mix(hash(floor(P.xy*2.6)+.5),ign(gl_FragCoord.xy),clamp(length(fwidth(P.xy))*2.6-.5,0.,1.)),lie=up-.35-1.9*(g0-.42)-1.7*(g1-.42);if(C.b>.5&&lie<1.5*(g2-.5))discard;
    vec2 q=P.xy/112.+.3;vec4 s=texture(picS,vec3(q,mark.w)),f=texture(picS,vec3(q*4.3+.4,mark.w));vec3 c=texture(picC,vec3(q,mark.w)).rgb;c*=c;float m0=mean[int(mark.w)].x;vec2 e=(s.xy*2.-1.)*1.1+(f.xy*2.-1.)*.7;m=normalize(frame(n,P,P.xy*.01)*vec3(e,1.));
    col=vec3(.72,.75,.79)*mix(1.,lum(c)/m0,.9)*mix(vec3(.62,.72,.86),vec3(1),clamp(open*1.1,0.,1.));float dirt=C.b>.5?clamp(.16+(g0-.40)*.9,0.,.45)+clamp(1.-lie/2.6,0.,1.)*.42:clamp((g0-.5)*.6,0.,.2);col*=mix(vec3(1),vec3(.42,.38,.33),dirt*(.55+.9*g1));R=.62;M=0.;vec3 E=from(q0(A0,A1,A2,A3),normalize(mix(m,n,.35)))*mix(.45,1.,open);
    float gl=pow(hash(floor(P.xy*3.1)+floor(v.xy*70.)),90.);O=vec4(col*E*(1.+gl*2.5)+lamps(P,m,v,col,vec3(.03),R),1.);return;}
  if(S==17){vec2 w=fwidth(U)*1.2,s=abs(fract(U/vec2(.100,.034))-.5)*vec2(.100,.034);float bar=1.-clamp((s.y-.0026)/max(w.y,1e-5)+.5,0.,1.),rod=1.-clamp((s.x-.0032)/max(w.x,1e-5)+.5,0.,1.),far=clamp(max(w.y/.012,w.x/.03)-.6,0.,1.);if(mix(max(bar,rod),.45+.29-ign(gl_FragCoord.xy),far)<.45)discard;vec4 c=texture(cloud,U/1.3+W.xy*.004);float r=clamp((c.r+c.g*.6-.72)*3.,0.,1.);R=mix(.45,.86,r);M=1.-r;col=mix(vec3(.21,.205,.20),vec3(.105,.052,.030),r);m=n;}
  else{
  vec4 tone=Tone[S],coat=Coat[S],und=Under[S],look=Look[S];vec2 d=U/look.x,r=U/1.1+W.xy*.0031;vec4 D=texture(picS,vec3(d,Fine[S])),Us=texture(picS,vec3(r,mark.x));vec3 Uc=texture(picC,vec3(r,mark.x)).rgb;Uc*=Uc;
  vec4 c1=texture(cloud,U/3.1+W.yz*.0047),c2=texture(cloud,U.yx/.62+W.xz*.0083);T=tone.w>.5?dye[int(clamp(C.a*15.+.5,0.,15.))]:tone.rgb;vec2 k=(D.xy*2.-1.)*look.y;
  float grain=0.;vec4 re=Real[S];if(re.x>=0.){bool cross_=re.y<0.;vec2 q=(cross_?U.yx:U)/abs(re.y)+vec2(Id*7.31,Id*3.77);vec4 Q=texture(picS,vec3(q,re.x));vec3 qc=texture(picC,vec3(q,re.x)).rgb;qc*=qc;float m0=mean[int(re.x)].x,l=lum(qc)/m0;vec2 qm=Q.xy*2.-1.;if(cross_)qm=qm.yx;k=mix(k,qm*1.1,.85);T=mix(T*mix(1.,l,re.z),qc*lum(T)/m0,re.w);grain=Q.z-mean[int(re.x)].y;}
  T*=.82+.36*c1.r;T=mix(T,vec3(lum(T)),.10+.16*c1.g);R=coat.x*(.76+.48*c2.r)+(D.z-.6)*.35*look.y*(re.x>=0.?.2:1.)+grain*.9;
  if(coat.x<.55){vec4 a=texture(picS,vec3(U/.62+W.yx*.013,mark.y)),b=texture(picS,vec3(U.yx/.45+W.zx*.011,mark.z));float cut=clamp((a.z-mean[int(mark.y)].y)*2.2,0.,1.),wipe=(b.z-mean[int(mark.z)].y);R+=wipe*.55+cut*.18;k+=(a.xy*2.-1.)*.5;T*=1.+cut*.10;}
  if(look.z>.5&&re.x<0.){vec4 f=texture(cloud,vec2(U.x*.16+W.x*.01,U.y*3.7+c1.r*.35)),h=texture(cloud,vec2(U.x*.9,U.y*21.));float ring=clamp(f.r*1.6-.3,0.,1.);T*=mix(.55,1.28,ring)*mix(.80,1.12,h.g);R+=(.5-h.g)*.22;k+=vec2(0.,(h.g-.5)*.32);}
  float rust=clamp((Uc.r-Uc.b)*5.,0.,1.),edge=C.g;float w=clamp((edge*.95*und.w+(1.-open)*.10+(c2.g-.5)*.55+(c1.b-.5)*.45+(rust-.5)*.24-.60)*7.,0.,1.)*step(.01,und.w),deep=clamp((edge*und.w+(c2.g-.5)*.4-.86)*8.,0.,1.);
  vec3 X=mix(Uc*und.rgb*1.5,vec3(.33,.31,.29),deep*coat.w);col=mix(T,X,w);k=mix(k,(Us.xy*2.-1.)*.8,w);vec2 ux=dFdx(U),uy=dFdy(U);k+=rise(w,ux,uy,-.0012)*clamp(1.-(length(ux)+length(uy))*300.,0.,1.);
  R=mix(R,mix(coat.z,.38,deep*coat.w),w);M=mix(coat.y,deep*coat.w,w);
  float g=clamp((C.b*.9+(1.-open)*.55+(c1.g-.5)*.7+(c2.b-.5)*.35-.34)*1.25,0.,1.)*look.w,dust=clamp(n.z*1.5-.55,0.,1.)*clamp(.30+c2.r*.9,0.,1.)*look.w;
  col=mix(col,vec3(.052,.042,.031),g*.68);col=mix(col,vec3(.17,.150,.118),dust*.52);R=mix(R,.86,clamp(g*.72+dust*.7,0.,1.));M*=1.-clamp(g*.55+dust*.75,0.,1.);col*=mix(.50,1.,open);m=normalize(frame(n,P,U)*vec3(k,1.));}
  R=calm(clamp(R,.05,1.),m);M=clamp(M,0.,1.);vec3 f0=mix(vec3(.04),col,M);col*=1.-M;vec3 E=from(q,m)*mix(.30,1.,open);O=vec4(col*E+(plain>.5?f0*E:mirror(P,m,v,R,E)*fres(f0,dot(m,v),R))+lamps(P,m,v,col,f0,R),1.);
}`;
// Scanned furniture: every piece has its own photographs. Old dust lies on what faces up, each copy is a little different.
GLSL.propF=GLSL.head+GLSL.light+GLSL.skin+`
in vec3 P,N,W,A0,A1,A2,A3;in vec4 C;in vec2 U;flat in int S;flat in float Id;out vec4 O;uniform float plain;uniform sampler2DArray bigC,bigS,lowC,lowS;uniform vec2 skinAt[128];uniform vec3 bulb;
void main(){vec3 n=normalize(N),v=normalize(eye-P);if(!gl_FrontFacing)n=-n;Air q=Air(A0,A1,A2,A3);
  vec2 at=skinAt[S-32],dx=dFdx(U),dy=dFdy(U);vec3 c;vec4 s;if(at.x>.5){c=textureGrad(bigC,vec3(U,at.y),dx,dy).rgb;s=textureGrad(bigS,vec3(U,at.y),dx,dy);}else{c=textureGrad(lowC,vec3(U,at.y),dx,dy).rgb;s=textureGrad(lowS,vec3(U,at.y),dx,dy);}
  c*=c;vec2 m=s.xy*2.-1.;vec3 nn=normalize(frame(n,P,U)*vec3(m,sqrt(clamp(1.-dot(m,m),0.,1.))+.001));if(dot(nn,v)<0.)nn=normalize(nn+v*(.02-dot(nn,v)));
  c*=.86+.26*Id;vec4 k1=texture(cloud,P.xy/187.+Id*5.),k2=texture(cloud,(P.xz+P.yx)/61.+Id*9.);float dust=clamp(n.z*1.5-.5,0.,1.)*clamp(.18+k1.r*.75+(k2.g-.5)*.6,0.,1.);float R=s.z,M=s.w;
  float soil=clamp((1.-smoothstep(0.,26.,P.z-W.z))*(.25+k2.r*.7),0.,1.)*step(abs(n.z),.8);c=mix(c,vec3(.17,.150,.118),dust*.50);c=mix(c,c*vec3(.45,.40,.34),soil*.7);R=mix(R,.88,max(dust*.8,soil*.5));M*=1.-dust*.8;R=calm(clamp(R,.06,1.),nn);
  vec3 f0=mix(vec3(.04),c,M);vec3 lit=c*(1.-M);vec3 E=from(q,nn);float up=clamp(dot(nn,n),0.,1.);E*=mix(.75,1.,up);
  O=vec4(lit*E+(plain>.5?f0*E:mirror(P,nn,v,R,E)*fres(f0,dot(nn,v),R))+lamps(P,nn,v,lit,f0,R),1.);}`;
// People, guns and machines: Art/Milestone1/Shaders/suit.hlsl and glow.hlsl, tinted by the game.
GLSL.manV=GLSL.head+GLSL.light+`
layout(location=0)in vec3 p;layout(location=1)in vec2 s;layout(location=2)in vec4 n;layout(location=3)in vec4 c;layout(location=4)in vec4 b;layout(location=5)in vec4 w;
uniform mat4 pv;uniform vec3 lo,hi;uniform vec4 m0,m1,m2;uniform sampler2D bones;uniform int bone;out vec3 P,N,Q,Qn,A0,A1,A2,A3;out vec4 C;flat out int S;
vec4 row(int i,int k){int t=(bone+i)*3+k;return texelFetch(bones,ivec2(t%1536,t/1536),0);}
void main(){Q=mix(lo,hi,p);Qn=n.xyz;vec4 a=m0,d=m1,e=m2;if(bone>=0){a=d=e=vec4(0);for(int k=0;k<4;k++){float f=w[k];if(f<=0.)continue;int j=int(b[k]*255.+.5);a+=row(j,0)*f;d+=row(j,1)*f;e+=row(j,2)*f;}}
  vec4 q=vec4(Q,1.);P=vec3(dot(a,q),dot(d,q),dot(e,q));N=normalize(vec3(dot(a.xyz,n.xyz),dot(d.xyz,n.xyz),dot(e.xyz,n.xyz)));C=c;S=int(s.x*255.+.5);Air r=air(P+N*16.);A0=r.a;A1=r.x;A2=r.y;A3=r.z;gl_Position=pv*vec4(P,1.);}`;
GLSL.manF=GLSL.head+GLSL.light+GLSL.skin+`
in vec3 P,N,Q,Qn,A0,A1,A2,A3;in vec4 C;flat in int S;out vec4 O;uniform sampler2D wear;uniform vec4 sTint[19],sUnder[19],sTarn[19],sGrain[19],sKind[19],sFin[19],lookT[19],lookG[19];uniform float plain,lift,loose;
void main(){vec3 WN=normalize(N),v=normalize(eye-P);if(!gl_FrontFacing)WN=-WN;Air q0=Air(A0,A1,A2,A3);vec3 N0=normalize(Qn);
  if(S==8||S==9||S==18){float f=clamp(dot(WN,v),0.,1.);vec3 core=lookG[S].a>=0.?lookG[S].rgb:S==8?vec3(1.,.52,.16):S==9?vec3(1.,.42,.09):vec3(1.,.30,.06),rim=core*vec3(.55,.25,.18);float pw=lookG[S].a>=0.?lookG[S].a:1.;float c=pow(f,S==9?1.6:1.15),sw=.72+.28*sin(Q.z*.9+time*1.7+2.2*sin(Q.x*.6+time*.9));vec3 E=from(q0,WN);O=vec4(mix(rim*.4,core,c)*(S==9?sw*2.4:S==8?5.:7.)*pw+(plain>.5?vec3(0):mirror(P,WN,v,.1,E)*fres(vec3(.04),f,.1)),1.);return;}
  vec4 gr=sGrain[S],kd=sKind[S],fi=sFin[S],ta=sTarn[S];vec3 tint=lookT[S].a>=0.?lookT[S].rgb:sTint[S].rgb;if(loose>.5){kd.w=0.;fi.w*=.45;}
  vec3 w=abs(N0);w=w*w*w;w*=w;w/=w.x+w.y+w.z;vec3 q=Q/gr.x;float L=sTint[S].w;vec4 a=texture(picS,vec3(q.yz,L)),b=texture(picS,vec3(q.xz+.37,L)),c=texture(picS,vec3(q.xy+.71,L)),t=a*w.x+b*w.y+c*w.z;vec3 g=vec3(0.,a.rg-.502)*w.x+vec3(b.r-.502,0.,b.g-.502)*w.y+vec3(c.rg-.502,0.)*w.z;
  vec4 W1=mix(texture(wear,Q.xz/93.),texture(wear,Q.yz/93.+.4),w.x),W2=mix(texture(wear,Q.zx/21.+.2),texture(wear,Q.zy/21.+.7),w.x);
  vec3 K=C.rgb;float open=K.r,edge=clamp(K.g*2.-1.,0.,1.),dip=clamp(1.-K.g*2.,0.,1.),cav=clamp((1.-open)*1.3,0.,1.);vec3 col=tint*(1.+(W1.r-.5)*.34+(W2.g-.5)*.18);col*=mix(1.,.45+.92*t.b,gr.z);
  float rub=clamp(edge*1.6+(t.a-.5)*.55+(W2.b-.4)*.3-.12,0.,1.)*kd.x;col=mix(col,col*1.62+.018,rub);float hit=edge*1.35+t.a*.72+W1.g*.40+(W2.a-.5)*.22,chip=clamp((hit-1.10)*9.,0.,1.)*kd.y,ring=clamp((hit-.96)*6.,0.,1.)*kd.y*(1.-chip);col=mix(col,col*vec3(.60,.40,.27),ring*.75);col=mix(col,sUnder[S].rgb*(.65+.7*t.b),chip);
  float m=clamp(kd.z,0.,1.),tn=m*clamp(cav*1.25+W1.r*.65-.42,0.,1.);col=mix(col,ta.rgb*(.7+.6*W2.r),tn*ta.a);float grime=clamp(cav*1.15+(W2.r-.5)*.55+dip*.55-.16,0.,1.)*fi.z;col*=mix(vec3(1.),vec3(.33,.28,.235),grime);
  float up=clamp(WN.z*1.35-.2,0.,1.),dusty=clamp(up*(.22+.62*W1.b)+clamp(1.-Q.z/58.,0.,1.)*(.28+.6*W1.r)*kd.w,0.,1.)*fi.w*(.35+.65*open);col=mix(col,vec3(.30,.235,.165),dusty*.72);g*=2.*gr.y*(1.-.6*dusty);
  vec3 dpx=dFdx(Q),dpy=dFdy(Q),sx=dFdx(P),sy=dFdy(P);float hx=dot(g,dpx),hy=dot(g,dpy);vec3 r1=cross(sy,WN),r2=cross(WN,sx);float det=dot(sx,r1);vec3 nn=normalize(abs(det)*WN-sign(det)*(hx*r1+hy*r2)+WN*1e-9);
  float metal=clamp(max(m*(1.-tn*.75*ta.a),chip*.75),0.,1.)*(1.-dusty*.85)*(1.-grime*.35),R=clamp(fi.x+(t.b-.6)*-.22*gr.z+(W2.g-.5)*fi.y+grime*.22,0.,1.);R=mix(R,.47,chip*.8);R=mix(R,fi.x*.82,rub*.5);R=calm(clamp(mix(R,.93,dusty*.8),.05,1.),nn);
  col=clamp(col*mix(.62,1.,open),0.,1.);vec3 f0=mix(vec3(.04),col,metal);col*=1.-metal;vec3 E=from(q0,nn)+lift;E=(E+held(nn,E))*mix(.25,1.,open);vec3 c3=col*E+(plain>.5?f0*E:mirror(P,nn,v,R,E)*fres(f0,dot(nn,v),R))*mix(.35,1.,open)+lamps(P,nn,v,col,f0,R)+gleam(nn,v,f0,R)*mix(.2,1.,open);
  if(lookG[S].a>0.)c3+=lookG[S].rgb*lookG[S].a*(S==13?2.2:1.2);O=vec4(c3,1.);
}`;
// The same model many times in one go: the links of a chain.
GLSL.manyV=GLSL.manV.replace('uniform int bone;','uniform int bone;layout(location=8)in vec4 i0;layout(location=9)in vec4 i1;layout(location=10)in vec4 i2;').replace('vec4 a=m0,d=m1,e=m2;','vec4 a=i0,d=i1,e=i2;');
// Cubes, cylinders, balls: the plain shapes the game still builds things from.
GLSL.bitV=GLSL.head+GLSL.light+`
layout(location=0)in vec3 p;layout(location=1)in vec3 n;layout(location=8)in vec4 i0;layout(location=9)in vec4 i1;layout(location=10)in vec4 i2;layout(location=11)in vec4 tint;layout(location=12)in vec4 glow;
uniform mat4 pv;out vec3 P,N,Q,A0,A1,A2,A3;out vec4 T,G;
void main(){vec4 q=vec4(p,1.);Q=p;P=vec3(dot(i0,q),dot(i1,q),dot(i2,q));vec3 a=i0.xyz,b=i1.xyz,c=i2.xyz;vec3 k=vec3(dot(vec3(a.x,b.x,c.x),vec3(a.x,b.x,c.x)),dot(vec3(a.y,b.y,c.y),vec3(a.y,b.y,c.y)),dot(vec3(a.z,b.z,c.z),vec3(a.z,b.z,c.z)));vec3 m=n/max(k,vec3(1e-9));N=normalize(vec3(dot(a,m),dot(b,m),dot(c,m)));T=tint;G=glow;Air r=air(P+N*16.);A0=r.a;A1=r.x;A2=r.y;A3=r.z;gl_Position=pv*vec4(P,1.);}`;
GLSL.bitF=GLSL.head+GLSL.light+`
in vec3 P,N,Q,A0,A1,A2,A3;in vec4 T,G;out vec4 O;uniform float plain;
void main(){vec3 n=normalize(N),v=normalize(eye-P);Air q=Air(A0,A1,A2,A3);float metal=T.a,rough=.46+.2*noise(P*.4);vec3 col=T.rgb*(.86+.2*noise(P*.13)),f0=mix(vec3(.04),col,metal);col*=1.-metal;vec3 E=from(q,n);O=vec4(col*E+(plain>.5?f0*E:mirror(P,n,v,rough,E)*fres(f0,dot(n,v),rough))+lamps(P,n,v,col,f0,rough)+G.rgb,1.);}`;
// A badge: struck metal and enamel, as in badge.hlsl. Each corner brings its own colour and says whether it is metal.
GLSL.pinV=GLSL.bitV.replace('layout(location=8)','layout(location=2)in vec4 ink;layout(location=8)').replace('T=tint;','T=ink;');
GLSL.pinF=GLSL.bitF.replace('rough=.46+.2*noise(P*.4)','rough=mix(.15,.46-.2*clamp(dot(T.rgb,vec3(.3,.5,.2))*2.2,0.,1.),T.a)').replace('T.rgb*(.86+.2*noise(P*.13))','T.rgb');
// Smoke, soot, sparks and flashes: cards that always face the eye, blended by what they are.
GLSL.puffV=GLSL.head+`
layout(location=0)in vec2 p;layout(location=8)in vec4 i0;layout(location=9)in vec4 i1;layout(location=10)in vec4 i2;layout(location=11)in vec4 tint;layout(location=12)in vec4 glow;
uniform mat4 pv;out vec2 U;out vec4 T,G;out vec3 P;void main(){U=p*2.;vec4 q=vec4(p*100.,0.,1.);P=vec3(dot(i0,q),dot(i1,q),dot(i2,q));T=tint;G=glow;gl_Position=pv*vec4(P,1.);}`;
GLSL.puffF=GLSL.head+GLSL.light+`
float gas(vec2 x){vec2 i=floor(x),f=fract(x);f=f*f*(3.-2.*f);return mix(mix(hash(i),hash(i+vec2(1,0)),f.x),mix(hash(i+vec2(0,1)),hash(i+vec2(1,1)),f.x),f.y);}
in vec2 U;in vec4 T,G;in vec3 P;out vec4 O;uniform sampler2D deep;uniform vec2 size;uniform vec2 zz;
void main(){float r=length(U),k=G.w;float z=texelFetch(deep,ivec2(gl_FragCoord.xy),0).r;float far=zz.x/(zz.y-z*2.+1.),me=zz.x/(zz.y-gl_FragCoord.z*2.+1.);float soft=clamp((far-me)/28.,0.,1.);
  if(k<.5||k>1.5&&k<2.5){float n=noise(vec3(U*1.7,T.a*7.+dot(floor(P*.02),vec3(3,5,7))))*.5+noise(vec3(U*4.1,3.+T.a*5.))*.3;float a=clamp(1.-r+n*.45,0.,1.);a*=a*(1.-smoothstep(.75,1.,r));vec3 E=from(air(P),vec3(0,0,1));float dark=k>1.5?.25:1.;O=vec4((T.rgb*E*dark+G.rgb*a)*a*soft*.55,a*soft*(k>1.5?.7:.42));}
  else if(k>3.5){ // fire: Art/Milestone1/Shaders/flame.hlsl, change them together
    float t=G.y,s=floor(G.x),a=clamp((G.x-s-.05)/.9,0.,1.);vec2 q=U,w=q*vec2(1.6,2.1)+vec2(-t*5.2+s*3.7,s*7.3);
    q+=vec2(.26,.34)*(vec2(gas(w),gas(w+vec2(17.3,9.1)))-.5)*(1.+.6*a);r=length(vec2(q.x>0.?q.x*1.12:q.x*.94,q.y*(1.+.8*clamp(-q.x,0.,1.))));
    float n=gas(q*vec2(2.4,4.)+vec2(-t*9.+s*11.,s*5.))*.6+gas(q*vec2(5.4,9.)+vec2(-t*15.-s*4.,s*13.))*.4,d=(1.-r*r)*1.35+(n-.5)*1.5-.3-.55*a*a;
    float body=smoothstep(0.,.28,d)*(1.-smoothstep(.84,1.,max(abs(U.x),abs(U.y))))*soft,heat=clamp(d*.95*(1.-.5*a),0.,1.),B=max(T.r,max(T.g,max(T.b,.001)));
    vec3 K=T.rgb/B,C=mix(K*K*K*.8,K,smoothstep(.05,.5,heat));C=mix(C,mix(K,vec3(1.,.95,.8),.7),smoothstep(.5,1.,heat));
    O=vec4(C*B*(.25+3.6*heat*heat)*body,body*(.25+.35*heat));}
  else if(k<1.5){float s=.55*pow(max(0.,1.-r),4.5)+.5*pow(max(0.,1.-abs(U.x*U.y)*44.),3.)*pow(max(0.,1.-r),1.6);O=vec4(T.rgb*s*soft*3.,0.);}
  else{ // a spray of hot splinters: thin lines away from the middle, no two alike
    float t=atan(U.y,U.x)*.159155+.5,s=.4*pow(max(0.,1.-r*2.4),3.);for(int j=0;j<2;j++){float N=j==0?15.:10.,q=t*N+float(j)*.37+T.a*17.,i=mod(floor(q),N),a=hash(vec2(i*1.7+T.a*91.,float(j)*7.+1.)),b=hash(vec2(i*3.1+2.,T.a*53.+float(j)*5.)),x=(fract(q)-.2-.6*a)/N*6.2832*r,w=.008+.012*b,lo=.06+.34*b,hi=min(1.,lo+.22+.42*a);s+=exp(-x*x/(w*w))*smoothstep(lo-.05,lo,r)*(1.-smoothstep(hi-.2,hi,r));}
    O=vec4(T.rgb*s*soft*2.4,0.);}
}`;
GLSL.fullV=GLSL.head+`out vec2 U;void main(){vec2 p=vec2((gl_VertexID<<1)&2,gl_VertexID&2);U=p;gl_Position=vec4(p*2.-1.,1.,1.);}`;
// The world outside: a photograph of a winter graveyard, turned to our sun (Art/World/outside.py). Nine readings enlarge it without squares.
GLSL.skyF=GLSL.head+`in vec2 U;out vec4 O;uniform mat3 look;uniform vec2 tanf;uniform vec3 sun;uniform sampler2D pano;
vec3 out_(vec3 d){vec2 s=vec2(2048.,1024.),p=vec2(atan(d.y,d.x)/6.2831853,acos(clamp(d.z,-1.,1.))/3.14159265)*s-.5,i=floor(p),f=p-i;
 vec2 w0=f*(-.5+f*(1.-.5*f)),w1=1.+f*f*(-2.5+1.5*f),w2=f*(.5+f*(2.-1.5*f)),w3=f*f*(-.5+.5*f),w=w1+w2,a=(i-.5)/s,b=(i+.5+w2/w)/s,c=(i+2.5)/s;
 vec3 q=(textureLod(pano,vec2(b.x,a.y),0.).rgb*w0.y+textureLod(pano,vec2(b.x,c.y),0.).rgb*w3.y)*w.x+(textureLod(pano,vec2(a.x,b.y),0.).rgb*w0.x+textureLod(pano,vec2(c.x,b.y),0.).rgb*w3.x+textureLod(pano,b,0.).rgb*w.x)*w.y;
 q/=w.x*w.y+w.x*(w0.y+w3.y)+w.y*(w0.x+w3.x);return max(exp2(clamp(q,0.,1.)*10.55170)-1.,0.)*.02;}
void main(){vec3 d=normalize(look*vec3((U*2.-1.)*tanf,1.));float s=max(dot(d,sun),0.);vec3 c=out_(d)+vec3(1.,.80,.56)*(pow(s,18.)*.7+pow(s,220.)*2.6+pow(s,2600.)*60.);O=vec4(c,1.);}`;
// Dust in the air, lit by the same probes: walks from the eye to what is seen and gathers light.
GLSL.fogF=GLSL.head+GLSL.beam+`in vec2 U;out vec4 O;uniform int lampN;uniform vec4 lampAt[8];uniform vec4 lampC[8];uniform vec4 lampD[8];uniform sampler2D deep;uniform sampler3D mist;uniform vec3 eye,mistLo,mistHi;uniform mat3 look;uniform vec2 tanf,zz;uniform float time,thick;uniform sampler3D rays;uniform vec3 raysLo,raysHi,sun;uniform float raysOn;
float ign(vec2 p){return fract(52.9829189*fract(dot(p,vec2(.06711056,.00583715))));}
void main(){float z=textureLod(deep,U,0.).r;float d=zz.x/(zz.y-z*2.+1.);vec3 r=look*vec3((U*2.-1.)*tanf,1.);float k=length(r);float far=min(d,6500.)*k;r/=k;const int N=24;int few=min(lampN,3);float face=dot(r,sun),glow=.0796*(.62/pow(1.36-1.2*face,1.5)+.38);vec3 s=vec3(0);float t=1.,j=ign(gl_FragCoord.xy+mod(time*60.,64.)*5.588),was=0.;
  for(int i=0;i<N;i++){float a=(float(i)+j)/float(N);float x=far*a*a;float w=x-was;was=x;vec3 p=eye+r*x;vec3 q=(p-mistLo)/(mistHi-mistLo);vec3 l=textureLod(mist,q,0.).rgb;l=l*l*60.;l/=1.+dot(l,vec3(.24,.48,.08));   // out in the snow the haze must not swallow whoever stands in it
    if(raysOn>.5){vec3 h=(p-raysLo)/(raysHi-raysLo);if(all(greaterThan(h,vec3(0)))&&all(lessThan(h,vec3(1)))){vec3 e=min(h,1.-h)*(raysHi-raysLo);l+=vec3(1.,.90,.74)*(raysOn*glow*textureLod(rays,h,0.).r*smoothstep(0.,320.,min(e.x,e.y))*smoothstep(0.,620.,raysHi.z-p.z));}}
    // The dust in a beam. Whoever looks along it sees little, whoever looks into it is blind.
    for(int k=0;k<few;k++){vec3 e=(lampAt[k].xyz-p)*.01;float l2=dot(e,e);vec3 v=e*inversesqrt(l2+1e-6);float c=lampD[k].w<-1.5?0.:cone(v,lampD[k]);if(k==beamOn&&c>.001)c*=shade(p,vec3(0));float h=.88/pow(max(1.12-.7*dot(v,r),.1),1.5)*.0796;l+=lampC[k].rgb*lampC[k].w*(c*h*(k==beamOn?2.8:lampD[k].w>-1.5&&lampD[k].w<.2?1.5:14.)/(l2+.09));}
    float dn=thick*w;float g=exp(-dn);s+=t*(1.-g)*l;t*=g;}
  O=vec4(s,t);}`;
// How much of the half sphere over a point is open, judged from the picture's depth: three slices, both ways, five steps each.
GLSL.nookF=GLSL.head+`in vec2 U;out vec4 O;uniform highp sampler2D deep;uniform vec2 zz,tanf,px;uniform float time;
float lin(vec2 u){float z=textureLod(deep,u,0.).r;return z<.0402?-1.:zz.x/(zz.y-z*2.+1.);}
vec3 at(vec2 u,float d){return vec3((u*2.-1.)*tanf*d,-d);}
float ign(vec2 p){return fract(52.9829189*fract(dot(p,vec2(.06711056,.00583715))));}
void main(){float d=lin(U);if(d<0.||d>9000.){O=vec4(1.,d<0.?0.:1.,0.,1.);return;}vec3 p=at(U,d);
  vec2 ex=vec2(px.x,0.),ey=vec2(0.,px.y);float l=lin(U-ex),r=lin(U+ex),b=lin(U-ey),t=lin(U+ey);vec3 dx=abs(l-d)<abs(r-d)?p-at(U-ex,l):at(U+ex,r)-p,dy=abs(b-d)<abs(t-d)?p-at(U-ey,b):at(U+ey,t)-p;vec3 n=normalize(cross(dx,dy)),v=normalize(-p);
  float R=min(70.,d*.35),pr=R/(d*tanf.y)*.5;vec2 as=vec2(px.x/px.y,1.);float j=ign(gl_FragCoord.xy),j2=fract(j*7.13+.37),open=0.;
  for(int s=0;s<3;s++){float a=(float(s)+j)*1.0472;vec2 w=vec2(cos(a),sin(a));vec3 D=vec3(w,0.),o=D-dot(D,v)*v,ax=normalize(cross(D,v)),pn=n-ax*dot(n,ax);float pl=length(pn)+1e-5,sg=sign(dot(o,pn)),cn=clamp(dot(pn,v)/pl,0.,1.),g=sg*acos(cn);
    float h[2];for(int k=0;k<2;k++){float side=k==0?-1.:1.,c=-1.;for(int i=0;i<5;i++){float f=(float(i)+.25+.75*j2)/5.;f*=f;vec2 u=U+w*side*(f*pr*as+px*1.5);if(u.x<0.||u.y<0.||u.x>1.||u.y>1.)break;float q=lin(u);if(q<0.)continue;vec3 e=at(u,q)-p;float m=length(e);float fall=clamp(1.-m*m/(R*R*1.6),0.,1.);c=max(c,mix(-1.,dot(e/m,v),fall));}h[k]=c;}
    float a0=g+max(-acos(clamp(h[0],-1.,1.))-g,-1.5708),a1=g+min(acos(clamp(h[1],-1.,1.))-g,1.5708),sn=sin(g);
    open+=pl*.25*((cn+2.*a0*sn-cos(2.*a0-g))+(cn+2.*a1*sn-cos(2.*a1-g)));}
  O=vec4(clamp(open/3.,0.,1.),clamp(d/9000.,0.,1.),0.,1.);}`;
GLSL.nookOnF=GLSL.head+`in vec2 U;out vec4 O;uniform sampler2D nook;uniform vec2 px;uniform float much;
void main(){vec4 c=textureLod(nook,U,0.);if(c.y<=0.){O=vec4(1);return;}float s=0.,w=0.;for(int y=-2;y<=2;y++)for(int x=-2;x<=2;x++){vec2 q=textureLod(nook,U+vec2(x,y)*px,0.).xy;float k=q.y<=0.?0.:exp(-abs(q.y-c.y)/(c.y*.035+1e-5))*(3.-.5*length(vec2(x,y)));s+=q.x*k;w+=k;}
  float a=w>0.?s/w:1.;a=mix(1.,a,much);O=vec4(pow(vec3(a),vec3(.94,1.,1.05)),1.);}`;
GLSL.halfF=GLSL.head+`in vec2 U;out vec4 O;uniform sampler2D src;void main(){vec3 c=texture(src,U).rgb;O=vec4(c.r>0.?min(c.r,200.):0.,c.g>0.?min(c.g,200.):0.,c.b>0.?min(c.b,200.):0.,1.);}`;
GLSL.downF=GLSL.head+`in vec2 U;out vec4 O;uniform sampler2D src;uniform vec2 px;uniform float first;vec3 g(vec2 o){vec3 c=texture(src,U+o*px).rgb;c=vec3(c.r>0.?c.r:0.,c.g>0.?c.g:0.,c.b>0.?c.b:0.);if(first>.5){c=min(c,6e4);float l=max(c.r,max(c.g,c.b));c*=1./(1.+l*.12);}return c;}
void main(){vec3 c=g(vec2(0))*4.+g(vec2(1,1))+g(vec2(-1,1))+g(vec2(1,-1))+g(vec2(-1,-1))+(g(vec2(2,0))+g(vec2(-2,0))+g(vec2(0,2))+g(vec2(0,-2)))*.5;O=vec4(c/10.,1.);}`;
GLSL.upF=GLSL.head+`in vec2 U;out vec4 O;uniform sampler2D src;uniform vec2 px;uniform float gain;void main(){vec3 c=texture(src,U).rgb*4.;for(int i=0;i<8;i++){float a=float(i)*.7854;c+=textureLod(src,U+vec2(cos(a),sin(a))*px*1.6,0.).rgb;}O=vec4(c/12.*gain,1.);}`;
GLSL.meterF=GLSL.head+`in vec2 U;out vec4 O;uniform sampler2D src,old;uniform float speed,start;void main(){float s=0.,w=0.,h=0.;for(int y=0;y<12;y++)for(int x=0;x<16;x++){vec2 u=(vec2(x,y)+.5)/vec2(16.,12.);float l=dot(textureLod(src,u,0.).rgb,vec3(.3,.6,.1));float k=1.-.7*length(u-.5);s+=log(max(l,.0008))*k;h+=l*l*l*l*k;w+=k;}vec2 t=vec2(exp(s/w),pow(max(h/w,1e-16),.25)),a=max(texelFetch(old,ivec2(0),0).rg,vec2(1e-4));O=vec4(start>.5?t:exp(mix(log(a),log(t),speed)),0.,1.);}`;
GLSL.lastV=GLSL.head+`out vec2 U;flat out float X;uniform sampler2D meter;uniform float bias;void main(){vec2 p=vec2((gl_VertexID<<1)&2,gl_VertexID&2);U=p;X=bias*lid(texelFetch(meter,ivec2(0),0).rg);gl_Position=vec4(p*2.-1.,1.,1.);}`;
GLSL.lastF=GLSL.head+`in vec2 U;flat in float X;out vec4 O;uniform sampler2D src,bloom,fog;uniform vec2 px,fogPx;uniform float time,hurt,dead;
float h(vec2 p){vec3 q=fract(vec3(p.xyx)*.1031);q+=dot(q,q.yzx+33.33);return fract((q.x+q.y)*q.z);}
vec3 film(vec3 x){x*=.82;vec3 a=x*(2.51*x+.03),b=x*(2.43*x+.59)+.14;return clamp(a/b,0.,1.);}
void main(){vec2 c=U-.5;float r2=dot(c,c);vec3 k=texelFetch(src,ivec2(gl_FragCoord.xy),0).rgb;k=vec3(k.r>0.?min(k.r,6e4):0.,k.g>0.?min(k.g,6e4):0.,k.b>0.?min(k.b,6e4):0.);
  // a spark that stands alone among its eight neighbours is no spark, only a bevel thinner than a pixel
  float M=0.;for(int i=0;i<9;i++)if(i!=4)M=max(M,dot(texelFetch(src,clamp(ivec2(gl_FragCoord.xy)+ivec2(i%3-1,i/3-1),ivec2(0),textureSize(src,0)-1),0).rgb,vec3(.3,.6,.1)));k*=min(1.,(M*1.15+.001)/max(dot(k,vec3(.3,.6,.1)),1e-5));
  vec4 f=vec4(0);for(int y=-1;y<=1;y++)for(int x=-1;x<=1;x++)f+=textureLod(fog,U+vec2(x,y)*fogPx,0.);f/=9.;k=k*f.a+f.rgb;
  k+=texture(bloom,U).rgb*.075;k*=X;k*=1.-1.05*r2;k*=mix(vec3(1.),vec3(1.04,1.,.95),clamp(dot(k,vec3(.33)),0.,1.));k=film(k);
  float l=dot(k,vec3(.3,.6,.1));k=mix(vec3(l),k,1.08);k=mix(k,k*vec3(.93,1.0,1.03),(1.-l)*.55);k=pow(k,vec3(1./2.2));k=mix(k,smoothstep(0.,1.,k),.22);
  k=mix(k,vec3(dot(k,vec3(.3,.6,.1))),hurt*.6);k.gb*=1.-hurt*.35*smoothstep(.05,.5,r2);k*=1.-dead*.75;O=vec4(k+(h(gl_FragCoord.xy+fract(time)*517.)-.5)/255.,1.);}`;
// A smaller picture drawn up to the size of the window along its edges instead of across them: FidelityFX Super Resolution 1.0 (EASU), (c) 2021 Advanced Micro Devices, Inc., MIT licence.
GLSL.growF=GLSL.head+`in vec2 U;out vec4 O;uniform sampler2D src;uniform vec2 from;ivec2 at,top;
vec3 T(int x,int y){return texelFetch(src,clamp(at+ivec2(x,y),ivec2(0),top),0).rgb;}float L(vec3 c){return c.r*.5+c.g+c.b*.5;}
void lean(inout vec2 d,inout float len,float w,float A,float B,float C,float D,float E){float x=D-B,y=E-A,p=clamp(abs(x)/max(max(abs(D-C),abs(C-B)),1e-5),0.,1.),q=clamp(abs(y)/max(max(abs(E-C),abs(C-A)),1e-5),0.,1.);d+=vec2(x,y)*w;len+=(p*p+q*q)*w;}
void tap(inout vec3 c,inout float w,vec2 o,vec2 d,vec2 l,float lob,float clp,vec3 t){vec2 v=vec2(dot(o,d),o.y*d.x-o.x*d.y)*l;float q=min(dot(v,v),clp),b=.4*q-1.,a=lob*q-1.;b=1.5625*b*b-.5625;a*=a;c+=t*(a*b);w+=a*b;}
void main(){vec2 pp=U*from-.5,fp=floor(pp);pp-=fp;at=ivec2(fp);top=ivec2(from)-1;
  vec3 b=T(0,-1),c=T(1,-1),e=T(-1,0),f=T(0,0),g=T(1,0),h=T(2,0),i=T(-1,1),j=T(0,1),k=T(1,1),l=T(2,1),n=T(0,2),o=T(1,2);
  float bL=L(b),cL=L(c),eL=L(e),fL=L(f),gL=L(g),hL=L(h),iL=L(i),jL=L(j),kL=L(k),lL=L(l),nL=L(n),oL=L(o);vec2 d=vec2(0);float len=0.;
  lean(d,len,(1.-pp.x)*(1.-pp.y),bL,eL,fL,gL,jL);lean(d,len,pp.x*(1.-pp.y),cL,fL,gL,hL,kL);lean(d,len,(1.-pp.x)*pp.y,fL,iL,jL,kL,nL);lean(d,len,pp.x*pp.y,gL,jL,kL,lL,oL);
  float r=dot(d,d);d=r<3e-5?vec2(1.,0.):d*inversesqrt(r);len*=.5;len*=len;float s=1./max(abs(d.x),abs(d.y));vec2 l2=vec2(1.+(s-1.)*len,1.-.5*len);float lob=.5-.29*len,clp=1./lob;
  vec3 lo=min(min(f,g),min(j,k)),hi=max(max(f,g),max(j,k)),a=vec3(0);float w=0.;
  tap(a,w,vec2(0,-1)-pp,d,l2,lob,clp,b);tap(a,w,vec2(1,-1)-pp,d,l2,lob,clp,c);tap(a,w,vec2(-1,1)-pp,d,l2,lob,clp,i);tap(a,w,vec2(0,1)-pp,d,l2,lob,clp,j);tap(a,w,-pp,d,l2,lob,clp,f);tap(a,w,vec2(-1,0)-pp,d,l2,lob,clp,e);
  tap(a,w,vec2(1,1)-pp,d,l2,lob,clp,k);tap(a,w,vec2(2,1)-pp,d,l2,lob,clp,l);tap(a,w,vec2(2,0)-pp,d,l2,lob,clp,h);tap(a,w,vec2(1,0)-pp,d,l2,lob,clp,g);tap(a,w,vec2(1,2)-pp,d,l2,lob,clp,o);tap(a,w,vec2(0,2)-pp,d,l2,lob,clp,n);O=vec4(clamp(a/w,lo,hi),1.);}`;
// Sharpens as far as nothing rings (RCAS of the same library), then the grain of the film.
GLSL.crispF=GLSL.head+`in vec2 U;out vec4 O;uniform sampler2D src;uniform float much,time;
float r1(vec2 p){vec3 q=fract(vec3(p.xyx)*.1031);q+=dot(q,q.yzx+33.33);return fract((q.x+q.y)*q.z);}
vec3 T(ivec2 p){return texelFetch(src,clamp(p,ivec2(0),textureSize(src,0)-1),0).rgb;}
void main(){ivec2 p=ivec2(gl_FragCoord.xy);vec3 b=T(p+ivec2(0,-1)),d=T(p+ivec2(-1,0)),e=T(p),f=T(p+ivec2(1,0)),h=T(p+ivec2(0,1));vec3 lo=min(min(b,d),min(f,h)),hi=max(max(b,d),max(f,h));
  vec3 a=min(lo,e)/max(4.*hi,vec3(1e-4)),c=(1.-max(hi,e))/min(4.*lo-4.,vec3(-1e-4)),l=max(-a,c);float w=max(-.1875,min(max(l.r,max(l.g,l.b)),0.))*much;vec3 k=(w*(b+d+f+h)+e)/(4.*w+1.);
  float g=dot(k,vec3(.3,.6,.1));k+=(r1(gl_FragCoord.xy+fract(time)*917.)-.5)*(.022*(1.-g)+.006);O=vec4(k,1.);}`;
// The game's own screen. Colours come linear and are mixed the way a monitor counts them, as the engine does it.
GLSL.inkV=GLSL.head+`layout(location=0) in vec2 p;layout(location=1) in vec4 c;uniform vec2 size;out vec4 C;
void main(){vec3 k=clamp(c.rgb,0.,1.);C=vec4(mix(k*12.92,1.055*pow(max(k,vec3(1e-5)),vec3(1./2.4))-.055,step(.0031308,k)),clamp(c.a,0.,1.));gl_Position=vec4(p.x/size.x*2.-1.,1.-p.y/size.y*2.,0.,1.);}`;
GLSL.inkF=GLSL.head+`in vec4 C;out vec4 O;void main(){O=C;}`;
GLSL.nothing=GLSL.head+`void main(){}`;
