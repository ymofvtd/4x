// The bake reserves 30 for static detail, 40 for ties and horsehair, 50/51 for water.
// Only the bronze hearth has negative, phase-encoded UVs.
float3 p=Pos*.01;
if (Data.x < -1.5)
{
    float2 uv=float2(p.x+p.y,p.z)*float2(.084,.053);
    float curl=Texture2DSample(Grain,GrainSampler,uv-float2(.024,.31)*Seconds).r;
    float sparks=Texture2DSample(Grain,GrainSampler,uv*2.7-float2(.03,.63)*Seconds).r;
    float h=saturate(Data.y+.38*(curl-.5)+.24*(sparks-.5)+.07*sin(Data.x+Seconds*5));
    return lerp(float3(2.1,1.04,.28),float3(.96,.047,.006),smoothstep(.1,.87,h));
}
float3 light=float3(-.25,-.62,.74);
float sun=saturate(dot(Nrm,light)*.73+.39);
float3 c=Pigment*lerp(float3(.57,.68,.81),float3(1.16,1.12,1.05),sun)*(.92+.08*Nrm.z);
float eye=length(Eye-Pos)*.01;
if (Data.x>=49)
{
    // Wide glints on the lake and narrow streaks of foam moving down the cascade.
    float2 uv=Data.x>50.5 ? float2(p.y*.16,p.z*.065+Seconds*.32) : p.xy*float2(.088,.022);
    float a=Texture2DSample(Grain,GrainSampler,uv+float2(.052,-.016)*Seconds).r;
    float b=Texture2DSample(Grain,GrainSampler,uv*2.31-float2(.069,.013)*Seconds).r;
    float glint=smoothstep(.63,.75,.53*a+.47*b);
    c=Pigment*(.97+.44*(a-.5)+.18*(b-.5));
    c+=float3(.59,.72,.72)*glint*(1-Data.y*.55);
}
else if (Data.x>=29)
{
    float2 uv=p.xy+float2(.48,-.72)*p.z;
    float stone=Texture2DSample(Grain,GrainSampler,uv*.163).r;
    float grain=Texture2DSample(Grain,GrainSampler,uv*float2(.55,.86)).r;
    float silk=Data.x>39 ? .4 : 1;
    c*=1+silk*((stone-.5)*.49+(grain-.5)*.37);
    float metal=smoothstep(.11,.35,Pigment.r-Pigment.b)*smoothstep(.36,.65,Pigment.g);
    float shine=pow(saturate(dot(Nrm,normalize(light+normalize(Eye-Pos)))),15);
    c+=float3(.48,.36,.14)*metal*shine;
}
else if (Data.x>0)
{
    c=lerp(c,Pigment*float3(1.02,1,.92),Data.y*.32);
    c=lerp(c,dot(c,float3(.26,.6,.14)),.14)*float3(.94,.9,.93);
}
float fog=.57*smoothstep(75,480,eye)*(1-smoothstep(150,450,Eye.z*.01));
return pow(max(0,lerp(c,float3(.73,.91,1),fog)),2.2);
