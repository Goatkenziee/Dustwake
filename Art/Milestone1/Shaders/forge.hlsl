// Guns, machines and clothes from the workshop, each with pictures baked and painted for it alone.
// S: openness, roughness, metal.  E: what gets hot, what glows, what is dyed. On people nothing gets hot: there the first says where the colour of the crew is.
float w=saturate(dot(normalize(N),normalize(V)));
float Open=S.r;
Metal=S.b;Rough=clamp(S.g,.09,1);Occ=Open;
float h=saturate(Heat)*E.r;
// Hot metal: nothing for a long time, then a dull red, orange only where it is hottest. Scale and dirt shine, what is polished hardly does.
Fuel=Core*max(Power,0)*E.g*1.15*lerp(.14,1,w*w)+float3(1,.035+.21*h*h,.004+.04*h*h*h)*(h*h*h*2.1*lerp(.35,1,S.g)*lerp(.5,1,Open)*saturate(1.2-1.1*dot(C,float3(.33,.34,.33))));
return C*lerp(float3(1,1,1),Dye,E.b)*lerp(float3(1,1,1),Band,E.r)*lerp(.70,1,Open);
