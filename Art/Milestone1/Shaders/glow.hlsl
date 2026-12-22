// Lamps and lit glass: bright in the middle where you look through the most of it, dark and glassy at the rim.
float f=saturate(dot(normalize(VN),normalize(Cam)));
float core=pow(f,Shape.x);
float swirl=.72+.28*sin(RP.z*.9+Time*1.7+2.2*sin(RP.x*.6+Time*.9));
Fuel=lerp(Rim,Core,core)*lerp(1,swirl,Shape.y)*Shape.z*Power;
Rough=.08;
return Rim*.06;
