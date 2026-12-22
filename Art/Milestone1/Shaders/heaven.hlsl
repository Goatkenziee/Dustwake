// The sky. Two cloud decks lit from the low sun, gold under it, cold slate away from it.
float3 V=normalize(Dir),L=normalize(Sun);
float h=max(V.z,0),c=dot(V,L);
float az=saturate(dot(normalize(V.xy+1e-4),normalize(L.xy))*.5+.5);
float3 sky=lerp(Middle,Zenith,pow(saturate(h*1.1),.55));
float3 rim=lerp(Far,Near,pow(az,2.4));
sky=lerp(sky,rim,exp(-h*6.2)*.95);
sky+=Glow*(pow(saturate(c),6)*.16+pow(saturate(c),60)*.55+pow(saturate(c),1400)*5);
#define CL(x) Texture2DSampleBias(Cloud,CloudSampler,x,View.MaterialTextureMipBias)
float2 q=V.xy/(h+.150),wind=Clock*float2(.00105,.00052);
float2 a=q*.118+wind+float2(.21,.47),e=normalize(L.xy)*.021;
float3 t1=CL(a),t2=CL(a*2.9+wind*1.6+.3),t3=CL(a*8.3+wind*2.4);
float body=t1.r*.60+t2.r*.27+(t2.g*.55+t3.g*.45)*.13;
float den=smoothstep(Cover,Cover+.24,body);
float3 u1=CL(a+e),u2=CL((a+e)*2.9+wind*1.6+.3);
float thick=smoothstep(Cover-.04,Cover+.40,u1.r*.60+u2.r*.27+t3.g*.13);
float lit=exp(-thick*2.6);
float3 deck=lerp(Shade,Lit,lit*(.45+.55*az))+Near*.10*(1-h);
deck+=Glow*pow(saturate(c),10)*(1-den*.8)*lit*1.5;
float show=smoothstep(.012,.17,h);
float cirrus=smoothstep(.42,.95,CL(q*.043+wind*.35).b*.75+CL(q*.171+wind*.5).g*.25)*smoothstep(.04,.32,h);
sky=lerp(sky,Lit*(.55+.45*az),cirrus*.34);
sky=lerp(sky,deck,den*show*.95);
sky+=Glow*smoothstep(.99989,.99996,c)*46*(1-den*.93);
return sky*Gain;
#undef CL
