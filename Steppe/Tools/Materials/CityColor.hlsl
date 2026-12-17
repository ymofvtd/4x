// Sun direction matches the baked penumbrae. Rich sky fill keeps the shaded
// face of each building readable even under eaves and across the whole city.
float3 light = float3(-.25,-.62,.74);
float sun = saturate(.69*dot(Nrm,light)+.43);
float3 c = Pigment*lerp(float3(.78,.87,1.04),float3(1.21,1.17,1.06),sun);
c += lerp(float3(.062,.088,.112),float3(.028,.019,.009),sun)*(1-Pigment);
float tag = floor(Data.x);
float3 p = Pos*.01;
float2 uv = p.xy+float2(.48,-.72)*p.z;
float stone = Texture2DSample(Grain,GrainSampler,uv*.34).r;
float grain = Texture2DSample(Grain,GrainSampler,uv*float2(1.1,1.72)).r;
c *= 1+((stone-.5)*.27+(grain-.5)*.25)*(tag == 30 ? 1 : .42);
float metal = smoothstep(.11,.35,Pigment.r-Pigment.b)*smoothstep(.36,.65,Pigment.g);
float shine = pow(saturate(dot(Nrm,normalize(light+normalize(Eye-Pos)))),15);
c += float3(.46,.33,.14)*metal*shine;
// Glints pass down the river and move across the sanctuary pool.
if (tag == 50 || tag == 51)
{
    float2 water = (tag == 51 ? p.yz : p.yx)*float2(.53,.9);
    float a = Texture2DSample(Grain,GrainSampler,water-float2(.28,.071)*Seconds).r;
    float b = Texture2DSample(Grain,GrainSampler,water*2.3-float2(.31,-.082)*Seconds).r;
    c = Pigment*(1.04+.49*(a-.5)+.29*(b-.5));
    c += float3(.68,.84,.77)*smoothstep(.61,.76,.53*a+.47*b);
}
else if (tag == 70 || tag == 71)
{
    float heat = .5+.5*sin(Seconds*11+Data.x*7+p.z*14);
    c = float3(1.43,.41+.44*heat,.09+.26*heat);
}
else if (tag == 78)
{
    float wave = frac(Seconds*.37-p.y*.21-p.z*.28);
    c += float3(.84,.71,.42)*(1-smoothstep(0,.12,abs(wave-.5)));
}
if (PreviewTint.x>0)
{
    float rim = pow(1-saturate(abs(dot(Nrm,normalize(Eye-Pos)))),2);
    c = lerp(c,float3(.48,1,.79),.33+.25*rim);
}
else if (PreviewTint.y>0)
{
    // Sweep a warm band up the worksite in model metres. Existing levels
    // keep their colour during upgrades, fresh construction has a muted base.
    float rise = frac(Seconds*.55-p.z/(12*PreviewTint.y));
    float pulse = 1-smoothstep(.02,.13,abs(rise-.5));
    c = lerp(c, float3(.54,.43,.32), .34*(1-PreviewTint.z));
    c += pulse*float3(.29,.19,.06);
}
return pow(max(0,c),1.92);
