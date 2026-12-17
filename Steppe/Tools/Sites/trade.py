"""Artisans, summer camps and frontier landscapes for the starter city.

Local coordinates are east, north, up in metres. Patterns are original, with
motifs shared between painted posts, the striped stall roofs and cart covers.
"""
from contextlib import contextmanager
from math import cos, sin, pi, tau
import activity as act
import court
import harvest
import horses
import materials
import metals
import mountains
import waters
from mesh import Mesh, add, shade, rgb

BARK, OAK, HONEY, ROPE = 0x593222, 0x945830, 0xc68748, 0xe3b46f
FELT, GOLD, EMBER, RED = 0xffefd4, 0xf9c05a, 0xda5325, 0xa62b23
JADE, LAKE, SKY, INK = 0x16838a, 0x185b90, 0x52c1d0, 0x14364a
STONE, IVORY, BLACK = 0x88847b, 0xd9c29a, 0x251c23


@contextmanager
def _place(m,x=0,y=0,z=0,s=1,a=0,paint=None):
    """Place a subassembly, keeping its cloth and water shader channels."""
    cs, sn = s*cos(a), s*sin(a)
    def point(p):
        return x+p[0]*cs-p[1]*sn, y+p[0]*sn+p[1]*cs, z+p[2]*s
    part = Mesh(m.fine)
    swaps = {rgb(k):v for k,v in (paint or {}).items()}
    yield part
    for (p,q,r),c,uv in zip(part.triangles,part.colors,part.uvs):
        m.tri(point(p),point(q),point(r),swaps.get(c,c),uv)


def _strip(m,x,y,h,col,w=1):
    # Light, forked courier silks tied to a turned finial.
    m.beam((x,y,0),(x,y,h),.097*w,BARK,7,.064*w)
    m.lathe((x,y,h),[(.115*w,-.29),(.1*w,-.15),(.17*w,-.09),(.013,.21)],GOLD,8)
    for j in range(2):
        mountains.silk(m,(x,y,h-.27-j*.29*w),w*(1.98-j*.53),w*(.41-j*.15),
                       col if j==0 else GOLD,.06-.32*j)


def _fence(m,pts,h=1.2):
    for i,(x,y) in enumerate(pts):
        m.beam((x,y,-.13),(x,y,h+.04*sin(i)),.102,BARK,6,.088)
        if m.fine:
            for z in (.76,.83):
                m.beam((x,y,z*h),(x,y,z*h+.057),.129,ROPE,6)
            m.beam((x,y,h+.04*sin(i)),(x,y,h+.04*sin(i)+.02),.091,HONEY,6)
        if i:
            for z in (.36,.78):
                m.beam((*pts[i-1],h*z),(x,y,h*z),.086,OAK,5 if m.fine else 4)


def _edge(m,points):
    for i,(x,y) in enumerate(points):
        waters._sedge(m,x,y,.03,.8,i%3==0)
        if m.fine:
            for j in range(3):
                r = m.rng.uniform(.14,.37)
                m.rock((x+.42*cos(j*2+i),y+.42*sin(j*2+i),.08),
                       (r,r*.8,r*.73),mountains.SLATE[(i+j)%7],j,5)


def _jar(m,x,y,z,h,c):
    n = 13 if m.fine else 7
    def ring(profile,col):
        m.lathe((x,y,z),[(h*r,h*v) for r,v in profile],col,n)
    ring([(.22,0),(.36,.41),(.35,.61),(.28,.74),(.17,.79),(.17,.91),
          (.21,.96),(.21,1),(.15,1)],c)
    ring([(.15,1),(.13,.85),(.005,.84)],BLACK)
    ring([(.365,.40),(.365,.49)],GOLD)
    if m.fine:
        ring([(.36,.54),(.36,.57)],IVORY)
        ring([(.212,.954),(.212,.996)],shade(c,1.33))


def _bale(m,x,y,z,w,d,h,c):
    m.box((x,y,z+h/2),(w,d,h),c)
    for t in (-.28,.28):
        m.box((x+t*w,y,z+h/2),(.067,d+.028,h+.034),ROPE)
    if m.fine:
        m.box((x,y,z+h/2),(w+.03,d+.023,.058),shade(c,.67))
        m.box((x,y,z+h+.01),(w+.025,.042,.035),ROPE)


def _cart(m,load='felt'):
    """Two-wheeled cart with tusked shafts, planked bed and bound luggage."""
    for y in (-1.05,1.05):
        materials._wheel(m,(0,y,.88),.82)
        m.beam((-1.42,y*.75,.92),(2.92,y*.55,.71),.107,BARK,6,.062)
        for x in (-1.18,1.18):
            m.beam((x,y*.84,.81),(x,y*.9,1.87),.073,OAK,6)
        for j in range(2):
            m.box((0,y*.82,1.37+.29*j),(2.63,.074,.21),HONEY)
    m.beam((0,-1.33,.88),(0,1.33,.88),.112,BARK,8)
    m.box((0,0,1.096),(2.59,1.72,.21),OAK)
    if load=='felt':
        for i,c in enumerate((RED,LAKE,IVORY)):
            _bale(m,(i-1)*.8,0,1.2,.76,1.57,.9-.16*i,c)
        for i in range(3):
            y = (i-1)*.5
            m.beam((-1.12,y,2.27),(.65,y,2.27),.26,FELT,9)
            for x in (-.89,.42):
                m.beam((x,y,2.27),(x+.08,y,2.27),.277,JADE,9)
    elif load=='grain':
        m.box((0,0,1.285),(2.35,1.58,.18),0xcc841f)
        metals._pile(m,0,0,1.35,.91,harvest.GRAIN,31)
    elif load=='ger':
        for i in range(12):
            y = (i-5.5)*.394
            length = (2.45**2-y*y)**.5
            m.box((0,y,1.54),(2*length,.382,.259),shade(HONEY,.92+.124*cos(i*3)))
        for side in (-1,1):
            m.beam((-.94,side*.77,1.14),(-.94,side*2.09,1.44),.103,BARK,6)
            m.beam((.94,side*.77,1.14),(.94,side*2.09,1.44),.103,BARK,6)


def _canopy(m,w,d,h,c,alternate=None):
    """Curved cloth roof with a high central ridge and scalloped valance."""
    w,d = w*.5,d*.5
    side = h*.646
    for a in (-1,1):
        x = a*(w-.23)
        for b in (-1,1):
            y = b*(d-.17)
            m.beam((x,y,-.06),(x,y,side+.08),.105,BARK,7)
            m.beam((x,y,side*.77),(x-a*.53,y,side-.11),.071,OAK,5)
            m.beam((x,y,side-.41),(x,y,side-.24),.113,GOLD,7)
            if m.fine:
                m.rope([(x,y,side+.01),(x+a*.275,y+b*.227,.02)],.021,ROPE,4)
        m.beam((x,-d,side-.1),(x,d,side-.1),.112,HONEY,6)
        m.beam((x,0,side-.1),(x,0,h+.19),.083,BARK,7)
        m.beam((x,0,h+.1),(x,0,h+.42),.154,GOLD,7,.015)
    m.beam((-w-.16,0,h-.054),(w+.16,0,h-.054),.1,RED,8)
    start = len(m.triangles)
    n = 20 if m.fine else 10
    steps = (0,.06,.27,.54,.81,.86,.94,1) if m.fine else (0,.5,.91,1)
    for sign in (-1,1):
        for i in range(n):
            # Each strip is cut and tensioned between the posts and ridge.
            panel = i*10//n
            color = c if alternate is None or panel%2==0 else alternate
            def point(j,t):
                u = 2*j/n-1
                drop = (.091*(1-u*u)+.072*sin(t*pi))*h
                z = h+(side-h)*t-drop+.029*cos(j*pi)
                return u*w*sign,-sign*d*t,z
            for a,b in zip(steps,steps[1:]):
                hue = GOLD if b==1 or a==.81 else (INK if a==.86 else color)
                m.quad(point(i,a),point(i+1,a),point(i+1,b),point(i,b),
                       shade(hue,.96+.065*sin(panel*2.8)))
            p,q = point(i,1),point(i+1,1)
            t = .26+.127*sin(pi*10*i/n)**2
            v = .26+.127*sin(pi*10*(i+1)/n)**2
            m.quad(add(p,(0,0,-t)),add(q,(0,0,-v)),q,p,color)
            if m.fine:
                m.beam(add(p,(0,0,-t)),add(q,(0,0,-v)),.028,GOLD,4)
                if i%2==0 and alternate is None:
                    m.rope([point(i,a) for a in steps],.021,ROPE,4)
                if i%2 and alternate is None:
                    # One nested, hand-stitched diamond between each pair of tapes.
                    border = [add(point(i+u,t),(0,0,.078))
                              for u,t in ((-.77,.48),(0,.68),(.77,.48),(0,.28))]
                    mid = tuple((v+w)*.5 for v,w in zip(border[0],border[2]))
                    core = [tuple((u+v)*.5 for u,v in zip(p,mid)) for p in border]
                    for j in range(4):
                        m.quad(border[j-1],border[j],core[j],core[j-1],FELT)
    act.rig(m,start,act.CLOTH,lambda x,y,z:(0,(1-abs(x)/w)*abs(y)/d))


def _stall(m,c,kind):
    _canopy(m,4,2.72,3.71,c,FELT)
    m.box((0,.91,.98),(3.52,.2,1.96),shade(c,.53))
    m.box((0,-1,.48),(3.51,.89,.94),OAK)
    m.box((0,-1,.989),(3.78,1.16,.157),HONEY)
    for i in range(5):
        x = (i-2)*.685
        hue = (RED,JADE,EMBER,LAKE,GOLD)[(kind+i)%5]
        m.box((x,-1.47,.59),(.61,.117,.84),hue)
        if m.fine:
            m.quad((x-.21,-1.533,.62),(x,-1.533,.33),(x+.21,-1.533,.62),
                   (x,-1.533,.91),FELT)
        if kind==0:
            _jar(m,x,-1.06,1.05,.74+.17*sin(1.57*i),hue)
        elif kind==1:
            m.box((x,-.94,1.134),(.65,.88,.18),BARK)
            metals._pile(m,x,-.97,1.22,.352,(hue,shade(hue,1.16)),12)
        else:
            m.beam((x,-1.44,1.34),(x,-.34,1.34),.255,hue,10)
            m.beam((x,-1.47,1.34),(x,-1.43,1.34),.195,ROPE,9)
            m.beam((x,-1.49,1.34),(x,-1.45,1.34),.071,BARK,8)


def marketplace(m):
    # A three-sided souk with a carpeted aisle and distinct commodity colours.
    court.carpet(m,2.14,-4.82,1.44,.079,RED,ROPE,4)
    act.villager(m,0,-2.04,.092,JADE,load=True)
    for i,(x,y,s,a,c) in enumerate(((0,3.01,1.42,0,JADE),(-3.37,-1.18,1.04,.48,RED),
                                     (3.41,-1.11,1.01,-.49,LAKE))):
        with _place(m,x,y,0,s,a) as unit:
            _stall(unit,c,i)
    for side in (-1,1):
        _strip(m,side*2.92,1.72,5.03,RED)
        harvest.basket(m,side*1.56,-4.1)
        _jar(m,side*2.51,-3.98,0,1.25,JADE if side==1 else EMBER)
    _edge(m,[(-4.7,1.77),(-3.5,3.2),(4.66,1.8),(4.22,2.9)])


def _sheep(m,coat):
    face = 0x41312c
    for side in (-1,1):
        for a in (-1,1):
            x,y = .46*a,.26*side
            m.beam((x+.067*side,y,.06),(x,y,.88),.064,face,6,.128)
        m.beam((.63,side*.09,1.16),(.58,side*.39,1.13),.13,face,6,.034)
        if m.fine:
            m.rock((.845,side*.19,1.12),(.048,)*3,BLACK,n=5)
    m.rock((0,0,.85),(.867,.511,.57),coat,n=9)
    m.rock((.78,0,1.02),(.32,.255,.31),face,n=7)
    m.rock((.99,0,.91),(.19,.18,.14),BLACK,n=6)
    m.rock((-.77,0,.77),(.19,.26,.31),coat,n=6)
    if m.fine:
        for i in range(15):
            t = (i%5-2)*.28
            a = (i//5-1)*.91
            r = .376-.36*t*t
            m.rock((t,r*sin(a),.91+r*cos(a)),(.27,.26,.243),shade(coat,1+.05*sin(i)),i,n=5)


def livestock_pasture(m):
    _fence(m,[(-1.7,-4.47),(-3.6,-4.14),(-4.93,-2.41),(-5,-.3),(-4.9,2),(-3.7,4.24),
              (-1.59,4.7),(.16,4.75),(2.9,4.6),(4.52,3.39),(4.89,1.25),(4.78,-1.04),
              (4.26,-3.17),(2.97,-4.24),(1.21,-4.51)])
    with _place(m,-1.82,2.36,0,1,.16) as unit:
        _canopy(unit,4.85,3,4.25,0xd68b30)
        for i in range(4):
            unit.box((0,.99,.27+.43*i),(4.36,.17,.401),shade(OAK,.86+.08*i))
    for i,(x,y,a,s) in enumerate(((-2.73,-.81,-.76,1.21),(-.36,-.24,.19,1.03),
            (2.54,.26,-1.23,1.25),(-1.76,-2.88,.225,.85),(1.29,-2.37,2.31,1.13),
            (1.68,1.83,.14,1.12))):
        start = len(m.triangles)
        with _place(m,x,y,0,s,a) as unit:
            _sheep(unit,FELT if i!=3 else 0xbf9c7f)
        act.graze(m,start,x,y,a,s,.32,.45,.39)
    for x,y in ((-3.74,1.26),(3.72,2.31),(3.22,3.28)):
        harvest.sheaf(m,x,y,1.62)
    _strip(m,-4.33,2.07,3.8,JADE)
    _edge(m,[(-4.98,1),(-4,-4.29),(-1.3,-4.3),(1.43,-4.35),(4.6,-2.8),(4.91,1)])


def horse_ranch(m):
    _fence(m,[(-1.67,-4.64),(-3.89,-4.32),(-5.01,-2.24),(-5,0),(-4.5,2.89),
              (-2.8,4.34),(0,4.76),(2.53,4.57),(4.47,3.27),(5,1.02),(4.91,-1.66),
              (4,-3.76),(1.71,-4.42)],1.44)
    with _place(m,2.03,2.63,0,1,-.1) as unit:
        _canopy(unit,4.23,3.16,4.37,JADE)
        for i in range(5):
            unit.box((0,1,.18+i*.401),(3.74,.13,.38),shade(BARK,.91+.09*i))
    _strip(m,-3.68,1.79,4.62,EMBER,1.25)
    _strip(m,-1.57,2.67,3.85,SKY)
    for x,y,a,c,s,cloth in [(-2.33,.48,-.27,0xa75327,.79,LAKE),(2,-1.14,pi+.39,
            0xf4dfba,.78,RED),(-1.64,-2.56,.16,0x6b3b2a,.683,JADE)]:
        start = len(m.triangles)
        horses._horse(m,x,y,a,c,0x34242a,cloth,s)
        act.graze(m,start,x,y,a,s)
    for x in (-3.16,-2.34):
        harvest.sheaf(m,x,2.76,1.43)
    _edge(m,[(4.69,-2.38),(-4.74,-1.92),(-3.71,-4.26),(2.3,4.47),(4.5,3.2)])


def _camel(m):
    # A Bactrian with the saddle pad nestled between the humps. Cross-sections
    # are perpendicular to the spine so the long bent neck joins the chest.
    tan,ruff = 0xb96e36,0x71391e
    def sweep(sections,c,v=0,n=10):
        n = n if m.fine else 5
        for k,(x,z,w,r) in enumerate(sections):
            lo,hi = sections[max(0,k-1)],sections[min(k+1,len(sections)-1)]
            t,b = hi[0]-lo[0],hi[1]-lo[1]
            d = (t*t+b*b)**.5
            ring = [(x-b*r*sin(i*tau/n)/d,v+w*cos(i*tau/n),z+t*r*sin(i*tau/n)/d)
                    for i in range(n)]
            if k:
                m.connect(last,ring,c)
            if k==0 or k==len(sections)-1:
                for j in range(2,n):
                    if k: m.tri(ring[0],ring[j-1],ring[j],c)
                    else: m.tri(ring[0],ring[j],ring[j-1],c)
            last = ring
    sweep([(-1.48,1.68,.21,.34),(-1.2,1.72,.48,.54),(-.61,1.77,.53,.64),
           (.25,1.64,.49,.66),(.93,1.68,.47,.58),(1.19,1.85,.32,.41)],tan,n=14)
    for side in (-1,1):
        x = side*.63-.16
        sweep([(x,2.06,.46,.47),(x,2.38,.4,.41),(x+.09,2.76,.24,.26),
               (x+.12,2.88,.08,.085)],tan)
        m.rock((x+.11,0,2.789),(.238,.181,.153),ruff,n=6)
        for j in (-1,1):
            x,y = .98*j-.125,.31*side
            knee = x+.19*j*side
            foot = x-.28*j*side
            sweep([(x,1.91,.157,.21),(x,1.43,.19,.22),(knee,1.02,.124,.15),
                   (knee,.84,.092,.107),(foot,.22,.064,.081),(foot+.11,.069,.093,.119)],
                  tan,y,7)
            m.rock((foot+.1,y,.095),(.17,.122,.1),ruff,n=5)
        _bale(m,-.18,.61*side,1.36,1.12,.49,.76,RED)
        m.box((-.18,.52*side,1.18),(1.33,.13,.27),JADE)
        if m.fine:
            for j in range(8):
                x = -.74+.154*j
                m.beam((x,.57*side,1.09),(x,.61*side,.918),.027,GOLD,4,.042)
            for j in (-1,1):
                m.rope([(-.18,.24*side,2.42),(-.18+.28*j,.53*side,2.1),
                        (-.18+.28*j,.67*side,1.94)],.034,ROPE,4)
    sweep([(.71,1.62,.32,.39),(1.25,1.56,.35,.37),(1.63,1.87,.24,.28),
           (1.77,2.47,.213,.245),(1.68,2.91,.224,.233),(1.84,3.1,.197,.218)],tan)
    sweep([(1.63,3.092,.153,.211),(1.87,3.13,.236,.264),(2.13,3.05,.174,.16),
           (2.45,2.99,.17,.182)],tan)
    sweep([(-1.29,1.85,.107,.106),(-1.58,1.69,.106,.12),(-1.69,.91,.074,.076),
           (-1.84,.42,.139,.14),(-1.9,.26,.036,.011)],ruff,n=6)
    for side in (-1,1):
        m.rock((1.646,.176*side,3.307),(.107,.078,.137),ruff,n=6)
        m.rock((1.962,.208*side,3.16),(.057,.044,.057),BLACK,n=5)
        if m.fine:
            m.rope([(1.8,.132*side,3.35),(1.92,.262*side,3.04),
                    (2.32,.18*side,2.93),(2.32,0,3.16)],.025,RED,4)
            m.rope([(1.92,.262*side,3.04),(1.71,.29*side,2.49),
                    (.74,.43*side,2.11),(.06,.57*side,2.11)],.019,BARK,4)
    for j in range(6):
        y = (j-2.5)*.062
        m.beam((1.99,y,2.94),(1.96,y*.82,2.62+.06*sin(j*2)),.071,ruff,5,.017)


def caravan_station(m):
    with _place(m,-1.58,2.18,0,1,.07) as unit:
        _canopy(unit,6.55,4.14,5.4,EMBER)
        for i in range(6):
            x = (i-2.5)*.92
            unit.box((x,1.78,1.48),(.94,.11,2.97),shade(RED,.52+.13*(i%2)))
            _bale(unit,x,1.14,0,.879,.88,1.56 if i%2 else 1.12,IVORY if i%2 else BARK)
            if i%2==0:
                _bale(unit,x,1.07,1.12,.86,.89,.89,JADE)
    for x,y,s,a in ((-2.44,-1.18,1.13,-.33),(2.58,-2.91,1.04,pi+.07)):
        start = len(m.triangles)
        with _place(m,x,y,0,s,a) as unit:
            _camel(unit)
        act.graze(m,start,x,y,a,s,.96,.91,.75)
    with _place(m,3.52,2.39,0,1,-1.74) as unit:
        _cart(unit)
    _strip(m,-4.94,.06,5.11,JADE)
    _strip(m,1.85,.21,4.21,RED)
    _fence(m,[(-4.72,-2.85),(-3.03,-3.51),(-1.28,-4.14)])
    _jar(m,-3.99,-4.21,0,1.15,LAKE)
    _jar(m,-2.96,-4.31,0,.92,EMBER)
    _edge(m,[(-4.71,3.88),(4.81,3.92),(4.11,-4.01),(2.26,-4.15)])


def relay_station(m):
    # Fresh mounts at the relay, a pair of hanging brass passes at the threshold.
    with _place(m,-1.46,1.85,0,1,0,{court.INDIGO:RED,court.BLUE:EMBER}) as unit:
        court.ger(unit,0,0,0,3.25)
    _fence(m,[(-4.82,-1.92),(-3.51,-2.15),(-2.34,-2.35)])
    _fence(m,[(.27,-2.32),(2.44,-2.03),(4.77,-1.5)],1.52)
    for x,y,a,c,cloth in [(-2.96,-3.49,-.05,0xe2b67e,LAKE),(2.34,-3.52,pi+.24,0x864128,RED)]:
        start = len(m.triangles)
        nose = horses._horse(m,x,y,a,c,0x392524,cloth,.789)
        m.rope([nose,add(nose,(0,.45,-1.15)),(-2.34 if x<0 else .27,-2.32,1.05)],.023,ROPE,5)
        act.graze(m,start,x,y,a,.789)
    for i in range(2):
        _strip(m,2.31+i*.68,2.89+i*.79,5.41+i*.94,RED if i else LAKE,1.57)
    x,y = 3.28,.59
    m.beam((x,y,-.06),(x,y,4.29),.192,RED,8)
    m.beam((x-1.29,y,3.99),(x+1.29,y,3.99),.151,BARK,7)
    for j in (-1,1):
        u = x+j*.682
        start = len(m.triangles)
        m.beam((u,y,4.06),(u,y,3.52),.062,ROPE,6)
        m.box((u,y,2.76),(.741,.18,1.42),GOLD)
        for z in (2.06,3.46):
            m.beam((u,y-.09,z),(u,y+.09,z),.37,GOLD,14)
        m.beam((u,y-.143,3.43),(u,y-.086,3.43),.129,BARK,9)
        if m.fine:
            for k in range(5):
                m.box((u,y-.108,2.22+.186*k),(.45-.22*(k%2),.057,.103),BARK,.04)
        act.pendulum(m,start,u,4.06)
    harvest.sheaf(m,4.39,1.91,1.62)
    _edge(m,[(-4.9,1.94),(-4.11,3.62),(3.39,2.6),(3.82,.54),(4.71,-1.54)])


def _frame(m,r):
    """Bare ger being packed. Crossed willow lattice and radial roof poles."""
    n = 32 if m.fine else 16
    def p(a,z,k=1):
        return k*r*cos(a),k*r*sin(a),z*r
    # Leave a break in the crossed wall at the painted door frame.
    for i in range(2,n-2):
        a,b = -pi/2+i*tau/n,-pi/2+(i+1)*tau/n
        for z in ((.08,.36,.679) if m.fine else (.09,.68)):
            m.beam(p(a,z),p(b,z),.058,BARK,5)
        for sign in (-1,1):
            u = a if sign==1 else b
            m.beam(p(u,.06),p(u+sign*tau*2/n,.671),.048,HONEY,4)
    for i in range(n):
        a = i*tau/n
        m.beam(p(a,.68),p(a,1.19,.259),.052,HONEY if i%2 else EMBER,5)
    for x in (-.39,.39):
        m.box((r*x,-r*.933,.341*r),(.17,.19,.68*r),RED)
    m.box((0,-r*.933,.68*r),(.91*r,.21,.19),EMBER)
    m.lathe((0,0,0),[(.272*r,1.15*r),(.274*r,1.21*r),(.22*r,1.21*r),(.22*r,1.15*r)],RED,n)
    for side in (-1,1):
        m.beam((r*.23*side,0,0),(r*.23*side,0,1.16*r),.058,RED,5)


def migration_camp(m):
    with _place(m,-2.18,2.01,0,1,.31) as unit:
        _frame(unit,2.86)
    with _place(m,2.39,2.183,0,.935,-.274) as unit:
        _cart(unit,'ger')
        court.ger(unit,0,0,1.68,2.41)
    with _place(m,-2.87,-2.46,0,1.18,-.27) as unit:
        _cart(unit)
    start = len(m.triangles)
    with _place(m,2.74,-2.46,0,1.17,pi+.56) as unit:
        _camel(unit)
    act.graze(m,start,2.74,-2.46,pi+.56,1.17,.96,.91,.79)
    for i in range(3):
        m.beam((-1,-4.42+i*.31,.192),(.98,-4.42+i*.31,.19),.183,IVORY,8)
    _edge(m,[(-4.69,-.22),(-4.72,3.7),(4.15,3.85),(4.41,-.75),(2.84,-4.31)])


def village(m):
    for x,y,r,a,c in [(0,2.37,2.91,0,LAKE),(-3.36,-1.65,2.05,.48,RED),
                      (3.31,-1.47,2.14,-.52,JADE)]:
        with _place(m,x,y,0,1,a,{court.INDIGO:c,court.BLUE:c}) as unit:
            court.ger(unit,0,0,0,r)
    _strip(m,-2.89,2.19,4.84,LAKE)
    _strip(m,2.97,2.34,4.59,SKY)
    # A low iron cauldron over glowing logs.
    act.flame(m,0,-2.31,.27,.49)
    act.sparks(m,0,-2.31,.51)
    for i in range(12):
        a = i*tau/12
        m.rock((1.02*cos(a),-2.31+1.02*sin(a),.14),(.32,.27,.24),mountains.SLATE[i%7],a)
        m.beam((0,-2.31,.37),(.81*cos(a),-2.31+.81*sin(a),.17),.13,EMBER if i%2 else BARK,6)
        if i%4==0:
            m.beam((1.14*cos(a),-2.31+1.14*sin(a),.03),(0,-2.31,2.32),.061,BARK,6)
    m.beam((0,-2.31,2.26),(0,-2.31,.93),.039,BLACK,6)
    m.lathe((0,-2.31,.61),[(.11,0),(.45,.1),(.54,.32),(.49,.43),(.56,.48),(.44,.48)],0x36363d,15)
    court.disk(m,0,-2.31,1.04,.471,0xdfcda6,15)
    for side in (-1,1):
        _jar(m,side*1.55,-3.77,0,.79,EMBER)
        _fence(m,[(side*5.04,.97),(side*4.56,2.65),(side*3.68,4.23)])
        _edge(m,[(side*3.6,3.88),(side*5,.31),(side*4.34,-3.45)])
    with _place(m,-.25,-4.35,0,.79,.16) as unit:
        _sheep(unit,FELT)



def _hall(m,w,d,h,tile):
    """Plastered Karakorum shopfront, arcaded porch and glazed, swept eaves."""
    m.box((0,0,.21),(w*2+.28,d*2+.31,.51),STONE)
    m.box((0,.27,h*.51),(w*1.94,2*d-.54,h*.93),IVORY)
    for x in (-w,0,w):
        for y in (-d,d):
            m.box((x,y,h*.52),(.231,.231,h),RED)
            for z in (.45,h-.59):
                m.box((x,y,z),(.336,.35,.21),GOLD)
            for s in (-1,1):
                m.beam((x,y,h-.63),(x+s*.48,y,h-.19),.081,BARK,5)
    for s in (-1,1):
        u = s*w*.51
        m.box((u,-d+.511,h*.452),(.85*w,.17,.728*h),BARK)
        m.box((u,-d+.411,h*.452),(.73*w,.12,.659*h),INK)
        for j in range(6 if m.fine else 3):
            m.box((u+(j/(5 if m.fine else 2)-.5)*.65*w,-d+.32,.45*h),
                  (.074,.102,.646*h),HONEY)
        m.box((u,-d+.32,.61*h),(.746*w,.106,.099),HONEY)
    m.box((0,0,h-.26),(w*2+.83,2*d+.77,.33),BARK)
    m.box((0,-d-.32,h-.48),(2*w+.69,.097,.15),HONEY)
    # A short ridge with hipped sides, upturned corner caps, and distinct
    # alternating glaze values for parallel rows of tiles.
    for face in range(4):
        n = (25 if face%2==0 else 16) if m.fine else 6
        def p(u,t):
            a = u*(w+.72-(d+.26)*t)
            b = (d+.69)*(1-t)
            f = (w+.72-(d+.26)*t)
            dx,dy = [(a,-b),(f,b*u),(-a,b),(-f,-b*u)][face]
            return dx,dy,h+1.75*t**1.83+.47*(1-t)**2*u**4
        steps = (0,.12,.32,.57,.74,1) if m.fine else (0,.55,1)
        for i in range(n):
            a,b = 2*i/n-1,2*(i+1)/n-1
            l,r = p(a,0),p(b,0)
            m.quad(add(l,(0,0,-.21)),add(r,(0,0,-.21)),r,l,INK)
            for j,(t,v) in enumerate(zip(steps,steps[1:])):
                color = shade(tile,.95+.09*sin(i*3.41+j*.33))
                if v==1 and face%2:
                    m.tri(p(a,t),p(b,t),p(a,v),color)
                else:
                    m.quad(p(a,t),p(b,t),p(b,v),p(a,v),color)
            if i==0 or (m.fine and i%2==0):
                m.rope([p(a,t) for t in steps],.076 if i==0 else .039,GOLD if i==0 else shade(tile,1.31),4)
            if m.fine:
                m.beam(l,r,.056,GOLD,4)
    length = w-d+.52
    m.beam((-length,0,h+1.76),(length,0,h+1.76),.136,INK,8)
    for s in (-1,1):
        m.beam((length*s,0,h+1.74),((length+.23)*s,0,h+2.23),.174,GOLD,7,.062)


def trading_settlement(m):
    with _place(m,0,2.37) as unit:
        _hall(unit,3.84,1.94,3.78,JADE)
    for s in (-1,1):
        act.hanging_lamp(m,2.91*s,.046,3.76)
        _strip(m,4.32*s,.31,4.4,EMBER,.89)
        with _place(m,3.32*s,-2.64,0,.91,-.362*s) as unit:
            _stall(unit,LAKE if s==1 else EMBER,2 if s==1 else 0)
        _edge(m,[(4.94*s,.98),(4.86*s,3.13),(4.06*s,-4.36)])
    for i in range(4):
        m.box((0,-.52+.22*i,.079+i*.103),(2.22,.27,.177),shade(STONE,.95+.12*i))
    with _place(m,-.28,-2.53,0,.751,-1.32) as unit:
        _cart(unit)


def workshop(m):
    with _place(m,-1.87,2.26,0,1,.071) as unit:
        _hall(unit,2.46,1.85,3.31,0x416e82)
    # Rounded kiln, raised chimney flues and an orange mouth set into ash-fired clay.
    p = 3.48,1.18,0
    m.lathe(p,[(1.72,-.13),(1.71,1.51),(1.51,2.36),(1.1,2.98),(.68,3.32),
               (.61,4.61),(.63,4.79),(.44,4.79),(.43,4.26)],0xbd6234,17)
    court.disk(m,*p[:2],4.29,.448,BLACK,17)
    act.sparks(m,*p[:2],4.63)
    act.flame(m,3.48,-.674,.18,.48)
    for z,r in ((.23,1.752),(1.48,1.76),(3.52,.69),(4.42,.665)):
        m.lathe((*p[:2],z),[(r,0),(r,.14)],BARK,17)
    for i in range(11):
        a = i*pi/10
        m.rock((3.48+.76*cos(a),-.435,.25+1.27*sin(a)),(.29,.424,.32),
               shade(HONEY,.89+.25*sin(i*2)),a,6)
    for y,r,z,col in ((-.573,.774,.45,BLACK),(-.595,.573,.35,0xdc3613),(-.619,.331,.286,0xffad26)):
        m.beam((3.48,y,z),(3.48,y-.037,z),r,col,13)
    # Workbench with a potter's wheel in front and glazed wares on a second rack.
    for x in (-3.84,-.16):
        for y in (-2.31,-1.41):
            m.box((x,y,.56),(.192,.192,1.22),BARK)
    m.box((-2,-1.88,1.17),(4.61,1.36,.21),HONEY)
    for i,c in enumerate((EMBER,LAKE,JADE,RED,0x45949e)):
        _jar(m,-3.78+.83*i,-1.92,1.26,.97+.21*sin(i*2),c)
    m.beam((.86,-3.25,0),(.86,-3.25,1.06),.26,BARK,10)
    start = len(m.triangles)
    for z,r,c in ((.17,.841,HONEY),(1.06,.729,OAK)):
        m.beam((.86,-3.25,z),(.86,-3.25,z+.166),r,c,17)
        for i in range(6):
            a = i*tau/6
            m.box((.86+r*.76*cos(a),-3.25+r*.76*sin(a),z+.171),(.29,.091,.029),INK,a)
    _jar(m,.86,-3.25,1.226,1.138,0xc47851)
    act.rig(m,start,act.SPIN,lambda a,b,h:(a-.86,b+3.25))
    for j in range(3):
        for k in range(2):
            _jar(m,-3.95+.74*j,-3.36-.74*k,0,.88,(JADE,LAKE,EMBER)[(j+k)%3])
    for i in range(6):
        materials._log(m,2.71+(i%3)*.409,-4.39,.23+.41*(i//3),2.61,.204,.28,m.rng)
    _edge(m,[(-4.9,-.33),(-4.96,-2.91),(4.86,-1.17),(4.48,3.24)])


def lumber_camp(m):
    # The canopy, stacked cordwood, and finished planks differ from the
    # small world-map node while sharing its branch and cut-ring details.
    for x,y,h,seed in ((-3.45,2.82,6.91,41),(-1.24,3.58,5.64,317)):
        materials._pine(m,x,y,h,seed)
    with _place(m,2.42,1.94,0,1,-.19) as unit:
        _canopy(unit,5.36,4.25,4.92,LAKE)
        for j in range(8):
            unit.box((0,.45,.18+.32*j),(4.34-.12*(j%3),1.32,.296),
                     shade(HONEY,.81+.25*(j%2)))
    with _place(m,-2.83,-1.68,0,1,-.35) as unit:
        for y in (-1.41,.94):
            unit.box((0,y,.13),(4.12,.29,.31),BARK)
        for j in range(4):
            for i in range(4-j):
                x = (i-(3-j)*.5)*.922
                materials._log(unit,x,-2.17+.18*cos(i+j),.74+j*.775,
                               4.06+.18*sin(i*j),.459,0,m.rng)
        for side in (-1,1):
            for y in (-1.42,.95):
                unit.beam((1.94*side,y,0),(1.94*side,y,1.31),.106,OAK,6)
                unit.rope([(1.94*side,y,.28),(1.83*side,y,1.03),
                           (.41*side,y,3.36),(0,y,3.56)],.062,ROPE,5)
    for x,y,h in ((2.52,-2.17,1.2),(4.32,-3.37,.78)):
        m.beam((x,y,-.04),(x,y,h),.72,BARK,12,.539)
        m.beam((x,y,h),(x,y,h+.03),.46,HONEY,12)
        m.beam((x,y,h+.03),(x,y,h+.05),.282,ROPE,12)
        if m.fine:
            for i in range(33):
                a = i*2.4
                m.box((x+1.21*cos(a),y+1.18*sin(a),.056),(.181,.087,.068),HONEY,a)
    for j in range(4):
        m.box((1.16-.33*(j%2),-3.86+.066*j,.086+.185*(j//2)),(.26,2.13,.165),HONEY,.316)
    # Sawyers face each other over a log on the tall block.
    act.sawyers(m,2.52,-2.17)
    _edge(m,[(-4.58,2.1),(-4.54,3.2),(-3.04,4.04),(-.58,4.31),(4.6,.13),(4.14,-1.22)])


def stone_quarry(m):
    # A stair of pale granite benches, freshly exposed below the weathered crest.
    for i in range(8):
        x = -4.08+1.11*i
        h = 1.51+3.63*sin(pi*i/7)**.7
        m.rock((x,3.56,h*.44),(1.09,1.16,.62*h),mountains.SLATE[i%7],i,8)
    for j,(y,h,n) in enumerate(((.08,1.21,3),(1.34,2.41,4),(2.59,3.72,4),(3.8,4.53,3))):
        for i in range(n):
            x = -4.08+.32*j+1.39*i
            level = h+.14*cos(3*i+j)-.23*(i==n-1)
            materials._block(m,(x,y,(level-.92)*.5),(1.4,1.26,level-.66),0x8b9299)
            materials._block(m,(x,y-.07,level-.424),(1.39,1.29,.864),
                             shade(0xcdd4d3,1-.06*((i+j)%3)),drilled=True)
    for x in (-.62,.05):
        m.beam((x,-.83,.02),(x,.84,2.44),.062,OAK,6)
    for i in range(7):
        y,z = -.69+.233*i,.24+.331*i
        m.beam((-.68,y,z),(.11,y,z),.055,HONEY,5)
    with _place(m,.21,0,0,1.13) as unit:
        materials._derrick(unit,animate=True)
    # Finished blocks travel south on timber rollers under the strip of ochre cloth.
    with _place(m,-3.31,-2.34,0,.91) as unit:
        _canopy(unit,3.62,3.15,3.43,0xca582b)
        for i in range(6):
            y = .86-i*.489
            unit.beam((-1.22,y,.173),(1.22,y,.173),.18,OAK,8)
        for i in range(2):
            materials._block(unit,(0,-.29,.708+i*.721),(2.12-i*.1,1.84,.716),
                             shade(0xeee6cb,.91+.045*i))
    _strip(m,-4.11,2.26,5.94,JADE,1.25)
    for i in range(3):
        materials._block(m,(3.22,-3.84+.264*i,.31+.65*i),(2.62-.28*i,1.47,.65),
                         0xcbd2d2,-.19+.079*i,True)
    _edge(m,[(-4.86,.56),(-4.36,3.26),(-2.82,-4.39),(2.02,-4.41),(4.7,-1.32),(4.28,2.36)])


def iron_mine(m):
    # Ore colour and the rail cart echo the game's iron deposit. The works
    # inside the walls have their own trestle, enlarged gallery and log store.
    with _place(m,0,0,0,1.19) as unit:
        for x,y,w,h in ((-3.09,.84,1.33,3.01),(-2.32,2.08,1.72,4.14),(-.58,2.15,2.05,5.22),
                        (1.21,2.34,1.61,4.11),(2.92,2.51,1.31,2.84)):
            metals._crag(unit,x,y,w,h,.17)
        metals._portal(unit)
        carriage = metals._cart(unit)
        act.rig(unit,carriage,act.CART)
        bucket = metals._hoist(unit)
        act.rig(unit,bucket,act.LIFT,lambda a,b,h:(0,.59 if h<2 else 0))
        metals._pile(unit,-3.26,-1.11,.168,1.056,metals.RUST)
        metals._pile(unit,2.96,-2.94,.176,1.09,metals.RUST)
        _strip(unit,-2.26,-.77,4.14,EMBER)
        _strip(unit,1,-.73,3.71,RED)
    for i in range(6):
        materials._log(m,-4.55+.53*(i%3),-4.71,.26+.49*(i//3),2.03,.269,.103,m.rng)
    _edge(m,[(-4.98,.46),(-4.38,3.63),(3.48,4.39),(4.85,2.73),(4.49,-.47)])


def gold_mine(m):
    # A steep cut with veins of gold. Timber headframe and a raised
    # sorting floor make the shaft read differently from the open iron adit.
    for x,y,r,h in [(-3.67,.41,1.6,3.62),(-2.65,2.36,2.14,5.29),
                    (-.63,2.47,2.07,6.23),(1.43,3.04,1.38,4.11)]:
        metals._crag(m,x,y,r,h,.19,metals.GOLD)
        for j in range(6 if m.fine else 3):
            a = j*2.4
            m.rock((x+r*(.17+.29*cos(a)),y+.18*r+.23*r*sin(a),h*.982),
                   (.29,.28,.21),metals.GOLD[j%5],a,5)
    with _place(m,-1.42,-.23,0,.91,-.36) as unit:
        _canopy(unit,3.82,2.71,3.174,JADE)
        unit.box((0,-1.05,.457),(3.45,.69,.907),BARK)
        unit.box((0,-1.05,.94),(3.61,.79,.112),HONEY)
        for i in range(3):
            metals._pile(unit,(i-1)*1.063,-1.053,1.023,.422,metals.GOLD,14)
    with _place(m,2.79,.78,0,1,-.08) as unit:
        for s in (-1,1):
            for j in (-1,1):
                unit.beam((1.61*s,1.47*j,-.11),(.91*s,.76*j,5.79),.18,OAK,7)
            unit.beam((1.55*s,-1.36,.44),(-1.18*s,-1.04,3.34),.109,HONEY,6)
            unit.beam((1.49*s,-1.33,.44),(1.21*s,1.05,3.34),.113,HONEY,6)
            for z in (3.23,5.59):
                unit.box((0,s, z),(3.163,.23,.27),BARK)
        for z in (.25,3.35):
            for i in range(8):
                unit.box((0,(i-3.5)*.327,z),(3.56,.314,.19),shade(HONEY,.91+.11*sin(i*3)))
        start = len(unit.triangles)
        unit.beam((-1.27,0,4.65),(1.27,0,4.65),.433,OAK,14)
        for x in (-.91,.91):
            unit.beam((x,0,4.65),(x+.147,0,4.65),.673,BARK,13)
        unit.beam((-.74,0,4.65),(.76,0,4.65),.479,ROPE,15)
        for k in range(7):
            a = k*tau/7
            unit.beam((-.74,.46*cos(a),4.65+.46*sin(a)),(.74,.46*cos(a),4.65+.46*sin(a)),.049,BARK,5)
        act.rig(unit,start,act.ORE_DRUM,lambda a,b,h:(b,h-4.65))
        for s in (-1,1):
            unit.beam((s*1.23,0,5.82),(s*1.23,-2.38,4.86),.144,BARK,6)
        unit.beam((-1.29,-2.38,4.86),(1.29,-2.38,4.86),.165,OAK,8)
        start = len(unit.triangles)
        unit.rope([(0,-.23,5.15),(0,-2.46,4.98),(0,-2.47,2.59)],.057,ROPE)
        for s in (-1,1):
            unit.beam((0,-2.47,2.59),(.57*s,-2.47,1.96),.039,BARK,4)
        unit.lathe((0,-2.47,1.06),[(.45,0),(.61,.89),(.56,.95),(.49,.84)],HONEY,12)
        for z,r in ((1.17,.5),(1.79,.614)):
            unit.lathe((0,-2.47,z),[(r,0),(r,.085)],INK,13)
        metals._pile(unit,0,-2.47,1.89,.54,metals.GOLD,17)
        act.rig(unit,start,act.LIFT,lambda a,b,h:(0,.88 if h<3 else 0))
        _strip(unit,-.89,.72,6.41,LAKE)
    for x,y,r in [(-3.26,-2.14,1.34),(-1.33,-3.1,1.44),(3.9,-3.43,1.07)]:
        metals._pile(m,x,y,.22,r,metals.GOLD)
    for j in range(3):
        m.box((.61+j*.41,-3.75,.239),(.36,.99,.352),metals.GOLD[j])
    _edge(m,[(-4.32,2.7),(-4.55,-2.24),(-3.47,-3.93),(-.29,-4.63),(4.7,-1.12)])


def production(m):
    with _place(m,-.03,-.03,-.083,1.229,.035) as unit:
        harvest.wheat(unit)
        harvest.fence(unit)
    with _place(m,-.95,.139,-.11,1.59) as unit:
        harvest.granary(unit)
    act.windmill(m,2.45,-.73,4.29)
    with _place(m,2.41,-2.87,0,.903,-.37) as unit:
        _cart(unit,'grain')
    for x,y in ((3.45,-.92),(4.37,-.726)):
        harvest.sheaf(m,x,y,1.82)
    _edge(m,[(-4.75,-2.22),(-4.83,.97),(-4.23,3.14),(1.04,-4.35),(4.53,-3.44)])



def mountain_pass(m):
    # An open saddle. Upright timber posts and draped sky-coloured khadags
    # mark the turn into the mountain road while the horizon stays open.
    act.villager(m,0,-2.43,.16,RED,load=True)
    for side in (-1,1):
        for i,(x,y,w,h) in enumerate(((3.13,2.23,1.89,6.47),(4.19,.48,1.18,4.67),
                                       (3.82,-1.72,1.46,2.78))):
            mountains.ridge(m,x*side,y,w,h*(1+side*.066),[0x746c6a,0x777879,0x958673][i])
        x,y = 1.969*side,-1.33
        mountains.cairn(m,(x,y,.02),1.119,1.24,3)
        m.beam((x,y,.06),(x+side*.226,y,5.62),.171,BARK,6,.124)
        for z,c in ((1.32,LAKE),(1.57,GOLD),(3.94,JADE),(4.78,RED)):
            m.beam((x+.042*z*side,y,z),(x+.042*z*side,y,z+.19),.218,c,8)
        for k in range(3):
            mountains.silk(m,(x+side*.211,y,5.55-.25*k),1.89-k*.28,.32,
                           (LAKE,FELT,JADE)[k],-.33+.31*k)
        m.beam((x,y,2.48),(side*1.033,y,4.14),.126,OAK,6)
        for j in range(3):
            x = side*(1.42+j*.303)
            y = -2.527-j*.926
            m.rock((x,y,.27),(.39,.44,.629),mountains.SLATE[j],j)
            waters._scarves(m,(x,y-.29,.722),.261)
        _edge(m,[(side*4.38,-2.77),(side*3.72,-3.42),(side*2.82,-4.34)])
    for z,r,c in ((4.11,.241,OAK),(4.48,.225,LAKE),(4.71,.074,GOLD)):
        m.beam((-2.83,-1.33,z),(2.83,-1.33,z),r,c,8)
    for i in range(11):
        x = (i-5)*.351
        m.quad((x-.14,-1.56,4.476),(x,-1.56,4.312),(x+.14,-1.56,4.476),
               (x,-1.56,4.639),GOLD)
    mountains.line(m,(-2.09,-1.51,4.14),(2.09,-1.51,4.14),.58,13,.76)
    for j in range(15):
        y = -4.94+.714*j
        x = .26*sin(.85*y)
        materials._block(m,(x,y,.061),(2.27+.23*cos(j),.731,.173),
                         shade(0xb69d74,.91+.12*sin(j*2.71)),.08*cos(y))


def _bridge(m):
    # The deck boards, longitudinal beams, braces and rails all follow the
    # same curved path, with the ends tapering into worn stone ramps.
    def h(t):
        return .185+1.249*(1-t*t)
    n = 24 if m.fine else 12
    for j in range(n):
        a,b = 2*j/n-1,2*(j+1)/n-1
        w = 1.407+.061*sin(j*2.41)
        top = [(-w,4.36*a,h(a)),(w,4.36*a,h(a)),(w,4.36*b,h(b)),(-w,4.36*b,h(b))]
        bottom = [add(p,(0,0,-.17)) for p in top]
        m.quad(*top,shade(HONEY,.87+.146*sin(j*2.3)))
        m.connect(bottom,top,BARK if j%3 else OAK)
        if m.fine:
            for s in (-1,1):
                x,y = s*1.031,2.18*(a+b)
                m.beam((x,y,h(y/4.36)),(x,y,h(y/4.36)+.039),.043,INK,5)
    for side in (-1,1):
        x = side*1.278
        for i in range(7):
            t = (i-3)/3
            y,z = 4.36*t,h(t)
            m.beam((x,y,-.09),(x,y,z+1.11),.14,BARK,7)
            for u,c in ((.13,LAKE),(.74,ROPE),(.98,RED)):
                m.beam((x,y,z+u),(x,y,z+u+.143),.161,c,8)
            m.beam((x,y,z+1.11),(x,y,z+1.399),.154,GOLD,7,.032)
            if i:
                for height,r,c in ((-.26,.196,BARK),(.84,.091,RED)):
                    m.beam((x,y,z+height),(x,old_y,old_z+height),r,c,6)
                if m.fine:
                    m.beam((x,old_y,old_z+.24),(x,y,z+.704),.044,HONEY,4)
                    m.beam((x,old_y,old_z+.704),(x,y,z+.24),.044,HONEY,4)
            old_y,old_z = y,z
        _strip(m,1.93*side,3.5,3.86,LAKE)
        materials._block(m,(0,4.72*side,.058),(3,.76,.222),IVORY)
        materials._block(m,(0,5.321*side,.034),(2.72,.58,.129),STONE)


def river_crossing(m):
    n = 32 if m.fine else 15
    u = m.rng.uniform
    for i in range(n+1):
        t = 2*i/n-1
        x,y = 5.4*t,.44*sin(t*5)
        w = (2.06+.241*sin(7.7*t))*(1-.91*abs(t)**5)
        row = [(x,y+k*w,.148+.019*sin(t*2)) for k in (-1,-.871,-.62,-.11,.51,.83,1)]
        if i:
            for j,c in enumerate((0x9fddcf,0x4cb8bd,0x1987a4,0x217da4,0x41a8bc,0x9dded5)):
                m.quad(last[j],row[j],row[j+1],last[j+1],c,[(50,.124)]*4)
        last = row
        for side in (-1,1):
            r = u(.194,.391) if m.fine else .484
            m.rock((x,y+side*w,.12),(r,r*.947,r*1.076),m.rng.choice(mountains.SLATE),i,6)
            if 2.6<abs(x)<5.16:
                waters._sedge(m,x,y+side*(w+.176),.11,.869,i%4==0)
            if m.fine and 2.66<abs(x)<4.48 and i%2:
                for k in range(3):
                    m.rock((x+.134*k,y+side*.66*w,.149),(.263,.07,.042),0xd1ebdf,.031,4)
    with _place(m,0,0,0,1,-.259) as unit:
        _bridge(unit)
    act.villager(m,0,0,1.437,RED,bridge=True)
    with _place(m,-3.11,3.26,0,.461) as unit:
        waters._birch(unit,0,0,8.98,-.15)
    _edge(m,[(-4.13,-1.78),(-2.97,-3.37),(3.21,3.36),(3.81,2.74),(3.53,-2.76)])


def ruins(m):
    act.swifts(m,6.79)
    # A broken courtyard in two ages of stone, the older deer stelae joined
    # by a newer line of weathered ashlar on a shallow, stepped terrace.
    for i in range(-3,4):
        for j in range(-3,4):
            if abs(i)+abs(j)>4 and (i-j)%3:
                continue
            materials._block(m,(1.338*i,1.26*j,.059),(1.297,1.212,.178),
                             shade(0xa89c87,.91+.11*sin(i*3+j*7)),.041*sin(i+j))
    for i,(x,y,n) in enumerate(((-3.37,2.75,6),(-1.18,2.75,6),(1.18,2.75,5),
                                 (3.37,2.75,4),(3.37,.58,2),(-3.37,.58,3),
                                 (-3.37,-1.68,1),(3.37,-1.68,1))):
        materials._block(m,(x,y,.304),(1.87,1.75,.51),0x66655f)
        for j in range(n):
            c = shade(0xb1a58f,.92+.112*sin(i+j*5))
            materials._block(m,(x+.049*j*sin(i),y,.903+j*.787),(1.214,1.269,.799),c,
                             .033*sin(i+j))
            if j==n-1 and n<6:
                m.rock((x,y,.952+j*.787+.417),(.743,.612,.466),STONE,i)
        if n==6:
            materials._block(m,(x,y,5.426),(1.53,1.71,.371),0x66655f)
    materials._block(m,(-2.18,2.75,5.93),(4.42,1.55,.738),IVORY)
    m.box((-2.18,1.997,5.96),(3.95,.06,.39),0x6f5641)
    for j in range(8):
        x = -3.891+j*.49
        m.quad((x-.19,1.956,5.96),(x,1.956,5.803),(x+.19,1.956,5.96),
               (x,1.956,6.12),0xd2a356)
    for x,y,h,a in ((-.14,.13,4.82,-.331),(2.19,-1.03,2.82,-.67),(-2.18,-2.34,2.46,.14)):
        waters._stele(m,x,y,h,a)
    materials._block(m,(.96,-3.48,.42),(3.22,1.015,.793),STONE,-.481)
    for i in range(7):
        a = i*2.4
        x,y = 4.36*cos(a),4.22*sin(a)
        for j in range(6 if m.fine else 2):
            r = m.rng.uniform(.184,.594)
            m.rock((x+.58*cos(j*2),y+.54*sin(j*2),.201),(r,r*.94,r*.831),
                   mountains.SLATE[(i+j)%7],i+j,6)
        waters._sedge(m,x,y,.117,1.51,True)
    _edge(m,[(-3.91,-2.88),(-1.24,-3.17),(3.81,-2.38),(2.94,3.89),(-.2,.041),(-.8,2.3)])


def sacred_mountain(m):
    act.swifts(m,8.13)
    # A summit cairn, snow-edged crags and a winding pilgrim path. Keep the
    # skyline asymmetric so that the tallest streamers read against the snow.
    for i,(x,y,r,h) in enumerate(((0,1.51,3.49,6.72),(-2.77,1.41,2.27,5.417),
                 (2.81,1.51,1.93,4.44),(-3.11,-1.36,1.631,3.37),(3.26,-1.414,1.53,2.68))):
        mountains.ridge(m,x,y,r,h,0x6a737d if i%2==0 else 0x696968,i<3)
    for j in range(21):
        t = j/20
        x,y,z = (1.38-.77*t)*sin(8*t),-4.94+t*5.913,4.409*t**2.43
        m.rock((x,y,z*.46-.01),(.931,.65,z*.635+.183),0x69615d,tau*t,6)
        m.rock((x,y,z+.118),(.83,.432,.223),mountains.SLATE[4+j%3],-.47*cos(8*t),7)
    mountains.cairn(m,(.01,1.47,6.05),.993,.909,4)
    m.beam((0,1.47,5.81),(0,1.47,8.13),.127,BARK,7,.076)
    for i,c in enumerate((LAKE,SKY,FELT,LAKE)):
        mountains.silk(m,(0,1.47,8.088-.22*i),2.27-.23*i,.389,c,-.38+.16*i)
    for s in (-1,1):
        x,y = 2.327*s,-2.58
        mountains.cairn(m,(x,y,0),.966,.942,3)
        m.beam((x,y,.38),(x,y,2.59),.086,BARK,6)
        mountains.line(m,(0,1.47,7.59),(x,y,2.53),.398,11,.843)
        _edge(m,[(s*3.67,-3.56),(s*3,-4.12),(s*4.59,-1.644)])


BUILDINGS = {
    'LivestockPasture':livestock_pasture,
    'LumberCamp':lumber_camp,
    'StoneQuarry':stone_quarry,
    'IronMine':iron_mine,
    'GoldMine':gold_mine,
    'HorseRanch':horse_ranch,
    'Marketplace':marketplace,
    'CaravanStation':caravan_station,
    'Workshop':workshop,
    'RelayStation':relay_station,
    'MigrationCamp':migration_camp,
    'MountainPass':mountain_pass,
    'RiverCrossing':river_crossing,
    'TradingSettlement':trading_settlement,
    'ResourceProductionSite':production,
    'NomadicVillage':village,
    'AncientRuins':ruins,
    'SacredMountain':sacred_mountain,
}

