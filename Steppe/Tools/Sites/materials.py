"""Timber yard and stepped granite workings. Metres, with the approach to the south."""
from math import sin, cos, pi, tau
from random import Random

from mesh import add, mul, sub, shade

HEART = 0xcf8740
SAP = 0xf3c578
BEAM = 0x805030
BARK = 0x62301b
HEMP = 0xc39556
IRON = 0x363639


def _polar(r, a, h):
    return r*cos(a), r*sin(a), h


def _apron(m, quarry):
    rng = Random(219)
    n = 64 if m.fine else 24
    color = 0x9c8e7c if quarry else 0xa1784f
    rim = []
    for j in range(n):
        t = j*tau/n
        r = 1 + .05*cos(3*t) + .044*sin(5*t) + .027*cos(9*t) + rng.uniform(-.04,.06)
        rim.append((4.68*r*cos(t), 4.21*r*sin(t)))
    previous = None
    for k,(r,z) in enumerate(((1,-.32),(.965,.03),(.75,.105),(.33,.126))):
        row = [(x*r,y*r,z+r*rng.uniform(-.042,.034)) for x,y in rim]
        if previous:
            for j in range(n):
                c = shade(color,(.68+.105*k)*rng.uniform(.93,1.08))
                m.quad(previous[j-1],previous[j],row[j],row[j-1],c)
        previous = row
    for i in range(n):
        m.tri(row[i-1],row[i],(0,0,.13),color)
    if not m.fine:
        return
    # Loose chips trail out past the trampled verge, with tufts of uncut grass.
    for j in range(74):
        x,y = rim[rng.randrange(n)]
        f = rng.uniform(.78,1.01)
        x,y = f*x,f*y
        if quarry or j%2==1:
            d = rng.uniform(.044,.25)
            m.rock((x,y,.072),(d,d*.75,d*.64),shade(color,rng.uniform(.7,1.45)),j,5)
        if j%2==0 and (y>0 or abs(x)>1.6):
            for i in range(12):
                a = i*2.4
                p = add((x,y,-.04),_polar(rng.uniform(.013,.14),a,0))
                tip = add(p,_polar(rng.uniform(.1,.23),a,rng.uniform(.25,.5)))
                m.tri(p,add(p,_polar(.065,a+1.57,0)),tip,rng.choice((0x798044,0xa39656,0x9b9d4e)))


def _pine(m, x, y, h, seed):
    rng = Random(seed)
    n = 40 if m.fine else 21
    m.beam((x,y,-.2),(x,y,h),.053*h,0x593725,9 if m.fine else 5,.012*h)
    # Each bough has an arched midrib and staggered fans of needles.
    for i in range(n):
        t = (i+.2)/n
        a = 2.4*i + rng.uniform(-.21,.21)
        span = h*(.057+.234*(1-t)**.7)*rng.uniform(.74,1.13)
        c = shade(0x35755a,rng.uniform(.75,1.16)*(.81+t*.47))
        def bud(u,v,z):
            return x+span*(u*cos(a)-v*sin(a)),y+span*(u*sin(a)+v*cos(a)),h*(.23+.72*t)+z*span
        if m.fine:
            m.beam(bud(0,0,0),bud(.89,0,.01),.039,BEAM,4,.011)
        # Ladder of serrated skirts against the sky.
        divisions = 9 if m.fine else 3
        for j in range(divisions):
            s = j/divisions
            width = .41*(1-s*.78)
            rise = .33-.38*s
            for side in (-1,1):
                b = bud(s,0,rise)
                d = bud(s+.22,width*side*.61,rise-.26)
                p = bud(s+.06,width*side,rise-.33)
                q = bud(s+.36,width*side*rng.uniform(.79,1.1),rise-rng.uniform(.4,.61))
                if side<0:
                    m.tri(b,p,q,shade(c,1.08))
                    m.tri(b,q,d,c)
                    if m.fine:
                        m.tri(p,d,q,shade(c,.87))
                else:
                    m.tri(b,q,p,c)
                    m.tri(b,d,q,shade(c,1.11))
                    if m.fine:
                        m.tri(p,q,d,shade(c,.86))
    m.lathe((x,y,h),[(.068*h,-.14*h),(0,.025*h)],0x518560,7)


def _log(m, x, y, z, length, radius, angle, rng):
    """Cut end faces the south approach. Bark stays rough along the trunk."""
    n = 13 if m.fine else 7
    def at(u,v,w):
        return x+u*cos(angle)+v*sin(angle),y-u*sin(angle)+v*cos(angle),z+w
    bark = shade(0x874220,rng.uniform(.75,1.28))
    def rim(distance,r):
        return [at(r*radius*cos(j*tau/n),distance,r*radius*sin(j*tau/n)) for j in range(n)]
    front, back = rim(0,1),rim(length,.91)
    for j in range(n):
        m.quad(front[j-1],back[j-1],back[j],front[j],shade(bark,rng.uniform(.69,1.27)))
        m.tri(back[j],back[j-1],at(0,length,0),HEART)
        if m.fine and j<n//2:
            u = rng.uniform(.14,.43)
            p = add(mul(front[j],1-u),mul(back[j],u))
            q = add(mul(front[j-1],1-u),mul(back[j-1],u))
            s = rng.uniform(.05,.94)
            b = add(mul(front[j],1-s),mul(back[j],s))
            color = rng.choice((0xc88544,0x593018,0xa25926))
            lift = sub(at(.015*cos(j*tau/n),0,.015*sin(j*tau/n)),at(0,0,0))
            m.tri(add(p,lift),add(q,lift),add(b,lift),color)
    prev = front
    rings = ((.84,BARK),(.6,SAP),(.49,HEART),(.42,SAP),(.31,HEART)) if m.fine else ((.84,BARK),)
    for k,(r,c) in enumerate(rings):
        row = rim(-.003*k,r)
        for j in range(n):
            m.quad(prev[j-1],prev[j],row[j],row[j-1],c)
        prev = row
    for j in range(n):
        m.tri(prev[j-1],prev[j],at(0,-.018,0),HEART if m.fine else SAP)
    if m.fine:
        p = at(.25*radius,-.02,.03)
        m.tri(at(.5*radius,-.02,.61*radius),p,at(.47*radius,-.02,.45*radius),BARK)


def _awning(m):
    for x in (.39,3.35):
        for y in (.43,2.88):
            m.beam((x,y,-.17),(x,y,2.11),.104,BEAM,6)
        m.beam((x,.21,2.1),(x,3.01,2.1),.094,BARK,6)
        for y in (.2,3.11):
            m.beam((x,y,2.04),(x,1.66,3.32),.092,BEAM,6)
    m.beam((.02,1.66,3.31),(3.71,1.66,3.31),.108,BEAM,7)
    for i in range(7):
        m.box((1.87,1.56,.27+i*.13),(3.25-.1*(i%3),1.7,.124),shade(0xac6c37,.9+.1*(i%2)))
    # Stitched felt in a rich petrol blue, with ochre edge binding and ivory chevrons.
    for side in (-1,1):
        count = 24 if m.fine else 5
        for j in range(count+1):
            x = .12+3.48*j/count
            def pt(d):
                sag = .134*sin(pi*d)+.084*sin(j*pi/count)
                return x,1.66+side*d*1.65,3.43-d*1.33-sag+.031*cos(j*2)
            row = [pt(d) for d in (0,.07,.82,.88,.98,1.06)]
            if j:
                for k,c in enumerate((0xc07c3a,0x225775,0xdfb472,0x603931,0xd89d52)):
                    m.quad(last[k],row[k],row[k+1],last[k+1],c)
                if m.fine and j%4==0:
                    m.beam(row[1],row[2],.023,HEMP,4)
            last = row
        if m.fine:
            for x in (.31,3.43):
                y = 1.66+side*1.74
                m.beam((x,y,2.02),(x,.52 if side<0 else 2.9,.1),.027,HEMP,4)
            for i in range(9):
                x = .22+i*.391
                y = 1.66+side*1.744
                m.tri((x,y,2.028),(x+.34,y,2.028),(x+.17,y,1.84),0xe8d4ae)
            for x in (.7,3.04):
                y = 1.66+.77*side
                for i in range(2):
                    r = .235-i*.137
                    pts = [(x+r*cos(t*pi/2),y+r*sin(t*pi/2),2.698-side*.8*r*sin(t*pi/2)+.014*i)
                           for t in range(4)]
                    m.quad(*pts,0xe3ca93 if i==0 else 0x2d6372)


def wood(m):
    _apron(m,False)
    _pine(m,-2.35,2.07,6.47,113)
    _pine(m,-.58,3.1,4.77,64)
    _awning(m)
    # Logs stacked four courses high across two sleepers.
    rng = Random(75)
    a = .32
    for y in (-2.02,-.24):
        m.box((-1.55+.35*(y+1),y,.19),(3.91,.32,.32),BARK,-a)
    for layer in range(4):
        for i in range(4-layer):
            u = (i-.5*(3-layer))*.85
            _log(m,-2.02+u*cos(a),-2.87-u*sin(a)+rng.uniform(-.12,.12),
                 .76+layer*.703,3.86+rng.uniform(-.16,.14),rng.uniform(.398,.431),a,rng)
    # Fresh stumps, buttress roots and loose bark.
    for x,y,r,h in ((1.28,-2.25,.64,1.13),(3.49,-1.81,.45,.67),(-3.88,1.06,.4,.84)):
        n = 12 if m.fine else 6
        m.lathe((x,y,0),[(1.38*r,-.21),(r,.36),(.94*r,h),(.79*r,h+.015)],BARK,n)
        m.lathe((x,y,h),[(.79*r,.015),(.49*r,.019)],SAP,n)
        m.lathe((x,y,h),[(.49*r,.019),(0,.024)],HEART,n)
        if m.fine:
            for j in range(7):
                m.beam(add((x,y,.53*h),_polar(.74*r,j*.9,0)),
                       add((x,y,-.06),_polar(1.52*r,j*.9,0)),.14,BEAM,5,.066)
    for i in range(5):
        m.box((1.92,-.37-i*.195,.234), (2.7-.16*(i%2),.182,.21),shade(HEART,.77+.065*i),-.041)
    for i in range(3):
        m.box((2.43+.22*i,-2.15,.23),(.19,1.66,.18),0xd49451,.35+.12*i)
    if m.fine:
        for x,y in ((-.04,-2.63),(3.85,-.16),(-1.55,-3.69)):
            for j in range(15):
                delta = _polar(rng.uniform(.08,.42),j*2.4,0)
                m.rock(add((x,y,.117),delta),(.093,.051,.076),rng.choice((HEART,BEAM,BARK)),j,n=5)
        for v in (1.04,2.87):
            def bind(u,t,z):
                return -2.02+u*cos(a)+t*sin(a),-2.87-u*sin(a)+t*cos(a),z
            for t in (v,v+.092):
                for side in (-1,1):
                    m.rope([bind(0,t,3.31),bind(side*.34,t,3.18),
                            bind(side*1.679,t,.98),bind(side*1.72,t,.65),
                            bind(side*1.67,t,.39)],.055,HEMP,6)
                m.beam(bind(-1.82,t,.06),bind(-1.82,t,1.18),.09,BARK,6)
                m.beam(bind(1.82,t,.06),bind(1.82,t,1.18),.09,BARK,6)
        for i in range(97):
            p = add((1.32,-2.27,.148),_polar(rng.uniform(.63,1.61),i*2.4,0))
            m.box(p,(rng.uniform(.07,.26),.052,.036),rng.choice((SAP,HEART,BEAM)),i*1.43)
        # Cut cordwood and wedges standing on the chopping block.
        for j in range(3):
            _log(m,.96+j*.23,-2.43,1.245,.53,.119,.43,rng)


def _block(m, center, size, color, angle=0, drilled=False):
    """Roughly squared granite with broken corners and a line of extraction marks."""
    x,y,z = center
    w,d,h = mul(size,.5)
    def local(u,v,t):
        return x+u*cos(angle)-v*sin(angle), y+u*sin(angle)+v*cos(angle),z+t
    if not m.fine:
        m.box(center,size,color,angle)
        return
    u = m.chip.uniform
    bevel = .24*min(w,d,h)
    profile = [(-w+bevel,-d),(w-bevel,-d),(w,-d+bevel),(w,d-bevel),
               (w-bevel,d),(-w+bevel,d),(-w,d-bevel),(-w,-d+bevel)]
    for j,(level,s) in enumerate(((-h,.93),(-h+bevel,1),(h-bevel,1),(h,.94))):
        row = [local(a*s+bevel*u(-.28,.28), b*s+bevel*u(-.28,.28), level+bevel*u(-.22,.14))
               for a,b in profile]
        if j:
            for i in range(8):
                m.quad(prev[i-1],prev[i],row[i],row[i-1],shade(color,u(.92,1.02)))
        else:
            for i in range(8):
                m.tri(row[i],row[i-1],local(0,0,-h),color)
        prev = row
    for i in range(8):
        m.tri(row[i-1],row[i],local(0,0,h),shade(color,u(.982,1.017)))
    if drilled:
        for i in range(5):
            a = (i-2)*w*.33
            m.box(local(a,-d*.79,h+.005),(.05,.087,.036),0x807a70,angle)


def _wheel(m, p, radius, raised=False):
    n = 16 if m.fine else 8
    def rim(r,t,y=0):
        return add(p,(radius*r*cos(t),y,radius*r*sin(t)))
    for i in range(n):
        a,b = i*tau/n,(i+1)*tau/n
        m.beam(rim(1,a),rim(1,b),.066,0x573823,6 if m.fine else 4)
        if i%(n//8)==0:
            m.beam(p,rim(1,a),.038,0xb87940,5 if m.fine else 3)
    m.beam(rim(0,0,-.147),rim(0,0,.09),.11,IRON,n)
    if raised:
        m.beam(rim(.67,1,-.31),rim(.67,1,.08),.064,BEAM,6)


def _derrick(m, animate=False):
    # A tripod on sleepers. The banded jib reaches over the cut to the loaded sled.
    foot = (2.66,.42,.25)
    top = (2.64,.33,5.57)
    end = (.32,-1.84,4.47)
    heel = (3.73,1.38,.45)
    for x in (1.97,3.55):
        m.box((x,.32,.21),(.47,3.14,.4),BEAM)
    for x,y in ((1.97,1.67),(3.55,1.67),(3.55,-1.03)):
        m.beam((x,y,.32),top,.177,BARK,6,.128)
        m.beam((x,y,.52),foot,.122,HEART,6)
    m.beam(foot,add(top,(0,0,.44)),.229,BEAM,8,.157)
    for t in (.15,.79,.88,.94):
        m.beam(add(foot,mul(sub(top,foot),t)),add(foot,mul(sub(top,foot),t+.037)),.246,IRON,8)
    for side in (-1,1):
        m.beam(add(foot,(0,side*.255,.15)),add(end,(0,side*.158,.02)),.152,0xaa6230,6,.131)
        m.beam(add(end,(0,side*.178,0)),add(top,(0,side*.199,0)),.056,HEMP,5)
        m.beam(add(heel,(0,side*.18,0)),add(top,(0,side*.18,0)),.045,HEMP,4)
    m.beam(add(end,(0,-.29,0)),add(end,(0,.29,0)),.259,0x583622,10)
    m.beam(add(end,(0,-.31,0)),add(end,(0,.31,0)),.093,0xd79d57,8)
    cable = len(m.triangles)
    for sign in (-1,1):
        m.beam(add(end,(.154*sign,0,0)),add(end,(.114*sign,0,-1.48)),.043,HEMP,5)
    if animate:
        import activity
        # Only the free end of each cable follows the suspended block.
        activity.rig(m,cable,activity.LIFT,lambda x,y,z:(0,.71 if z<3.5 else 0))
    if m.fine:
        m.beam((2.62,.28,5.69),(2.62,-.51,1.29),.036,HEMP,5)
        m.beam((2.62,-.15,1.32),(2.62,-1.17,1.32),.27,BEAM,14)
        for i in range(8):
            y = -.19-i*.083
            m.beam((2.62,y,1.32),(2.62,y-.07,1.32),.283,HEMP,13)
        for x in (2.17,3.07):
            m.beam((x,-.86,.26),(2.62,-.86,1.27),.093,BARK,6)
        _wheel(m,(2.62,-1.19,1.32),.67,True)
        # Small red cloth ties distinguish the moving block.
        for i in range(3):
            m.ribbon([(2.63+t*.31,.23+t*(i*.2-.29),5.79-.17*t+.11*sin(t))
                      for t in range(5)],.13,0x923a2d)
    sling = len(m.triangles)
    m.beam((.32,-2.02,2.96),(.32,-1.66,2.96),.18,IRON,8)
    _block(m,(.32,-1.84,1.79),(1.65,.99,.74),0xe3ddc8)
    for x in (-.24,.88):
        for s in (-1,1):
            m.rope([(.32,-1.84,2.98),(x,-1.84+s*.493,2.18),(x,-1.84+s*.51,1.405),
                    (x,-1.84,1.394)],.048,HEMP,5 if m.fine else 3)
    if animate:
        activity.rig(m,sling,activity.LIFT,lambda x,y,z:(0,.71))


def stone(m):
    _apron(m,True)
    rng = Random(131)
    # A broken escarpment behind a stair of newly worked benches. The warm
    # weathered faces frame the much lighter fresh cuts along the front edge.
    for i in range(19 if m.fine else 8):
        a = i*pi/(18 if m.fine else 7)
        x,y = -1.17+2.62*cos(a),1.41+1.74*sin(a)
        h = rng.uniform(1.33,2.37)*(1+.86*sin(a))
        m.rock((x,y,h*.45),(rng.uniform(.57,.93),.73,h*.58),rng.choice((0x8d877f,0x8e9495,0xa09e92,0x747576)),a,8 if m.fine else 5)
    for j,(y,h,w,start,count) in enumerate(((-.31,1.08,1.22,-3.27,3),
                                              (.84,2.27,1.15,-3.32,4),
                                              (1.97,3.39,1.28,-2.97,4),
                                              (2.81,4.19,1.17,-1.92,3))):
        for i in range(count):
            x = start+w*i
            z = h-.1*i+(.08 if i%2 else 0)
            if j==1 and i==0:
                z -= .48
            if j==2 and i==0:
                z -= .36
            if j==1 and i==3:
                z -= .63
            if j==3 and i==2:
                z -= .72
            # Latent bedding planes vary in thickness and hue per course.
            cut = (.64 if j<2 else 1.42)
            _block(m,(x,y,z*.5-.14),(w,1.14,z+.25),0x9e9c94)
            _block(m,(x,y-.042,z-cut*.5+.072),(w+.03,1.22,cut),shade(0xc6cac6,1.065-.048*((i+j)%3)),drilled=(i+j)%2==0)
    if m.fine:
        for x,y,z in ((-3.98,.08,.55),(-3.64,.8,1.26),(-2.97,1.54,2.47),(-2.39,2.24,3.28),(-.91,.3,1.84)):
            for i in range(12):
                d = .48*(1-i/14)
                p = add((x,y,z),_polar(.43*sin(i*2.51),i*2.4,-d*.39))
                m.rock(p,(d,d*.75,d),shade(0xb7b7ac,rng.uniform(.82,1.08)),i,6)
        # Weathered crown and rough broken stone at the foot.
        for i in range(28):
            x,y = rng.uniform(-2.41,-.4),rng.uniform(2.71,3.32)
            d = rng.uniform(.097,.42)
            m.rock((x,y,4.19),(d*1.2,d,d*.73),shade(0xa49f93,rng.uniform(.78,1.16)),i,6)
        for x,y in [(-3.9,-.85),(-2.92,-1.21),(-.31,.15),(1.16,1.56),(3.52,1.72),(2.35,-2.43),(-.91,-3.47)]:
            for j in range(21):
                d = rng.uniform(.057,.41)*(1.05-j*.028)
                p = add((x,y,.105),_polar(rng.uniform(.06,.81),j*2.4,d*.29))
                m.rock(p,(d,d*.82,d*.76),shade(0xb9b9b2,rng.uniform(.66,1.15)),j,6)
        # Short climbing ladder leaning against the eastern face.
        for x in (.52,1.17):
            m.beam((x,.08,.04),(x,1.56,3.41),.054,BEAM,6)
        for i in range(9):
            m.beam((.49,.17+i*.16,.25+i*.363),(1.2,.17+i*.16,.25+i*.363),.049,HEART,6)
    # Cribbed timber sledge and dressed stone close to the approach.
    for x in (-3.04,-1.81):
        m.box((x,-2.35,.214),(.224,2.57,.28),BARK)
        m.beam((x,-3.51,.213),(x,-3.91,.55),.14,BEAM,5)
    for i in range(5):
        m.box((-2.42,-3.23+.409*i,.416),(2.08,.382,.152),shade(BEAM,1+.08*i))
    for j in range(2):
        _block(m,(-2.42,-2.78+j*.88,.806),(1.79,.837,.62),0xd7d7cf)
    _block(m,(-2.42,-2.45,1.395),(1.64,.86,.566),0xe1e1d3,-.06)
    for x in (-2.89,-1.91):
        m.rope([(x,-3.37,.338),(x,-3.19,1.11),(x,-2.87,1.706),(x,-2.02,1.72),
                (x,-1.51,1.084),(x,-1.46,.36)],.044,HEMP,5 if m.fine else 3)
    _derrick(m)
