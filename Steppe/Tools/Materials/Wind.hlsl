float3 p = Pos*.01;
if(Data.x < -1.5)
{
    float t=Seconds*5+Data.x;
    float h=Data.y;
    return h*float3(64*cos(t+h*7),87*sin(t+h*8)+74*h,106*sin(t*1.6));
}
// Keep structures rigid. Only tied cloth and the tips of the manes move.
if (Data.x>=29)
{
    if (Data.x!=40) return float3(0,0,0);
    float t=Seconds*3.6+dot(p.xy,float2(.47,-.98))-Data.y*4;
    return Data.y*float3(17*sin(t),12*sin(.72*t),14*cos(t+.87));
}
float phase = dot(p.xy,float2(.057,.106));
if(Data.x<=0) return float3(0,sin(Seconds*1.54+phase+p.z*.32)*Weight*14,0);
float gust = pow(saturate(.5+.5*sin(Seconds*.71-phase*.32)),4);
float wave = sin(Seconds*1.69+phase-p.z*.117);
float roll = sin(Seconds*2.53+phase*1.57);
float flutter = sin(Seconds*6.2+phase+dot(p,float3(.85,1.71,1.38)));
float2 sway = float2(.006*roll+.004*wave,.012+.011*wave)+float2(.28,1)*gust*(.049+.009*roll);
float tip = Data.y*(.029+.061*gust);
return 100*float3(Data.x*sway+tip*float2(roll,flutter),-.5*Data.x*dot(sway,sway)+tip*(flutter*.58-wave*.34));

