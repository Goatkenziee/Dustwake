// Guns, machines and clothes from the workshop, each with pictures baked and painted for it alone.
// S: openness, roughness, metal.  E: what gets hot, what glows, what is dyed.
float w=saturate(dot(normalize(NW),normalize(V)));
float Open=S.r;
Metal=S.b;Rough=clamp(S.g,.09,1);Occ=Open;
// What glows looks the same in a dark cellar and in the snow: the eye has set itself to the room.
float X=pow(max(Eye,.001),-.6),h=saturate(Heat)*E.r;
Fuel=(Core*max(Power,0)*E.g*1.15*lerp(.14,1,w*w)+float3(1,.14+.42*h,.02+.20*h*h)*(h*h*6))*X;
return C*lerp(1,Dye,E.b)*lerp(.70,1,Open);
