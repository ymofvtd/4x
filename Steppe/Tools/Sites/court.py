"""Ceremonial courts for the Steppe bake. Coordinates are east, north and height in metres."""
from math import cos, sin, pi, tau, sqrt


GOLD, GILT, BRASS = 0xc99142, 0xf6d891, 0x946233
INDIGO, BLUE, SKY = 0x18384b, 0x28648b, 0x6cb7c9
MADDER, RED, CYPRESS = 0x842a26, 0xac4530, 0x4f3127
FELT, CREAM, WOOL = 0xe8d9ba, 0xf6efd8, 0xae9473
IRON, COAL, SHADOW = 0x484748, 0x2c3034, 0x191618


def tone(c, k):
    return tuple(min(255, round(((c >> n) & 255) * k)) for n in (16, 8, 0))


def polar(r, a, z, x=0, y=0):
    return x + r*cos(a), y + r*sin(a), z


def disk(m, x, y, z, r, c, n=40):
    for i in range(n):
        m.tri((x, y, z), polar(r, tau*i/n, z, x, y), polar(r, tau*(i+1)/n, z, x, y), c)


def curb(m, x, y, r, w, base, z, stone, count=36, phase=0):
    """Each ashlar is a separate wedge with its own tapered edge and weathering."""
    n = count if m.fine else count//2
    m.lathe((x, y, base), [(r-.09, 0), (r-.09, z-base-.075)], tone(stone, .51), n*2)
    disk(m, x, y, z-.074, r-.09, tone(stone, .67), n*2)
    for i in range(n):
        a, b = phase+tau*i/n+.003, phase+tau*(i+1)/n-.003
        radius = r + m.rng.uniform(-.046, .046)
        h = z + m.rng.uniform(-.03, .03)
        col = tone(stone, m.rng.uniform(.77, 1.12))
        ring = [polar(radius, a, base, x, y), polar(radius, b, base, x, y)]
        for rad, height in ((radius, h-.08), (radius-.08, h), (r-w, h), (r-w, z-.1)):
            nxt = [polar(rad, j, height, x, y) for j in (a, b)]
            m.quad(*ring, *reversed(nxt), col)
            ring = nxt


def carpet(m, width, start, end, z, ground, thread, repeats):
    """Woven approach with a nested diamond border and paired hooked motifs."""
    mid = (start+end)/2
    m.box((0, mid, z-.07), (width, end-start, .14), ground)
    if not m.fine:
        return
    for sign in (-1, 1):
        for offset, line in ((.47, .018), (.36, .035)):
            m.box((sign*width*offset, mid, z+.012), (width*line, end-start, .024), thread)
    for i in range(repeats):
        l = (end-start)/repeats
        y = start+l*(i+.5)
        for level, c in enumerate((thread, ground, thread)):
            rx = width*(.31-level*.11)
            ry = l*(.47-level*.165)
            h = z+.013*(1+level)
            m.quad((rx,y,h), (0,y+ry,h), (-rx,y,h), (0,y-ry,h), c)
        for sign in (-1, 1):
            for s in (-1, 1):
                p = (.265*width*sign, y+s*.35*l, z+.025)
                q = (p[0]*.65, p[1], p[2])
                m.beam(p, q, .035, thread, 4)
                m.beam(p, (p[0], y+s*.18*l, p[2]), .035, thread, 4)


def loop(m, x, y, z, radius, thick, c, n=16, a=0):
    def p(t):
        return x+cos(a)*radius*cos(t), y+sin(a)*radius*cos(t), z+radius*sin(t)
    m.rope([p(tau*i/n) for i in range(n+1)], thick, c, 6)


def standard(m, x, y, z, height, hair, sash, principal=False):
    # Wind pulls the loose locks east. The pole, cap and rings stay rigid.
    s = height/14
    n = (32 if principal else 16) if m.fine else 10
    dark = hair == COAL
    trim, edge = (0x9c9081, 0xdbd1b8) if dark else (GOLD, GILT)
    def p(dx, dy, h):
        return x+s*dx, y+s*dy, z+s*h
    def turned(profile, c):
        m.lathe((x, y, z), [(r*s, h*s) for r, h in profile], c, n)
    turned([(1.23,-.36), (1.23,.5), (1,.68), (.67,.68), (.47,1.26), (.27,1.38)], IRON if dark else 0x897461)
    turned([(.27,.83), (.19,11.31)], CYPRESS if dark else 0x895129)
    for h in ((1.23,1.68,4,4.24,10.8) if m.fine else (1.23,)):
        turned([(.31,h), (.33,h+.06), (.31,h+.18)], trim)
    turned([(1.36,10.96), (1.44,11.23), (1.36,11.35), (.53,11.65), (.35,12.03), (.05,12.12)], trim)
    if m.fine or principal:
        turned([(1.47,11.12), (1.47,11.24), (1.36,11.36)], edge)
        turned([(.55,11.65), (.48,11.82)], sash)
    if m.fine:
        for i in range(4):
            a = pi*i/2+.45
            loop(m, *p(1.46*cos(a),1.46*sin(a),10.92), .31*s, .058*s, edge, 10, a+pi/2)
    # Gilded open solar disc on a turned collar, common emblem of the fictional court.
    if m.fine or principal:
        loop(m, *p(0,0,12.9), .95*s, .158*s, edge, 20 if m.fine else 8)
    m.beam(p(0,-.13,12.9), p(0,.13,12.9), .57*s, trim, n)
    turned([(.123,11.93), (.1,12.58)], trim)
    count = (54 if principal else 27) if m.fine else 10
    facets = 5 if m.fine else 3
    for i in range(count):
        a = tau*i/count
        length = m.rng.uniform(4.17, 5.93)
        bend = m.rng.uniform(.65, 1.64)
        color = tone(hair, m.rng.uniform(.70, 1.21) if dark else m.rng.uniform(.81, 1.09))
        last = None
        for t in ((0,.12,.42,.72,.91,1) if m.fine else (0,.38,1)):
            r = 1.21 + .45*sin(pi*t) + .34*t+.19*t*sin(23*a+t*4)
            radius = (tau*1.23/count)*(.69+.13*sin(t*pi)-.79*t**4)
            row = []
            for j in range(facets):
                b = tau*j/facets
                dx = r*cos(a+.09*t) + radius*cos(b) + bend*t*t
                dy = r*sin(a+.09*t) + radius*sin(b) + .31*sin(t*3.4+.3)*t
                row.append(p(dx, dy, 11.14-length*t))
            if last:
                for j in range(facets):
                    m.quad(row[j-1], row[j], last[j], last[j-1], color,
                           [(40,t*t),(40,t*t),(40,previous_t**2),(40,previous_t**2)])
            previous_t = t
            last = row
    if principal or m.fine:
        turned([(.29,5.02), (.35,5.63), (.22,5.87)], sash)
        for i in range(3 if principal else 1):
            m.ribbon([p(.18+(.32+.05*i)*k, .37*sin(k*.78+i)-.28, 5.46-.25*k+.29*sin(k*.68+i))
                      for k in range(10+i)], .36*s, (sash, trim, sash)[i])


def table(m, x, y, z, paint):
    """Low lacquer table, felt runner, silver offering vessels."""
    m.box((x,y,z+1.01), (3.5,1.6,.28), paint)
    for sx in (-1,1):
        for sy in (-1,1):
            m.box((x+sx*1.38,y+sy*.52,z+.37), (.32,.32,1.16), CYPRESS)
    if not m.fine:
        return
    m.box((x,y,z+1.17), (1.45,1.73,.065), GOLD)
    m.box((x,y-.84,z+.91), (1.45,.05,.56), GOLD)
    for i in range(-1,2):
        m.lathe((x+i*1.08,y,z+1.15), [(.26,0), (.2,.15), (.35,.27), (.45,.50), (.4,.5), (.22,.28)], 0xcac4ad, 12)
        disk(m, x+i*1.08, y, z+1.54, .31, CREAM, 12)


def white(m):
    """One great white horsehair banner, eight smaller ones, and a coronation path."""
    curb(m, 0,0, 10.76,1.28,-.4,.37,0xb49d83,44)
    disk(m, 0,0,.36,9.99,0xa68d70)
    for r, z, c in ((7.2,.38,FELT),(6.88,.396,INDIGO),(6.6,.41,BLUE),(5.1,.43,FELT),(4.91,.45,INDIGO)):
        disk(m, 0,0,z,r,c,64 if m.fine else 24)
    for i in range(32):
        a = i*tau/32
        m.quad(polar(6.49,a,.47),polar(5.92,a+.084,.47),polar(5.3,a,.47),
               polar(5.92,a-.084,.47), CREAM if i%2 else GILT)
    curb(m, 0,0,4.15,.96,.4,.95,0xd3bfa4,20)
    curb(m, 0,0,3.51,1.05,.92,1.42,0xcbb999,16,.15)
    standard(m,0,0,1.34,18.4,CREAM,BLUE,True)
    for i in range(8):
        a = (i+.5)*tau/8
        standard(m,*polar(8.69,a,.35),10.55,CREAM,BLUE)
    carpet(m, 3.9, -17.3, -4.16,.52,INDIGO,FELT,6)
    m.box((0,-14,-.08),(4.13,6.72,.94), WOOL)
    for side in (-1, 1):
        table(m,side*4.38,-11.78,.05,BLUE)
        for k in range(6):
            a = pi/2 + side*(.202+k*.404)
            # Curved ranks of white felt seating flank the open south aisle.
            for r in (13.28, 15.36):
                if k in (2,4) and r>14:
                    continue
                m.box(polar(r,a,.18), (1.48,4.92,1.03), CYPRESS, a)
                m.box(polar(r,a,.82), (1.6,5.03,.33), tone(FELT,.91+.08*cos(5*a+r)), a)
                if m.fine:
                    m.box(polar(r,a,.74), (1.66,5.07,.1), WOOL, a)
                    for da in (-.098,.098):
                        m.box(polar(r+.07,a+da,1.02), (1.69,.34,.11), BLUE, a)
                    # Rolled felt cushions with bound ends.
                    u, v = [polar(r+.51,a+j,1.19) for j in (-.138,.138)]
                    m.beam(u,v,.25,WOOL,8)
                    for sign in (-1,1):
                        m.beam(polar(r+.51,a+sign*.11,1.19),polar(r+.51,a+sign*.125,1.19),.265,INDIGO,8)


def drum(m, x, y):
    for s in (-1,1):
        for side in (-1,1):
            m.beam((x+1.08*s,y+side*.71,-.37),(x+.47*s,y+.42*side,2.2),.17,CYPRESS,6)
    m.beam((x,y-.75,2.29),(x,y+.75,2.29),1.5,MADDER,20)
    for sign in (-1,1):
        m.beam((x,y+.65*sign,2.29),(x,y+.88*sign,2.29),1.58,BRASS,20)
        m.beam((x,y+.88*sign,2.29),(x,y+.96*sign,2.29),1.4,WOOL,20)
        if m.fine:
            loop(m,x,y+.97*sign,2.29,.95,.06,MADDER)
            for i in range(16):
                a = i*tau/16
                m.beam((x+1.31*cos(a),y+.94*sign,2.29+1.31*sin(a)),
                       (x+1.31*cos(a),y+1.02*sign,2.29+1.31*sin(a)),.09,BRASS,5)
                b = a+.19
                m.beam((x+1.54*cos(a),y+.71*sign,2.29+1.54*sin(a)),
                       (x+1.54*cos(b),y-.71*sign,2.29+1.54*sin(b)),.04,WOOL,4)


def black(m):
    # Basalt paving breaks into rubble outside the squared court.
    m.box((0,0,-.15), (19.9,19.9,.83), COAL)
    for i in range(-4,5):
        for j in range(-4,5):
            m.box((i*2.21,j*2.21,.18), (2.18,2.18,m.rng.uniform(.39,.51)), tone(0x5a5753,m.rng.uniform(.74,1.19)))
    curb(m, 0,0,5.47,1.42,.35,.93,0x474344,24)
    curb(m, 0,0,4.16,1.72,.88,1.53,0x655e52,20)
    standard(m,0,0,1.43,18.3,COAL,RED,True)
    for side in (-1,1):
        for y in (-6.72,6.72):
            standard(m,side*7.37,y,.41,12.26,COAL,RED)
        drum(m,side*5.9,-12.4)
        table(m,side*7.64,-1.74,.44,COAL)
        if m.fine:
            for j in range(3):
                m.box((side*7.64,1.2+j*.78,.49), (3.44,.69,.14),tone(MADDER,.7+j*.12))
    carpet(m,3.94,-16.53,-5.48,.47,MADDER,WOOL,5)
    m.box((0,-13.18,-.11), (4.34,6.74,.91),COAL)
    # Back screens form a windbreak, dark wool bound in strips of madder and brass.
    posts = [(-12.2,-9),(-12.2,-3.4),(-12.2,2.2),(-12.2,7.8),(-8,12),(-2.65,12),
             (2.65,12),(8,12),(12.2,7.8),(12.2,2.2),(12.2,-3.4),(12.2,-9)]
    prev = None
    for x,y in posts:
        h = 4.83+.19*y
        m.beam((x,y,-.5),(x,y,h+.22),.24,CYPRESS,8)
        m.beam((x,y,h-.05),(x,y,h+.39),.34,BRASS,8,.22)
        if prev:
            px,py,ph = prev
            n = 12 if m.fine else 3
            for i in range(n+1):
                t = i/n
                s = .16*sin(t*tau*3)
                dx,dy = px+t*(x-px)+s,py+t*(y-py)-s
                dz = ph+t*(h-ph)-sin(t*pi)*.49
                row = [(dx,dy,dz*k) for k in (.09,.15,.78,.91,1)]
                if i:
                    for j,c in enumerate((MADDER,0x272733,MADDER,GOLD)):
                        m.quad(last[j],last[j+1],row[j+1],row[j],c)
                last = row
        prev = x,y,h
        for i in range(12 if m.fine else 2):
            r = m.rng.uniform(.39,1.18)
            m.rock((x+m.rng.uniform(-1.79,1.79),y+m.rng.uniform(-1.79,1.79),.04),
                   (r,r*.83,r*.79),tone(IRON,m.rng.uniform(.72,1.4)),m.rng.random()*pi,6)


def ger(m, x, y, z, radius, court=False):
    s = radius
    n = (64 if court else 32) if m.fine else 16
    trim, rim = (MADDER,GILT) if court else (INDIGO,WOOL)
    def p(a,b,h):
        return x+a*s, y+b*s, z+h*s
    def at(r,a,h):
        return polar(s*r,a,z+h*s,x,y)
    def turned(profile, color):
        m.lathe((x,y,z),[(r*s,h*s) for r,h in profile], color, n)

    # Layered felt overlaps the wall lattice. Bound seams catch a shadow under the eave.
    turned([(1,-.14),(1,.696)], 0xdec299 if court else FELT)
    turned([(1.01,-.04),(1.01,.086),(1,.11)], CYPRESS)
    turned([(1.016,.53),(1.02,.65),(1.064,.65),(1.06,.691)],trim)
    for h in (.19,.5,.63):
        turned([(1.017,h),(1.028,h+.017),(1.017,h+.031)],rim if court else CYPRESS)
    turned([(1.061,.694),(.274,1.134)], 0xd99e4d if court else FELT)
    turned([(1.067,.685),(1.066,.708),(.973,.764)],trim)
    turned([(.366,1.091),(.271,1.14),(.27,1.194),(.205,1.194),(.205,1.14)],trim)
    turned([(.28,1.148),(.28,1.194),(.246,1.202),(.204,1.202)],rim)
    disk(m,x,y,z+1.14*s,.271*s,SHADOW,n)
    for i in range(4 if court else 2):
        a = i*pi/(4 if court else 2)
        m.beam(at(.23,a,1.191),at(-.23,a,1.191),s*.016,RED,6)
    if court or m.fine:
        # Couched roof tapes, paired gold lozenges and small pendants.
        for i in range(n//2):
            a = tau*2*i/n
            m.beam(at(.29,a,1.145),at(1.038,a,.718),s*.008,rim,5)
            if not court or not m.fine:
                continue
            a += tau/n
            for r, dr, da, c in ((.814,.146,.077,GILT),(.81,.093,.046,MADDER),(.487,.083,.067,GILT)):
                def stitch(u,v):
                    return at(u,v,1.308-.559*u+(.007 if c==MADDER else 0))
                m.quad(stitch(r+dr,a),stitch(r,a+da),stitch(r-dr,a),stitch(r,a-da),c)
            m.tri(at(1.058,a-.076,.66),at(1.048,a,.485),at(1.058,a+.076,.66),RED)
            m.beam(at(1.048,a,.5),at(1.04,a,.415),.008*s,GOLD,5,.023*s)

    # Painted south-facing door and deep inset jambs.
    m.box(p(0,-.993,.315),(.53*s,.12*s,.647*s),CYPRESS)
    m.box(p(0,-1.046,.30),(.423*s,.06*s,.56*s),SHADOW if court else RED)
    m.box(p(0,-1.023,.63),(.63*s,.156*s,.072*s),RED)
    if m.fine:
        for side in (-1,1):
            m.box(p(side*.23,-1.069,.316),(.045*s,.055*s,.58*s),GOLD)
            m.box(p(side*.19,-1.086,.309),(.025*s,.021*s,.564*s),MADDER)
        # Heavy ropes leave the roof at a tangent and descend to the outer stakes.
        for i in range(8):
            a = (i+.5)*tau/8
            m.beam(at(1.22,a,-.15),at(1.22,a,.12),.024*s,CYPRESS,5)
            m.rope([at(.31,a,1.15),at(1.059,a,.726),at(1.22,a,.08)],.011*s,WOOL,4)
        if not court:
            turned([(.49,1.028),(.43,1.067)],INDIGO)
            for i in range(16):
                a = tau*i/16
                m.tri(at(.49,a+.124,1.035),at(.49,a-.124,1.035),at(.697,a,.916),BLUE)
            for side in (-1,1):
                m.box(p(.106*side,-1.08,.30),(.166*s,.023*s,.40*s),BRASS)
                m.box(p(.106*side,-1.09,.30),(.122*s,.026*s,.36*s),MADDER)


def palace(m):
    """Golden textile court, crown wheel, south-facing awning and four household gers."""
    curb(m,0,2,9.31,1.4,-.42,.77,0x877161,44)
    curb(m,0,2,8.84,1.24,.74,1.28,0xb19673,40,.1)
    ger(m,0,2,1.22,8.01,True)
    for sign in (-1,1):
        ger(m,sign*12.51,-3.6,.08,3.78)
        ger(m,sign*10.37,9.78,.08,3.42)
        table(m,sign*6.07,-9.55,.06,MADDER)
        standard(m,sign*6.2,-12.8,.04,7.43,FELT,RED)
        x = sign*3.15
        m.beam((x,-10.17,-.32),(x,-10.17,6.44),.166,RED,10)
        m.beam((x,-10.17,5.87),(x,-10.17,6.73),.269,GOLD,10,.14)
        m.rope([(x,-10.17,6.19),(sign*4.13,-11.1,3.05),(sign*4.69,-12.48,.12)],.052,WOOL)
        m.beam((sign*4.69,-12.48,-.32),(sign*4.69,-12.48,.43),.145,CYPRESS)
        if m.fine:
            # Lacquered chests and copper-bound storage jars between the household gers.
            for j in range(3):
                x,y = sign*(11.77+j*1.32), 3.46-.16*j
                m.box((x,y,.47),(1.21,1.89,1.44),tone(RED,.81+.11*j))
                m.box((x,y,1.19),(1.28,1.97,.23),CYPRESS)
                for u in (-.36,.36):
                    m.box((x+u,y,.68),(.12,2.01,1.33),BRASS)
                m.lathe((x,y-1.61,-.21), [(.28,0),(.47,.93),(.23,1.22),(.31,1.35),(.2,1.35)], 0x886541,12)
                disk(m,x,y-1.61,1.04,.24,SHADOW,12)
    for i in range(6):
        h = .24+.168*i
        m.box((0,-10.5+i*.76,h*.5-.15),(6.8,.79,h+.3),0xb59f81)
        m.box((0,-10.51+i*.76,h+.04),(4.12,.81,.08),MADDER)
        for sign in (-1,1):
            m.box((sign*1.72,-10.51+i*.76,h+.092),(.118,.81,.039),GILT)
    carpet(m,4.12,-17.1,-10.88,.18,MADDER,GILT,3)
    # Sagged awning in individually hemmed widths, extending past the doorway.
    for i in range(19):
        x = -3.15+i*.35
        row = [(x, -5.65-j*.45, 6.78-.063*j-.54*cos(x*.5)-.39*sin(j*pi/10)) for j in range(11)]
        row.append((x,-10.15,row[-1][2]-.55-.31*(i%2)))
        if i:
            for k in range(11):
                c = GILT if i in (1,18) or k==9 else MADDER if k==10 else INDIGO
                m.quad(old[k], old[k+1], row[k+1], row[k], c)
            if m.fine and i%2==0:
                m.rope(row,.036,GOLD,4)
        old = row


def stones(m,x,y,z,r,h,stone):
    n = (8 if r > 3 else 5) if m.fine else (4 if r > 3 else 2)
    m.lathe((x,y,z),[(r*.92,-.4),(r*.24,h),(.06,h)],tone(stone,.64),16)
    for j in range(n):
        t = (j+.5)/n
        width = r*(1-.71*t)
        count = int(4.2*n*width/r)
        for i in range(count):
            a = (i+.5*(j%2))*tau/count
            b = r*m.rng.uniform(.87,1.20)/n
            m.rock(polar(width,a,t*h-.11,x,y),(b,1.19*b,.85*b),tone(stone,m.rng.uniform(.62,1.24)),a,6)


def golden(m):
    """Granite ovoo beneath a single golden standard. Ceremonial silk radiates to outlying cairns."""
    stones(m,0,0,0,6.29,5.83,0x938579)
    standard(m,0,0,5.61,14.31,0xc48a39,BLUE,True)
    for i in range(8):
        a = (i+.5)*tau/8+.062*sin(i*14.25)
        r = 12.94+1.78*cos(i*2.37)
        x,y,_ = polar(r,a,0)
        stones(m,x,y,0,2.16+.48*sin(i*2.18),1.88+.68*cos(i*2.5),0x978876)
        m.beam((x,y,1),(x,y,4.81),.17,CYPRESS,7)
        m.beam((x,y,4.29),(x,y,4.88),.214,GOLD,7,.143)
        pts = [polar(r*j/16, a, 10.63-.386*j-1.31*sin(pi*j/16)) for j in range(17)]
        m.rope(pts if m.fine else pts[::4],.06,WOOL,5)
        for j in range(3,16,1 if m.fine else 3):
            u,v,w = pts[j]
            dy = m.rng.uniform(-.42,.33)
            silk = (BLUE,SKY,0x246398,GILT,0x366397,FELT)[(i+j)%6]
            m.ribbon([(u+1.83*t*t,v+dy*t,w-1.36*t+.17*sin(7*t)) for t in (0,.25,.5,.75,1)],.43,silk)
        if m.fine:
            for j in range(19):
                v = m.rng.uniform(.16,.87)
                m.rock(polar(r+m.rng.uniform(-3.8,2.87),a+m.rng.uniform(-.27,.27),0),
                       (v,.69*v,.65*v),tone(0x999488,m.rng.uniform(.65,1.15)),i+j,6)
    for sign in (-1,1):
        table(m,sign*2.02,-7.12,.09,MADDER)
        for i in range(12):
            d = i%3
            m.rock((sign*(2.81+d*.66),-9-i*.62,.03),(.61,.64,.39),tone(0x967866,.81+m.rng.random()*.33),i,6)


def flame(m):
    """A cast bronze hearth, tripod and scorched boulders enclosing the only living flame."""
    for i in range(17):
        a = -.754+i*.285
        r = 14.02+1.28*sin(2.71*i)
        h = (5.42+1.37*cos(2.29*i))*(1+.51*sin(a))
        m.rock(polar(r,a,h*.39),(1.71,2.11,h*.65),tone(0x604039,m.rng.uniform(.67,1.13)),a,8)
        if m.fine:
            for j in range(11):
                v = m.rng.uniform(.38,1.26)
                m.rock(polar(r+m.rng.uniform(-2.7,1.21),a+m.rng.uniform(-.16,.16),.14),
                       (1.44*v,.91*v,.94*v),tone(0x8b5f4d,m.rng.uniform(.64,1.12)),a+j,7)
    curb(m,0,0,9.49,2.31,-.42,.42,0x87574b,36)
    curb(m,0,0,7.96,2.32,.38,.91,0x754a39,32)
    curb(m,0,0,5.92,1.62,.86,1.47,0x553d37,30)
    for i in range(3):
        a = pi/2+tau*i/3
        m.beam(polar(5.72,a,1.19),polar(2.46,a,3.4),.57,IRON,10,.49)
        m.beam(polar(5.72,a,1.26),polar(5.12,a,1.72),.65,GOLD,10)
        m.beam(polar(4.94,a,1.67),polar(4.86,a,5.37),.42,BRASS,10)
        loop(m,*polar(4.9,a,6.14),.94,.19,GOLD,16,a+pi/2)
    n = 64 if m.fine else 24
    m.lathe((0,0,0),[(1.41,2.17),(3.41,2.83),(4.51,3.79),(4.98,5.07),
                      (4.51,5.17),(4.28,4.32),(2.44,3.03)],0x815237,n)
    m.lathe((0,0,0),[(4.79,4.53),(5.1,4.64),(5.15,5.09),(4.74,5.22),(4.46,5.17)],GOLD,n)
    disk(m,0,0,4.68,4.54,0xba3814,n)
    if m.fine:
        for i in range(44):
            a = tau*i/44
            m.beam(polar(5,a,4.9),polar(5.24,a,4.9),.13,GILT,6,.095)
        for i in range(118):
            m.rock(polar(4*sqrt(m.rng.random()),tau*m.rng.random(),4.78),(.63,.49,.41),
                   m.rng.choice([COAL,0xa43414,0xed6c1b,0x763321]),i,5)
        # Split wood stacked either side of the approach.
        for s in (-1,1):
            for j in range(3):
                for i in range(5-j):
                    x = s*(6.76+(i+.5*j)*.66)
                    m.beam((x,-13.78+.31*sin(i+j),.28+j*.564),(x,-10.74,.28+j*.564),
                           .34, tone(0x7b5138,m.rng.uniform(.71,1.29)),8,.31)
    for i in range(17 if m.fine else 10):
        a = i*2.4
        r = 3.2*sqrt(i/17)
        h = (12.58-2.04*r)*(.92+.16*cos(2.23*i))
        phase = -2-i*1.18
        for k in range(9):
            t = k/8
            row = [polar((1.34-.127*r)*(1-.97*t**1.35), b*pi/5, 4.68+h*t,
                         r*cos(a)*(1-t*.51)+t*sin(7*t+a)*.66, r*sin(a)*(1-t*.51)+t*cos(7*t+a)*.66) for b in range(10)]
            if k:
                for j in range(10):
                    m.quad(last[j-1],last[j],row[j],row[j-1],0xec7527,
                           [(phase,t-.125),(phase,t-.125),(phase,t),(phase,t)])
            last = row


