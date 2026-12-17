// UV0 channels come from Tools/Sites/activity.py. Keep the many static
// triangles out of the animation path. All offsets below are in model metres.
float tag = floor(Data.x);
[branch] if (tag == 30 || tag == 50 || tag == 51 || tag == 78) return float3(0,0,0);

float scale = max(.001,Size.x);
float t = Seconds + 5.71*frac(dot(Centre.xy,float2(.001895,.003537)));
float2 q = float2((frac(Data.x)-.5)*16,Data.y);
float3 shift = 0;
float angle = 0;
float2 pivot = q;
bool rotate = false;
bool vertical = false;
bool north = false;

[branch] if (tag == 40 || tag == 77 || tag == 85)
{
    // Wind over cloth, wheat and horsehair. Pinned edges have zero weight.
    float phase = dot(Pos.xy,float2(.0063,-.0117));
    float gust = .71+.29*sin(Seconds*1.57+phase*.54);
    float wave = Seconds*3.63 + phase - Data.y*3.1;
    shift = Data.y*gust*float3(.37*sin(wave), .31*sin(wave*.83), .18*cos(wave+.83));
    if (tag == 85) shift = shift.zxy*.53;
}
else if (tag == 64 || tag == 65 || tag == 87)
{
    // Armillary, prayer and pottery wheels. The hoist pays out rope on descent.
    rotate = true;
    vertical = tag != 64;
    north = tag == 87;
    angle = north ? -2.76*sin(t*1.56) : t*(vertical ? 1.81 : 1.44);
}
else if (tag == 66)
{
    rotate = vertical = true;
    angle = .186*sin(2.83*t)+.049*sin(4.61*t);
}
else if (tag == 67 || tag == 68)
{
    // Leave each leaf open and closed for a moment at the ends of the swing.
    rotate = true;
    angle = (tag == 67 ? -1.35 : 1.35)*smoothstep(-.31,.78,sin(t*1.04));
}
else if (tag == 69)
{
    // Eagle stretches its wings in short bursts without moving the perch.
    rotate = vertical = true;
    angle = sign(q.x)*(.36*sin(6*t)-.11)*smoothstep(-.32,.42,sin(t*1.51));
}
else if (tag == 70)
{
    float wave = t*7.4+q.x+q.y;
    shift = q.y*float3(.19*sin(wave),.12*cos(wave),.21*sin(wave*1.63));
}
else if (tag == 71)
{
    float life = frac(t*.74+q.x);
    shift = life*float3(.82+.27*cos(9*life+q.x*13),.26*sin(q.x*22),2.18);
    shift.z -= q.y*smoothstep(.63,.99,life);
}
else if (tag == 72)
{
    float nod = smoothstep(-.34,.91,sin(t*1.73+q.x)+.26*sin(4.76*t+q.x));
    shift = q.y*float3(.13*sin(t*2.9+q.x),.08*cos(t*3.3),-nod);
}
else if (tag == 73)
{
    shift = q.y*float3(.11,.49*sin(5.26*t),.23)*(.65+.35*sin(2.2*t));
}
else if (tag == 74) shift.y = .58+1.42*sin(t*1.23);
else if (tag == 75) shift.z = q.y*(.13+1.19*sin(t*1.56));
else if (tag == 76)
{
    float cycle = frac(.49*t+q.x);
    shift.y = q.y*sin(cycle*39)*exp(-9*cycle)*.46;
}
else if (tag == 79)
{
    // Keep wrestling feet planted during the clinch, then step into the turn.
    float z = max(0,Pos.z*.01/scale-.16);
    float foot = saturate(1-z*2);
    float turn = t*2.46;
    float beat = sin(turn*2);
    angle = .23*sin(turn)+.11*cos(turn*2);
    angle -= .09*cos(turn)*foot*sign(q.y);
    rotate = true;
    shift.x = .21*beat*(1-foot);
    shift.z = -.125*saturate(z)*beat*beat+.096*foot*max(0,sign(q.y)*beat);
}
else if (tag == 80 || tag == 81)
{
    // Walk, slow down and turn to face back along the path. The bridge deck
    // follows the same parabola and yaw as trade._bridge.
    bool bridge = tag == 81;
    float d = bridge ? 4.03 : 1.37;
    float cycle = t*(bridge ? .43 : 1.01);
    float along = d*sin(cycle);
    float stride = round(q.y*.25);
    pivot.y -= 4*stride;
    angle = 3.141593*smoothstep(-.25,.25,-cos(cycle));
    float step = t*8.3;
    float pace = abs(cos(cycle));
    float swing = stride*.0625*pace;
    float2 leg = float2(0,swing*.26*sin(step));
    float2 body = pivot+leg;
    float yaw = bridge ? -.259 : 0;
    shift.xy = float2(-sin(yaw),cos(yaw))*along;
    shift.xy += (cos(angle+yaw)-1)*body+sin(angle+yaw)*float2(-body.y,body.x)+leg;
    shift.z = max(0,.17*swing*cos(step))+.044*pace*abs(sin(step));
    if (bridge) shift.z -= 1.249*(along/4.36)*(along/4.36);
}
else if (tag == 82)
{
    // Trot a pair around opposite sides of the sand oval. The legs on
    // opposite diagonals advance together. Place the body over the supporting pair.
    float side = sign(q.y);
    float turn = t*.98;
    float gait = 10*turn+side;
    float foot = saturate(1-Pos.z*.01/(scale*.92));
    float diagonal = sign((q.y-side*3.62)*(q.x-.13*side));
    float2 step = float2(.412*foot*diagonal*sin(gait),0);
    float2 leg = q+step;
    shift.xy = (cos(turn)-1)*leg+sin(turn)*float2(-leg.y,leg.x)+step;
    shift.x -= .44*side*sin(turn);
    shift.z = .21*foot*max(0,diagonal*side*cos(gait))+.104*(1-foot)*abs(sin(gait));
}
else if (tag == 83)
{
    rotate = true;
    angle = t*.94;
    float wing = abs(q.x-(q.x<0 ? -2.78 : 3.38));
    shift.z = .34*sin(t*1.74+sign(q.x))+.42*wing*sin(t*9.2+sign(q.x));
}
else if (tag == 84) shift.x = .56*sin(4.82*t)*q.y;
else if (tag == 86)
{
    float f = smoothstep(-.17,.62,sin(t*1.43+q.x));
    shift = float3(.23*q.y*f,.26*q.y*f,.21*f*(1-f));
}

if (rotate)
{
    float2 delta = (cos(angle)-1)*pivot+sin(angle)*float2(-pivot.y,pivot.x);
    if (north) shift.yz += delta;
    else if (vertical) shift.xz += delta;
    else shift.xy += delta;
}
return shift.yxz*(scale*100);
