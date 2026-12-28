// Sight glasses and the glass round the charge: almost nothing face on, a bright skin at the edge, dirt where nobody wipes.  E.b: dirt.
float f=saturate(abs(dot(normalize(N),normalize(V)))),Dirt=saturate(E.b*.6);
Rough=lerp(.06,.62,Dirt);
Fade=clamp(Dirt+.05+.45*pow(1-f,3),0,.92);
Glow=Core*max(Power,0)*.05;
return float3(.30,.26,.20)*Dirt;
