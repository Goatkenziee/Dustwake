// The forged things of the preview: the guns from the new workshop and the hunter. Their skins were baked and painted for them alone
// (Bench/web/forge.py): colour with openness, normal, roughness, metal, and what glows, gets hot or lies on the glass.
GLSL.forgeV=GLSL.head+GLSL.light+`
layout(location=0)in vec3 p;layout(location=1)in vec2 s;layout(location=2)in vec4 n;layout(location=3)in vec4 t;layout(location=4)in vec2 u;
uniform mat4 pv;uniform vec3 lo,hi;uniform float flip;uniform vec4 m0,m1,m2;out vec3 P,N,A0,A1,A2,A3;out vec4 T;out vec2 U;
void main(){vec3 k=vec3(1.,flip,1.),a=n.xyz*k,b=t.xyz*k;vec4 h=vec4(mix(lo,hi,p)*k,1.);P=vec3(dot(m0,h),dot(m1,h),dot(m2,h));N=normalize(vec3(dot(m0.xyz,a),dot(m1.xyz,a),dot(m2.xyz,a)));
  T=vec4(dot(m0.xyz,b),dot(m1.xyz,b),dot(m2.xyz,b),(t.w<0.?-1.:1.)*flip);U=u;Air r=air(P+N*8.);A0=r.a;A1=r.x;A2=r.y;A3=r.z;gl_Position=pv*vec4(P,1.);}`;
// What has bones: gloves and sleeves, and later whole people.
GLSL.softV=GLSL.forgeV.replace('uniform mat4 pv;','layout(location=5)in vec4 b;layout(location=6)in vec4 w;uniform sampler2D bones;uniform int bone;uniform mat4 pv;').replace('void main(){',`vec4 row(int i,int k){int t=(bone+i)*3+k;return texelFetch(bones,ivec2(t%1536,t/1536),0);}
void main(){vec4 m0=vec4(0),m1=vec4(0),m2=vec4(0);for(int k=0;k<4;k++){float f=w[k];if(f<=0.)continue;int j=int(b[k]*255.+.5);m0+=row(j,0)*f;m1+=row(j,1)*f;m2+=row(j,2)*f;}
`).replace('vec3 k=vec3(1.,flip,1.),a=n.xyz*k,b=t.xyz*k;','vec3 k=vec3(1.,flip,1.),a=n.xyz*k,c=t.xyz*k;').replace('T=vec4(dot(m0.xyz,b),dot(m1.xyz,b),dot(m2.xyz,b),','T=vec4(dot(m0.xyz,c),dot(m1.xyz,c),dot(m2.xyz,c),').replace('uniform vec4 m0,m1,m2;','');
GLSL.forgeF=GLSL.head+GLSL.light+`
in vec3 P,N,A0,A1,A2,A3;in vec4 T;in vec2 U;out vec4 O;uniform sampler2D fc,fs,fe;uniform float plain,lift,heat,clear;uniform vec4 core,dye;uniform vec3 band;
// How much of the surroundings a surface gives back: the usual fit for the whole lobe instead of one direction.
vec3 give(vec3 f0,float r,float c){vec4 a=vec4(-1.,-.0275,-.572,.022)*r+vec4(1.,.0425,1.04,-.04);float q=min(a.x*a.x,exp2(-9.28*c))*a.x+a.y;vec2 k=vec2(-1.04,1.04)*q+a.zw;return f0*k.x+k.y;}
void main(){vec3 n0=normalize(N),v=normalize(eye-P);vec4 c=texture(fc,U),s=texture(fs,U);vec2 e=texture(fe,U).rg;Air q0=Air(A0,A1,A2,A3);
  if(clear>.5){if(!gl_FrontFacing)n0=-n0;float f=clamp(dot(n0,v),0.,1.),dirt=e.g*.6;vec3 E=from(q0,n0)+lift,d=vec3(.30,.26,.20);E+=held(n0,E);
    vec3 k=mirror(P,n0,v,.05,E)*give(vec3(.045),.05,f)+d*E*dirt+lamps(P,n0,v,d*dirt,vec3(.045),.09);O=vec4(k+core.rgb*max(core.a,0.)*.05,clamp(dirt+.05+.45*pow(1.-f,3.),0.,.92));return;}
  vec3 t=T.xyz-n0*dot(T.xyz,n0);t*=inversesqrt(max(dot(t,t),1e-12));vec3 b=cross(n0,t)*T.w;vec2 m=s.xy*2.-1.;vec3 n=normalize(t*m.x+b*m.y+n0*sqrt(max(.03,1.-dot(m,m))));
  float w=dot(n,v);if(w<.03)n=normalize(n+v*(.06-w));w=clamp(dot(n,v),.02,1.);
  vec3 col=pow(c.rgb,vec3(2.2));if(dye.a>.5){float b=smoothstep(.62,.85,e.g);col*=mix(mix(vec3(1.),dye.rgb,min(1.,e.g*2.22)),band,b);}float open=c.a,metal=s.w,R=clamp(s.z,.06,1.);vec3 dx=dFdx(n),dy=dFdy(n);R=sqrt(min(1.,R*R+min(.09,.25*(dot(dx,dx)+dot(dy,dy)))));
  vec3 f0=mix(vec3(.04),col,metal),d=col*(1.-metal),E=from(q0,n)+lift;E+=held(n,E);float way=clamp(pow(w+open,exp2(-16.*R-1.))-1.+open,0.,1.);
  vec3 o=d*E*mix(.28,1.,open)+(plain>.5?f0*E*open:mirror(P,n,v,R,E)*give(f0,R,w)*way)+lamps(P,n,v,d,f0,R)*mix(.35,1.,open)+gleam(n,v,f0,R)*mix(.2,1.,open);
  float X=lid(texelFetch(meter0,ivec2(0),0).rg);   // what glows looks the same in the dark cellar and in the snow: the eye has set itself to the room
  o+=core.rgb*max(core.a,0.)*e.r*1.15*mix(.14,1.,w*w)*pow(X,-.6);float h=clamp(heat,0.,1.)*e.g;o+=vec3(1.,.035+.21*h*h,.004+.04*h*h*h)*h*h*h*2.1*mix(.35,1.,s.z)*mix(.5,1.,open)*clamp(1.2-1.1*dot(col,vec3(.33)),0.,1.);O=vec4(o,1.);}`;
// Two files become three pictures. The grey sheet: normal right, normal down, roughness, then metal | openness over glow | heat.
GLSL.forgeCopy=GLSL.head+`layout(location=0)out vec4 A;layout(location=1)out vec4 B;uniform sampler2D a,b;uniform float side,part;
float g(float x,float y){return texelFetch(b,ivec2(gl_FragCoord.xy)+ivec2(x*side,y*side),0).r;}
float q(float x,float y){vec2 p=clamp(gl_FragCoord.xy*(part>.5?1.:.5),vec2(.5),vec2(side*.5-.5))+vec2(x,y)*side;return texture(b,p/vec2(side,side*4.)).r;}
void main(){if(part>.5){A=vec4(q(0.,3.5),q(.5,3.5),0.,1.);B=vec4(0);return;}A=vec4(texelFetch(a,ivec2(gl_FragCoord.xy),0).rgb,q(.5,3.));B=vec4(g(0.,0.),g(0.,1.),g(0.,2.),q(0.,3.));}`;
GLSL.forgeMip=GLSL.head+`layout(location=0)out vec4 A;layout(location=1)out vec4 B;uniform sampler2D pc,ps;
void main(){ivec2 p=ivec2(gl_FragCoord.xy)*2;vec4 c=vec4(0),s=vec4(0);float z=0.;for(int k=0;k<4;k++){ivec2 q=p+ivec2(k&1,k>>1);vec4 e=texelFetch(pc,q,0);c+=vec4(e.rgb*e.rgb,e.a);vec4 t=texelFetch(ps,q,0);vec2 m=t.xy*2.-1.;s+=t;z+=sqrt(clamp(1.-dot(m,m),0.,1.));}
  c*=.25;s*=.25;z*=.25;vec2 m=s.xy*2.-1.;float l=min(1.,length(vec3(m,z))),v=(1.-l)/max(l,.05);A=vec4(sqrt(c.rgb),c.a);B=vec4(s.xy,min(1.,sqrt(s.z*s.z+min(.35,v*.9))),s.w);}`;
Object.assign(Renderer.prototype,{
 forgePrograms(){this.prog('forge',GLSL.forgeV,GLSL.forgeF);this.prog('forgeZ',GLSL.forgeV,GLSL.nothing);this.prog('soft',GLSL.softV,GLSL.forgeF);this.prog('softZ',GLSL.softV,GLSL.nothing);this.prog('forgeCopy',GLSL.fullV,GLSL.forgeCopy);this.prog('forgeMip',GLSL.fullV,GLSL.forgeMip);},
 async forgeFiles(base,say){const W=this.world;if(!W.forge||!W.forge.length)return null;const [m,b,...p]=await Promise.all([unzip(base+'forged.txt',say),Object.values(W.forged).some(f=>f.soft)?unzip(base+'forged_b.txt',say):null].concat(W.forge.flatMap(s=>['c','s'].map(k=>this.picture(`${base}forge_${s[0]}_${k}512.webp`,say)))));return{m,b,p};},
 forgeMesh(name,m,soft){const g=this.g;this.mesh(name,m,v=>{if(soft){v(5,4,g.UNSIGNED_BYTE,true,20);v(6,4,g.UNSIGNED_BYTE,true,24);}v(0,3,g.UNSIGNED_SHORT,true,0);v(1,2,g.UNSIGNED_BYTE,true,6);v(2,4,g.INT_2_10_10_10_REV,true,8);v(3,4,g.INT_2_10_10_10_REV,true,12);v(4,2,g.UNSIGNED_SHORT,true,16);});},
 forgeReady(f){const g=this.g,W=this.world;this.forgeMesh('forged',unpackMesh(f.m));if(f.b)this.forgeMesh('soft',unpackMesh(f.b),true);
  this.forgeF=g.createFramebuffer();this.irons_=W.forge.map((s,i)=>({name:s[0],soft:Object.values(W.forged).filter(f=>f.set===i).every(f=>f.soft),sides:[s[1],s[2]],low:this.forgeSkin(f.p[i*2],f.p[i*2+1]),sharp:null,asked:false,last:0}));},
 // Makes the three pictures of a set, with their smaller levels.
 forgeSkin(ci,si){const g=this.g,n=ci.width,put=im=>{const t=g.createTexture();g.bindTexture(g.TEXTURE_2D,t);g.texImage2D(g.TEXTURE_2D,0,g.RGBA8,g.RGBA,g.UNSIGNED_BYTE,im);g.texParameteri(g.TEXTURE_2D,g.TEXTURE_MIN_FILTER,g.LINEAR);for(const k of [g.TEXTURE_WRAP_S,g.TEXTURE_WRAP_T])g.texParameteri(g.TEXTURE_2D,k,g.CLAMP_TO_EDGE);return t;};
  g.activeTexture(g.TEXTURE0);const a=put(ci),b=put(si),mk=(s,f)=>{const t=g.createTexture();g.bindTexture(g.TEXTURE_2D,t);g.texStorage2D(g.TEXTURE_2D,Math.log2(s)+1,f,s,s);g.texParameteri(g.TEXTURE_2D,g.TEXTURE_MIN_FILTER,g.LINEAR_MIPMAP_LINEAR);if(this.aniso)g.texParameterf(g.TEXTURE_2D,this.aniso.TEXTURE_MAX_ANISOTROPY_EXT,8);return t;};
  const C=mk(n,g.RGBA8),S=mk(n,g.RGBA8),E=mk(n/2,g.RG8),aim=(c,s,k,w)=>{g.framebufferTexture2D(g.FRAMEBUFFER,g.COLOR_ATTACHMENT0,g.TEXTURE_2D,c,k);g.framebufferTexture2D(g.FRAMEBUFFER,g.COLOR_ATTACHMENT1,g.TEXTURE_2D,s,s?k:0);g.drawBuffers(s?[g.COLOR_ATTACHMENT0,g.COLOR_ATTACHMENT1]:[g.COLOR_ATTACHMENT0]);g.viewport(0,0,w,w);};
  g.bindFramebuffer(g.FRAMEBUFFER,this.forgeF);g.disable(g.DEPTH_TEST);g.disable(g.BLEND);g.disable(g.CULL_FACE);g.bindVertexArray(this.empty);
  let u=this.use('forgeCopy');this.tex('a',a);this.tex('b',b);g.uniform1f(u.side,n);g.uniform1f(u.part,0);aim(C,S,0,n);g.drawArrays(g.TRIANGLES,0,3);g.uniform1f(u.part,1);aim(E,null,0,n/2);g.drawArrays(g.TRIANGLES,0,3);
  this.use('forgeMip');this.tex('pc',C);this.tex('ps',S);const range=(t,k,l)=>{g.bindTexture(g.TEXTURE_2D,t);g.texParameteri(g.TEXTURE_2D,g.TEXTURE_BASE_LEVEL,k);g.texParameteri(g.TEXTURE_2D,g.TEXTURE_MAX_LEVEL,l);};g.activeTexture(g.TEXTURE0+31);
  for(let k=1;k<=Math.log2(n);k++){range(C,k-1,k-1);range(S,k-1,k-1);aim(C,S,k,n>>k);g.drawArrays(g.TRIANGLES,0,3);}range(C,0,1000);range(S,0,1000);g.bindTexture(g.TEXTURE_2D,E);g.generateMipmap(g.TEXTURE_2D);g.deleteTexture(a);g.deleteTexture(b);ci.close&&ci.close();si.close&&si.close();return{C,S,E,n};},
 // The sharp skin of a set is fetched when it comes close for the first time. Only a few stay on the graphics card.
 forgeSet(i,near){const s=this.irons_[i];if(near){s.last=this.frameNo;if(!s.sharp&&!s.asked)this.forgeFetch(i);}return s.sharp||s.low;},
 async forgeFetch(i){const s=this.irons_[i];if(!s||s.asked||s.sharp)return;s.asked=true;const n=s.sides[this.opt.pictures>600?0:1];if(n<=512)return;
  try{const fine=this.opt.pictures>600&&s.name!=='timmy'&&s.name!=='arms'&&s.name!=='courier'&&!this.vao['fine_'+s.name];const [c,b,m]=await Promise.all(['c','s'].map(k=>this.picture(`${this.base}forge_${s.name}_${k}${n}.webp`)).concat(fine?[unzip(`${this.base}forge_${s.name}_m.txt`)]:[]));this.forgeNew=(this.forgeNew||[]);this.forgeNew.push({s,c,b,m:m&&unpackMesh(m)});}catch(e){console.warn(s.name,String(e));s.asked=false;}},
 forgeSettle(){const q=this.forgeNew&&this.forgeNew.shift();if(!q)return;const g=this.g;q.s.sharp=this.forgeSkin(q.c,q.b);if(q.m)this.forgeMesh('fine_'+q.s.name,q.m,q.s.soft);const L=this.irons_.filter(s=>s.sharp).sort((a,b)=>a.last-b.last),most=this.opt.pictures>600?5:3;
  while(L.length>most){const o=L.shift();if(o===q.s)continue;for(const k of 'CSE')g.deleteTexture(o.sharp[k]);o.sharp=null;o.asked=false;}},
 irons(cam,S,own){for(const soft of [false,true])this.iron_(cam,S,own,soft);},
 iron_(cam,S,own,soft){const list=(this.iron||[]).filter(j=>!!(j.fl&1)===own&&!!j.m.soft===soft);if(!list.length)return;const g=this.g,D=S.draws,K=S.looks,u=this.use(soft?'soft':'forge'),show=[];this.common(u,cam,false);if(soft)this.tex('bones',this.bones);if(u.lift)g.uniform1f(u.lift,own?.012:.004);this.shoulder(u,cam,own);
  for(const j of list){const o=j.o,m=j.m,s=Math.max(len3([D[o+8],D[o+9],D[o+10]]),1),far=len3(sub(j.p,cam.p)),size=Math.hypot(m.hi[0]-m.lo[0],m.hi[1]-m.lo[1],m.hi[2]-m.lo[2])*s;
   // A part of a body hangs on bones and is measured from the feet: whoever looks somebody in the face does not see those, and still wants to see a head.
   const mid=soft?[j.p[0],j.p[1],j.p[2]+Math.max(90,(m.hi[2]+m.lo[2])/2)]:j.p;if(!own&&(far>9000||size/Math.max(far,1)<.0016||!cam.sees(mid,soft?Math.max(150,size*.7):size)))continue;
   if(j.room===undefined)j.room=this.roomAt(own?cam.p:soft?[j.p[0],j.p[1],j.p[2]+60]:j.p);if(!own&&j.room>=0&&!this.seen.includes(j.room))continue;const big=this.irons_[m.set].name==='vielle',lv=own?0:far<(big?900:420)?0:far<(big?2300:1100)?1:2;const fine=lv===0&&m.fine&&this.vao['fine_'+this.irons_[m.set].name];show.push([m.set,Math.max(0,j.room),j,fine?m.fine:m.lod[Math.min(lv,m.lod.length-1)],own||far<(big?1500:260),fine||(soft?this.vao.soft:this.vao.forged)]);}
  show.sort((a,b)=>a[0]-b[0]||a[1]-b[1]);
  // One side only, as Unreal draws them: the lining of a hood must not show through its cloth.
  const pass=clear=>{let set=-1,room=-1,vao=null,side=0;if(u.clear)g.uniform1f(u.clear,clear);if(clear)g.disable(g.CULL_FACE);else g.enable(g.CULL_FACE);for(const [n,r,j,l,near,va] of show){const c=l[2+clear];if(!c)continue;if(va!==vao){vao=va;g.bindVertexArray(va);}const o=j.o,m=j.m,q=j.look+clear*8;if(n!==set){set=n;const t=this.forgeSet(n,near);this.tex('fc',t.C);this.tex('fs',t.S);this.tex('fe',t.E);}if(r!==room){room=r;this.inRoom(u,this.world.rooms[r]);}
    if(!clear){let w=m.flip?-1:1;if(!soft){const a=[D[o+8],D[o+9],D[o+10]],b=[D[o+11],D[o+12],D[o+13]],c=[D[o+14],D[o+15],D[o+16]];if(a[0]*(b[1]*c[2]-b[2]*c[1])+a[1]*(b[2]*c[0]-b[0]*c[2])+a[2]*(b[0]*c[1]-b[1]*c[0])<0)w=-w;}if(w!==side){side=w;g.frontFace(w*this.turn>0?g.CCW:g.CW);}}
    g.uniform3fv(u.lo,m.lo);g.uniform3fv(u.hi,m.hi);g.uniform1f(u.flip,m.flip?-1:1);if(soft)g.uniform1i(u.bone,D[o+3]);else{g.uniform4f(u.m0,D[o+8],D[o+11],D[o+14],D[o+17]);g.uniform4f(u.m1,D[o+9],D[o+12],D[o+15],D[o+18]);g.uniform4f(u.m2,D[o+10],D[o+13],D[o+16],D[o+19]);}
    if(u.core){const y=j.look+16,has=K[y+3]>0,w=j.look+24,flag=K[w+3]>0;g.uniform4f(u.dye,has?K[y]:1,has?K[y+1]:1,has?K[y+2]:1,has||flag?1:0);g.uniform3f(u.band,flag?K[w]:1,flag?K[w+1]:1,flag?K[w+2]:1);g.uniform4f(u.core,K[q+4],K[q+5],K[q+6],K[q+7]);g.uniform1f(u.heat,K[q]);}g.drawElements(g.TRIANGLES,c,g.UNSIGNED_INT,(l[1]+(clear?l[2]:0))*4);this.tris+=c/3;this.calls++;}};
  this.turn=this.turn||1;pass(0);g.disable(g.CULL_FACE);g.frontFace(g.CCW);if(!this.zed&&show.some(q=>q[3][3])){g.enable(g.BLEND);g.blendFunc(g.ONE,g.ONE_MINUS_SRC_ALPHA);g.depthMask(false);pass(1);g.depthMask(true);g.disable(g.BLEND);}},
});
