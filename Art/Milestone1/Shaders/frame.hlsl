// Vertex stage. Gives every scaled part a flat measuring frame in centimetres, so texture size no longer depends on part size.
// P local position, X Y Z the part's scaled axes in the world, N vertex normal, Shape 0 box, 1 cylinder, 2 sphere, 3 authored mesh.
// Returns u,v from the middle of the face and the half size of the face. Along is the direction of u.
float3 S=float3(length(X),length(Y),length(Z));
float3 x=X/max(S.x,1e-5),z=Z/max(S.z,1e-5);
float3 n=normalize(N);
float3 t=abs(dot(n,z))>.6?x:normalize(cross(-z,n));
float3 b=cross(n,t);
float3 C=X*P.x+Y*P.y+Z*P.z;
float4 F=float4(dot(C,t),dot(C,b),50*(abs(dot(X,t))+abs(dot(Y,t))+abs(dot(Z,t))),50*(abs(dot(X,b))+abs(dot(Y,b))+abs(dot(Z,b))));
if(Shape>.5&&Shape<1.5){
    if(abs(dot(n,z))<.6)F=float4(UV.x*1.5708*100*(S.x+S.y)*.5*2,F.y,1e6,F.w);
    else F.zw=1e6;
}
else if(Shape>1.5&&Shape<2.5)F=float4(UV.x*157.08*(S.x+S.y),UV.y*157.08*S.z,1e6,1e6);
else if(Shape>2.5)F.zw=1e6;
Along=t;
return F;
