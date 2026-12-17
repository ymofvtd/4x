"""The ancestral pair, the lake and the burial valley. Dimensions are in metres."""
from math import cos, hypot, sin, tau


def _shade(rgb, factor):
    return tuple(min(255, int((rgb >> shift & 255) * factor)) for shift in (16, 8, 0))


def _polar(x, y, r, a, z):
    return (x + r*cos(a), y + r*sin(a), z)


def _effigy(m, x, y, z, angle, scale, wolf=False):
    """A single cast figure. Sweep elliptical sections along each anatomical contour."""
    def pt(u, v, w):
        return (x+scale*(u*cos(angle)-v*sin(angle)), y+scale*(u*sin(angle)+v*cos(angle)), z+scale*w)

    def cast(offset, sections, color, n=12):
        n = n if m.fine else 6
        previous = []
        for i, (u, w, breadth, depth) in enumerate(sections):
            start, end = sections[max(i-1, 0)], sections[min(i+1, len(sections)-1)]
            dx, dz = end[0]-start[0], end[1]-start[1]
            norm = hypot(dx, dz)
            row = []
            for j in range(n):
                a = tau*j/n
                h = sin(a)*depth/norm
                row.append(pt(u-h*dz, offset+breadth*cos(a), w+h*dx))
            if i:
                for j in range(n):
                    c = color if isinstance(color, int) else color[j*len(color)//n]
                    m.quad(previous[j-1], previous[j], row[j], row[j-1], c)
            if i in (0, len(sections)-1):
                for j in range(n):
                    a, b = row[j-1], row[j]
                    if i==0:
                        a, b = b, a
                    m.tri(pt(u, offset, w), a, b, color if isinstance(color, int) else color[0])
            previous = row

    metal, light, dark = (0x366883, 0x7aafa9, 0x182f42) if wolf else (0xbd7431, 0xf0c689, 0x754523)
    gold = 0xebba69
    coat = (metal, light, light, metal, metal, dark, dark, metal)
    if wolf:
        cast(0, [(-2.11,2.2,.17,.27),(-1.93,2.25,.43,.59),(-1.54,2.3,.57,.75),
                 (-.96,2.35,.47,.59),(-.3,2.27,.54,.71),(.46,2.26,.68,.96),
                 (.96,2.21,.59,.85),(1.32,2.24,.39,.63),(1.49,2.38,.13,.28)], coat, 16)
        cast(0, [(.25,2.37,.47,.65),(.66,2.71,.7,.9),(1.04,3.23,.57,.77),
                 (1.37,3.69,.43,.54),(1.49,4.03,.32,.33)], coat)
        cast(0, [(1.26,3.55,.32,.32),(1.49,3.93,.49,.55),(1.75,4.19,.47,.52),
                 (1.86,4.44,.32,.36),(2,4.53,.25,.25),(2.38,4.96,.18,.17)], coat)
        cast(0, [(1.96,4.07,.23,.25),(2.27,4.23,.21,.13),(2.55,4.56,.13,.07)], light, 8)
        cast(0, [(2.28,4.85,.17,.16),(2.41,4.99,.2,.15),(2.5,5.03,.14,.10)], dark)
        cast(0, [(-1.87,2.55,.18,.18),(-2.29,2.27,.31,.36),(-2.56,1.83,.36,.43),
                 (-2.79,1.3,.35,.47),(-3.22,.91,.26,.36),(-3.7,.79,.16,.21),(-4.07,.94,.01,.02)], coat)
    else:
        cast(0, [(-1.94,2.26,.19,.29),(-1.72,2.36,.46,.65),(-1.22,2.4,.53,.74),
                 (-.55,2.4,.5,.67),(.26,2.34,.55,.71),(.83,2.36,.46,.72),
                 (1.1,2.44,.36,.55),(1.28,2.47,.16,.31)], coat, 16)
        cast(0, [(.66,2.45,.46,.54),(1.07,2.94,.41,.55),(1.31,3.53,.32,.39),
                 (1.36,4.15,.24,.29),(1.5,4.54,.25,.29)], coat)
        cast(0, [(1.23,4.6,.17,.18),(1.49,4.66,.33,.4),(1.79,4.62,.32,.39),
                 (2.03,4.54,.24,.24),(2.4,4.37,.17,.15)], coat)
        cast(0, [(2.37,4.4,.18,.14),(2.47,4.38,.13,.12)], dark)
        cast(0, [(-1.68,2.82,.11,.13),(-1.98,2.58,.16,.19),(-2.08,2.13,.04,.08)], light)

    for side in (-1,1):
        stagger = side*.19
        px, ox = .94+stagger, -1.92-stagger
        t = .096 if wolf else .068
        cast(.34*side, [(.58,2.82,.16,.28),(.78,2.38,.31,.39),(.63,1.69,.19,.21),
                        (px,1.02,t,t*1.3),(px,.8,t*1.25,t*1.37),(px,.3,t,t),
                        (px+.09,.12,t*1.2,t*1.24)], metal, 8)
        cast(.3*side, [(-1.64,2.78,.22,.23),(-1.5,2.26,.33,.49),(-1.3,1.68,.26,.32),
                       (-1.58,1.3,.14,.21),(ox,.92,t*1.33,t*1.5),(ox+.08,.35,t,t),
                       (ox+.14,.13,t,t*1.2)], metal, 8)
        for ax in (px, ox+.06):
            cast(.32*side, [(ax-.05,.13,t,.1),(ax+.08,.12,t*1.68,.15),
                            (ax+.24,.09,t*1.73,.114),(ax+.36,.07,t,.06)], dark, 8)
        if wolf:
            cast(.29*side, [(1.6,4.13,.2,.25),(1.29,4.34,.16,.21),(1,4.67,.015,.02)], metal)
            eye = 1.72,.46*side,4.27
            if m.fine:
                for j in range(5):
                    u, w = 1.36-j*.26, 3.8-j*.32
                    cast(.33*side, [(u+.26,w,.17,.19),(u-.03,w-.02,.23,.25),
                                    (u-.43,w-.23,.024,.02)], metal if j%2 else light, 6)
        else:
            cast(.24*side, [(1.61,4.72,.1,.11),(1.37,5.11,.17,.24),(1.01,5.4,.018,.035)], metal)
            eye = 1.81,.313*side,4.71
            if m.fine:
                for j in range(12):
                    m.rock(pt(-1.5+j*.16, side*.494, 2.52+.19*(j%2)), (scale*.06,)*3, 0xf8d99c, n=5)
        m.rock(pt(*eye), (scale*.087,)*3, dark, n=7)
        if m.fine:
            m.rock(pt(eye[0]+.025,eye[1]*1.14,eye[2]+.025), (scale*.041,)*3, gold, n=5)
    # Paired collars make the shared origin of the two effigies visible from above.
    for j in range(2):
        a, b, r, d = (1.27,3.57,.52,.64) if wolf else (1.33,3.73,.32,.36)
        m.rope([pt(a+cos(t)*d, r*sin(t), b+.16*j-cos(t)*d*(.64 if wolf else .2))
                for t in [tau*i/16 for i in range(17)]], .088, gold)


def _sedge(m, x, y, z, h=1, bloom=False):
    u = m.rng.uniform
    for j in range(12 if m.fine else 4):
        a = u(0, tau)
        c = m.rng.choice((0x4d653b,0x708343,0x9c964f,0x96a350))
        base = _polar(x,y,u(0,.38),a,z-.28)
        p, q = [_polar(*base[:2], .105*h, a+t, base[2]) for t in (-1.4,1.4)]
        tip = _polar(*base[:2],u(.28,.75)*h,a,z+u(.42,1.24)*h)
        m.tri(p,q,tip,c)
        if bloom and m.fine and j%4==0:
            m.rock(tip,(.13,.12,.17),m.rng.choice((0xe2e5d8,0xafa9e7,0x8873cd)),n=4)


def _scarves(m, p, size=1):
    for j in range(4 if m.fine else 2):
        m.ribbon([(p[0]+size*(.5*t+.19*sin(6*t+j)+.38*j*t),
                   p[1]+size*(.27*sin(9*t+j)+t*.12*j),p[2]-t*size*(1.88+.39*j))
                  for t in [i/8 for i in range(9)]],.29*size,
                 (0x0a5aad,0x4cb8c8,0xe2e7dc,0x1b8bd0)[j])


def _birch(m, x, y, h, lean):
    """Split trunks, narrow drooping boughs and bunches of leaves."""
    u = m.rng.uniform
    bark = 0xb8ad8d
    for side in (-1,1):
        crown = (x+lean+side*1.47, y+side*1.1, h*(.94+.08*side))
        mid = (x+lean*.3+.3*side, y-.24*side, h*.34)
        m.beam((x,y,-.34),mid,.49,bark,8,.32)
        m.beam(mid,crown,.32,bark,7,.075)
        for j in range(10 if m.fine else 5):
            a = j*2.4+side
            t = .17+.074*j
            pivot = tuple(v+(w-v)*t for v,w in zip(mid,crown))
            elbow = _polar(*pivot[:2], 1.26, a,pivot[2]+1.3)
            tip = _polar(*pivot[:2],u(1.78,3.18),a,pivot[2]+u(1.47,2.64))
            m.beam(pivot,elbow,.14,0x7e735a,6,.1)
            m.beam(elbow,tip,.1,bark,5,.04)
            if j==0:
                _scarves(m,tip,1.4)
            for k in range(6 if m.fine else 2):
                b = u(0,tau)
                leaf = _polar(*tip[:2],u(.13,1.45),b,tip[2]+u(-.59,.18))
                radius = u(.67,1.23) if m.fine else 1.46
                c = m.rng.choice((0x506735,0x748443,0x819348,0x668632,0xa1a44b))
                m.rock(leaf,(radius,radius*.72,radius*.52),c,b,5)
                if m.fine:
                    for k in range(19):
                        p = _polar(*leaf[:2],u(.08,.9)*radius,k*2.4,leaf[2]+u(-.26,.49))
                        q = _polar(*p[:2],.43,k*2.4+1.4,p[2]+.11)
                        tip = _polar(*p[:2],u(.38,.95),k*2.4,p[2]-u(.32,1.51))
                        m.tri(p,q,tip,c)


def _pool(m, lake):
    """Irregular, shallow shelf around the clear central water."""
    rx, ry, cy, z = (13.4,10.55,0,.58) if lake else (8.78,6.27,-3.1,.72)
    u = m.rng.uniform

    def at(a, d, h):
        r = d*(1+(.063*sin(a*5)+.042*cos(a*3)+.041*sin(a*9)+.02*sin(a*19))*(d if lake else 1))
        return (rx*cos(a)*r, cy+ry*sin(a)*r,h)

    n = 96 if m.fine else 44
    previous = []
    hues = ((.19,0x112e51),(.28,0x154461),(.54,0x146d8c),(.65,0x43b6b8),(.71,0x248c9e),
            (.9,0x67c3bf),(1,0xc4dbbf)) if lake else ((.32,0x176672),(.62,0x239595),(.86,0x57bbaa),(1,0xc8dbaf))
    # Interpolate the mineral shelf colours between depth contours. The kit
    # stores one albedo per face, so retain extra contours at viewing distance.
    bands = [hues[0]]
    steps = 8 if m.fine else 3
    for (r0, c0), (r1, c1) in zip(hues,hues[1:]):
        for j in range(1,steps+1):
            t = j/steps
            color = tuple(round((c0>>s & 255)*(1-t)+(c1>>s & 255)*t) for s in (16,8,0))
            bands.append((r0+(r1-r0)*t,color))
    for d, color in bands:
        row = [at(i*tau/n,d,z) for i in range(n)]
        for j in range(n):
            if not previous:
                m.tri((0,cy,z),row[j-1],row[j],color,[(50,1)]*3)
            else:
                m.quad(previous[j-1],row[j-1],row[j],previous[j],color,[(50,1-d)]*4)
        previous = row
    for j in range(n):
        a = tau*j/n
        b = tau*(j-1)/n
        p, q = at(a,1,z+.21), at(b,1,z+.21)
        m.quad(at(b,.95,z-.12),at(a,.95,z-.12),p,q,0xc6c29f)
        m.quad(q,p,at(a,1.13,-.42),at(b,1.13,-.42),0x84785d)
        size = u(.64,1.64) if m.fine else 1.45
        m.rock(at(a,1,u(.08,.45)), (size,size*.77,size*.65),
               m.rng.choice((0x9c937e,0xa09785,0x797e76,0x67695e,0x869387)),a,6)
        if j%3==0:
            _sedge(m,*at(a,1.05,z*.76),u(.88,1.68),not lake)
        if m.fine:
            for _ in range(2):
                r = u(.09,.38)
                m.rock(at(a+u(-.1,.1),u(.83,1.2),z*.86),(r,r*.84,r*.64),0xb2b5a5,a,5)
    # Thin catches of light on short, broken arcs at the spring and the lake's 'pupil'.
    for j in range(26 if m.fine else 7):
        a = u(0,tau)
        d = u(.18,.82)
        for k in range(6):
            b = a+.043
            m.quad(at(a,d,z+.024),at(a,d+.006,z+.024),at(b,d+.006,z+.024),at(b,d,z+.024),
                   0x7bcbd2 if lake else 0xace2d1,[(50,.19)]*4)
            a = b


def _cascade(m):
    # Broken sheets of water over the stone lips, from the headwater down to the pool.
    for x,y,z,w,h in [(-2.6,6.2,6,2.38,2.53),(-2.15,3.97,3.5,3.6,1.39),(-1.69,2.3,2.14,4.9,1.5)]:
        m.rock((x,y,z*.45),(w*.9,1.66,z*.54),0x5c6963,n=10)
        for side in (-1,1):
            m.rock((x+w*.74*side,y,.48*z),(1.45,2.1,z*.65),0x81816d,n=8)
        count = 23 if m.fine else 8
        for i in range(count):
            fall = h*m.rng.uniform(1,1.1)
            xx = x+w*(i/count-.5)
            depth = m.rng.uniform(-.08,.08)
            line = [(xx+.57*t, y+depth-2.32*t, z-fall*t*t) for t in (0,.23,.5,.71,.87,1)]
            for a,b in zip(line,line[1:]):
                dx = 1.14*w/count
                col = m.rng.choice((0x61b8b5,0x93ceca,0xb8deda,0xddeadc))
                m.quad(a,b,(b[0]+dx,*b[1:]),(a[0]+dx,*a[1:]),col,[(51,.12)]*4)
            if m.fine:
                m.rock(line[-1],(.3,.31,.32),0xd4eee6,n=5)


def spring(m):
    _pool(m, False)
    _birch(m,-11.3,6.25,9.4,-1.66)
    _birch(m,6.62,10.6,7.9,1.7)
    for i in range(14):
        a = tau*i/14
        m.rock(_polar(-.3,7.8,4.42,a,.68),(2.25,2.38,2.28+1.82*sin(a)),0x757763,a)
    _cascade(m)
    m.rock((5.6,2.93,1.1),(5.32,3.1,1.52),0x978b72,n=12)
    m.lathe((5.62,2.82,2.11),[(3.53,-.35),(3.06,.68),(.001,.68)],0xb2a68e,12)
    _effigy(m,5.48,2.73,2.78,tau*.54,1.59)
    for _ in range(60 if m.fine else 17):
        a = m.rng.uniform(0,tau)
        _sedge(m,*_polar(0,-1,m.rng.uniform(11,15),a,0),m.rng.uniform(.6,1.47),True)


def lake(m):
    _pool(m, True)
    _birch(m,-10.5,8.36,9,-1)
    _birch(m,-14.01,3.25,7.2,.62)
    for j in range(7):
        x = j*1.66-.23
        h = 6.8+2.73*sin(j*.52)
        m.rock((x,10.87,.31),(1.68,1.42,1.17),0x717878)
        tip = (x+.47*cos(j),11.18,h)
        m.beam((x,10.95,-.3),tip,.15,0x6d4b35,8,.092)
        _scarves(m,tip,1.25)
    # The timber offering pier projects from the east bank. Leave the iris open.
    for side in (-1,1):
        m.beam((6.41,-2+1.27*side,.98),(16.93,-2+1.27*side,.98),.24,0x553a29)
        for i in range(4):
            x = 6.8+i*3.15
            m.beam((x,-2+side*1.73,-.32),(x,-2+side*1.73,2.3),.24,0x68472f)
            m.beam((x,-2+side*1.73,2.08),(x,-2+side*1.73,2.22),.255,0xb39461)
    for j in range(20):
        m.box((6.59+j*.53,-2,1.27),(.495,3.89+.16*sin(j*8),.23),_shade(0x976b46,m.rng.uniform(.87,1.12)))
    m.box((7.78,-2,1.68),(1.27,3.04,.63),0x593429)
    for j in range(3):
        m.lathe((7.78,j-3,2),[(.17,0),(.27,.11),(.4,.41),(.348,.43),(.01,.31)],0xe1bc79,16)
    for i in range(34):
        _sedge(m,*_polar(0,0,m.rng.uniform(14.7,17),i*2.34,0),1.33)


def wolf(m):
    u = m.rng.uniform
    basalt = (0x595a61,0x465260,0x73706b,0x565e62,0x71726d)
    # An open saddle between two spurs, lower at the front to reveal the climb.
    for side in (-1,1):
        for j in range(16 if m.fine else 8):
            y = -10.3+21.2*j/(15 if m.fine else 7)
            x = (7.2+u(-1,1.85)+.011*y*y)*side
            h = u(4,8)*(.8+.05*y)
            w = u(2.86,4.39)
            for i in range(3 if m.fine else 1):
                m.rock((x+i*.38*side,y+i*.16,h*(.21+i*.23)),
                       (w-i*.46,3.87-i*.52,h*(.69-.11*i)),m.rng.choice(basalt),side*.36,n=7)
        for j in range(120 if m.fine else 29):
            y = u(-13.5,13.5)
            x = side*u(2.72, min(14,(16**2-y*y)**.5))
            r = min(abs(x)*.32,u(.24,1.72))
            m.rock((x,y,.24*r),(r,r*.87,r*1.31),m.rng.choice(basalt),u(0,tau),n=6)
            if j%3==0:
                _sedge(m,x+side*.31,y+.19,0,u(.79,1.26))
    # Horizontal rock ledges support all four paws.
    for i in range(4):
        m.rock((-6.46,-1.96,1.22+i*1.98),(5.1-i*.35,4.61-i*.35,2.22),basalt[i],-.1,n=9)
    m.lathe((-6.6,-2,8),[(4.02,-1.5),(3.69,1.12),(.001,1.12)],0x8b8477,10)
    _effigy(m,-6.14,-2,9.12,-.27,1.79,True)
    # Scraps of blue silk on the ridgeline frame the throat of the pass.
    for i in range(4):
        x,y = 4.96+1.46*i, .44+2*i
        tip = (x+.32*i,y,8.32+i*1.54)
        m.beam((x,y,0),tip,.22,0x6b4d39,8,.13)
        _scarves(m,tip,1.6)
    for j in range(33 if m.fine else 19):
        y = -15+30*j/(32 if m.fine else 18)
        x = .51*cos(y*.28)
        w = u(1.42,2.45)
        m.rock((x,y,-.24+.67*cos(y*.1)),(w,.95,.38),m.rng.choice((0xb0a693,0x8d8779,0x9c9684)),u(-.15,.15),n=7)
    if m.fine:
        for side in (-1,1):
            for j in range(13):
                y = -12+j*2
                x = .51*cos(y*.28)+side*2.6
                for k in range(4):
                    r = u(.12,.46)
                    m.rock((x+u(-.3,.3),y+u(-.9,.9),.07),(r,r*.82,r),m.rng.choice(basalt),n=5)


def _stele(m, x, y, height, angle):
    """Sloped, fractured slabs with low relief, flowing-antler deer motifs."""
    def at(a, b, c):
        return (x+height*(a*cos(angle)-(b+c*.17)*sin(angle)),
                y+height*(a*sin(angle)+(b+c*.17)*cos(angle)), height*c)

    # A single flat front plane allows narrow incised lines to follow the stone.
    boundary = [(-.16,-.04),(.166,-.04),(.18,.07),(.165,.82),(.127,.95),
                (.016,1),(-.123,.98),(-.17,.89),(-.18,.65)]
    front = [at(a,-.074,c) for a,c in boundary]
    back = [at(a,.074,c) for a,c in boundary]
    for i in range(len(boundary)):
        m.tri(at(0,-.074,.5),front[i-1],front[i],0x6d6860)
        m.tri(at(0,.074,.5),back[i],back[i-1],0x5a554d)
        m.quad(front[i],front[i-1],back[i-1],back[i],0x867f72)
    if not m.fine:
        return

    def stroke(line, width, color):
        for (a,b),(c,d) in zip(line,line[1:]):
            t = width/hypot(c-a,d-b)
            dx, dz = t*(d-b), t*(a-c)
            m.quad(at(a+dx,-.077,b+dz),at(c+dx,-.077,d+dz),
                   at(c-dx,-.077,d-dz),at(a-dx,-.077,b-dz),color)

    ochre = 0xd1ae79
    stroke([(-.15,.2),(.15,.2)],.015,0x413d38)
    stroke([(-.15,.17),(.15,.17)],.006,ochre)
    stroke([(-.15,.815),(.15,.815)],.007,ochre)
    for j in range(10):
        t = j*.03-.135
        stroke([(t,.76),(t,.795)],.006,0x453b30)
    stroke([(.034+.048*cos(tau*i/17),.89+.048*sin(tau*i/17)) for i in range(18)],.009,ochre)
    for j in range(3):
        t = j*.026
        stroke([(-.119+t,.848),(-.063+t,.934)],.005,0x433f39)
    for h in (.25,.49):
        # Tucked legs, raised head and swept antler branches.
        for line, width in (
            ([(-.104,.057),(-.066,.054),(.022,.082),(.077,.167),(.128,.143)],.018),
            ([(-.116,.032),(-.096,.002),(-.028,.033)],.011),
            ([(.019,.064),(.082,.054),(.037,.029)],.009),
            ([(.075,.174),(.033,.205),(-.066,.169),(-.126,.156)],.009),
            ([(-.071,.168),(-.114,.201),(-.123,.235)],.006),
            ([(-.025,.184),(-.065,.211),(-.073,.246)],.006),
            ([(.014,.198),(-.008,.233)],.007),
            ([(.123,.148),(.146,.093)],.007)):
            stroke([(a,b+h) for a,b in line],width,ochre)


def ancestors(m):
    u = m.rng.uniform
    rock = (0x8c8171,0x877765,0x796f5c,0xa5967f,0x68645f)
    # A khirigsüür with a circular enclosure and smaller satellite circles to
    # the south and east. The deer stones predate the empire by many centuries.
    m.lathe((0,0,0),[(7.27,-.42),(6.63,1.31),(4.26,2.92),(1.83,3.43),(.001,3.53)],0x786756,25)
    for j in range(432 if m.fine else 93):
        a = j*2.4
        d = (j/(432 if m.fine else 93))**.5*7.31
        z = min(3.52,5.93-.71*d)
        r = u(.34,.95) if m.fine else 1.27
        m.rock(_polar(0,0,d,a,z-.19),(r,r*.85,r*.76),m.rng.choice(rock),a,n=6)
    for i in range(5):
        a = .29+.66*i
        x,y,_ = _polar(0,0,9.16,a,0)
        _stele(m,x,y,(5.42,8.43,11.34,7.69,6.36)[i],(2-i)*-.21)
        for j in range(10 if m.fine else 4):
            m.rock(_polar(x,y,1.21,j*2.4,.12),(.74,.56,.54),m.rng.choice(rock),j,n=6)
    for i in range(97 if m.fine else 36):
        a = i*tau/(97 if m.fine else 36)
        if sin(a)<-.98:
            continue
        r = .73 if m.fine else 1.2
        m.rock(_polar(0,0,u(11.41,11.83),a,.04),(r*.86,r,u(.47,1.18)),m.rng.choice(rock),a,n=6)
        _sedge(m,*_polar(0,0,u(12.12,15.68),a,0),u(.51,1.21))
    for i in range(6):
        x,y,_ = _polar(0,0,15.16,i*.44-1.34,0)
        for j in range(15 if m.fine else 6):
            a = j*tau/(15 if m.fine else 6)
            m.rock(_polar(x,y,1.83,a,.03),(.5,.53,.46),m.rng.choice(rock),a,n=5)
        m.rock((x,y,.06),(.95,.86,.62),m.rng.choice(rock),n=7)


