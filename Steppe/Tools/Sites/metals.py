"""Ironstone adit and alluvial wash. Model axes are east, north, up."""
from math import cos, sin, tau, pi, sqrt, hypot
from mesh import shade, add

OAK, LARCH, CHESNUT = 0x734125, 0xb5733b, 0x98572e
IRON, TIN, ROPE = 0x32343a, 0x7c8484, 0xcea66b
RUST = (0xb7522e, 0xcc642e, 0x873423, 0xe68c47, 0x583c35)
SLATE = (0x594e4a, 0x56575b, 0x3f444a, 0x675959, 0x80736a)
GRAVEL = (0x8e8072, 0x9b8569, 0x745846, 0xcdab78, 0x737874)
GOLD = (0xffba1a, 0xe99a14, 0xffd243, 0xf5c548, 0xffdf74)


def _apron(m, soil):
    # An irregular brow of excavated earth, fading into chips on the low side.
    n = 44 if m.fine else 22
    contour = []
    for i in range(n):
        a = tau*i/n
        k = 1+.04*sin(7*a)+.038*sin(4*a+.9)+.026*sin(13*a)
        contour.append((4.58*k*cos(a),4.08*k*sin(a)))
    for fraction,z in ((1.05,-.31),(1,.02),(.9,.109),(.63,.118)):
        row = [(x*fraction,y*fraction,z+.011*sin(j*7.23)) for j,(x,y) in enumerate(contour)]
        if fraction<1.05:
            for j in range(n):
                m.quad(prev[j-1],prev[j],row[j],row[j-1],shade(soil,.96+.062*cos(j*1.4)))
        prev = row
    for j in range(n):
        m.tri(prev[j-1],prev[j],(0,0,.12),soil)


def _scrub(m, water):
    u = m.rng.uniform
    for i in range(62 if water else 40):
        a = u(0,tau)
        x,y = 4.3*cos(a),3.9*sin(a)
        if water and abs(x-1.45)<1.4 and y<0:
            continue
        for j in range(9):
            t = j*2.4
            k = u(.1,.24)
            p = (x+k*cos(t),y+k*sin(t),-.03)
            q = add(p,(.1*sin(t),-.1*cos(t),0))
            b = u(.32,.96) if water else u(.22,.51)
            tip = add(p,(k*cos(t),k*sin(t),b))
            c = m.rng.choice((0x607733,0x959846,0xa5b259) if water else (0x776630,0xb3985e))
            m.tri(p,q,tip,c)
            if water and j==0:
                m.beam(tip,add(tip,(.03,0,.23)),.043,0x995126,5)
    for i in range(95):
        a = u(0,tau)
        x,y = u(3.7,4.92)*cos(a),u(3.38,4.36)*sin(a)
        if water and abs(x-1.46)<1.16 and y<0:
            continue
        r = u(.062,.218)
        m.rock((x,y,.071),(r,.77*r,.55*r),m.rng.choice(GRAVEL if water else SLATE),a,5)


def _pile(m,x,y,z,r,palette,amount=38):
    for i in range(amount if m.fine else 8):
        a = i*2.4
        t = sqrt((i+.5)/amount) if m.fine else sqrt((i+.5)/8)
        d = r*m.rng.uniform(.16,.29)*(1 if m.fine else 1.88)
        m.rock((x+t*r*cos(a),y+.85*t*r*sin(a),z+.48*r*(1-t*t)),
               (d,.77*d,d*.82),palette[i%len(palette)],a,5 if m.fine else 4)


def _crag(m,x,y,w,h,dy,vein=(0x993819,0xe37030,0xb64922,0xc65128)):
    # Broad split faces with a continuous vein that follows their fractures.
    n = 10 if m.fine else 6
    rim = []
    for i in range(n):
        a = tau*(i+.13*sin(5*i))/n
        rim.append((cos(a)*(1+.11*sin(7*i)),sin(a)*(.85+.09*cos(3*i)),.073*sin(i*2.32)))
    rows = [(-.045,1.09),(.33,1),(.56,.87),(.605,.89),(.654,.89),(.712,.84),(.91,.68),(1,.48)]
    if not m.fine:
        rows = [(-.045,1.09),(.56,.87),(.69,.85),(.92,.65),(1,.46)]
    for k,(v,s) in enumerate(rows):
        row = []
        for j,(u,b,lip) in enumerate(rim):
            lean = s+.05*sin(1.6*j+k*.64)
            height = h*(v+v*(lip+u*.078+b*.061)+.019*sin(k+j))
            row.append((x+w*(u*lean+.19*v),y+w*(b*lean+dy*v),height))
        if k:
            for j in range(n):
                if k in ((3,4,5) if m.fine else (2,)):
                    color = vein[k-3] if m.fine else vein[3]
                else:
                    color = SLATE[(j+k//2)%len(SLATE)]
                m.quad(prev[j-1],prev[j],row[j],row[j-1],shade(color,.95+.13*sin(3.61*j)))
        prev = row
    for j in range(n):
        m.tri(row[j-1],row[j],(x+w*.19,y+w*dy,h*1.04),SLATE[j%5])


def _portal(m):
    # Gallery recedes into two dark jambs, with a shallow shed over the mouth.
    m.box((-.7,.33,1.43),(2.36,.35,2.72),0x171418)
    m.box((-.7,-.19,.14),(2.26,1.16,.06),0x34201a)
    for s in (-1,1):
        x = -.7+1.23*s
        m.box((x,-.17,1.37),(.35,1.03,2.69),OAK)
        m.beam((x,-.87,-.14),(x-s*.1,-.87,2.82),.212,LARCH,8)
        m.beam((x,-.94,1.55),(x-s*.81,-.94,2.65),.122,CHESNUT,6)
        if m.fine:
            for z in (.32,2.33,2.65):
                for i in range(4):
                    p = (x-s*.1*z/2.82,-.87,z+i*.047)
                    m.beam(p,add(p,(0,0,.043)),.23,IRON if z<1 else ROPE,10)
            for j in range(9):
                m.box((x-s*.24,-.23,.24+.27*j),(.15,.97,.243),shade(OAK,.71+.3*sin(j)))
    m.beam((-2.43,-.9,2.66),(1.03,-.9,2.66),.219,LARCH,10)
    for j in range(12 if m.fine else 5):
        width = 3.33/(12 if m.fine else 5)
        x = -.7-1.665+(j+.5)*width
        m.box((x,-.38,2.906),(.98*width,1.42+.08*cos(2*j),.148),shade(CHESNUT,1+.17*cos(j*2)))
        if m.fine:
            m.beam((x,-.92,2.97),(x,-.92,3.01),.046,IRON,6)
    if m.fine:
        for s in (-1,1):
            x = -.7+1.54*s
            m.beam((x,-.85,0),(x,-.85,2.7),.061,0x663724,6)
            for k in range(2):
                m.ribbon([(x+.47*t,-.99+.13*sin(t*5+k),2.64-t*(.76+.21*k)) for t in (0,.27,.6,.84,1)],
                         .193,0x982d1f if k else 0xe78835)


def _cart(m):
    x,y = -.7,-2.61
    for i in range(10 if m.fine else 5):
        m.box((x,-.17-i*(.428 if m.fine else .91),.155),(1.9,.22,.13),shade(OAK,.96+.09*sin(i)))
    for s in (-1,1):
        m.box((x+s*.59,-2.04,.257),(.127,4.16,.13),TIN)
    carriage = len(m.triangles)  # City animation leaves the rails fixed.
    m.box((x,y,.81),(1.26,1.5,.21),OAK)
    for k in range(3):
        z = .98+k*.2
        for s in (-1,1):
            m.box((x+s*(.59+k*.05),y,z),(.1,1.43+.1*k,.188),shade(LARCH,1-.076*k))
            m.box((x,y+s*(.69+k*.05),z),(1.1+.1*k,.113,.188),shade(CHESNUT,.86+.17*k))
    for s in (-1,1):
        for j in (-1,1):
            xx, yy = x+.61*s, y+.53*j
            m.beam((xx-.15,yy,.56),(xx+.15,yy,.56),.295,IRON,12 if m.fine else 6)
            if m.fine:
                m.beam((xx,yy,.56),(xx+s*.18,yy,.56),.215,0x8b725a,10)
                m.beam((xx,yy,.56),(xx+s*.23,yy,.56),.104,IRON,8)
                m.beam((xx+s*.01,yy,.85),(xx+s*.15,yy,1.5),.068,IRON,6)
                m.box((xx-.1*s,y+j*.862,1.24),(.089,.043,.59),IRON)
    m.box((x,y,1.17),(1.14,1.32,.42),0x4e3229)
    _pile(m,x,y,1.36,.645,RUST,42)
    return carriage


def _hoist(m):
    # Timber trestle, raised drum, hanging ore bucket.
    x,y = 2.61,-.36
    for s in (-1,1):
        u = x+.87*s
        for j in (-1,1):
            m.beam((u+s*.18,y+j*.96,-.08),(u,y,4.38),.13,LARCH,7)
        m.beam((u,y-.51,2.26),(u,y+.51,2.26),.114,CHESNUT,6)
    m.beam((x-1.31,y,4.38),(x+1.31,y,4.38),.164,CHESNUT,8)
    for i in range(4):
        m.box((x,y+(i-1.5)*.35,2.48),(2.16,.33,.122),shade(OAK,1+i*.08))
    m.beam((x-.62,y,4.04),(x+.62,y,4.04),.319,ROPE,10)
    for s in (-1,1):
        u = x+s*.61
        m.beam((u,y,4.04),(u+s*.11,y,4.04),.451,IRON,12)
        if m.fine:
            m.beam((u,y,4.04),(u+s*.136,y,4.04),.39,CHESNUT,16)
    if m.fine:
        for j in range(14):
            q = (x-.56+j*.084,y,4.04)
            m.beam(q,add(q,(.068,0,0)),.342,0xb48859,12)
        for k in range(8):
            m.box((x-1.19,y-.96+.069*k,.42+k*.288),(.58,.092,.112),LARCH)
        for s in (-1,1):
            m.beam((x-1.19+s*.264,y-1.05,.11),(x-1.19+s*.264,y-.26,3.18),.063,OAK,6)
    m.beam((x,y-.33,4.12),(x,y-1.13,3.24),.062,ROPE,5)
    m.beam((x,y,3.21),(x,y-1.26,3.21),.117,CHESNUT,6)
    bucket = len(m.triangles)  # Include cable down to the handle.
    m.beam((x,y-1.13,3.24),(x,y-1.13,1.75),.047,ROPE,5)
    for s in (-1,1):
        m.beam((x,y-1.13,1.76),(x+.38*s,y-1.13,1.29),.04,IRON,5)
    m.lathe((x,y-1.13,.63),[(.31,0),(.46,.69),(.38,.69),(.32,.49)],LARCH,12 if m.fine else 7)
    m.beam((x,y-1.13,.63),(x,y-1.13,1.12),.31,OAK,12 if m.fine else 7)
    if m.fine:
        for z,r in ((.71,.35),(1.17,.461)):
            m.lathe((x,y-1.13,z),[(r,0),(r,.073)],IRON,14)
        _pile(m,x,y-1.13,1.16,.34,RUST,13)
    return bucket


def iron(m):
    _apron(m,0x7b5542)
    for x,y,w,h in [(-3.18,.62,1.24,2.6),(-2.39,1.89,1.64,3.52),(-.65,1.91,1.76,4.62),
                    (.98,1.82,1.56,3.82),(2.69,1.56,1.26,2.82),(-2.85,-.98,.93,1.68)]:
        _crag(m,x,y,w,h,.12)
    _portal(m)
    _cart(m)
    _hoist(m)
    _pile(m,-2.76,-2.26,.127,.99,RUST,63)
    _pile(m,1.67,-2.72,.125,.84,RUST,50)
    if m.fine:
        for j in range(40):
            a = tau*j/40
            x,y = 3.95*cos(a),3.23*sin(a)
            if y<0 and -2<x<.57:
                continue
            d = m.rng.uniform(.2,.61)
            m.rock((x,y,.13),(d,d*.74,d*.97),m.rng.choice(SLATE),a,7)
        for j in range(13):
            a = j*2.4
            m.rock((-.61+cos(a)*.49,2.18+sin(a)*.39,4.71),(.29,.22,.23),RUST[j%5],a,6)
        _scrub(m,False)


def _pool(m):
    # Meandering tail race below the sluice, banked with river cobbles.
    u = m.rng.uniform
    n = 30 if m.fine else 12
    for i in range(n+1):
        t = i/n
        y = -.12-3.86*t
        x = .74-.71*sin(tau*t+.2)
        w = min(.96+.53*sin(pi*t)+.26*sin(4*pi*t),.33+5*(1-t))
        row = [(x+w*k,y,.214-.04*t) for k in (-1,-.81,-.45,.25,.74,1)]
        if i:
            for j,c in enumerate((0x91dcca,0x49b6b4,0x238496,0x359eaa,0x9de2c8)):
                m.quad(prev[j],row[j],row[j+1],prev[j+1],c,[(50,.29)]*4)
        prev = row
        for s in (-1,1):
            r = u(.13,.39) if m.fine else .35
            m.rock((x+s*w,y,.13),(r,r*1.26,r*.79),m.rng.choice(GRAVEL),i,6 if m.fine else 4)
            if m.fine and i%3==1:
                _pile(m,x+s*(w-.09),y,.215,.19,GOLD,8)
    if m.fine:
        for j in range(28):
            a = j*2.4
            m.rock((.28+.68*cos(a),-1.19+.44*sin(a),.21),(.16,.13,.13),0xd4f0db,a,5)


def _sluice(m):
    # The trough drains south-west from its spring on a raised trestle.
    def p(s,t,z):
        return (1.66+s-1.39*t,3.24-.39*s-4.02*t,2.54-1.78*t+z)
    for s in (-1,1):
        l = .84*s
        for t in (.06,.48,.93):
            x,y,h = p(l,t,.26)
            m.beam((x,y,-.08),(x,y,h),.136,LARCH,7)
            if m.fine:
                m.beam((x,y,h-.29),(x,y,h-.13),.15,ROPE,7)
        for h in (-.28,0,.2):
            m.beam(p(l,0,h),p(l,1,h),.161,CHESNUT if h<=0 else LARCH,6)
        if m.fine:
            m.beam(p(l,.49,-.25),p(l,.04,-2.4),.1,CHESNUT,6)
    for t in (.08,.48,.93):
        m.beam(p(-1.02,t,-.32),p(1.02,t,-.32),.119,OAK,6)
    m.quad(p(-.85,0,-.23),p(-.85,1,-.23),p(.85,1,-.23),p(.85,0,-.23),OAK)
    for i in range(11):
        t = .038+.09*i
        m.beam(p(-.78,t,.021),p(.78,t,.021),.068,OAK,5)
        if m.fine:
            for j in range(6):
                r = m.rng.uniform(.048,.118)
                m.rock(p(m.rng.uniform(-.69,.69),t-.019,.081),(r,r*.8,r*.63),
                       GOLD[(i+j)%5] if j%2 else GRAVEL[(i+j)%5],j,5)
    n = 16 if m.fine else 6
    for i in range(n):
        a = -.78+1.56*i/n
        b = -.78+1.56*(i+1)/n
        c = (0x69cace,0xa8e2da,0x48abad,0x3098ae)[i%4]
        m.quad(p(a,0,0),p(a,1,0),p(b,1,0),p(b,0,0),c,[(51,.19)]*4)
        s = .028*sin(i*6.9)
        for j in range(6):
            def fall(x,t):
                return p(x,1+t*.094,s*t-.48*t*t)
            m.quad(fall(a,j/6),fall(a,(j+1)/6),fall(b,(j+1)/6),fall(b,j/6),c,[(51,.1)]*4)


def _wheel(m):
    # Two iron-bound felloes and projecting scoops on the high side of the race.
    x,y,z = 2.66,1.19,1.98
    def p(a,r,v):
        return (x+v*.9+r*.43*cos(a),y-v*.43+r*.9*cos(a),z+r*sin(a))
    for s in (-1,1):
        q = p(0,0,s*.64)
        for j in (-1,1):
            m.beam(add(q,(j*.28,j*.76,-2)),q,.14,CHESNUT,6)
    m.beam(p(0,0,-.87),p(0,0,.87),.192,IRON,9)
    m.beam(p(0,0,-.53),p(0,0,.53),.29,LARCH,9)
    n = 16 if m.fine else 8
    for i in range(n):
        a,b = tau*i/n,tau*(i+1)/n
        if i%2==0:
            m.beam(p(a,0,0),p(a,1.46,0),.098,CHESNUT,5)
        for s in (-.39,.39):
            m.beam(p(a,1.34,s),p(b,1.34,s),.133,LARCH,5)
            if m.fine:
                m.beam(p(a,1.46,s),p(b,1.46,s),.052,IRON,5)
        m.quad(p(a,1.31,-.47),p(a,1.31,.47),p(a+.053,1.66,.47),p(a+.053,1.66,-.47),
               LARCH if i%2 else CHESNUT)


def _canopy(m):
    # Indigo dyed canvas, ochre braid and a scalloped edge on the sorting shelter.
    x,y = -2.04,1.51
    for s in (-1,1):
        m.beam((x,y+s*1.12,0),(x,y+s*1.12,3.14),.106,CHESNUT,7)
        for j in (-1,1):
            m.beam((x+1.35*s,y+j,0),(x+1.35*s,y+j,2.14),.103,LARCH,6)
        n = 12 if m.fine else 6
        def p(t,z):
            return (x+1.52*s*z,y+2.62*(t-.5),3.06-1.04*z-.22*sin(pi*z)-.14*sin(t*pi))
        for j in range(n):
            t,u = j/n,(j+1)/n
            last = 0
            for b,c in ((.08,0xe9a636),(.68,0x185a79),(.74,0xf5c450),(.94,0x123f52),(1,0xe2a43a)):
                m.quad(p(t,last),p(t,b),p(u,b),p(u,last),0xe8cd9b if j in (0,n-1) else c)
                last = b
            m.tri(p(t,1),p(u,1),add(p((t+u)/2,1),(0,0,-.29)),0xd09a43)
            if m.fine and 0<j<n-1:
                m.quad(add(p(t,.49),(0,0,.055)),add(p((t+u)/2,.64),(0,0,.055)),
                       add(p(u,.49),(0,0,.055)),add(p((t+u)/2,.34),(0,0,.055)),0xffcc56)
        if m.fine:
            m.rope([p(.03,k/8) for k in range(9)],.06,ROPE,5)
            m.ribbon([add(p(.12,1),(.45*t,-.41*t, -.79*t+.07*sin(t*7))) for t in (0,.23,.42,.6,.79,1)],.19,0xb54c2e)
    m.beam((x,y-1.42,3.04),(x,y+1.35,3.04),.087,OAK,6)
    m.box((x,y,.34),(2.41,1.76,.61),OAK)


def _pan(m,x,y,r):
    n = 24 if m.fine else 8
    m.lathe((x,y,.1),[(.56*r,0),(.97*r,.32),(r,.46),(.88*r,.46),(.68*r,.23)],0xd9902c,n)
    m.beam((x,y,.11),(x,y,.34),.68*r,0x49382a,n)
    m.lathe((x,y,.1),[(1.003*r,.42),(1.014*r,.47),(.89*r,.47)],0xffda76,n)
    _pile(m,x,y,.36,r*.76,GOLD,40)


def gold(m):
    _apron(m,0xb28c58)
    for i,(x,y,h,r) in enumerate(((1.17,3.15,2.67,1.15),(2.46,2.39,2.43,1.23),
                                  (.17,2.88,1.67,1.02),(3.36,1.82,1.02,.81))):
        m.rock((x,y,h*.41),(r,r,h*.64),GRAVEL[i],i,9 if m.fine else 5)
        if m.fine:
            _pile(m,x,y,h*.91,r*.44,GOLD,15)
    _pool(m)
    _sluice(m)
    _wheel(m)
    _canopy(m)
    _pan(m,-2.66,-1.19,1.01)
    _pan(m,-1.73,-2.83,.78)
    _pan(m,3.04,-1.23,.76)
    if m.fine:
        for x,y in ((-3.69,.04),(-.72,-3.28),(3.55,-.2)):
            m.lathe((x,y,.095),[(.32,0),(.46,.43),(.39,.71),(.11,.87),(.23,1.06)],0xdfbd83,11)
            m.beam((x,y,.89),(x,y,1),.167,OAK,9)
        for s in (-1,1):
            for j in range(12):
                r = m.rng.uniform(.067,.19)
                m.rock((s*3.53+.29*sin(j*2),-1.86+.76*cos(j*2),.16),(r,r,.89*r),GOLD[j%5],j,6)
        _scrub(m,True)
