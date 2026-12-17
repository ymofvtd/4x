"""Steppe camps, riding yards and walled compounds. ENU metres, entrances south.

The ger, horsehair standard, drums and saddled horses share the landmarks' forms.
Green glaze, polychrome timber and tiled hips draw on Karakorum's Great Hall.
The silhouettes, sun and split-wing devices are inventions for the game.
"""
from math import atan2, cos, hypot, pi, sin, tau

import activity as act
import court
import horses
import mountains
from mesh import Mesh, add, mul, shade


OAK, DARK, HONEY, CORD = 0x95512d, 0x522e26, 0xd38540, 0xe5b877
RED, RUST, INK, GOLD = 0xbf4025, 0x862b21, 0x252430, 0xffc75b
BLUE, SKY, JADE, IVORY = 0x216295, 0x62c6cf, 0x237178, 0xffefc9
SLATE, LIMESTONE, BRICK = 0x67616a, 0xc4ac8e, 0x9a7460
PAIR = (-1, 1)


def miniature(m, model, x, y, z, scale, *args):
    """Preserve the proportions of small details (bridle, rings, etc.) at city scale."""
    part = Mesh(m.fine)
    model(part, *args)
    for tri in part.triangles:
        m.triangles.append(tuple(add((x,y,z),mul(p,scale)) for p in tri))
    m.colors.extend(part.colors)
    m.uvs.extend(part.uvs)


def horse(m, x, y, a, coat=0xbe6439, blanket=BLUE, s=.62):
    start = len(m.triangles)
    miniature(m,horses._horse,x,y,0,s,0,0,a,coat,0x312327,blanket,1)
    act.graze(m,start,x,y,a,s)


def pennant(m, x, y, z, h, length, color):
    """Tied swallowtail with a bright field, contrasting lining and free tails."""
    m.beam((x,y,z),(x,y,z+h),.09,DARK,7,.067)
    m.lathe((x,y,z+h),[(.11,-.24),(.16,-.08),(.14,.02),(.03,.26)],GOLD,8)
    def p(t,u):
        return (x+length*(t-.38*max(t*2-1,0)*(1-abs(u))),
                y+length*.1*sin(t*6),
                z+h-.22+length*(.22*(u-1)-.23*t+.08*sin(7*t))), (40,t*.78)
    n = 12 if m.fine else 5
    for i in range(n):
        for a,b,c in ((-1,-.78,GOLD),(-.78,0,color),(0,.78,color),(.78,1,GOLD)):
            pts,uv = zip(p(i/n,a),p((i+1)/n,a),p((i+1)/n,b),p(i/n,b))
            m.quad(*pts,c,uv)


def silk(m, x, y, top, w, h, color, trim=GOLD):
    """A stylised gold sun and a pair of outstretched wings on a hanging banner."""
    m.beam((x-w*.67,y,top),(x+w*.67,y,top),.058,trim,6)
    n = 12 if m.fine else 6
    def p(u,t,d=0):
        return ((x+w*(u*.5+.13*t*t),y-w*(.036*sin(5*u+4*t)+.17*t+d),
                 top-h*t*(1-.18*abs(u))), (40,t*t*.85))
    for i in range(n):
        for j in range(n):
            a,b = 2*i/n-1,2*(i+1)/n-1
            pts,uv = zip(p(a,(j+1)/n),p(b,(j+1)/n),p(b,j/n),p(a,j/n))
            m.quad(*pts,trim if j==n-1 or i in (0,n-1) else color,uv)
    def sun(t):
        return p(.32*cos(t),.33-.094*sin(t),.024)
    rays = 16 if m.fine else 7
    for i in range(rays):
        pts,uv = zip(p(0,.33,.045),sun(i*tau/rays),sun((i+1)*tau/rays))
        m.tri(*pts,trim,uv)
    for side in PAIR:
        for i in range(2):
            t = .57+.12*i
            u = side*(.69-.14*i)
            pts,uv = zip(p(0,t,.047),p(u,t-.2,.06),p(u*.91,t-.09,.065),p(0,t+.078,.047))
            if side>0:
                pts,uv = pts[::-1],uv[::-1]
            m.quad(*pts,trim,uv)


def rail(m, points, h=1.23, palisade=False):
    """Split rails or a screen of uneven timber planks lashed to the same posts."""
    for x,y in points:
        m.beam((x,y,-.08),(x,y,h+.2),.14,DARK,6,.12)
        if m.fine:
            for z in (.53*h,h):
                m.beam((x,y,z-.09),(x,y,z+.09),.154,CORD,7)
    for (x,y),(u,v) in zip(points,points[1:]):
        for z in (.53*h,h):
            m.beam((x,y,z),(u,v,z),.095,OAK,6)
        if palisade:
            a = atan2(v-y,u-x)
            d = hypot(u-x,v-y)
            n = round(d/.34) if m.fine else 3
            for i in range(n):
                k = (i+.5)/n
                z = h*m.rng.uniform(1.05,1.28)
                col = shade(OAK,m.rng.uniform(.68,1.28))
                m.box((x+(u-x)*k,y+(v-y)*k,z*.5),(d/n-.026,.14,z),col,a)


def chest(m, x, y, z, w=1.28, col=OAK):
    m.box((x,y,z+w*.28),(w,.62*w,.56*w),col)
    m.box((x,y,z+w*.58),(w*1.05,.66*w,.14*w),shade(col,1.3))
    for s in PAIR:
        m.box((x+s*w*.35,y,z+w*.33),(.09*w,.69*w,.67*w),INK)
        if m.fine:
            m.box((x+s*w*.35,y-w*.36,z+w*.45),(.09,.05,.09),GOLD)
    m.box((x,y-w*.348,z+w*.42),(.2*w,.064,.21*w),GOLD)


def barracks(m):
    rail(m,[(-5.34,-1),(-5.34,3),(-3.8,5),(0,5.26),(3.8,5),(5.34,3),(5.34,-1)],1.77,True)
    for side in PAIR:
        x = side*2.55
        court.ger(m,x,1.88,0,2.26)
        m.box((x,-1.67,.034),(1.45,2.38,.094),RUST)
        for i in PAIR:
            m.box((x+.58*i,-1.67,.093),(.07,2.38,.021),GOLD)
        chest(m,side*4.31,-1.63,0,1.33)
        chest(m,side*4.31,-2.59,0,1.33,RUST)
        chest(m,side*4.31,-2.08,.89,.98)
        rail(m,[(side*5.25,-2.3),(side*5.25,-4.25),(side*2.31,-4.25)],.88)
        pennant(m,side*2.31,-4.25,.65,2.86,1.87,RED)
    court.standard(m,0,-.86,0,6.62,court.COAL,RED)
    miniature(m,court.drum,0,-3.23,0,.56,0,0)
    act.villager(m,-2.18,-2.26,.095,RUST)


def hip(m, x, y, z, w, d, h, tile, edging=GOLD):
    """Curved eaves with flared tips, raised ceramic ribs and a short ridge."""
    def p(face,u,t):
        a = (w-(d-.22)*t)*.5
        b = (d-(d-.22)*t)*.5
        dx,dy = ((a*u,-b),(a,b*u),(-a*u,b),(-a,-b*u))[face]
        return (x+dx,y+dy,z+h*(t**1.68+.26*u**4*(1-t)**2))
    levels = (0,.1,.36,.69,1) if m.fine else (0,.5,1)
    for face in range(4):
        n = max(6,round((w if face%2==0 else d)/.36)) if m.fine else 4
        for i in range(n):
            a,b = 2*i/n-1,2*(i+1)/n-1
            q,r = p(face,a,0),p(face,b,0)
            m.quad(add(q,(0,0,-.2)),add(r,(0,0,-.2)),r,q,DARK)
            for j,(lo,hi) in enumerate(zip(levels,levels[1:])):
                col = edging if j==0 and m.fine else shade(tile,1+.105*sin(i*4+face))
                m.quad(p(face,a,lo),p(face,b,lo),p(face,b,hi),p(face,a,hi),col)
            if i==0 or (m.fine and i%2==0):
                pts = [p(face,a,t) for t in levels]
                m.rope(pts,.071 if i==0 else .031,edging if i==0 else shade(tile,1.51),4)
    m.box((x,y,z+h),(w-d+.48,.31,.21),edging)
    for side in PAIR:
        xx = x+side*((w-d)*.5+.16)
        m.beam((xx,y,z+h),(xx+side*.21,y,z+h+.29),.13,edging,6,.056)


def horse_seal(m):
    """Inlaid horse profile, attached to the central binder on the south roof."""
    def p(u,v,t):
        return (u,1.05+v*.8-t*.6,4.11+v*.6+t*.8)
    for i,(r,c) in enumerate(((1.17,DARK),(1.07,GOLD),(.94,JADE))):
        m.beam(p(0,0,i*.088),p(0,0,(i+1)*.088),r,c,24 if m.fine else 12)
    silhouette = [(-.57,-.58),(-.18,.19),(-.23,.54),(-.028,.4),(.056,.68),
                  (.18,.43),(.38,.29),(.67,-.056),(.49,-.27),(.08,-.11),(.29,-.59)]
    for a,b in zip(silhouette,silhouette[1:]):
        m.tri(p(0,.069,.302),p(*b,.302),p(*a,.302),IVORY)
    for i in range(4):
        m.tri(p(-.12-.061*i,.39-.18*i,.334),p(-.24-.068*i,.11-.18*i,.334),
              p(-.55-.07*i,.21-.18*i,.334),GOLD)
    if m.fine:
        m.beam(p(.168,.17,.29),p(.168,.17,.33),.061,INK,7)


def stable(m):
    # A long open hay barn with a layered straw roof and blue-painted stall dividers.
    for y in (.82,4.72):
        for x in (-4.68,-1.56,1.56,4.68):
            m.box((x,y,1.53),(.27,.27,3.16),DARK)
            m.box((x,y,2.86),(.46,.46,.24),GOLD)
        m.box((0,y,3.05),(9.76,.31,.33),JADE)
    m.box((0,4.77,1.32),(9.32,.16,2.64),OAK)
    for x in (-4.68,-1.56,1.56,4.68):
        rail(m,[(x,.93),(x,4.69)],1.25,True)
        m.tri((x,.82,3.1),(x,4.72,3.1),(x,2.77,4.77),DARK)
    for side in PAIR:
        for i in range(3):
            def straw(x,t):
                return (x,2.77+side*(t*2.64+.13),5.03-1.95*t+.057*i+.046*cos(10*x))
            n = 47 if m.fine else 8
            for j in range(n):
                l,r = (j/n-.5)*10.86,((j+1)/n-.5)*10.86
                a,b = i/3-.06,(i+1)/3+.047*sin(4*j)*m.fine
                pts = [straw(l,a),straw(l,b),straw(r,b),straw(r,a)]
                if side>0:
                    pts.reverse()
                m.quad(*pts,shade(0xe0a74f,.92+.124*cos(j*7.64+i)))
                q,v = straw(l,b),straw(r,b)
                m.quad(add(q,(0,0,-.24)),add(v,(0,0,-.24)),v,q,0xb87532)
        for x in (-5.26,-3.18,0,3.18,5.26):
            m.beam((x,2.77,5.18),(x,2.77+side*2.97,3.18),.103,DARK,6)
    m.beam((-5.51,2.77,5.14),(5.51,2.77,5.14),.22,JADE,8)
    horse_seal(m)
    for side in PAIR:
        rail(m,[(side*5.11,.9),(side*5.11,-1.9),(side*5.11,-4.62),(side*2.17,-4.62)])
        mountains.silk(m,(side*5.11,-4.62,1.38),.78,.21,BLUE)
    horse(m,-2.52,-1.54,-.56)
    horse(m,2.27,-2.41,pi+.22,0xf0d5a3,RUST,.68)
    for i in range(3):
        x,z = 2.62+i%2*1.38,.74+(i//2)*1.27
        m.beam((x,1.44,z),(x,3.43,z),.71,0xe6a839,10)
        for y in (1.84,3):
            m.beam((x,y,z),(x,y+.105,z),.73,DARK,10)
    m.box((0,-4.46,.44),(2.67,.82,.93),OAK)
    m.box((0,-4.46,.918),(2.42,.62,.06),SKY)
    for x in (-1.19,1.19):
        m.box((x,-4.46,.48),(.14,.91,.96),DARK)
    for i in range(2):
        y = -1.31-i*1.31
        m.beam((-4.29,y,0),(-4.29,y,.94),.54,0xe7ad48,11,.62)
        m.beam((-4.29,y,.42),(-4.29,y,.56),.61,OAK,11)
        if m.fine:
            for j in range(31):
                r = .54*m.rng.random()
                a = j*2.4
                m.beam((-4.29+r*cos(a),y+r*sin(a),.92),
                       (-4.29+r*cos(a)*1.2,y+r*sin(a)*1.2,m.rng.uniform(1.04,1.34)),
                       .061,m.rng.choice((CORD,GOLD,0xd48e31)),4,.017)


def target(m, x, y, z, r, yaw=0):
    def p(dx,dy,dz):
        return x+cos(yaw)*dx-sin(yaw)*dy,y+sin(yaw)*dx+cos(yaw)*dy,z+dz
    for side in PAIR:
        m.beam(p(.71*side,.6,-z),p(.22*side,.16,.18),.12,DARK,6)
        m.beam(p(.74*side,-.23,-z),p(.31*side,.12,.18),.105,OAK,6)
    start = len(m.triangles)
    for i,(k,c) in enumerate(((1.08,DARK),(1,CORD),(.89,RED),(.66,IVORY),(.48,BLUE),(.27,GOLD),(.16,RED))):
        m.beam(p(0,.18 if i==0 else -.04*i,0),p(0,-.04*(i+1),0),r*k,c,24 if m.fine else 10)
    if m.fine:
        for j in range(20):
            a = tau*j/20
            m.beam(p(.962*r*cos(a),-.095,.962*r*sin(a)),p(.97*r*cos(a),-.108,.97*r*sin(a)),
                   .046,IVORY,4)
    act.rig(m,start,act.TARGET,lambda a,b,h:(.102*x,(h-z)/r))


def awning(m, x, y, z, width, depth, h, color, stripe, bays):
    """Striped festival canvas, scalloped fringe and dark timber supports."""
    n = 4 if m.fine else 2
    for i in range(bays):
        def p(u,t):
            return (x+width*((i+u)/bays-.5),y+depth*t*.5,
                    z+h*(1-abs(t)**.65)-.12*sin(u*pi))
        c = color if i%2==0 else stripe
        for j in range(n):
            a,b = j/n,(j+1)/n
            for k in range(-n,n):
                m.quad(p(a,k/n),p(b,k/n),p(b,(k+1)/n),p(a,(k+1)/n),c)
            for v in PAIR:
                q,r = p(a,v),p(b,v)
                l = add(q,(0,0,-.22-.18*sin(a*pi)))
                t = add(r,(0,0,-.22-.18*sin(b*pi)))
                m.quad(l,t,r,q,shade(c,.88))
                if m.fine:
                    m.beam(l,t,.046,GOLD,4)
    for side in PAIR:
        xx = x+side*(width*.5-.21)
        for k in (-1,0,1):
            m.beam((xx,y+depth*.48*k,0),(xx,y+depth*.48*k,z+(k==0)*h),.12,DARK,6)
    m.beam((x-width*.5,y,z+h),(x+width*.5,y,z+h),.14,OAK,6)


def archery(m):
    awning(m,0,3.56,3.66,10.53,3.37,1.38,RED,IVORY,9)
    m.box((0,4.98,1.59),(10.2,.23,3.18),DARK)
    for i in (-1,0,1):
        x = i*3.27
        target(m,x,1.72,1.69,1.18,-.12*i)
        # Small stacked leather cylinders echo the low targets of a Naadam field.
        for row in range(2):
            for j in range(6-row):
                dx = x+(.39*j-(5-row)*.195)
                m.beam((dx,.51,.35*row),(dx,.51,.35*(row+1)),.19,
                       RED if j in (2,3) else 0xad7048,9 if m.fine else 5)
        m.box((x,-3.99,.052),(1.98,1.48,.104),RUST)
        for sign in PAIR:
            m.box((x+.82*sign,-3.99,.116),(.08,1.48,.033),GOLD)
            m.box((x+1.18*sign,-1.69,.019),(.09,3.14,.051),CORD)
    for sign in PAIR:
        pennant(m,sign*4.61,3.56,4.72,1.64,1.34,BLUE)
        rail(m,[(sign*5.01,.84),(sign*5.01,-1.94),(sign*5.01,-4.68)],.76)
    # Contrasting lozenges break up the striped awning.
    for i in range(-4,5):
        x = i*1.17
        def motif(u,v):
            return (x+u,3.56-1.685*v,3.81+1.38*(1-v**.65)-.12*cos(pi*u/1.17))
        m.quad(motif(.36,.49),motif(0,.16),motif(-.36,.49),motif(0,.82),GOLD if i%2==0 else BLUE)


def mounted(m):
    # A compressed oval sand lane.
    def p(t,r,h):
        return (5.04*r*cos(t),4.59*r*sin(t),h)
    n = 56 if m.fine else 24
    for i in range(n):
        a,b = i*tau/n,(i+1)*tau/n
        for u,v,c in ((.57,.63,0x9b6039),(.63,1.03,0xd99e5b),(1.03,1.09,0xad7039)):
            m.quad(p(a,u,.045),p(a,v,.045),p(b,v,.045),p(b,u,.045),shade(c,1+.05*sin(7*a)))
        if m.fine and sin(a)<.3:
            for r in (.74,.86):
                m.box(p(a+.04*(r>.8),r,.065),(.13,.21,.039),0x966038,a)
    rail(m,[p((i-1.5)*pi/10,1.09,0)[:2] for i in range(14)],1.14)
    for side in PAIR:
        target(m,1.29*side,.27,1.53,.99,.35*side)
        pennant(m,3.47*side,3.51,0,4.81,2.39,RED)
    start = len(m.triangles)
    miniature(m,horses._horse,0,-3.62,.056,.68,0,0,0,0xf1d19f,INK,RED,1)
    miniature(m,horses._horse,0,3.62,.056,.61,0,0,pi,0x993f21,INK,BLUE,1)
    act.rig(m,start,act.LAP,lambda x,y,z:(x,y))
    silk(m,0,4.94,3.93,1.96,2.96,JADE)
    for sign in PAIR:
        m.beam((sign*1.11,4.94,-.04),(sign*1.11,4.94,4.13),.11,DARK,6)


def wheel(m, x, y, r):
    """Spokes, an iron tyre and a turned wooden hub on the cartwright's floor."""
    def p(t,rad,v):
        return x+rad*r*cos(t),y+r*v,r*(1+rad*sin(t))
    n = 20 if m.fine else 10
    for i in range(n):
        a,b = i*tau/n,(i+1)*tau/n
        rings = [[p(t,u,v) for u,v in ((1,-.13),(1,.13),(.81,.13),(.81,-.13))]
                 for t in (a,b)]
        for j in range(4):
            m.quad(rings[0][j-1],rings[0][j],rings[1][j],rings[1][j-1],INK if j==1 else HONEY)
        if i%2==0 or not m.fine:
            m.beam(p(a,.14,0),p(a,.86,0),.065*r,OAK,5)
            if m.fine:
                m.beam(p(a,.903,-.12),p(a,.903,-.16),.046*r,GOLD,5)
    m.beam(p(0,0,-.31),p(0,0,.29),.22*r,DARK,9)
    m.beam(p(0,0,-.36),p(0,0,-.3),.158*r,GOLD,9)


def workshop(m):
    # Split shop: ochre timber stacks and large freight wheels opposite the
    # covered joinery floor. The crown of the unfinished gable is visible.
    x1,x2 = -4.93,.94
    for y in (.2,2.66,5.12):
        for x in (x1,x2):
            m.box((x,y,2.02),(.33,.34,4.27),OAK)
            m.box((x,y,.34),(.48,.52,.75),SLATE)
            m.box((x,y,3.53),(.54,.48,.28),DARK)
            m.beam((x,y,2.16),(x+(1 if x==x1 else -1)*1.5,y,3.92),.13,HONEY,5)
            m.beam((x,y,3.92),(-2,y,6.12),.158,OAK,6)
        m.box((-2,y,3.96),(6.39,.27,.25),HONEY)
        m.box((-2,y,5),(.19,.19,2.1),OAK)
    for x in (x1,x2):
        m.box((x,2.66,3.79),(.28,5.66,.28),DARK)
        # An indigo rain cloth, pinned to the ridge and the side rafters.
        n = 10 if m.fine else 3
        for i in range(n):
            def cloth(t,u):
                return (-2+(x+2)*t*1.14,1.28+u*4.17-.88*t,
                        6.34-t*2.44-.063*sin(t*pi)+.024*sin(u*8))
            for j in range(n):
                pts = [cloth(i/n,j/n),cloth((i+1)/n,j/n),
                       cloth((i+1)/n,(j+1)/n),cloth(i/n,(j+1)/n)]
                if x<0:
                    pts.reverse()
                edge = m.fine and (i==n-1 or j in (0,n-1))
                m.quad(*pts,GOLD if edge else BLUE)
    m.beam((-2,-.26,6.2),(-2,5.59,6.2),.149,DARK,7)
    for x in (-4.93,.94):
        for y in (.2,.52,.84):
            m.beam((x,y,3.77),(x,y+.17,3.77),.24,CORD,7)
    for i in range(9):
        a = pi*i/8
        p = (-2+1.23*cos(a),-.05,3.97+1.24*sin(a))
        m.beam((-2,-.05,3.97),p,.067,HONEY,5)
        if i:
            m.beam(last,p,.105,GOLD,6)
        last = p
    m.beam((-2,.04,3.97),(-2,-.23,3.97),.24,INK,10)
    m.box((-2,5.03,1.72),(5.65,.23,3.44),DARK)
    for i in range(5):
        m.box((-2,1.44+i*.48,1.21),(4.68,.46,.19),shade(HONEY,1+.12*sin(i*3.91)))
    for x in (-3.86,-.14):
        for y in (1.68,3.14):
            m.box((x,y,.61),(.27,.32,1.22),DARK)
        chest(m,x,2.11,1.31,1.02)
    if m.fine:
        for x in (-4.95,.95):
            mountains.silk(m,(x,.18,3.74),1.12,.26,RED,-.51)
    for j in range(3):
        for i in range(4-j):
            x,z = 2.08+.84*i+.42*j,.42+.74*j
            y = -.93+.29*m.rng.uniform(-1,1)
            m.beam((x,y,z),(x,4.71,z),.43,shade(OAK,.81+.41*m.rng.random()),9)
            m.beam((x,y-.06,z),(x,y,z),.35,CORD,9)
            if m.fine:
                m.beam((x,y-.074,z),(x,y-.06,z),.19,HONEY,7)
    for y in (.24,3.87):
        m.rope([(1.58,y,0),(2.63,y,2.34),(4.06,y,2.34),(5.09,y,0)],.064,INK,5)
    # Loaded cart with tied planks in the open forecourt.
    m.box((-1.89,-2.43,1.2),(5.24,2.12,.27),DARK)
    for j in range(4):
        m.box((-1.99,-2.51,1.47+.26*j),(4.97-.21*j,1.82,.22),shade(HONEY,.73+.11*j))
    for sign in PAIR:
        m.box((-1.88+sign*1.47,-2.51,1.87),(.139,1.93,1.21),INK)
        wheel(m,-1.89,-2.43+sign*1.39,1.29)
    # Mounted on spindle stands for truing, separate from the parked cart.
    for x,y,r in ((2.73,-2.21,1.51),(4.53,-3.18,.98)):
        m.box((x,y+.38,.5*r),(.32,.18,r+.14),DARK)
        start = len(m.triangles)
        wheel(m,x,y,r)
        act.rig(m,start,act.WHEEL,lambda a,b,h:(a-x,h-r))
    if m.fine:
        for _ in range(24):
            m.box((m.rng.uniform(.9,4),m.rng.uniform(-5.18,-3.28),.04),
                  (m.rng.uniform(.12,.57),.09,.08),m.rng.choice((OAK,HONEY,CORD)),m.rng.random()*pi)


def blacksmith(m):
    # Hammered copper hood over a round kiln set apart from the timber canopy.
    x,y = 2.73,1.41
    n = 24 if m.fine else 12
    m.lathe((x,y,0),[(2.19,-.05),(2.17,.62),(1.96,.78),(1.84,2.26)],BRICK,n)
    m.lathe((x,y,0),[(1.87,2.15),(2.05,2.48),(1.96,2.86),(.96,4.47),
                     (.91,6.14),(1.08,6.24),(1.08,6.56),(.82,6.56),(.81,6.22)],0xb95c33,n)
    court.disk(m,x,y,6.24,.87,INK,n)
    act.sparks(m,x,y,6.36)
    act.flame(m,x,-1.29,.79,.76)
    for z,r in ((.53,2.19),(1.99,1.93),(2.58,2.08),(4.48,1.06),(5.82,1.01),(6.45,1.13)):
        m.lathe((x,y,z),[(r-.16,-.14),(r,-.1),(r,.09),(r-.12,.12)],INK,n)
        if m.fine:
            for i in range(14):
                a = tau*i/14
                m.beam((x+r*cos(a),y+r*sin(a),z),(x+(r+.063)*cos(a),y+(r+.063)*sin(a),z),
                       .069,GOLD,5,.04)
    if m.fine:
        for i in range(8):
            a = i*tau/8
            m.beam((x+2*cos(a),y+2*sin(a),2.79),
                   (x+cos(a),y+sin(a),4.46),.078,0xf59042,5)
    # Stepped portal of fired brick. Orange clinker sits on a deep stone lip.
    for i,(r,c) in enumerate(((1.24,DARK),(1.05,0x451b1b),(.91,0xd03712),(.67,0xff8b12),(.41,0xffde71))):
        m.beam((x,y-1.66-i*.06,1.21),(x,y-2.13-i*.06,1.21),r,c,18)
    for i in range(11):
        a = pi*i/10
        m.beam((x+1.07*cos(a),y-1.1,1.19+1.07*sin(a)),
               (x+1.07*cos(a),y-2.18,1.19+1.07*sin(a)),.22,shade(BRICK,1+.18*cos(i)),6)
    m.box((x,-1.12,.34),(3.11,1.72,.69),SLATE)
    for i in range(26 if m.fine else 8):
        m.rock((x+m.rng.uniform(-.88,.88),m.rng.uniform(-1.61,-1.02),.72),
               (.24,.2,.16),m.rng.choice((0xef4a15,0xfe9c13,0xffcf55,INK)),i,5)
    hip(m,-2.33,2.27,3.37,5.89,5.42,1.44,0x33455a,0xd18042)
    for a in (-4.58,-.08):
        for b in (.21,4.33):
            m.box((a,b,1.61),(.32,.32,3.43),DARK)
            m.box((a,b,2.87),(.58,.51,.21),HONEY)
        m.beam((a,.21,1.94),(a,1.61,3.22),.13,OAK,5)
    m.box((-2.34,4.24,1.58),(4.32,.23,3.27),BRICK)
    m.box((-2.34,2.39,.57),(3.76,1.68,1.13),DARK)
    # The smith's hanging sign and two smaller horseshoes in unfinished steel.
    m.beam((-4.74,.11,2.91),(.05,.11,2.91),.108,HONEY,7)
    for i in (-1,0,1):
        x,r = -2.33+i*1.47,.57-.16*abs(i)
        start = len(m.triangles)
        m.beam((x,.11,2.96),(x,-.11,2.28+r),.074,INK,5)
        pts = [(x+r*cos(j*pi/8),-.13,2.28+r*sin(j*pi/8)) for j in range(-3,12)]
        m.rope(pts,.117 if not i else .094,GOLD if not i else 0xc0bcb4,5)
        act.pendulum(m,start,x,2.96)
    for i in range(3):
        for j in range(5-i):
            m.box((-3.82+.74*j+.37*i,2.39,1.29+.32*i),(.63,1.25,.29),
                  shade(0x83909b,.81+.18*sin(i*4+j*7)))
    m.beam((-2.19,-2.33,-.04),(-2.19,-2.33,.98),.91,OAK,12,.82)
    for z,w,d,h,c in ((1.12,2.06,1.21,.31,INK),(1.44,1.13,.82,.56,SLATE),
                      (1.86,2.43,1.07,.39,INK),(2.09,2.48,1.11,.14,0x97a1a5)):
        m.box((-2.22,-2.33,z),(w,d,h),c)
    m.beam((-3.34,-2.33,1.89),(-4.58,-2.33,2.15),.37,SLATE,8,.09)
    m.lathe((2.61,-3.63,0),[(.82,0),(1.12,1.12),(.97,1.15),(.89,.87)],OAK,16)
    court.disk(m,2.61,-3.63,.94,.99,SKY,16)
    for z,r in ((.32,.94),(.92,1.11)):
        m.lathe((2.61,-3.63,z),[(r,-.072),(r,.072)],INK,16)
    mountains.scree(m,4.52,-2.54,1.15,22,.54)
    mountains.scree(m,-3.04,-4.08,1.18,23,.46)


def conical(m, x, y, r, h, color, trim):
    """Stitched travelling shelter with an open southward flap."""
    def p(t,a):
        return (x+r*(1-.92*t)*sin(a),y-r*(1-.92*t)*cos(a),t*h)
    n = 24 if m.fine else 12
    m.lathe((x,y,0),[(r*.79,0),(r*.33,h*.51)],INK,n)
    for i in range(n):
        a,b = i*tau/n,(i+1)*tau/n
        for l,k in ((0,.07),(.07,.17),(.17,.76),(.76,.81),(.81,1)):
            if k<=.76 and (i<n//12 or i>=11*n//12):
                continue
            c = trim if k in (.17,1) else shade(color,1+.068*cos(i*19.4))
            m.quad(p(l,a),p(l,b),p(k,b),p(k,a),c)
        if i%(n//6)==n//12:
            m.beam(p(0,a),p(1.16,a),.087,DARK,5,.051)
            if m.fine:
                m.beam(p(.81,a),p(-.04,a),.032,CORD,4)
        if i%2==0 and m.fine and n//12<=i<11*n//12:
            m.tri(p(.17,a),p(.17,b),p(.32,(a+b)*.5),trim)
    m.tri(p(.76,pi/6),p(.76,-pi/6),p(.53,0),trim)
    for s in PAIR:
        a = pi/6*s
        m.quad(p(.76,a),p(.53,0),p(0,a*.56),p(0,a),shade(color,.84))
    mountains.silk(m,(x,y,h*.99),r*.92,.29,trim,-.04)


def eagle(m, x, y, z):
    """A golden eagle opening its wings above the scouts' ridge."""
    def p(a,b,c):
        return (x+a,y+b,z+c)
    m.beam(p(0,.38,.11),p(0,-.08,.96),.31,0x513222,8,.44)
    m.beam(p(0,-.07,.78),p(0,-.38,1.38),.46,0x784326,9,.28)
    m.rock(p(0,-.41,1.35),(.36,.38,.32),0xcb7c31,n=8)
    m.beam(p(0,-.64,1.38),p(0,-.97,1.24),.15,GOLD,6,.043)
    for side in PAIR:
        m.beam(p(side*.25,0,.38),p(side*.24,-.26,-.12),.069,GOLD,5)
        m.rock(p(side*.23,-.64,1.43),(.083,)*3,INK,n=5)
        start = len(m.triangles)
        m.beam(p(side*.26,0,.76),p(side*1.18,-.17,1.47),.36,0x684029,8,.31)
        m.beam(p(side*1.18,-.17,1.47),p(side*1.83,-.28,1.73),.31,0xa86b32,8,.12)
        for j in range(9 if m.fine else 6):
            t = j/(8 if m.fine else 5)
            root = p(side*(.42+1.31*t),-.15*t,.88+.78*t)
            tip = p(side*(.48+2.33*t),1.18-.92*t,.41+t*1.82)
            m.beam(root,tip,.193,shade(0x38282a,1+.23*sin(j*7)),5,.067)
        act.rig(m,start,act.WINGS,lambda a,b,h:(a-x,h-z-.76))
        m.beam(p(.16*side,.31,.23),p(.26*side,.91,-.28),.23,0x392520,5,.14)


def scout(m):
    conical(m,-2.47,1.39,2.61,4.24,0xebcd9b,JADE)
    for x,y,r,h in ((2.65,2.71,2.12,3.91),(4.15,1.63,1.15,1.94),(1.48,1.23,1.35,2.34)):
        m.rock((x,y,h*.28),(r,r*.96,h*.77),shade(0x878481,.89+.19*m.rng.random()),.36)
    m.beam((2.37,2.53,2.17),(2.34,2.42,5.1),.23,DARK,7,.13)
    m.beam((1.32,2.38,5.06),(3.22,2.38,5.06),.11,OAK,6)
    eagle(m,2.33,2.37,5.13)
    mountains.silk(m,(2.37,2.35,4.93),2.17,.34,BLUE)
    mountains.scree(m,3.26,.04,1.89,33,.84)
    rail(m,[(-4.57,-2.17),(-1.54,-2.17)],1.26)
    horse(m,1.81,-2.64,pi-.16,0xe5ae64,BLUE,.79)
    chest(m,-3.16,-3.46,0,1.73,JADE)
    for i in range(3):
        x = -3.49+.42*i
        m.beam((x,-4.09,1.45),(x,-2.93,1.45),.23,IVORY,7)
    mountains.scree(m,-3.71,4.28,1.24,22,.58)


def training(m):
    # Round wrestling mat with nested eight-point devices and an elevated drum dais.
    for i,(r,c) in enumerate(((4.17,INK),(4.05,RED),(3.72,GOLD),(3.62,BLUE),
                              (2.86,GOLD),(2.79,0xcd914e),(1.55,RUST),(1.38,GOLD),(1.29,JADE))):
        court.disk(m,0,-1.2,.042+i*.014,r,c,52 if m.fine else 24)
    for j in range(24):
        a = tau*j/24
        def p(r,t,z=.124):
            return court.polar(r,a+t,z,0,-1.2)
        m.quad(p(3.54,0),p(3.23,.1),p(2.94,0),p(3.23,-.1),IVORY)
        if j%3==0:
            m.tri(p(1.21,0,.17),p(.38,.46,.17),p(.38,-.46,.17),GOLD)
    court.disk(m,0,-1.2,.18,.44,IVORY,16)
    act.wrestlers(m,-1.2,.185)
    awning(m,0,4.59,3.99,7.44,2.08,1.08,BLUE,JADE,7)
    m.box((0,4.02,.29),(7.66,2.84,.58),OAK)
    m.box((0,4.02,.63),(7.74,2.92,.12),CORD)
    for x,s in ((-2.36,.56),(0,.72),(2.36,.56)):
        miniature(m,court.drum,x,3.31,.71,s,0,0)
    for side in PAIR:
        pennant(m,4.41*side,2.09,0,5.01,1.48,RED)
        for i in range(3):
            x,y = side*(4.74-.11*i),.86-1.71*i
            m.beam((x,y,0),(x,y,1.78),.24,OAK,7)
            m.beam((x,y,1.16),(x,y,2.11),.43,RUST,9)
            for z in (1.31,1.98):
                m.beam((x,y,z-.07),(x,y,z+.07),.45,GOLD,9)


def gallery(m, x, y, z, w, d, h, bays, tile, trim, rise):
    """Lacquered timber hall with a deep gallery and nested painted brackets."""
    m.box((x,y,z+h*.5),(w*.72,d*.68,h),INK)
    for off,deep,c in ((0,.24,DARK),(.19,.17,RED),(h-.35,.27,JADE),(h-.12,.19,RUST)):
        m.box((x,y,z+off),(w+.19,d+.19,deep),c)
    for sign in PAIR:
        yy = y+sign*d*.48
        for i in range(bays+1):
            xx = x+w*(i/bays-.5)*.95
            m.beam((xx,yy,z+.12),(xx,yy,z+h-.21),.13,RED,8 if m.fine else 4)
            if m.fine:
                for dz,dims,c in ((.2,.34,IVORY),(h-.57,.35,GOLD),(h-.45,.48,JADE),(h-.28,.59,CORD)):
                    m.box((xx,yy,z+dz),(dims,dims,.115),c)
        if m.fine:
            for i in range(bays):
                xx = x+w*((i+.5)/bays-.5)*.95
                for j in (-1,0,1):
                    m.box((xx+j*.17,yy-sign*.21,z+h*.59),(.053,.13,h*.53),HONEY)
    hip(m,x,y,z+h,w+1.22,d+1.22,rise,tile,trim)


def watch(m):
    # Widely splayed feet and offset diagonal braces keep the tall structure legible.
    def foot(x,y,t):
        r = 2.56-1.08*t
        return (x*r,y*r,.36+t*4.76)
    for x in PAIR:
        for y in PAIR:
            m.rock(foot(x,y,0),(.89,.91,.79),LIMESTONE,.42)
            m.beam(foot(x,y,0),foot(x,y,1),.29,DARK,7,.19)
            for t in (.14,.48,.94):
                m.beam(foot(x,y,t-.02),foot(x,y,t+.02),.31-.07*t,CORD,7)
            for lo,hi in ((.07,.48),(.48,.95)):
                a,b = (-x,y) if x==y else (x,-y)
                m.beam(foot(x,y,lo),foot(a,b,lo),.17,OAK,6)
                m.beam(foot(x,y,lo),foot(a,b,hi),.14,0xb36233,6)
                m.beam(foot(x,y,hi),foot(a,b,lo),.14,OAK,6)
            if m.fine:
                m.beam(foot(x,y,.68),(x*2.36,y*2.36,4.99),.14,RED,6)
    for z,w,c in ((4.89,4.44,OAK),(5.07,4.95,DARK),(5.27,4.87,HONEY)):
        m.box((0,0,z),(w,w,.19),c)
    gallery(m,0,0,5.37,4.28,4.28,1.98,3,JADE,GOLD,1.51)
    pennant(m,0,0,8.84,1.61,3.47,RED)
    silk(m,0,-2.53,5.45,2.05,3.43,BLUE)
    for side in PAIR:
        act.hanging_lamp(m,side*2.39,-2.33,7.42)
    # Access ladder against the west fascia.
    for x in (-2.29,-1.39):
        m.beam((x,-4.66,-.02),(x,-2.23,5.62),.094,DARK,6)
    for i in range(11):
        m.beam((-2.4,-4.52+i*.2,.27+i*.469),(-1.28,-4.52+i*.2,.27+i*.469),.088,HONEY,5)
    rail(m,[(-4.21,-1.84),(-4.21,1.51),(-2.96,3.63),(0,4.26),
            (2.96,3.63),(4.21,1.51),(4.21,-1.84)],1.09,True)
    for side in PAIR:
        mountains.scree(m,3.85*side,-2.16,1.59,21,.82)
    chest(m,2.62,-4.06,0,1.42,RED)
    chest(m,3.87,-3.94,0,1.03)


def platform(m, x, y, w, d, h, color):
    """Stone corners and staggered facing courses over a limestone or dark clay core."""
    m.box((x,y,h*.5),(w,d,h),shade(color,.94))
    m.box((x,y,h-.08),(w+.21,d+.21,.27),shade(color,1.19))
    m.box((x,y,.26),(w+.29,d+.29,.54),shade(color,.72))
    if m.fine:
        rows = max(1,round((h-.43)/.46))
        for j in range(rows):
            step = (h-.43)/rows
            z = .47+step*(j+.5)
            n = max(2,round(w/1.12)+j%2)
            for i in range(n):
                xx = x+w*((i+.5)/n-.5)
                c = shade(color,m.rng.uniform(.83,1.12))
                m.box((xx,y-d*.5,z),(w/n-.037,.114,step-.035),c)
            for side in PAIR:
                m.box((x+side*(w*.5-.18),y-d*.5+.2,z),(.59,.64,step-.043),shade(color,1.11))


def door(m, y, w, h, color, edge):
    for side in PAIR:
        start = len(m.triangles)
        n = 5 if m.fine else 1
        for i in range(n):
            m.box((w*side*(i+.5)/(2*n),y-.26,h*.5),(w/(2*n)-.024,.31,h),
                  shade(color,1+.13*sin(i*4)))
        for f in (.17,.72,.95):
            m.box((side*w*.25,y-.47,h*f),(w*.48,.12,.14),INK)
            if m.fine:
                for j in range(4):
                    xx = side*w*(j+.5)/8
                    m.beam((xx,y-.48,h*f),(xx,y-.56,h*f),.055,edge,5)
        x = side*w*.11
        m.beam((x,y-.36,h*.51),(x,y-.61,h*.51),.22,edge,11,.167)
        if m.fine:
            court.loop(m,x,y-.68,h*.43,.21,.036,edge,10)
        act.hinge(m,start,side,side*w*.5,y-.26)
        m.box((side*w*.5,y-.33,h*.49),(.22,.6,h),DARK)
    m.box((0,y-.33,h),(w+.53,.7,.24),edge)


def rampart(m, x, y, w, d, h, stone):
    m.box((x,y,h*.5),(w,d,h),stone)
    m.box((x,y,h),(w+.17,d+.17,.24),shade(stone,1.41))
    n = round(max(w,d)/1.08)
    for i in range(n):
        t = (i+.5)/n-.5
        xx,yy = (x+w*t,y) if w>d else (x,y+d*t)
        m.box((xx,yy,h+.32),(.63,.65,.5),shade(stone,1.26))
        if m.fine:
            m.box((xx,yy,h+.57),(.72,.72,.13),shade(stone,1.51))


def fortress(m):
    # The alliance keep faces the approach between two glazed blue watch pavilions.
    rampart(m,0,4.76,10.17,.84,2.29,BRICK)
    platform(m,0,2.07,5.43,3.97,3.62,LIMESTONE)
    gallery(m,0,2.07,3.7,5.21,3.58,1.71,4,BLUE,GOLD,1.42)
    pennant(m,0,2.07,6.79,1.78,2.67,JADE)
    for side in PAIR:
        x = side*3.94
        rampart(m,4.68*side,.91,.81,7.24,2.46,BRICK)
        platform(m,x,-2.82,2.92,2.89,3.88,LIMESTONE)
        gallery(m,x,-2.82,3.96,2.53,2.53,1.36,2,BLUE,GOLD,1.31)
        silk(m,x,-4.45,4.03,1.67,3.18,JADE)
        m.box((side*2.17,-2.82,1.41),(.85,2.11,2.82),BRICK)
    door(m,-3.31,3.59,2.63,RUST,GOLD)
    hip(m,0,-2.86,2.95,4.69,2.97,.93,JADE)
    for i in range(4):
        for j in range(-1,2):
            m.box((j*1.17,-4.21-.47*i,.036),(1.13,.43,.092),shade(LIMESTONE,.81+.13*sin(i+j)))


def territory(m):
    """White horsehair standard and paired blue border cloths on a terraced plinth."""
    court.curb(m,0,0,3.71,.86,-.13,.55,0x96826e,22)
    court.curb(m,0,0,2.89,.74,.51,1.03,LIMESTONE,20,.15)
    court.disk(m,0,0,1.034,2.19,JADE,28)
    for i in range(16):
        a = tau*i/16
        m.quad(court.polar(2.19,a,1.05),court.polar(1.67,a+.148,1.05),
               court.polar(1.11,a,1.05),court.polar(1.67,a-.148,1.05),GOLD)
    court.standard(m,0,0,1.03,8.89,IVORY,BLUE,True)
    for side in PAIR:
        x,y = 3.68*side,.27
        m.lathe((x,y,0),[(.84,-.08),(.77,.64),(.47,.87),(.33,1.21),(.14,1.3)],SLATE,8)
        m.beam((x,y,.8),(x,y,6.77),.173,DARK,8,.11)
        for z in (1.33,5.61,6.48):
            m.beam((x,y,z),(x,y,z+.16),.234,GOLD,9,.16)
        m.lathe((x,y,6.74),[(.18,-.09),(.35,.14),(.28,.42),(.04,.59)],GOLD,10)
        silk(m,x,y-.2,6.23,2.47,4.76,BLUE)
        mountains.scree(m,x,-.89,1.84,29,.93)
        for j in range(4):
            m.rock((side*(1.62+.63*j),-3.31-.31*j,.24),(.53,.53,.69-.12*j),
                   shade(LIMESTONE,m.rng.uniform(.58,.87)),j*.26,6)
    court.carpet(m,2.17,-5.6,-3.63,.102,BLUE,GOLD,2)
    act.villager(m,0,-4.55,.11,BLUE)


def capital(m):
    # Glazed green roof courses and vivid polychrome brackets on a stepped,
    # whitewashed podium. The ceremonial stair has its own scarlet runner.
    platform(m,0,1.11,10.97,7.98,1.12,0xcdbb9c)
    gallery(m,0,1.23,1.24,9.98,6.7,2.87,7,JADE,GOLD,1.81)
    gallery(m,0,1.23,5.08,6.26,3.95,1.91,5,JADE,GOLD,1.65)
    m.lathe((0,1.23,8.64),[(.42,-.23),(.48,.13),(.24,.26),(.38,.58),(.31,.79),(.047,1.18)],GOLD,12)
    for i in range(6):
        y,z = -3.03-i*.47,1.12-i*.18
        m.box((0,y,z*.5),(4.36,.54,z),LIMESTONE)
        m.box((0,y,z-.064),(2.27,.57,.213),RUST)
        for side in PAIR:
            m.box((side*1.03,y,z+.05),(.117,.56,.046),GOLD)
            m.box((side*2.11,y,z+.11),(.22,.51,.32),IVORY)
    for side in PAIR:
        silk(m,side*3.34,-2.13,3.81,1.69,2.31,RUST)
        act.hanging_lamp(m,side*4.97,-2.51,4.23)
        x = side*3.82
        m.beam((x,-4.06,-.11),(x,-4.06,.64),.77,LIMESTONE,8,.64)
        m.beam((x,-4.06,.55),(x,-4.06,.86),.69,IVORY,8)
        court.standard(m,x,-4.06,.87,4.66,IVORY,RED)
        if m.fine:
            for i in range(5):
                xx = side*(2.18+.73*i)
                m.box((xx,-2.65,1.56),(.19,.19,.79),IVORY)
                m.beam((xx,-2.65,1.9),(xx,-2.65,2.11),.17,GOLD,7,.03)
        m.box((side*3.64,-2.65,1.89),(3.11,.23,.15),IVORY)


def bandit(m):
    # A hidden camp against a split outcrop, with patched hide cloth and stolen
    # textiles. Only one side of the path has a timber windbreak.
    for x,y,r,h in ((-3.71,2.86,1.67,3.88),(-1.21,3.56,1.73,5.24),
                    (1.26,3.87,1.44,4.19),(3.53,3.59,1.81,2.77),
                    (-4.37,.47,1.21,2.61),(-3.68,-1.24,.95,1.43)):
        m.rock((x,y,h*.36),(r,r,h*.71),m.rng.choice((SLATE,0x83726c,0x826650)),.18,7)
    for x,y in ((-3.41,-1.42),(2.11,-1.05)):
        m.beam((x,y,-.11),(x,y,2.67),.163,DARK,6,.11)
        m.beam((x,y,2.43),(-.62,-1.19,3.86),.09,OAK,5)
    m.beam((-.62,3.52,3.38),(-.62,-1.19,3.86),.154,DARK,7)
    for side in PAIR:
        def hide(t,u):
            return (-.62+side*t*3.53,-1.31+u*4.77+.25*sin(13*t)*t,
                    3.92-1.88*t**.71-.27*u+.13*sin(8*u+6*t))
        n = 12 if m.fine else 4
        for i in range(n):
            for j in range(n):
                pts = [hide(i/n,j/n),hide((i+1)/n,j/n),
                       hide((i+1)/n,(j+1)/n),hide(i/n,(j+1)/n)]
                if side<0:
                    pts.reverse()
                color = (RUST,0x5f4334,0x895536,0x713425,0x814736,0xae6237)
                m.quad(*pts,color[(i*3//n+3*(j*2//n))%6])
        if m.fine:
            for t in ((0,.33,.66,.99) if side>0 else (.33,.66,.99)):
                m.rope([hide(t,j/12) for j in range(13)],.037,CORD,4)
        m.beam(hide(1,0),(side*4.31,-2.83,.04),.041,CORD,5)
    pennant(m,-.61,2.18,3.64,2.29,2.66,RUST)
    rail(m,[(3.14,-4.46),(5.01,-3.41),(5.12,-.71),(4.91,2.2)],1.56,True)
    chest(m,-3.52,-3.32,0,1.59,RUST)
    chest(m,-3.11,-4.61,0,1.66)
    chest(m,-3.37,-3.92,1.1,1.13,JADE)
    court.carpet(m,2.63,-1.61,1.64,.088,RUST,CORD,3)
    chest(m,-.48,.21,.11,1.71,0x5b3b2b)
    for i in range(4):
        x,z = 2.47+.64*(i%3),.31 if i<3 else .87
        m.beam((x,-2.91,z),(x,-.21,z),.33,(GOLD,IVORY,BLUE,RED)[i],10)
        for y in (-2.26,-.67):
            m.beam((x,y,z),(x,y+.088,z),.36,DARK,10)
    court.disk(m,0,-3.14,.051,1.36,INK,16)
    for i in range(3):
        a = pi*i/3
        m.beam(court.polar(-1.16,a,.21,0,-3.14),court.polar(1.16,a,.39,0,-3.14),.19,DARK,6)
    for i in range(11):
        a = i*tau/11
        m.rock(court.polar(1.23,a,.165,0,-3.14),(.39,.34,.32),shade(SLATE,1+.27*sin(i*4)),a,6)
        # Bent amber tongues with a bright core and cooler red tips.
        h = 1.19+.61*sin(4*a)
        p = court.polar(.58,a,.23,0,-3.14)
        q = court.polar(.41,a+.32,.49*h+.24,0,-3.14)
        r = court.polar(.26,a+.72,h+.26,.23,-3.14)
        start = len(m.triangles)
        m.beam(p,q,.29,0xffa620 if i%2 else 0xffdd5c,5,.21)
        m.beam(q,r,.21,0xe95111 if i%2 else 0xfa7a1e,5,.013)
        act.rig(m,start,act.FIRE,lambda x,y,z:(a,z-.23))
    act.sparks(m,0,-3.14,.71)
    mountains.scree(m,-4.31,-1.57,.92,21,.58)


def warlord(m):
    # The basalt walls step down towards an austere saddle-coloured gatehouse.
    platform(m,0,1.88,7.89,6.52,3.08,0x51434a)
    court.ger(m,0,1.93,3.14,3.06,True)
    pennant(m,0,1.93,6.51,1.83,3.22,RUST)
    for side in PAIR:
        x = side*4.19
        rampart(m,side*4.63,.72,1.15,8.27,3.46,0x52454b)
        platform(m,x,-2.64,2.78,3.67,4.52,0x4f4644)
        for k in (-1,0,1):
            rampart(m,x+1.04*k,-4.14,.72,.71,4.63,0x443640)
            rampart(m,x+side*1.1,-2.66+1.1*k,.68,.71,4.61,0x443640)
        silk(m,x,-4.69,4.59,1.79,3.68,RUST)
        court.standard(m,x,-2.46,4.61,3.73,court.COAL,RED)
        rail(m,[(2.81*side,-3.06),(2.01*side,-3.06)],2.76,True)
    door(m,-3.06,3.93,2.64,OAK,0xe68539)
    m.box((0,-3.08,2.93),(5.72,1.79,.48),INK)
    for i in range(-2,3):
        m.box((i*1.12,-3.08,3.28),(.74,1.66,.46),SLATE)
    m.box((0,-4.64,.041),(3.76,1.91,.11),RUST)
    for i in PAIR:
        m.box((i*1.56,-4.64,.12),(.14,1.91,.05),GOLD)


BUILDINGS = {
    'Barracks': barracks,
    'Stables': stable,
    'ArcheryRange': archery,
    'MountedArcheryCamp': mounted,
    'SiegeWorkshop': workshop,
    'Blacksmith': blacksmith,
    'ScoutCamp': scout,
    'TrainingGrounds': training,
    'Watchtower': watch,
    'AllianceFortress': fortress,
    'TerritorialBanner': territory,
    'AllianceCapital': capital,
    'BanditCamp': bandit,
    'WarlordFortress': warlord,
}
