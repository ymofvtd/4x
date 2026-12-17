"""High passes and pilgrimage routes. South faces the player."""
from math import cos, sin, pi, tau
from mesh import add, mul, sub, shade

SLATE = [0x68625e, 0x80776a, 0x989083, 0x676769, 0xa29681, 0x8a8580, 0xb4ab98]
BLUE = [0x215799, 0x145598, 0x388fbc, 0x437bd4, 0x153c77, 0x6dc2cf, 0xe7dcc2]
BARK = [0x633a28, 0x7c4e2f, 0x4a3026, 0x8f603b, 0x9d754c]
BRASS, GOLD, BONE = 0xb37833, 0xefbe65, 0xe7dec6


def polar(r,a,h):
    return (r*cos(a),r*sin(a),h)


def scree(m, x, y, r, count, size):
    u = m.rng.uniform
    for i in range(count if m.fine else count//5):
        p = u(0,tau)
        d = size*u(.14,.95)**2
        q = add((x,y,0),polar(r*u(.16,1),p,.11*d))
        m.rock(q,(d,.72*d,.46*d),m.rng.choice(SLATE),u(-pi,pi),5)
        if m.fine and i%3==0:
            # Dry feather grass and wormwood pushing up between the rocks.
            a,b,_ = q
            for j in range(13):
                phi = j*2.4
                root = add((a,b,0),polar(u(.09,.25),phi,-.08))
                tip = add(root,polar(u(.18,.52),phi,u(.27,.93)))
                c = m.rng.choice([0x777338,0xad9255,0x6b6c40,0xd8b478])
                m.tri(root,add(root,polar(.1,phi+1.57,0)),tip,c)


def cairn(m, position, radius, height, layers):
    # Gaps in the courses expose rubble, not the hollow interior.
    c = .88 if layers>4 else .81
    m.lathe(position,[(radius*c,-.24),(radius*.57,.55*height),(.06*radius,height*.99)],0x514b48,14)
    n = layers if m.fine else max(2,round(layers*.61))
    u = m.rng.uniform
    for i in range(n):
        t = (i+.38)/n
        r = radius*(1-.89*t**1.42)
        count = max(4,round(2.4*n*r/radius))
        for j in range(count):
            a = (j+i*.45+u(-.15,.15))*tau/count
            p = add(position,polar(.88*r*u(.93,1.06),a,height*(t+u(-.16,.16)/n)))
            length = pi*r/count
            m.rock(p, (length*u(.94,1.51),length*u(.84,1.23),height*u(.59,.88)/n),
                   m.rng.choice(SLATE),a+pi/2+u(-.29,.29),7 if m.fine else 5)
    m.rock(add(position,(0,0,height)), (radius*.19,radius*.19,.54*height/n),0xc0b39c,.4)


def silk(m, origin, length, width, col, yaw=0):
    # Eased drop at the tie, trailing with the prevailing wind.
    pts = []
    n = 10 if m.fine else 4
    for j in range(n+1):
        t = j/n
        p = (t**1.55*.82, .085*sin(8*t+yaw)*t+t*yaw,
             -.58*t-.08*sin(6*t+yaw)+.08*sin(yaw))
        pts.append(add(origin,mul(p,length)))
    m.ribbon(pts,width,col)


def line(m, start, end, drop, ties, length):
    def point(t):
        return add(add(start,mul(sub(end,start),t)),(0,0,-4*drop*t*(1-t)))
    m.rope([point(i/10) for i in range(11)],.064,0x6b5136,5)
    u = m.rng.uniform
    for j in range(ties):
        t = (j+u(.33,.76))/ties
        if m.fine or j%2==0:
            p = point(t)
            silk(m,p,u(.7,1.3)*length,u(.32,.62),m.rng.choice(BLUE),u(-.42,.26))


def larch(m, root, height, radius, lean):
    tip = add(root,(*lean,height))
    m.beam(root,tip,radius,m.rng.choice(BARK),8,radius*.5)
    for j in range(5 if m.fine else 2):
        p = add(root,mul(sub(tip,root),.5+.105*j))
        m.beam(p,add(p,polar(radius*(2.8+j*.35),j*2.4,radius*(j+2))),
               .48*radius,BARK[j],5,.12*radius)
    return tip


def heaven(m):
    # A large stone ovoo supporting a sheaf of raw timber.
    u = m.rng.uniform
    cairn(m,(0,0,0),8,6.6,10)
    for j in range(35 if m.fine else 14):
        a = j*2.4
        base = polar(u(2.3,4.7),a,2.5)
        end = polar(u(.54,2.2),a+3,u(11,16.5))
        m.beam(base,end,u(.15,.31),m.rng.choice(BARK),7,.088)
        silk(m,end,u(1.7,4),u(.24,.56),m.rng.choice(BLUE),u(-.5,.44))
    larch(m,(0,0,3),16,.52,(.12,0))
    for j,z in enumerate([7.6,9.3,9.75,11.2,13.7,15.8,17.5,18.8]):
        r = max(.31,1.98-.16*(z-7.6))
        m.lathe((0,0,z),[(r,0),(r+.05,.36),(r-.14,.46)],BLUE[j%7],20)
        silk(m,(0,-r,z+.22),u(4.2,7.7),.92 if j<6 else 1.14,BLUE[(j+2)%7],u(-.45,.42))
    # Wooden binding poles with draped khadags. Leave the southern entry open.
    for j in range(8):
        a = tau*(j+.5)/8
        x,y,_ = polar(14+u(-.64,.64),a,0)
        cairn(m,(x,y,0),1.93,1.53,3)
        tip = larch(m,(x,y,.48),u(4.5,6.2),.22,(.2*cos(a),.25*sin(a)))
        end = add(tip,(0,0,-.6))
        line(m,(0,0,14.4 if j%2 else 12.2),end,1.88,11,2.0)
        silk(m,tip,3.1,.68,0x256cbe)
        scree(m,x,y,3.2,14,.97)
    # Split prayer cairns along the south approach and low offerings.
    for side in (-1,1):
        for j in range(3):
            x,y = side*(3.1+.29*j),-9.7-j*3.3
            cairn(m,(x,y,0),1.3-.14*j,1.5-.13*j,3)
        if m.fine:
            for j in range(4):
                x,y = side*(1.1+j*.72), -7.9+.12*j
                m.lathe((x,y,.05),[(.23,0),(.14,.21),(.33,.42),(.35,.5),(.28,.48),(.22,.33)],BRASS,16)
                m.lathe((x,y,.05),[(.25,.41),(0,.41)],BONE,16)
    for i in range(20):
        x,y,_ = polar(u(7.4,9),i*2.4,0)
        scree(m,x,y,1.95,9,1.04)


def ridge(m, x, y, width, height, color, frost=False):
    """Raked granite ribs with broken scree shelves and windward snowfields."""
    u = m.rng.uniform
    n = 14 if m.fine else 8
    points = [(tau*(j+u(-.25,.25))/n,u(.69,1.28),u(-.13,.1)) for j in range(n)]
    drift = (u(-.22,.23),u(-.16,.24))
    rows = [(-.06,1.26),(.15,.99),(.32,.77),(.4,.8),(.59,.61),(.68,.39),(.86,.35),(.98,.12)]
    prev = None
    for k,(h,scale) in enumerate(rows):
        row = []
        for a,d,f in points:
            r = d*scale*u(.86,1.14)
            row.append((x+width*(r*cos(a)+drift[0]*h),
                        y+width*(r*sin(a)*.82+drift[1]*h),
                        height*(h+(f+u(-.045,.045))*min(1,scale*2.1))))
        if prev:
            for j in range(n):
                rock = shade(color,u(.82,1.11)*(.83+h*.22))
                if frost and (k==7 or (k>=5 and points[j][2]<0) or (k==2 and j%4==0)):
                    rock = m.rng.choice([0xb7c5ce,0xe1e2da,0xd1dce1])
                m.quad(prev[j-1],prev[j],row[j],row[j-1],rock)
        prev = row
    for j in range(n):
        m.tri(row[j-1],row[j],(x+width*drift[0],y+width*drift[1],height),
              0xecebdc if frost else shade(color,1.11))
    for i in range(26 if m.fine else 6):
        a = i*2.4
        w = width*u(.13,.3)
        d = u(.57,1.08)
        z = height*u(.14,.5)*(1.27-d)
        m.rock(add((x,y,z*.74),polar(d*width,a,0)),(w,w*.73,z+.35),
               shade(color,u(.79,1.11)),a+pi*.5,7)


def gate(m):
    # A mountain threshold made of paired split trunks and a bound ridge beam.
    u = m.rng.uniform
    for side in (-1,1):
        for j,(x,y,w,h) in enumerate([(10,5,5.4,12.2),(13,1,3.5,8),(11,-4,3.3,5),(8,10,3.9,7.3)]):
            ridge(m,x*side,y,w,h*(1+side*.12),SLATE[j])
        for j in range(5):
            x,y = side*(5.7+.7*j),-6-j*2.51
            m.rock((x,y,.21),(1.04,1.06,.88),m.rng.choice(SLATE),j)
            scree(m,x,y,1.8,14,.71)
        for x,y in [(5.35,0),(5.89,.46),(5.08,.59)]:
            p = (side*x,y,-.3)
            tip = larch(m,p,u(12.8,15.2),.59,(.63*side,.11))
            silk(m,tip,u(2.3,4.8),.59,m.rng.choice(BLUE),u(-.39,.21))
        cairn(m,(5.55*side,0,0),2.94,2.91,5)
        for z in (3,3.6,8.3,11,11.54):
            x = side*(5.43+.048*z)
            m.lathe((x,.33,z),[(.99,0),(1.07,.12),(1.04,.37),(.84,.45)],
                    BRASS if z==3.6 else 0x325c8d,16)
            silk(m,(x,-.62,z+.14),3.43,.67,m.rng.choice(BLUE),-.36)
        m.beam((side*5.5,-.27,7.12),(side*3.05,-.27,10.6),.35,BARK[0],8)
        # Tall stones showing the route between the cliffs.
        for j in range(4):
            x,y = side*3.18,(j-2)*6
            m.rock((x,y,.86),(.68,.53,1.77),SLATE[j],j)
            silk(m,(x,-.37+y,1.5),1.61,.34,BLUE[j],-.39)
    for i in range(18):
        m.rock((u(-.14,.14),i*1.81-15.4,-.08),(2.72,1.22,.29),shade(0xa88f72,u(.81,1.19)),u(-.12,.12))
    m.beam((-8.5,.09,10.9),(8.5,.09,10.9),.63,BARK[0],12)
    m.box((0,-.25,11.49),(15.87,1.13,1.38),0x184875)
    for z in (10.84,12.17):
        m.box((0,-.29,z),(16.32,1.35,.17),BRASS)
    # Repeating, interlocking gold fret along the lintel.
    for i in range(14):
        x = i*1.1-7.1
        for h in (1,-1):
            m.box((x-.21*h,-.845,11.49+.27*h),(.78,.08,.13),GOLD)
            m.box((x+.12*h,-.845,11.49+.13*h),(.13,.08,.39),GOLD)
    line(m,(-5.75,-.34,10.93),(5.75,-.34,10.93),2.14,17,2.55)
    for side in (-1,1):
        line(m,(0,-.35,11.1),(side*5.69,-.48,9.21),.96,10,2.42)


def peak(m):
    # Nine granite summits on a horseshoe ridge. Shorter rock spurs and an
    # uneven flight of slabs draw the eye up the valley to the summit ovoo.
    peaks = [(0,4,6.9,15.5),(-6,6,5.4,12.7),(5.7,7.3,5.3,11.8),
             (-11.1,3.6,4.7,8.6),(10.6,2.7,4.5,10.2),(-12,-2.3,4.5,7.9),
             (12,-3.2,4.2,6.2),(-8.6,-8.4,3.5,5.5),(7,-9.1,3.8,4.1)]
    for j,(x,y,w,h) in enumerate(peaks):
        ridge(m,x,y,w,h,0x757781 if j%2==0 else 0x616b72, j<5)
        scree(m,x,y,1.23*w,24,1.4)
        p = (x,y,h*.86)
        cairn(m,p,w*.29,1.24,3)
        root = (x,y,h*.71)
        tip = larch(m,root,h*.29+(4.14 if j==0 else 2.78),.174,(.15,0))
        silk(m,tip,4.1 if j==0 else 2.8,.81,0x286db2,-.31)
        silk(m,add(tip,(0,0,-.38)),2.6,.47,0xb4d5db,.1)
    for j in range(39):
        t = j/38
        a = 11*t+.61
        x,y,z = sin(a)*(3.46-t),-16.18+18.57*t,11.6*t**2.58
        m.rock((x,y,z*.41-.12), (1.39,1.16,z*.66+.44),0x69615d,a,6)
        m.rock((x,y,z+.13), (1.4,.72,.42),SLATE[4+j%3],-.46*cos(a),8)
        if j%5==1:
            m.rock((x+1.4,y,z+.26),(.5,.48,.91),0x908a7f,a,7)
        if j<12:
            scree(m,x+(-1)**j*3.4,y,2.1,9,.96)
