// Clothing and armour on skinned bodies. UV runs in metres. Vertex colour: G worn edges in gamma space, A openness, both baked from the model.
// Kind.x 0 cloth, 1 enamel plate, 2 rubber.  Kind.y weave size in metres.  Kind.z roughness.  Kind.w dirt.
float3 c=Texture2DSample(Weave,WeaveSampler,UV/Kind.y).rgb;
float4 s=Texture2DSample(Knit,KnitSampler,UV/Kind.y);
float4 W1=Texture2DSample(Noise,NoiseSampler,UV/.83+.17),W2=Texture2DSample(Noise,NoiseSampler,UV.yx/.19+.61);
float4 p=Texture2DSample(Scuff,ScuffSampler,UV/.62);
float Open=saturate(Shade),Worn=pow(saturate(Bake.g),2.2);
float Plate=saturate(1-abs(Kind.x-1)),Rubber=saturate(Kind.x-1),Cloth=1-saturate(Kind.x);
float Fold=dot(c,float3(.33,.34,.33))/max(Mean,.01);
float3 col=Tint*lerp(1,Fold,Cloth*.85);
col*=lerp(.74,1.16,W1.r);
// enamel: chipped to primer and steel along the edges, scuffed across the faces
float Chip=Plate*saturate((Worn*1.5+W2.b*.62+p.a*.30-1.02)*4);
float Scrape=Plate*saturate((W2.r*.8+W1.b*.5-.98)*3)*.55;
col=lerp(col,float3(.165,.150,.135)*(.7+.6*p.a),Chip);
col=lerp(col,col*1.35+.015,Scrape);
// cloth rubs pale on its ridges
col=lerp(col,col*1.55+.012,Cloth*saturate(Worn*1.2-.15)*.65);
// dirt sits in the folds, dust falls on whatever faces up and climbs from the boots
float Grime=saturate((1-Open)*1.35+W1.r*.55-.42)*Kind.w;
col*=lerp(float3(1,1,1),float3(.40,.35,.30),Grime);
float Settle=saturate(saturate(VN.z*1.5-.35)*(.30+.55*W2.r)+saturate(1-Rise/52)*(.35+.6*W1.r))*Kind.w;
col=lerp(col,Dust*(.7+.5*W2.b),Settle*.62);
float2 n=(s.xy*2-1)*lerp(.0,1.1,Cloth)+(p.xy*2-1)*lerp(.12,.55,Plate)*(1-Cloth);
NormalT=normalize(float3(n,1));
Rough=saturate(lerp(Kind.z+(s.b-.6)*.35*Cloth+(p.b-.5)*.30*Plate,.88,max(Settle*.8,Grime*.4)));
Rough=lerp(Rough,.46,Chip*(1-Settle));
Metal=Chip*.72*(1-Settle);
Occ=lerp(.30,1,Open);
return saturate(col*lerp(.55,1,Open));
