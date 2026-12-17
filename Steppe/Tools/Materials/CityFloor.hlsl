// UV0 is the local position in metres east and north from the centre of the lawn.
float2 p = Data;
float2 uv = saturate(p/128+.5);
float3 field = Texture2DSample(Court,CourtSampler,uv).rgb;
float grain = Texture2DSample(Grain,GrainSampler,p*float2(.47,.25)).r;
float sweep = Texture2DSample(Grain,GrainSampler,p*float2(.036,.028)).r;
float rim = smoothstep(57,64,max(abs(p.x),abs(p.y)));
float3 steppe = lerp(float3(.18,.34,.095),float3(.51,.62,.145),sweep);
field = lerp(field,steppe,rim);
field *= (.84+.32*grain)*(.91+.18*sweep);

// Each occupied texel holds (plot x, plot y + 32 * side, atlas slot + 1, scale %).
float2 q = p/Lattice.z + .5*Lattice.xy;
float2 cell = floor(q);
float2 local = frac(q)-.5;
float2 pixel = max(fwidth(q),.0001);
bool inside = all(cell>=0) && all(cell<Lattice.xy);
float side = floor(BuildState.z/256);
float previewScale = fmod(BuildState.z,256)*.01;
float2 cursorCentre = Cursor.xy + frac(side*.5);
bool selected = Cursor.z!=0 && all(abs(q-cursorCentre)<side*.5);
float shadow = 0;
float paving = 0;
// Sample the 24 m shadow bake at each model’s configured scale. Every three
// tiles reaches inside each contributing footprint, even at its
// shadow's far corner. Only the sample nearest its centre shades each plot.
if (all(q>=-3) && all(q<Lattice.xy+3))
{
    [unroll] for (int i=0; i<9; ++i)
    {
        float2 offset = float2(i%3,i/3)-1;
        float2 at = cell+.5+3*offset;
        float4 plot = round(255*Texture2DSampleLevel(Plots,PlotsSampler,at/Lattice.xy,0));
        if (any(at<0) || any(at>=Lattice.xy)) plot=0;
        float visualScale=plot.w*.01;
        plot.w=floor(plot.y/32);
        plot.y=fmod(plot.y,32);
        if (Cursor.z>0)
        {
            if (plot.y*Lattice.x+plot.x+1==BuildState.y) plot=0;
            if (all(abs(at-cursorCentre)<side*.5))
            {
                plot=float4(Cursor.xyz,side);
                visualScale=previewScale;
            }
        }
        plot.xy+=frac(plot.w*.5);
        float2 nearest = clamp(round((plot.xy-q)/3),-1,1);
        if (plot.w>0 && all(nearest==offset))
        {
            float2 padUV=abs(q-plot.xy)/plot.w;
            float edge=max(max(padUV.x,padUV.y),(padUV.x+padUV.y)*.56);
            paving=max(paving,1-smoothstep(.425,.462,edge));
            float shadowWidth=24*visualScale/Lattice.z;
            float2 delta=(q-plot.xy)/shadowWidth;
            float id=plot.z;
            float2 slot=float2(fmod(id-1,8),floor((id-1)*.125));
            float2 sampleAt=(slot+.5+clamp(delta,-.49,.49))*.125;
            float mask=1-smoothstep(.45,.49,max(abs(delta.x),abs(delta.y)));
            float lod=max(0,log2(max(pixel.x,pixel.y)*256/shadowWidth));
            shadow=max(shadow,mask*Texture2DSampleLevel(Shades,ShadesSampler,sampleAt,lod).r);
        }
    }
}
// A small pad of sun-warmed sandstone, dry joints and a bevelled turf edge.
float2 stone = p*float2(2.5,3.5);
stone.x+=.5*fmod(floor(stone.y),2);
float2 joint=abs(frac(stone)-.5);
float mortar=smoothstep(.41,.49,max(joint.x,joint.y));
float3 base=float3(.83,.632,.366)*(.73+.28*grain+.18*sweep-.17*mortar);
field=lerp(field,base,paving*.94);
field*=pow(1-shadow*float3(.93,.78,.54),2.2);

// Pixel-aware hairlines and a coloured, four-corner placement outline.
if (inside && BuildState.x>0)
{
    float2 gap=(.5-abs(local))/pixel;
    float gridLine=1-smoothstep(.12,.92,min(gap.x,gap.y));
    field=lerp(field,float3(1,.98,.74),gridLine*.36);
}
if (selected)
{
    float3 accent = Cursor.z==-1 ? float3(1,.055,.021) :
        Cursor.z==-2 ? float3(1,.76,.16) : float3(.12,1,.25);
    float2 extent=abs(q-cursorCentre)/side;
    float border=smoothstep(.45,.48,max(extent.x,extent.y));
    field=lerp(field,accent,.18+.76*border);
    float corner=smoothstep(.81,.845,extent.x+extent.y);
    field=lerp(field,float3(1,1,.93),corner);
}
return field;
