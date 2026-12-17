"""A steppe grain holding, in metres. South faces the player."""
from math import cos, sin, tau, hypot
from random import Random

from mesh import add, shade


WOOD, HEART, PLANK = 0x693b25, 0x96572c, 0xc68f52
FELT, TEAL, DARK = 0xf3e5c2, 0x20747b, 0x183e49
GRAIN = (0xffd753, 0xe69e21, 0xf3be30, 0xffe283, 0xf1ae22, 0xffcb42)


def radial(center, r, angle, h=0):
    return add(center, (r*cos(angle), r*sin(angle), h))


def soil(m):
    rng = Random(731)
    n = 56 if m.fine else 26
    rim = []
    for i in range(n):
        a = tau*i/n
        w = 1+.034*sin(5*a)+.027*sin(9*a)+rng.uniform(-.03,.03)
        def curve(t):
            return t*abs(t)**-.33 if abs(t)>.00001 else 0
        rim.append((4.45*curve(cos(a))*w,3.71*curve(sin(a))*w))
    prev = None
    for d,h in ((1.08,-.32),(1,.047),(.91,.091),(.77,.102)):
        row = [(x*d, y*d, h+rng.uniform(-.024,.013)) for x,y in rim]
        for j in range(n):
            if prev:
                c = rng.choice((0xa17b48,0x95733a,0x8d6d3f,0x8a733f)) if d>.9 else 0xa17545
                m.quad(prev[j-1],prev[j],row[j],row[j-1],c)
            if d<.8:
                m.tri((0,0,.118),row[j-1],row[j],0xa17545)
        prev = row
    # A pale track between the fields and the outdoor threshing floor.
    for j in range(15 if m.fine else 7):
        t = j/(14 if m.fine else 6)
        x,y = 1.06+.9*t-.19*sin(6*t),-3.67+t*4.15
        w = .32+.08*sin(5*t)+rng.uniform(.05,.22)
        z = .138-.101*(1-t)**7
        row = [(x-w,y,z),(x+w,y,z)]
        if j:
            m.quad(*last,*reversed(row),shade(0xc09156,rng.uniform(.94,1.05)))
        last = row
    if not m.fine:
        return
    # Feather the transition to the surrounding pasture with scrub and gravel.
    for x,y in rim:
        if y<-3.2 and 0<x<2:
            continue
        x,y = x*.99,y*.99
        for _ in range(11):
            a = rng.uniform(0,tau)
            p = (x+rng.uniform(-.16,.16),y+rng.uniform(-.15,.15),-.04)
            tip = radial(p,rng.uniform(.11,.24),a,rng.uniform(.22,.66))
            m.tri(p,radial(p,.1,a+1.57),tip,rng.choice((0x8c8633,0xadb241,0x687e38,0xd3ba44)))
        if rng.random()<.51:
            m.rock((x,y,.055),(.19,.14,.12),rng.choice((0x977152,0xb09575,0x796050)),x,5)


def wheat(m):
    rng = Random(811)
    u = rng.uniform
    def wind(p):
        return (41,min(1,max(0,(p[2]-.13)/1.65)))

    def tri(a,b,c,color):
        m.tri(a,b,c,color,[wind(a),wind(b),wind(c)])

    def quad(a,b,c,d,color):
        m.quad(a,b,c,d,color,[wind(a),wind(b),wind(c),wind(d)])

    for i in range(6):
        x = -3.47+i*.7
        y0 = -2.94+.12*sin(i*1.91)+(.46 if i==0 else 0)
        y1 = 2.96-(.33 if i==0 else 0)
        h = 1.42+.25*sin(i*1.7)
        # Low, dark furrows and a dense layer of awns beneath the individual heads.
        for j in range(11):
            t = j/10
            y = y0+t*(y1-y0)
            cx = x+.16*t+.036*sin(i*11+y*3)
            tip = h*(.69+.06*sin(y*4))
            w = .22 if m.fine else .27
            row = [(cx+dx,y,z) for dx,z in ((-.32,.097),(-w,tip),
                                            (.01,tip+.12),(w,tip),(.32,.097))]
            if j:
                for k,c in enumerate((0xa4791b,0xdaa328,0xe6ad24,0xb68219)):
                    quad(last[k],row[k],row[k+1],last[k+1],shade(c,u(.94,1.1)))
            else:
                m.tri(row[0],row[4],row[2],0xa3781c)
            last = row
        count = 54 if m.fine else 20
        for j in range(count):
            t = j/(count-1)
            y = y0+t*(y1-y0)+u(-.083,.083)
            cx = x+.16*t+(-1)**j*u(.025,.195)
            z = h*u(.87,1.11)
            a = u(-.75,.75)
            dx,dy = .14*cos(a),.14*sin(a)
            p = (cx,y,.103)
            q = add(p,(dx*.62,dy*.62,z-.52))
            r = add(p,(dx*1.37,dy*1.37,z-.21))
            top = add(p,(dx*2.21,dy*2.21,z+.06))
            color = rng.choice(GRAIN)
            if not m.fine:
                # Keep the moving silhouette and alternating bright ears at range.
                for b in (0,1.57):
                    l,k = radial(r,.19,b),radial(r,-.19,b)
                    tri(p,l,k,0xd99d24)
                    tri(k,l,top,color)
                continue
            for b in (a,a+1.57):
                quad(radial(p,-.031,b),radial(p,.031,b),radial(q,.029,b),radial(q,-.029,b),0xc79521)
            for b in (a+1.28,a-1.82):
                base = add(p,(0,0,z*.34))
                leaf = radial(base,.24,b,.63)
                tri(base,radial(base,.13,b+1.64,.26),leaf,0xe4b332)
            # Distinct tapered ears with paired glumes and a spray of fine tips.
            belt = [radial(r,.125,a+k*tau/5) for k in range(5)]
            for k in range(5):
                tri(q,belt[k],belt[k-1],shade(color,.87))
                tri(top,belt[k-1],belt[k],color)
                tip = add(top,(.082*cos(a+k*tau/5),.082*sin(a+k*tau/5),u(.065,.16)))
                tri(belt[k-1],belt[k],tip,shade(color,1.08))
            for side in (-1,1):
                for step in (-.1,.027):
                    mid = add(r,(0,.094*side,step))
                    tri(add(mid,(-.058,0,-.052)),add(mid,(.061,0,-.052)),
                        add(mid,(.027,.074*side,.143)),0xffdb69)


def fence(m):
    rng = Random(832)
    posts = [(-2.46,-3.24),(-3.74,-2.98),(-4.03,-1.61),(-4.02,.03),
             (-4.01,1.77),(-3.57,3.06),(-2.12,3.35),(-.48,3.39),
             (.83,3.42),(2.54,3.34),(3.75,2.67),(4.03,1.32),(4.16,.1)]
    for j,(x,y) in enumerate(posts):
        h = rng.uniform(.94,1.19)
        m.beam((x,y,-.18),(x+.037,y,h),.104,WOOD,7 if m.fine else 4,.087)
        if m.fine:
            m.beam((x+.037,y,h-.06),(x+.037,y,h+.018),.09,PLANK,7)
            for z in (.4,.81,.87):
                m.beam((x,y,z),(x,y,z+.046),.135,0xd4ad70,6)
        if j:
            for z in (.39,.8):
                a = (x,y,z)
                b = (*posts[j-1],z+.04*sin(j))
                m.beam(a,b,.076,HEART if z>.4 else WOOD,5 if m.fine else 4)


def granary(m):
    # Round slatted storehouse with a felt rain cover, doorway and bound seams.
    cx,cy = 2.14,1.3
    base = (cx,cy,0)
    n = 36 if m.fine else 16
    def ring(profile,c):
        m.lathe(base,profile,c,n)
    ring([(1.28,.18),(1.28,2.06)],WOOD)
    if m.fine:
        for j in range(26):
            a = tau*j/26
            m.box(radial(base,1.274,a,1.23),(.093,.294,1.71),
                  shade(0xba7b43,m.rng.uniform(.78,1.24)),a)
    for z in (.29,1.71):
        ring([(1.39,z),(1.39,z+.17),(1.28,z+.19)],0x543225)
    for j in range(7):
        x = cx+(j-3)*.126
        m.box((x,cy-1.312,1.01),(.118,.125,1.31),shade(0x983a21,1-.05*(j%3)))
    for s in (-1,1):
        m.box((cx+s*.49,cy-1.36,1.06),(.113,.2,1.38),TEAL)
    for z in (.46,1.57):
        m.box((cx,cy-1.395,z),(1.04,.09,.13),PLANK)
    for i in range(3):
        m.box((cx,cy-1.73+i*.14,.145+i*.1),(1.08,.39,.162),shade(HEART,1.12-.13*i))
    # Broad eave with deep jade trim and a radial straw-coloured sun motif.
    ring([(1.28,1.81),(1.58,1.88),(1.61,2.16)],TEAL)
    ring([(1.62,2.13),(.37,3.18)],FELT)
    ring([(.45,3.14),(.38,3.31),(.003,3.46)],DARK)
    for i in range(12):
        a=tau*i/12
        def roof(r,b):
            return radial(base,r,b,2.15+(1.62-r)*.84)
        m.quad(roof(1.62,a-.26),roof(1.62,a+.26),roof(1.37,a+.26),roof(1.37,a-.26),TEAL)
        if m.fine:
            m.beam(roof(1.61,a-.26),roof(.39,a-.26),.027,0xb77836,5)
            m.quad(roof(1.46,a),roof(1.13,a+.104),roof(.89,a),roof(1.13,a-.104),0xc68429)
            m.tri(roof(.48,a-.174),roof(.48,a+.174),roof(.85,a),TEAL)
            m.beam(radial(base,1.63,a-.26,2.14),radial(base,1.87,a-.26,.037),.021,WOOD,4)


def sheaf(m,x,y,h):
    p = (x,y,.087)
    n = 14 if m.fine else 7
    m.lathe(p,[(.41,.01),(.22,h*.48),(.38,h*.83),(.06,h)],0xe2ab33,n)
    m.lathe(p,[(.277,h*.38),(.26,h*.54)],0x94411d,n)
    if not m.fine:
        return
    for j in range(19):
        a = tau*j/19
        mid = radial(p,.226,a,h*.49)
        end = radial(p,.42,a,h*m.rng.uniform(.84,1.12))
        m.beam(radial(p,.403,a),mid,.043,0xc49029,4)
        m.beam(mid,end,.039,m.rng.choice(GRAIN),4,.083)
        m.beam(end,add(end,(0,0,.15)),.084,0xffdd71,4,.011)
    for z in (.4,.49):
        m.lathe(p,[(.298,z*h),(.296,z*h+.056)],0x75321d,14)


def basket(m,x,y):
    p = (x,y,.062)
    n = 16 if m.fine else 7
    m.lathe(p,[(.29,0),(.42,.64),(.36,.64),(.33,.5)],0xa96932,n)
    m.lathe(p,[(.365,.595),(.003,.712)],0xf1bb4b,n)
    if m.fine:
        for j in range(6):
            r = .32+.024*j
            m.lathe(p,[(r,j*.103+.07),(r+.008,j*.103+.109)],PLANK,16)
        for j in range(12):
            a = tau*j/12
            m.beam(radial(p,.309,a,.01),radial(p,.43,a,.66),.023,0x764326,4)
        for _ in range(15):
            q = radial(p,m.rng.uniform(.01,.32),m.rng.uniform(0,tau),.66)
            m.rock(q,(.074,.058,.054),m.rng.choice(GRAIN),n=4)


def farm(m):
    soil(m)
    wheat(m)
    fence(m)
    granary(m)
    for x,y,h in ((3.53,-.91,1.76),(2.72,-1.6,1.5),(3.43,-1.93,1.36)):
        sheaf(m,x,y,h)
    basket(m,1.01,-.62)
    basket(m,2.43,-2.55)
