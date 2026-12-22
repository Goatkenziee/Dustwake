// The glass of a reflex sight. The mark is collimated: it sits where the bore points, however the eye and the housing move.
// The gun is drawn through its own lens, so the pixel's ray is taken back through that lens first.
float3 Near=mul(WP,(float3x3)ResolvedView.InvFirstPersonTransform);
float3 Ray=normalize(Near),Bore=normalize(Axis);
float a=57.2958*length(cross(Ray,Bore)),w=max(fwidth(a),.004);
float3 Right=normalize(cross(float3(0,0,1),Bore)),Up=cross(Bore,Right);
float2 q=57.2958*float2(dot(Ray,Right),dot(Ray,Up));
float Dot=1-smoothstep(Mark.x-w*.5,Mark.x+w*.5,a);
float Ring=1-smoothstep(Mark.z-w*.5,Mark.z+w*.5,abs(a-Mark.y));
// Four gaps in the ring; the lower stem gives the eye a vertical to hold.
float Gap=smoothstep(.16,.20,min(abs(q.x),abs(q.y)));
float Stem=(1-smoothstep(Mark.z-w*.5,Mark.z+w*.5,abs(q.x)))*step(q.y,-Mark.y*.55)*step(-Mark.y*1.45,q.y);
float Lit=saturate(Dot+Ring*Gap*.72+Stem*.72)*step(0,dot(Ray,Bore));
float Rim=pow(1-abs(dot(normalize(VN),Ray)),4);
Fade=saturate(.055+.30*Rim+Lit*.9);
return Ink*Lit*Power+Coat*(.010+.16*Rim);
