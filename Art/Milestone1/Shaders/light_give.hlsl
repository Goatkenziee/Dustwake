// What the surface makes of it. M0, M1: the room. M0.w: number of its first mirror ball, M1.w: how many (below 0: one behind the other along y).
// M2: brightness of the balls on average, extra height of rooms without a roof, -, 1 when all of this has been filled in.
if(M2.w<.5)return Glow;
float3 E=Day.On(N);
// Walls have a finer picture of their own. The points in the air only say how a bump leans towards the light.
//wall E=Day.Open(Texture2DSampleLevel(Bake,BakeSampler,(D1.yz+UV1*D1.w)*BakeSize.xy,0).rgb)*clamp(Day.Lum(E)/max(Day.Lum(Day.On(Ng)),1e-3),.35,1.8);
float c=clamp(dot(N,V),.02,1),R=clamp(Rough,.03,1);
float3 F0=lerp(.08*Spec.xxx,C,Metal),r=reflect(-V,N),lo=M0.xyz-5,hi=M1.xyz+float3(5,5,5+M2.y);
float3 z=1/(r+(step(0,r)*2-1)*1e-4),t=max((hi-P)*z,(lo-P)*z),w=P+r*max(min(t.x,min(t.y,t.z)),0);
float many=max(abs(M1.w),1),s=(M1.w<0?(P.y-M0.y)/max(M1.y-M0.y,1):(P.x-M0.x)/max(M1.x-M0.x,1))*many-.5,i0=clamp(floor(s),0,many-1),mixed=smoothstep(.25,.75,s-i0)*step(i0+1.5,many);
static const float3 Level[5]={float3(1,1,128),float3(131,1,64),float3(131,67,32),float3(165,67,16),float3(165,85,16)};
float l=R*4,l0=min(floor(l),3),lf=l-l0;float3 Seen=0;
[unroll]for(int i=0;i<2;i++){
    float n=min(i0+i,many-1),e=(n+.5)/many;float3 o=(M0.xyz+M1.xyz)*.5;o.z=M0.z+min(200,(M1.z-M0.z)*.5);if(M1.w<0)o.y=lerp(M0.y,M1.y,e);else o.x=lerp(M0.x,M1.x,e);
    float2 d=Day.Fold(w-o),cell=float2(fmod(M0.w+n,10)*200,floor((M0.w+n)/10+.001)*132);
    float3 a=Level[(int)l0],b=Level[(int)l0+1];
    Seen+=Day.Open(lerp(Texture2DSampleLevel(Ball,BallSampler,(cell+a.xy+d*a.z)*BallSize.xy,0).rgb,Texture2DSampleLevel(Ball,BallSampler,(cell+b.xy+d*b.z)*BallSize.xy,0).rgb,lf))*(i?mixed:1-mixed);
}
// The room as the ball saw it, as bright as it is here. Smooth floors get the rest from what the engine sees on the screen.
Seen*=clamp(Day.Lum(E)/max(M2.x,1e-3),.06,2.2)*lerp(.72,1,smoothstep(.25,.6,R));
float way=clamp(pow(max(c+Occ,1e-4),exp2(-16*R-1))-1+Occ,0,1);
return Glow+C*(1-Metal)*E*lerp(Dark,1,Occ)+Seen*Day.Give(F0,R,c)*way;
