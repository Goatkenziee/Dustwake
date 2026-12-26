// A lamp shines in the colour of its room (Tone). Where the workshop has painted the glass it shines in that: 4 a red signal, 12 fire and carbon filaments.
// The numbers are the page's, see S==14 in Bench/web/page/glsl.js. A lamp that is off (Power below 1) stays off.
int t=(int)clamp(V.a*15+.5,0,15);
float3 c=t==4?float3(3.4,.05,.025):t==12?float3(7.6,2.3,.36):Tone.rgb*Power;
return Power<1?Tone.rgb*Power:c;
