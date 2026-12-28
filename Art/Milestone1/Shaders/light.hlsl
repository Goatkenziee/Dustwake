// The finished light of the building, calculated by Art/World/Cecilia (cecilia.sh light) and packed by Art/World/light.py.
// It is added to a surface as its own glow, so it needs no lamps and no light build: the lamps of the game shine on top of it.
// A, X, Y, Z: light from all around, and how much more of it comes from +x, +y, +z.
struct FDay{
    float3 A,X,Y,Z;
    float3 On(float3 n){return max(A+X*n.x+Y*n.y+Z*n.z,A*.12);}
    float Lum(float3 c){return dot(c,float3(.3,.6,.1));}
    float3 Open(float3 c){return (pow(1501.,c)-1)*.02;}
    float2 Fold(float3 d){d/=dot(abs(d),1);float2 o=d.xy;if(d.z<0)o=(1-abs(d.yx))*(step(0,d.xy)*2-1);return o*.5+.5;}
    // How much of its surroundings a surface gives back, for the whole lobe (Karis' fit).
    float3 Give(float3 f,float r,float c){float4 a=float4(-1,-.0275,-.572,.022)*r+float4(1,.0425,1.04,-.04);float q=min(a.x*a.x,exp2(-9.28*c))*a.x+a.y;float2 k=float2(-1.04,1.04)*q+a.zw;return f*k.x+k.y;}
};
FDay Day;
