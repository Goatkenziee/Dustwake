// A badge: struck metal and enamel. Every colour comes with the corners of the mesh, which the game makes while it runs (Enamel.cpp). The fourth number says: metal.
// The engine writes colours of such a mesh along the curve of a screen. Here that is taken back.
float3 c = pow(max(Paint, 1e-4), 2.2);
// Enamel is glass. Metal is bright where a coat has rubbed it, and dull in the depth, where nobody has polished since it was struck.
float Bright = dot(c, float3(.3, .5, .2));
Rough = lerp(.15, .46 - .2 * saturate(Bright * 2.2), saturate(Kind));
Metal = saturate(Kind);
return c;
