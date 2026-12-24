// Things that never move: the light at each place comes out of the picture with the points of the whole room.
// D0: where the room's points begin in the picture, and how many there are along x and y.  D1.x: how many layers.  AirSize: one pixel, height of a part.
{
    float3 lo=M0.xyz+25,hi=M1.xyz-25,g=saturate((P+Ng*Off-lo)/max(hi-lo,1))*(float3(D0.zw,max(D1.x,2))-1);
    float k=min(floor(g.z),max(D1.x,2)-2),f=g.z-k;float2 u=D0.xy+g.xy+.5+float2(k*D0.z,0);float3 q[4];
    [unroll]for(int i=0;i<4;i++){float2 w=u+float2(0,i*AirSize.z);q[i]=lerp(Texture2DSampleLevel(Air,AirSampler,w*AirSize.xy,0).rgb,Texture2DSampleLevel(Air,AirSampler,(w+float2(D0.z,0))*AirSize.xy,0).rgb,f);}
    Day.A=Day.Open(q[0]);Day.X=(q[1]*4-2)*Day.A;Day.Y=(q[2]*4-2)*Day.A;Day.Z=(q[3]*4-2)*Day.A;
}
