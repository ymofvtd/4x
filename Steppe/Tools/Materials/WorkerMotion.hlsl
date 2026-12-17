// Rest is local centimetres, +X forward. Joint and side come from workers.py.
// Pose holds distance-driven gait phase, walk weight and work cycle (-1 off duty).
float3 p = Rest*.01;
float joint = round(Data.x);
float side = Data.y;
float phase = Pose.x;
float walk = Pose.y;
bool working = Pose.z >= 0;
float beat = max(Pose.z,0);
float stride = sin(phase)*walk;
float bob = .054*walk*cos(phase)*cos(phase);
float3 q = p;

// Quick downswing, short hold at impact, slower recovery. The handle, both
// grips and the chips share the same contact frame at 30% of the cycle.
float raised = working ? 1-smoothstep(.06,.30,beat)+smoothstep(.42,.96,beat) : 0;
float lean = working ? .47-.54*raised : .085*walk;
float2 tilt = float2(cos(lean),sin(lean));
float angle = -.205+1.86*raised;
float3 shaft = float3(cos(angle),0,sin(angle));
float3 grip = float3(.478-.105*raised+.07*sin(3.141593*raised),0,.804+.86*raised);

if (joint >= 6)
{
    if (!working) q = float3(0,0,.81);
    else if (joint == 6) q = grip + p.x*shaft + float3(-shaft.z*p.z,p.y,shaft.x*p.z);
    else if (joint == 8)
    {
        float t = saturate((beat-.30)*2.35);
        q += float3((side*.24-.16)*t,side*.57*t,1.88*t*(1-t)-.61*t*t);
    }
}
else if (joint == 1)
{
    float2 upper = p.xz-float2(0,.91);
    q.xz += (tilt.x-1)*upper+tilt.y*float2(upper.y,-upper.x);
    q.z += bob;
    q.y += .027*stride;
}
else if (joint == 2 || joint == 3)
{
    // The planted foot travels backwards at ground speed while the other lifts.
    float w = saturate((.88-p.z)/.71);
    float swing = max(0,side*cos(phase))*walk;
    float reach = .36*stride*side + (working ? .155*side : 0);
    if (joint == 2)
    {
        w *= .54;
        reach = .27*stride*clamp(p.y*4,-1,1);
    }
    q.x += reach*w + .53*w*(1-w)*swing;
    q.z += bob*(1-w)+.151*w*swing;
    q.y += (working ? .057*w*side : 0);
}
else
{
    // Solve the elbow between the moving shoulder and its point on the handle.
    float3 shoulder = float3(.42*tilt.y,.32*side+.027*stride,.91+.42*tilt.x+bob);
    float3 hand = working ? grip+(.111*side)*shaft+float3(0,.052*side,0) :
        shoulder+float3(.085-.302*stride*side,.046*side,-.634+.082*stride*stride);
    float3 span = hand-shoulder;
    float3 pole = float3(-1,.83*side,-.65);
    float3 bend = normalize(pole-span*(dot(span,pole)/dot(span,span)));
    float3 elbow = (hand+shoulder)*.5 + bend*sqrt(max(.001,.333*.333-.25*dot(span,span)));
    bool upperArm = joint == 4;
    float3 a = upperArm ? shoulder : elbow;
    float3 b = upperArm ? elbow : hand;
    float3 down = normalize(b-a);
    float3 forward = normalize(cross(down,float3(0,1,0)));
    float3 across = cross(forward,down);
    q = a + (b-a)*(((upperArm ? 1.33 : 1.01)-p.z)/.325)
        + p.x*forward + (p.y-.32*side)*across;
}
return (q-p)*100;
