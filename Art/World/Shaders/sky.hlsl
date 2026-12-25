// What one sees through every open gate and broken window: a photograph of a winter graveyard (Art/World/outside.py), turned so that its sun
// stands where ours stands. Stored as log2(1+50v)/log2(1501). Enlarged with a Catmull-Rom curve, because a window shows only a small part of it.
// The browser preview draws the same (Bench/web/page/glsl.js, skyF).
float3 d=normalize(Where);float2 s=PanoSize.xy,p=float2(atan2(d.y,d.x)/6.2831853,acos(clamp(d.z,-1,1))/3.14159265)*s-.5,i=floor(p),f=p-i;
float2 w0=f*(-.5+f*(1-.5*f)),w1=1+f*f*(-2.5+1.5*f),w2=f*(.5+f*(2-1.5*f)),w3=f*f*(-.5+.5*f),w=w1+w2,a=(i-.5)/s,b=(i+.5+w2/w)/s,c=(i+2.5)/s;
float3 q=(Texture2DSampleLevel(Pano,PanoSampler,float2(b.x,a.y),0).rgb*w0.y+Texture2DSampleLevel(Pano,PanoSampler,float2(b.x,c.y),0).rgb*w3.y)*w.x
    +(Texture2DSampleLevel(Pano,PanoSampler,float2(a.x,b.y),0).rgb*w0.x+Texture2DSampleLevel(Pano,PanoSampler,float2(c.x,b.y),0).rgb*w3.x+Texture2DSampleLevel(Pano,PanoSampler,b,0).rgb*w.x)*w.y;
q/=w.x*w.y+w.x*(w0.y+w3.y)+w.y*(w0.x+w3.x);
float g=saturate(dot(d,normalize(Sun)));
return (max(pow(1501,saturate(q))-1,0)*.02+float3(1,.80,.56)*(pow(g,18)*.7+pow(g,220)*2.6+pow(g,2600)*60))*Power;
