if(M2.w<.5)return 0;
float3 E=max(Day.On(-V),Day.On(V))*.6+Day.On(N)*.4;
return E*lerp(float3(.10,.12,.11),float3(.42,.42,.38),Film)*Film;
