// All pigment values use the kit's display-space palette. Pos is in centimetres.
float2 p = Pos.yx * .01;
float2 uv = (p+512)/3072;
float eye = length(Pos-Eye)*.01;
float zoom = smoothstep(235,830,Eye.z*.01);
float2 border = min(uv,1-uv)*3072;
float edge = min(border.x,border.y);
float px = max(.10,length(fwidth(p))*.64);
float cloud = Texture2DSample(Grain,GrainSampler,p*.0028+float2(.0009,.00048)*Seconds).r;
if (edge < 0)
{
    float2 chart = abs(frac(p/128)-.5);
    float lines = smoothstep(.47,.5,max(chart.x,chart.y));
    float mist = Texture2DSample(Grain,GrainSampler,p*.00039).r+.28*cloud;
    float3 sea = float3(.035,.084,.15)+float3(.044,.15,.19)*(mist+.48*exp(edge*.007))+.024*lines*zoom;
    sea += float3(.56,.41,.19)*(1-smoothstep(px,px*1.8,abs(edge+px*4)));
    return pow(max(sea,0),2.2);
}
float sweep = Texture2DSample(Grain,GrainSampler,p*float2(.018,.035)).r;
float fine = Texture2DSample(Grain,GrainSampler,p*float2(.11,.21)).r;
float sun = saturate(dot(Nrm,float3(-.25,-.62,.74))*.73+.39);
float3 c = Pigment*lerp(float3(.57,.68,.81),float3(1.16,1.12,1.05),sun)*(.92+.08*Nrm.z);
c *= .875 + cloud*.25 + (sweep-.5)*.20 + (fine-.5)*.1;
c += float3(.09,.06,-.025)*smoothstep(.52,.72,sweep);
// Dry steppe greens with buff highlights. Preserve the blue of rivers and springs.
float turf = smoothstep(.015,.18,c.g-c.b)*smoothstep(-.1,.13,c.g-c.r);
c = lerp(c,float3(.89,.77,.78)*c+float3(.039,.03,.044),turf);
c = lerp(c,dot(c,float3(.26,.60,.14)),.11);
if (Data.x < .1)
{
    float2 stream = p*float2(.015,.085);
    float ripple = Texture2DSample(Grain,GrainSampler,stream+float2(.013,.067)*Seconds).r;
    float glint = Texture2DSample(Grain,GrainSampler,stream*float2(1.8,1.25)-float2(.018,.024)*Seconds).r;
    float coast = -Data.x+(ripple-.5)*.27;
    float3 water = lerp(float3(.39,.92,.81),float3(.055,.59,.76),smoothstep(.05,2.75,coast))+.14*(ripple-.47);
    float foam = 1-smoothstep(.025,.14,abs(coast-.14));
    water = lerp(water,float3(.92,1,1),saturate(smoothstep(.61,.70,ripple*.58+glint*.42)+foam*.8));
    c = lerp(c,water,1-smoothstep(-.14,.08,Data.x));
}
if (Data.y>.014)
{
    float flow=Texture2DSample(Grain,GrainSampler,p*.009-float2(.028,.021)*Seconds).r;
    float lava=smoothstep(.12,1.06,Data.y+.62*(flow-.59));
    c=lerp(c,float3(1,.054,0)+float3(.12,.76,.04)*lava*lava,saturate(.05+lava*2.3));
    c+=float3(.32,.026,0)*Data.y;
}
float fade = smoothstep(174,340,eye);
float wear = smoothstep(.05,.86,Weight*(.27+1.73*fine));
c=lerp(c,float3(.72,.55,.365)*(.72+.56*fine),wear*.93*(1-fade));
// Project along height as well as the ground so steep faces retain their grain.
float2 rockUV=p+Data.x*float2(.58,-.74);
float bands=Texture2DSample(Grain,GrainSampler,float2(dot(p,float2(.067,.056)),Data.x*.069+fine*.11)).r;
float fleck=Texture2DSample(Grain,GrainSampler,rockUV*.62).r;
float fissure=Texture2DSample(Grain,GrainSampler,rockUV*.19).r;
float exposure=smoothstep(.08,.49,1-Nrm.z);
float closeUp=(1-smoothstep(115,335,eye))*smoothstep(.12,.97,Data.x)*(1-smoothstep(.0,.1,Data.y));
float3 granite=lerp(float3(.31,.29,.26),float3(.83,.79,.69),smoothstep(.22,.78,bands));
c=lerp(c,c*.73+granite*.24,exposure*closeUp);
c*=1+closeUp*((fleck-.5)*.22+(fissure-.5)*.17 + exposure*((bands-.5)*.22+(fissure-.5)*.19));
float shadow = Texture2DSample(Shadows,ShadowsSampler,uv).r;
c *= lerp(float3(.39,.52,.66),1,lerp(shadow,1,fade));
c=lerp(c,float3(.73,.91,1),.57*smoothstep(75,480,eye)*(1-smoothstep(150,450,Eye.z*.01)));

if (Survey.y>.5)
{
    float4 layer=Texture2DSampleLevel(Overlay,OverlaySampler,uv,0);
    c=lerp(c,layer.rgb,layer.a);
    zoom=Survey.y==1 ? 1 : 0;
}
if (zoom>0)
{
    // The baked divide follows the real crest, including the pass saddles.
    // Keep the tracing fine enough to see the mountain's light and dark faces.
    float crest=abs(Texture2DSampleLevel(Divides,DividesSampler,uv,0).r-.5)*127.5;
    float radius=length(p-1024);
    float3 ink=radius>1100 ? float3(.56,.94,1) : radius>550 ? float3(1,.89,.52) : float3(1,.47,.33);
    float w=min(crest,edge)/px;
    if (edge<crest) ink=float3(1,.87,.43);
    c=lerp(c,float3(.08,.12,.18),zoom*.72*(1-smoothstep(1.15,2.4,w)));
    c=lerp(c,ink,zoom*.93*(1-smoothstep(.43,1.15,w)));
}
if (Survey.x>.5)
{
    float2 cell=p/8;
    float2 gap=(.5-abs(frac(cell)-.5))/max(.0001,fwidth(cell));
    c=lerp(c,float3(.14,.23,.25),.74*(1-smoothstep(.35,1.35,min(gap.x,gap.y)))*(1-smoothstep(550,1200,eye)));
}
if (Survey.z>0 && dot(floor(uv*384),float2(1,384))==Survey.z-1)
    c=lerp(c,float3(1,.84,.2),.52);
if (Ring.z>0)
{
    float r=length(p-Ring.xy);
    float delta=abs(r-Ring.z);
    float w=max(.05,fwidth(r)*.92);
    c=lerp(c,float3(.49,.31,.11),.57*(1-smoothstep(w,3.8*w,delta)));
    c=lerp(c,float3(1,.91,.56),1-smoothstep(.45*w,1.8*w,delta));
}
return pow(max(0,c),2.2);



