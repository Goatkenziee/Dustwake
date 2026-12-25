// Guns, machines and clothes from the workshop, each with pictures baked and painted for it alone.
// S: openness, roughness, metal.  E: what gets hot, what glows, what is dyed. On people nothing gets hot: there the first says where the colour of the crew is.
float w=saturate(dot(normalize(N),normalize(V)));
float Open=S.r;
Metal=S.b;Rough=clamp(S.g,.09,1);Occ=Open;
float h=saturate(Heat)*E.r;
Fuel=Core*max(Power,0)*E.g*1.15*lerp(.14,1,w*w)+float3(1,.14+.42*h,.02+.20*h*h)*(h*h*6);
return C*lerp(float3(1,1,1),Dye,E.b)*lerp(float3(1,1,1),Band,E.r)*lerp(.70,1,Open);
