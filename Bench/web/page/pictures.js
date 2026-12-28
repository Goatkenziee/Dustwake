// The pictures of the preview: photo scans, packed by Bench/web/scans.py. A set is two files: the colour, and a grey sheet that holds
// the slope to the right, the slope downwards and, at half the size, the roughness and the height (or the metal).
GLSL.copy=GLSL.head+`in vec2 U;layout(location=0)out vec4 A;layout(location=1)out vec4 B;uniform sampler2D a,b;uniform vec4 ra,rb;uniform vec2 px;
float g(float x,float y,float w,float h){vec2 e=px*.5;vec2 lo=rb.xy+vec2(x,y)*rb.zw,hi=lo+vec2(w,h)*rb.zw;return texture(b,clamp(lo+U*vec2(w,h)*rb.zw,lo+e,hi-e)).r;}
void main(){A=vec4(texture(a,ra.xy+U*ra.zw).rgb,1.);B=vec4(g(0.,0.,1.,.4),g(0.,.4,1.,.4),g(0.,.8,.5,.2),g(.5,.8,.5,.2));}`;
// The next smaller level of one picture. Bumps that become too small to see make the surface duller instead of flickering.
GLSL.mip=GLSL.head+`in vec2 U;layout(location=0)out vec4 A;layout(location=1)out vec4 B;uniform sampler2DArray pc,ps;uniform int layer,level;
void main(){ivec2 p=ivec2(gl_FragCoord.xy)*2;vec3 c=vec3(0);vec4 s=vec4(0);float z=0.;for(int k=0;k<4;k++){ivec3 q=ivec3(p+ivec2(k&1,k>>1),layer);vec3 e=texelFetch(pc,q,level).rgb;c+=e*e;vec4 t=texelFetch(ps,q,level);vec2 m=t.xy*2.-1.;s+=t;z+=sqrt(clamp(1.-dot(m,m),0.,1.));}
  c*=.25;s*=.25;z*=.25;vec2 m=s.xy*2.-1.;float l=min(1.,length(vec3(m,z)));float v=(1.-l)/max(l,.05);A=vec4(sqrt(c),1.);B=vec4(s.xy,min(1.,sqrt(s.z*s.z+min(.35,v*.9))),s.w);}`;
