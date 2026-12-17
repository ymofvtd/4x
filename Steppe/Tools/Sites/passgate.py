"""Mountain pass. The road follows local north through a pair of oak doors."""
from math import cos, pi, sin

from court import BRASS, COAL, CYPRESS, GILT, GOLD, INDIGO, MADDER, RED, SHADOW, loop
from mesh import Mesh, shade

GRANITE, STONE, CAP = 0x797677, 0xaca092, 0xd6c6a8
TILE, SILK = 0x205874, 0x237bc1


def masonry(m, x, width, depth, height):
    """Staggered stone courses laid on a darker mortar core."""
    m.box((x, 0, (height-1)*.5), (width, depth, height+1), GRANITE if m.fine else STONE)
    if not m.fine:
        return
    u = m.rng.uniform
    rows = round(height/.75)
    for face in range(4):
        w, d = (width, depth) if face%2 == 0 else (depth, width)
        for row in range(rows):
            z = (row+.5)*height/rows
            left = -w*.5
            while left < w*.5:
                right = left + (.9 if left == -w*.5 and row%2 else u(1.55,2.15))
                if w*.5-right < .65:
                    right = w*.5
                a, b = (left+right)*.5, -d*.5+u(-.012,.045)
                dx, dy = ((a,b),(-b,a),(-a,-b),(b,-a))[face]
                c = shade(STONE, u(.84,1.14)*(.78+.22*min(1,z/3)))
                m.box((x+dx,dy,z),(right-left-.045,.21,height/rows-.045),c,face*pi/2)
                left = right


def portal(m):
    # The leaves sit just inside the stone reveals on both approaches.
    m.box((0,0,4.32), (9.2,2.48,9), SHADOW)
    for sx in (-1,1):
        boards = 8 if m.fine else 1
        for i in range(boards):
            w = 4.5/boards
            m.box((sx*(i+.5)*w,0,4.1),(w-.04,2.65,8.5),shade(0x934829,m.rng.uniform(.83,1.09)))
        m.box((sx*4.92,0,2.86),(.98,3.62,6.22),STONE)
        if m.fine:
            for j in range(7):
                m.box((sx*4.92,0,.425+j*.85),(1.04,3.83,.80),shade(CAP,m.rng.uniform(.85,1.04)))
            m.box((sx*4.92,0,5.95),(1.37,4.1,.39),CAP)
        for sy in (-1,1):
            for x in (.16,4.23):
                h = 7.71 if x<1 else 6.12
                m.box((sx*x,sy*1.36,h*.5),(.25,.19,h),COAL)
            for z in (.7,2.51,5.18,6.85):
                w = 3.28 if z>6 else 4.28
                m.box((sx*w*.5,sy*1.45,z),(w,.18,.34),COAL)
                if m.fine:
                    for j in range(5):
                        x = sx*w*(j+.5)/5
                        m.beam((x,sy*1.5,z),(x,sy*1.65,z),.105,GOLD,6,.062)
            # Deep bronze bosses and loose ring pulls on the centre seam.
            x = sx*1.03
            m.beam((x,sy*1.27,4.12),(x,sy*1.58,4.12),.67,BRASS,12 if m.fine else 6,.56)
            m.beam((x,sy*1.55,4.12),(x,sy*1.88,4.12),.39,GILT,8,.18)
            if m.fine:
                loop(m,x,sy*1.79,3.57,.55,.092,GOLD)

    # Elliptical arch with a projecting keystone. The haunches fill the space
    # between the extrados and the flat walk above.
    count = 17 if m.fine else 9
    for j in range(count):
        a,b = j*pi/count,(j+1)*pi/count
        key = j == count//2
        depth = 2.12 if key else 1.91
        def arc(t, outer, y):
            return ((5.31 if outer else 4.43)*cos(t), y, 5.91+(3.04 if outer else 2.13)*sin(t))
        for sy in (-1,1):
            p,q = arc(a,True,sy*1.72),arc(b,True,sy*1.72)
            if sy<0:
                p,q = q,p
            m.quad(p,q,(q[0],q[1],9.12),(p[0],p[1],9.12),STONE)
        rings = [[arc(t,o,y) for o,y in ((False,-depth),(True,-depth),(True,depth),(False,depth))]
                 for t in (a+.003,b-.003)]
        m.connect(*rings, GOLD if key else shade(CAP,1 if j%2 else .9))
    m.box((0,0,9.17),(10.9,3.83,.43),CAP)
    m.box((0,0,9.4),(10.4,2.4,.17),GRANITE)
    for sy in (-1,1):
        m.box((0,sy*1.49,9.61),(10.5,.78,.51),STONE)
        for i in range(-2,3):
            m.box((2*i,sy*1.49,10.12),(1.16,.78,.65),CAP)
    if m.fine:
        # Bronze and slate inlay on the walk is still visible from the side.
        for i in range(-2,3):
            for h,r,c in ((9.51,.97,BRASS),(9.53,.79,INDIGO),(9.55,.44,GILT)):
                x = 2*i
                m.quad((x+r,0,h),(x,r,h),(x-r,0,h),(x,-r,h),c)
        # Worn flagstones break up into the graded road.
        for i in range(-3,4):
            for j in range(-4,5):
                if abs(j)==4 and m.rng.random()<.34:
                    continue
                m.box((i*1.27,j*.96,m.rng.uniform(-.095,-.025)),
                      (1.21,.91,.22),shade(0x98826d,m.rng.uniform(.75,1.13)),m.rng.uniform(-.04,.04))


def banner(m,x,sy):
    """A gold sun rising between two wings on loose, hemmed blue silk."""
    y = sy*3.99
    m.beam((x-1.86,y,8.76),(x+1.86,y,8.76),.13,GOLD,8)
    for side in (-1,1):
        m.beam((x+side*1.17,sy*3.1,8.76),(x+side*1.17,y,8.76),.13,CYPRESS,5)
    def silk(u,t,lift=0):
        fold = .14*sin(5*u+4*t)+.34*t+.22*sin(t*pi)
        p = x+1.53*u+.34*t*t, y+sy*(fold+lift), 8.77-t*(5.04+1.03*(1-abs(u)))
        return p,(40,t*t)
    n = 10 if m.fine else 6
    for i in range(n):
        for j in range(n):
            pts,uvs = zip(*(silk(2*a/n-1,b/n) for a,b in ((i,j),(i+1,j),(i+1,j+1),(i,j+1))))
            trim = j==n-1 or (m.fine and (i==0 or i==n-1))
            if sy<0:
                pts,uvs = pts[::-1],uvs[::-1]
            m.quad(*pts,GILT if trim else SILK,uvs)
    if m.fine:
        # The emblem follows the cloth's folds and wind weight.
        for i in range(14):
            def ray(t):
                return silk(.273*cos(t),.408+.072*sin(t),.057)
            pts,uvs = zip(silk(0,.408,.08),ray(pi*i/7),ray(pi*(i+1)/7))
            m.tri(*pts,GILT,uvs)
        for s in (-1,1):
            for j in range(3):
                u = s*(.72-.10*j)
                t = .37+.114*j
                pts,uvs = zip(silk(0,.524+.077*j,.088),silk(u,t,.095),
                              silk(.78*u,t+.083,.135),silk(0,.58+.077*j,.086))
                m.quad(*pts,GILT,uvs)


def roof(m,x):
    """Swept hip roof with raised ridge tiles, gilded hems and turned finial."""
    def point(face,u,t):
        radius = 4.18-3.76*t
        a,b = u*radius,-radius
        dx,dy = ((a,b),(-b,a),(-a,-b),(b,-a))[face]
        return (x+dx,dy,12.17+3.43*t**1.75+.79*(1-t)**2*u**4)
    n = 16 if m.fine else 4
    steps = (0,.08,.26,.47,.69,.86,1) if m.fine else (0,.49,1)
    for face in range(4):
        for i in range(n):
            a,b = 2*i/n-1,2*(i+1)/n-1
            p,q = point(face,a,0),point(face,b,0)
            m.quad((p[0],p[1],p[2]-.27),(q[0],q[1],q[2]-.27),q,p,INDIGO)
            for j,(h,k) in enumerate(zip(steps,steps[1:])):
                col = GOLD if j==0 and m.fine else shade(TILE,1+.092*sin(i*3.7+j*.28))
                m.quad(point(face,a,h),point(face,b,h),point(face,b,k),point(face,a,k),col)
            if m.fine:
                m.rope([point(face,a,t) for t in steps],.056 if i else .14,0x398198 if i else GILT,4)
                if not i:
                    m.beam(p,(p[0]+.063*(p[0]-x),p[1]*1.063,p[2]+.58),.18,GOLD,6,.06)
            elif not i:
                m.rope([point(face,a,t) for t in steps],.175,GOLD,4)
    m.lathe((x,0,15.55),[(.72,-.36),(.65,.05),(.41,.2),(.56,.55),(.19,.93),(.08,1.17)],GOLD,12)
    m.beam((x,0,16.4),(x,0,19.64),.105,CYPRESS,6)
    m.beam((x,0,19.4),(x,0,20.07),.245,GILT,6,.025)
    # Split-tailed pennants catch the same breeze as the site ribbons.
    def flag(t,v):
        end = t*4.98
        notch = max(0, (t-.5)*2.56)*(1-abs(v))
        return (x+end-notch,.39*sin(end*1.64),18.37+v*.94+.31*sin(end)-.38*t),(40,t)
    for i in range(n):
        for a,b in zip((-1,-.81,0,.81),(-.81,0,.81,1)):
            pts,uvs = zip(flag(i/n,a),flag((i+1)/n,a),flag((i+1)/n,b),flag(i/n,b))
            m.quad(*pts,GILT if abs(a+b)>1 else 0xc04326,uvs)


def tower(m,x):
    masonry(m,x,6.13,6.59,8.99)
    for z,w,d,h,c in ((.39,6.72,7.26,1.37,GRANITE),(1.16,6.61,7.12,.31,CAP),
                      (8.33,6.65,7.04,.33,CAP),(8.99,6.93,7.4,.61,GRANITE),
                      (9.39,7.14,7.59,.28,CAP),(10.69,4.77,5.09,2.4,SHADOW),
                      (9.93,6.16,6.16,.86,MADDER),(11.91,6.64,6.64,.58,CYPRESS)):
        m.box((x,0,z),(w,d,h),c)
    for s in (-1,1):
        banner(m,x,s)
        for dx,dy in ((s,-1),(s,0),(s,1),(0,s)):
            px,py = x+dx*2.76,dy*2.76
            m.beam((px,py,9.72),(px,py,11.96),.26,RED,8 if m.fine else 4)
            if m.fine:
                for z in (10.42,11.51):
                    m.box((px,py,z),(.63,.63,.18),GOLD)
        if m.fine:
            # Recesses face the wing walk, under the overhanging gallery.
            for y in (-1.73,0,1.73):
                m.box((x+s*3.16,y,7.21),(.17,.36,1.47),SHADOW)
                m.box((x+s*3.21,y,7.94),(.36,.96,.19),CAP)
            for j in range(-2,3):
                for dx,dy in ((s*3.15,j*1.23),(j*1.23,s*3.15)):
                    m.box((x+dx,dy,8.64),(.71,.71,.38),STONE)
    roof(m,x)


def wing(m,s):
    u = m.rng.uniform
    masonry(m,s*14.13,7.72,3.88,5.76)
    m.box((s*14.13,0,5.84),(7.72,4.45,.46),CAP)
    if m.fine:
        for j in range(8):
            m.box((s*(11.04+.92*j),0,6.09),(.88,2.81,.13),shade(STONE,m.rng.uniform(.83,1.11)))
    for sy in (-1,1):
        m.box((s*14.13,sy*1.75,6.23),(7.72,.77,.51),STONE)
        for j in range(4):
            x = s*(11.86+1.84*j)
            m.box((x,sy*1.75,6.81),(1.09,.78,.75),CAP)
            if j%2==0:
                m.box((x,sy*2.14,1.71),(1.24,1.93,5.45),GRANITE)
                m.box((x,sy*2.14,4.53),(1.48,2.16,.36),CAP)
                m.box((x,sy*2.14,4.96),(.97,1.39,.56),STONE)
        for j in range(12 if m.fine else 4):
            r = u(.24,.73) if j>=4 else u(.7,1.56)
            m.rock((s*u(11,17),sy*u(2.1,3.73),.12*r),(r,r*.75,r*.83),
                   shade(GRANITE,u(.74,1.1)),u(0,pi),6)
        if m.fine:
            for j in range(20):
                x,y = s*u(4.25,15.2),sy*u(3.65,4.83)
                r = u(.12,.43)
                m.rock((x,y,.12*r),(r,r*.76,r*.71),shade(STONE,u(.56,1.13)),u(0,pi),4)
                for k in range(7):
                    dx,dy = cos(k*2.4),sin(k*2.4)
                    px,py = x+r*.68*dx,y+r*.68*dy
                    m.tri((px-.04*dy,py+.04*dx,-.05),(px+.04*dy,py-.04*dx,-.05),
                          (px+.19*dx,py+.19*dy,u(.24,.64)),shade(0x90914d,u(.66,1.28)))


def abutments(m):
    # Split bedrock continuing underneath the last course of masonry. Leave
    # the worn centre clear on both faces of the doors.
    u = m.rng.uniform
    for s in (-1,1):
        for j in (-1,1):
            for i in range(5):
                x = s*(19.5-i*.96+u(-.5,.5))
                y = j*(1.45+i*1.15+u(-.46,.46))
                h = (7.6-i*1.43)*u(.8,1.13)
                m.rock((x,y,h*.23),(u(1.7,3.2),u(1.5,2.8),h),
                       shade(0x737c87,u(.84,1.2)),s*j*.7,7)
            if not m.fine:
                continue
            for _ in range(25):
                x,y = s*u(10,17),j*u(4.8,9.2)
                r = u(.17,.95)
                m.rock((x,y,r*.14),(r,.74*r,.88*r),shade(0x898d87,u(.72,1.15)),u(-pi,pi),5)
            for _ in range(26):
                x,y = s*u(4.9,11.5),j*u(4.4,11.9)
                for k in range(9):
                    a = k*2.4
                    dx,dy = cos(a),sin(a)
                    px,py = x+.24*dx,y+.24*dy
                    m.tri((px-.06*dy,py+.06*dx,-.06),(px+.06*dy,py-.06*dx,-.06),
                          (px+.22*dx,py+.22*dy,u(.17,.69)),shade(0xb2a057,u(.72,1.21)))
            for _ in range(24):
                x,y = s*u(3.8,8.7),j*u(4.3,11.9)
                r = u(.07,.31)
                m.rock((x,y,0),(r,.77*r,.48*r),shade(STONE,u(.63,1.09)),u(-pi,pi),5)


def build(fine=True):
    m = Mesh(fine)
    portal(m)
    for s in (-1,1):
        wing(m,s)
        tower(m,s*7.95)
    abutments(m)
    return m
