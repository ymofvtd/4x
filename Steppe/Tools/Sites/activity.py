"""City subassemblies animated by CityMotion.hlsl. Local east, north, up metres."""
from math import cos, sin, tau
from mesh import add


# Full precision UV0 carries both a triangle-constant integer channel and two
# per-vertex parameters. Existing cloth, grain and water use channels 40–51.
SPIN, WHEEL, SWING, LEFT_DOOR, RIGHT_DOOR = range(64,69)
WINGS, FIRE, EMBER, GRAZE, TAIL, CART, LIFT = range(69,76)
TARGET, WIND, GLINT, SPAR, WALK, CROSS, LAP = range(76,83)
BIRD, SAW, CLOTH, MOVE_PIECE, ORE_DRUM = range(83,88)

# The floor contains a static shadow atlas. Keep moving silhouettes out of
# both the floor and the ambient occlusion on nearby stationary structures.
UNBAKED = (LEFT_DOOR,RIGHT_DOOR,FIRE,EMBER,CART,LIFT,WALK,CROSS,LAP,BIRD)


def check(m,name):
    """A missing activity, or a tag that changes within a triangle, is a bake error."""
    moving = False
    for uv in m.uvs:
        tag = int(uv[0][0])
        if tag >= SPIN:
            assert tag <= ORE_DRUM and all(int(p[0])==tag for p in uv), (name,uv)
            moving = True
    assert moving, f'{name} has no animation (fine={m.fine})'


def rig(m, start, channel, weights=lambda x,y,z: (0,0)):
    """Attach just the geometry emitted since start, leaving its supports fixed."""
    def encode(x,y,z):
        a,b = weights(x,y,z)
        assert -7.99 < a < 7.99
        return channel+.5+a/16,b
    for i in range(start,len(m.triangles)):
        m.uvs[i] = tuple(encode(*p) for p in m.triangles[i])


def hinge(m,start,side,x,y):
    rig(m,start,LEFT_DOOR if side<0 else RIGHT_DOOR,lambda a,b,h:(a-x,b-y))


def pendulum(m,start,x,z):
    rig(m,start,SWING,lambda a,b,h:(a-x,h-z))


def hanging_lamp(m,x,y,z):
    start = len(m.triangles)
    m.beam((x,y,z),(x,y,z-.54),.039,0x713d29,5)
    m.lathe((x,y,z),[(.19,-1.26),(.37,-1.11),(.41,-.77),(.23,-.51)],0xe9481d,9)
    for t in (-1.32,-.54):
        m.beam((x,y,z+t),(x,y,z+t+.105),.267,0xffc74d,9)
    m.beam((x,y,z-1.29),(x,y,z-1.69),.066,0xfb9836,6,.135)
    pendulum(m,start,x,z)


def sparks(m,x,y,z):
    # Seed tiny coals inside the chimney rim. They catch the wind as they rise.
    n = 10 if m.fine else 5
    for i in range(n):
        u = i*2.4
        start = len(m.triangles)
        p = x+.24*cos(u),y+.24*sin(u),z
        m.beam(p,add(p,(.036,0,.16)),.062,0xffbd43,4,.024)
        rig(m,start,EMBER,lambda a,b,h:(i/n,h-z))


def flame(m,x,y,z,r):
    for i in range(7):
        t = i*tau/7
        start = len(m.triangles)
        p = x+r*.51*cos(t),y+r*.46*sin(t),z
        q = x+r*.37*cos(t+.39),y+r*.24*sin(t+.57),z+.57*r
        tip = x+r*.29*cos(t+.69),y+.13*r*sin(t),z+r*(1.37+.41*sin(t*4))
        m.beam(p,q,.32*r,0xffcc39,5,.23*r)
        m.beam(q,tip,.23*r,0xff6923,5,.017*r)
        rig(m,start,FIRE,lambda a,b,h:(t,h-z))


def graze(m,start,x,y,angle,scale,neck=.72,reach=1.08,drop=.78):
    """Weighted neck bend and tail swish. Keep the feet and saddle fixed."""
    def forward(p):
        return ((p[0]-x)*cos(angle)+(p[1]-y)*sin(angle))/scale
    def weight(p):
        into_neck = min(1,max(0,(forward(p)-neck)/reach))
        high = min(1,max(0,(p[2]/scale-.81*drop)/(1.99*drop)))
        return (GRAZE+.5+sin(x*3+y)*.19,scale*drop*into_neck*high)
    for i in range(start,len(m.triangles)):
        tri = m.triangles[i]
        if max(map(forward,tri)) < -1.53:
            m.uvs[i] = tuple((TAIL+.5,scale*min(1,max(0,-forward(p)-1.6))) for p in tri)
        else:
            m.uvs[i] = tuple(map(weight,tri))


def villager(m,x,y,z,coat=0x166692,load=False,bridge=False):
    """A traveller in a belted deel, with a lidded bale or swinging sleeves."""
    start = len(m.triangles)
    def p(a,b,c):
        return x+a,y+b,z+c
    skin,hat,boot = 0xdd945b,0xe13923,0x4c3025
    for side in (-1,1):
        m.beam(p(side*.139,0,.089),p(side*.139,0,.698),.101,boot,6,.123)
        m.box(p(side*.139,.037,.099),(.196,.314,.173),boot)
        m.beam(p(side*.206,0,1.17),p(side*.313,.19 if load else .06,.726),.119,coat,6,.096)
        m.beam(p(side*.31,.18 if load else .055,.742),p(side*.309,.21 if load else .05,.637),.089,skin,6)
    m.lathe((x,y,z),[(.34,.43),(.26,.76),(.321,1.14),(.145,1.27)],coat,8)
    m.beam(p(0,0,.74),p(0,0,.86),.295,0xffc854,8)
    m.beam(p(0,0,1.211),p(0,0,1.59),.216,skin,8,.261)
    m.beam(p(0,0,1.51),p(0,0,1.64),.324,boot,8)
    m.beam(p(0,0,1.63),p(0,0,1.84),.296,hat,8,.046)
    if load:
        m.box(p(0,.359,.91),(.55,.491,.53),0xd9984b)
        m.box(p(0,.362,.91),(.101,.523,.562),0x74341f)
    def stride(a,b,h):
        # The upper bits of V carry a signed, quantised gait weight.
        w = max(0,min(1,(z+.61-h)/.42))
        if not load and abs(a-x)>.3 and h>z+.61:
            w = -max(0,min(.66,(z+1.19-h)*1.2))
        return a-x,b-y+4*round(w*16*(1 if a>x else -1))
    rig(m,start,CROSS if bridge else WALK,stride)


def wrestlers(m,y,z):
    """Two contestants lean, feint and circle with hands held at shoulder height."""
    for s,c in ((-1,0xc53218),(1,0x146ac0)):
        start = len(m.triangles)
        def p(a,b,h):
            return s*(.91-a),y+s*b,z+h
        for j in (-1,1):
            foot = p(j*.23,j*.33,.09)
            knee = p(.19+j*.19,j*.27,.49)
            m.beam(foot,knee,.161,0x69322a,6,.142)
            m.beam(knee,p(0,j*.14,.82),.143,0xe1a371,6,.179)
            m.beam(p(.21,j*.29,1.3),p(.48,j*.36,1.04),.143,c,6)
            m.beam(p(.46,j*.36,1.04),p(.873,j*.226,1.37),.102,0xe1a371,6)
        m.beam(p(0,0,.712),p(.139,0,.986),.323,c,8)
        m.beam(p(.119,0,.951),p(.241,0,1.32),.273,0xecab71,8,.376)
        m.beam(p(.184,0,1.24),p(.253,0,1.42),.412,c,8,.31)
        m.beam(p(.362,0,1.38),p(.476,0,1.76),.217,0xe09c65,8,.263)
        m.beam(p(.453,0,1.67),p(.49,0,1.82),.266,0x332323,8,.172)
        rig(m,start,SPAR,lambda a,b,h:(a,b-y))


def swifts(m,z):
    """A wheeling pair over the summit or upper lintels."""
    for i in range(2):
        start = len(m.triangles)
        x,y = ((-2.78,-.28),(3.38,1.11))[i]
        def p(a,b,h):
            return x+a,y+(-b if x<0 else b),z+h
        m.beam(p(0,-.29,.03),p(0,.35,.08),.132,0x344463,6,.091)
        for s in (-1,1):
            m.tri(p(0,.24,0),p(s*.62,.057,.168),p(0,-.21,.05),0x263451)
            m.tri(p(0,-.21,.05),p(s*.62,.057,.168),p(s*.97,-.36,.036),0xf1e6c5)
            m.tri(p(0,-.16,.09),p(s*.18,-.51,.039),p(0,-.32,.036),0x273050)
        rig(m,start,BIRD,lambda a,b,h:(a,b))


def windmill(m,x,y,z):
    """Four tapered linen sails and a timber hub mounted on the granary."""
    m.beam((x,y-.27,z),(x,y+1.04,z),.155,0x542e22,8)
    start = len(m.triangles)
    for i in range(4):
        a = (i+.5)*tau/4
        def p(r,w):
            return x+r*cos(a)-w*sin(a),y+w*.17,z+r*sin(a)+w*cos(a)
        m.beam(p(.11,0),p(1.94,0),.067,0x88411f,6)
        for r,s,w,v,c in ((.64,1.61,.22,.49,0xfff0c5),(1.61,1.77,.49,.54,0xd34d2c),
                          (1.77,1.89,.54,.57,0xfff0c5)):
            m.quad(p(r,0),p(s,0),p(s,v),p(r,w),c)
        for r,w in ((.64,.22),(1.23,.4),(1.89,.57)):
            m.beam(p(r,0),p(r,w),.036,0xa96234,5)
    m.beam((x,y-.19,z),(x,y+.19,z),.291,0x964220,10)
    m.beam((x,y-.28,z),(x,y-.19,z),.198,0xffc34b,10)
    rig(m,start,WHEEL,lambda a,b,h:(a-x,h-z))


def sawyers(m,x,y):
    """Shared stroke, with increasing weight from boots to shoulders to hands."""
    m.beam((x,y-.92,1.49),(x,y+.92,1.49),.27,0x90542b,9)
    m.beam((x,y-.94,1.49),(x,y-.91,1.49),.224,0xf0b979,9)
    start = len(m.triangles)
    m.box((x,y,1.71),(2.97,.079,.28),0x90a9bc)
    for s in (-1,1):
        m.beam((x+s*1.54,y,1.35),(x+s*1.54,y,1.99),.104,0x784632,6)
    rig(m,start,SAW,lambda a,b,h:(0,1))
    for s in (-1,1):
        def p(r,d,h):
            return x+r*s,y+d,h
        coat = 0x176e83 if s<0 else 0xd74c17
        start = len(m.triangles)
        for j in (-1,1):
            m.beam(p(1.87+.2*j,.15*j,.045),p(1.87,.14*j,.76),.13,0x483027,6)
        m.beam(p(1.87,0,.52),p(1.78,0,1.48),.295,coat,8,.361)
        m.beam(p(1.84,0,.84),p(1.84,0,.98),.335,0xfcbe4d,8)
        m.beam(p(1.76,0,1.46),p(1.73,0,1.78),.246,0xffc293,7)
        m.beam(p(1.73,0,1.77),p(1.76,0,2.08),.349,0x512b20,8,.097)
        rig(m,start,SAW,lambda a,b,h:(0,min(.69,h*.51)))
        start = len(m.triangles)
        for j in (-1,1):
            m.beam(p(1.79,j*.29,1.36),p(1.53,0,1.73+.073*j),.119,coat,6)
        rig(m,start,SAW,lambda a,b,h:(0,min(1,max(.69,h-0.64))))
