// The soft dark patch under whoever stands there: the finished light of the hospital knows nothing of people. Multiplied over the floor.
float2 d=(UV-.5)*2;float r=length(d),near=saturate(1-r*2.1),wide=saturate(1-r);
return (1-Much*(.55*near*near+.62*wide*wide*(3-2*wide))).xxx;
