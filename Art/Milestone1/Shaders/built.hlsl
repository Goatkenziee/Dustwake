// Pixel stage for walls, plant and containers. Size-true mapping, rounded and chipped edges, paint that fails to rust,
// rain streaks, dust on ledges and soil at the foot.
struct FKit{float Hash(float2 p){float3 q=frac(float3(p.xyx)*.1031);q+=dot(q,q.yzx+33.33);return frac((q.x+q.y)*q.z);}};
FKit Kit;
float3 N0=normalize(VN),T0=normalize(T-N0*dot(T,N0)),B0=cross(N0,T0);
float Sharp=View.MaterialTextureDerivativeMultiply;
float Wall=saturate(1.15-abs(N0.z)*1.6);
bool Turned=Shape>.5&&Shape<2.5;
float2 uv=Turned?F.xy+floor(Seed*97)*83.1:float2(dot(WP,T0),dot(WP,B0));
float2 gx=ddx(uv),gy=ddy(uv);
float Foot=max(max(length(gx),length(gy)),.02);
float2 Shift=0;float Tone=1,Groove=0;
if(Panel.x>1){
    float2 g=uv/Panel.xy,id=floor(g),q=(g-id)*Panel.xy;q=min(q,Panel.xy-q);
    float2 key=id+floor(dot(N0,float3(3,7,11))*5);
    Shift=float2(Kit.Hash(key)*911.7,floor(Kit.Hash(key.yx+17)*5)*Tile.x/3);
    Tone=lerp(.84,1.12,Kit.Hash(key+3.7));
    Groove=(1-smoothstep(Panel.z*.35,Panel.z,min(q.x,q.y)))*saturate(Panel.z*1.5/Foot);
}
float2 w=(uv+Shift)/Tile.x;
float3 c=Texture2DSampleGrad(Base,BaseSampler,w,gx/Tile.x*Sharp,gy/Tile.x*Sharp).rgb;
c=lerp(c,Tile.y*float3(1.04,1,.93),Soft);
float4 s=Texture2DSampleGrad(Surf,SurfSampler,w,gx/Tile.x*Sharp,gy/Tile.x*Sharp);
float4 W1=Texture2DSampleGrad(Noise,NoiseSampler,uv/1370,gx/1370,gy/1370);
float4 W2=Texture2DSampleGrad(Noise,NoiseSampler,uv.yx/237+.31,gx.yx/237,gy.yx/237);
// edges
float2 d=F.zw-abs(F.xy);
float R0=min(Edge.x,.3*min(F.z,F.w));
float2 k=saturate(1-d/max(R0,.01));k*=k*saturate(R0/Foot)*Edge.w;
float ed=min(d.x,d.y);
float chip=saturate((W2.b*.55+W2.r*.6+W1.b*.2-ed/max(Edge.y,.01))*3.2-1.05)*Edge.z*Edge.w*saturate(Edge.y/Foot);
// paint and rust
float Lum=dot(c,float3(.35,.5,.15));
float Low=exp(-max(WP.z,0)/max(Grit.w,1))*Wall;
float sound=smoothstep(Rust.x,Rust.y,Lum);
float bloom=saturate((W1.r*.75+W2.r*.55+W2.b*.25+Low*.3-(1.45-Rust.z))*3.5);
float bare=saturate(max(1-sound,max(bloom,chip*Rust.w)))*Tile.w;
float3 rusty=lerp(float3(.215,.078,.026),float3(.050,.021,.012),saturate(W2.r*1.35-.12))*(.5+.95*s.a);
float3 col=lerp(c*Tint,Tint*min(Lum/max(Tile.y,.001),2.2),Tile.w);
col=lerp(col,rusty,bare);
col=lerp(col,Chip*(.55+.85*s.a),chip*(1-Tile.w));
// age
float down=max(F.y+min(F.w,4000),0);
float run=Texture2DSampleGrad(Noise,NoiseSampler,float2(uv.x/640,down/2300+W1.r*.05),float2(gx.x/640,gx.y/2300),float2(gy.x/640,gy.y/2300)).g;
float streak=smoothstep(.30,1.05,run+.22*exp(-down/150))*Wall*Grit.y;
col*=lerp(float3(1,1,1),float3(.42,.37,.31),streak);
col*=lerp(1-Grit.x,1+Grit.x*.8,W1.r)*Tone*(1-.72*Groove);
float dust=saturate(N0.z*1.7-.5)*smoothstep(.12,.78,W1.a*.6+W2.r*.45+Grit.z-.5+(1-s.a)*.25);
dust=max(dust,saturate(Low*(.4+W2.r*1.15)-.12)*.85);
col=lerp(col,Dust*(.76+.46*W2.b),dust);
// response
float2 nt=(s.xy*2-1)*Tile.z*(1-dust*.7);
float3 nw=N0*max(sqrt(saturate(1-dot(nt,nt))),.25)+T0*nt.x+B0*nt.y;
nw+=T0*sign(F.x)*k.x+B0*sign(F.y)*k.y;
NormalW=normalize(nw);
Rough=saturate(lerp(s.b*Gloss.x+Gloss.y,.9,max(dust,bare*.9)));
Metal=Gloss.z*(1-saturate(dust+bare));
Occ=saturate((.5+.5*s.a)*(1-.6*Groove)*(1-.45*exp(-max(WP.z,0)/14)*Wall));
return saturate(col);
