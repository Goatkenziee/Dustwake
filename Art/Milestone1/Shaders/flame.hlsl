// A tongue of burning gas on a flat card: blunt in front (+x), drawn out behind. The older it is, the more holes burn into it.
// Up is the card's own third axis; its length is free, so the game writes into it which tongue this is and how old (Cinders.cpp, Tongue).
// The same sums are in Bench/web/page/glsl.js, puffF, kind 4: change them together. The colour comes out multiplied by its cover (alpha composite).
struct FGas{
    float Grain(float2 p){float3 q=frac(float3(p.xyx)*.1031);q+=dot(q,q.yzx+33.33);return frac((q.x+q.y)*q.z);}
    float At(float2 x){float2 i=floor(x),f=frac(x);f=f*f*(3-2*f);return lerp(lerp(Grain(i),Grain(i+float2(1,0)),f.x),lerp(Grain(i+float2(0,1)),Grain(i+float2(1,1)),f.x),f.y);}
};FGas Gas;
float2 U=UV*2-1;
float Z=length(Up),s=floor(Z),a=saturate((Z-s-.05)/.9),t=fmod(T,97.);
float2 q=U,w=q*float2(1.6,2.1)+float2(-t*5.2+s*3.7,s*7.3);
q+=float2(.26,.34)*(float2(Gas.At(w),Gas.At(w+float2(17.3,9.1)))-.5)*(1+.6*a);
float r=length(float2(q.x>0?q.x*1.12:q.x*.94,q.y*(1+.8*saturate(-q.x))));
float n=Gas.At(q*float2(2.4,4.)+float2(-t*9.+s*11.,s*5.))*.6+Gas.At(q*float2(5.4,9.)+float2(-t*15.-s*4.,s*13.))*.4;
float d=(1-r*r)*1.35+(n-.5)*1.5-.3-.55*a*a;
float body=smoothstep(0.,.28,d)*(1-smoothstep(.84,1.,max(abs(U.x),abs(U.y))))*Soft,heat=saturate(d*.95*(1-.5*a));
float B=max(Tint.r,max(Tint.g,max(Tint.b,.001)));float3 K=Tint/B;
float3 C=lerp(K*K*K*.8,K,smoothstep(.05,.5,heat));C=lerp(C,lerp(K,float3(1,.95,.8),.7),smoothstep(.5,1.,heat));
Fade=body*(.25+.35*heat);
return C*B*(.25+3.6*heat*heat)*body;
