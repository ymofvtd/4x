"""The audience ger, city walls and steppe garden. Coordinates are east, north, up."""
from math import cos, sin, pi, tau, hypot, atan2
from random import Random
from mesh import Mesh, add, shade
import court
import mountains
import passgate
import waters

IVORY, MILK, INDIGO, BLUE, SKY = 0xf2e1bc, 0xfff5dc, 0x112c4b, 0x135387, 0x309da9
GOLD, GLINT, RED, CLAY, WOOD = 0xd68a2c, 0xffdb7a, 0xb73524, 0xb88756, 0x573221


def place(m, part, x=0, y=0, z=0, scale=1, angle=0):
    c,s = scale*cos(angle), scale*sin(angle)
    def point(a,b,h):
        return (x+a*c-b*s,y+a*s+b*c,z+h*scale)
    m.triangles.extend(tuple(point(*p) for p in tri) for tri in part.triangles)
    m.colors.extend(part.colors)
    m.uvs.extend(part.uvs)


def headquarters(m):
    """Ribbed white felt audience ger, with a smaller golden crown over the roof wheel."""
    n = 72 if m.fine else 36
    def ring(profile, c):
        m.lathe((0,1,0),profile,c,n)
    def point(r,a,z):
        return r*cos(a),1+r*sin(a),z
    court.curb(m,0,1,4.83,1.15,-.55,.56,0xa58463,36)
    ring([(4.57,.48),(4.57,.67),(4.38,.78),(4.30,.78)],WOOD)
    ring([(4.27,.65),(4.27,3.34)],IVORY)
    for z in (.79,1.13,2.52,2.89,3.16):
        ring([(4.28,z),(4.34,z+.05),(4.32,z+.13),(4.26,z+.16)],INDIGO if z<2 else GOLD)
    ring([(4.295,2.62),(4.33,3.32),(4.65,3.30),(4.64,3.46)],BLUE)
    # Low point of each scallop carries a gold tassel.
    for i in range(24):
        a = tau*(i+.5)/24
        if m.fine:
            m.tri(point(4.39,a-.14,2.95),point(4.44,a,2.21),point(4.39,a+.14,2.95),BLUE)
            m.beam(point(4.44,a,2.27),point(4.47,a,1.93),.042,GOLD,6,.105)
            for d,c in ((.094,GLINT),(.046,RED)):
                r = 4.45 if c==GLINT else 4.47
                m.quad(point(r,a-d,2.89),point(r,a,2.89-3.6*d),
                       point(r,a+d,2.89),point(r,a,2.89+3.6*d),c)
        if i%2:
            m.beam(point(4.35,a,.49), point(4.35,a,3.35), .089, RED, 7)
    # Stitched felt panels. Two rows of coloured appliqué follow the roof slope.
    def roof(a,r,d=0):
        return point(r,a,6.23-.592*r+d)
    ring([(4.67,3.42),(4.69,3.50),(4.26,3.74)],INDIGO)
    ring([(4.69,3.48),(4.685,3.54),(4.58,3.60)],GLINT)
    ring([(4.32,3.68),(1.46,5.37)],MILK)
    ring([(4.39,3.66),(4.22,3.76)],SKY)
    for i in range(18):
        a = tau*i/18
        m.beam(roof(a,4.60,.024),roof(a,1.61,.024),.041,GOLD,5)
        b = a+pi/18
        for r,d,c in ((3.98,.59,BLUE),(2.17,-.67,BLUE)):
            m.tri(roof(a,r+d*.64,.032),roof(a+tau/18,r+d*.64,.032),roof(b,r-d,.038),c)
            if m.fine:
                m.quad(roof(b-.049,r,.063),roof(b,r-.24,.061),
                       roof(b+.049,r,.063),roof(b,r+.24,.061),GLINT)
        if m.fine:
            for sign in (-1,1):
                # Paired curving horn motifs.
                m.rope([roof(b+sign*(.08+.047*cos(t*.48)),3.22+.195*sin(t*.48),.064)
                        for t in range(10)],.036,0xd68532,4)
    ring([(1.97,5.10),(1.95,5.28),(1.58,5.41),(1.58,5.92)],INDIGO)
    for i in range(18):
        a = tau*i/18
        m.beam(point(1.6,a,5.29),point(1.6,a,5.99),.083,RED,6)
    ring([(2.04,5.84),(2.19,5.97),(1.67,6.12),(.86,6.48),(.33,6.96)],GOLD)
    ring([(2.2,5.98),(2.2,6.05),(1.66,6.19)],GLINT)
    for i in range(18):
        a = tau*i/18
        m.rope([point(2.23,a,6.03),point(1.6,a,6.2),point(.83,a,6.56),point(.29,a,6.98)],.052,GLINT,4)
    ring([(.35,6.87),(.37,7.04),(.16,7.24),(.11,7.47)],GLINT)
    court.loop(m,0,1,7.73,.49,.081,GLINT,20 if m.fine else 10)
    m.beam((0,.85,7.73),(0,1.15,7.73),.285,GOLD,18)
    # Recessed red door behind a winged portico. The woven runner follows each riser.
    for j in range(5):
        z = .16+j*.14
        y = -5.24+j*.415
        m.box((0,y,z-.28),(3.41,.44,.56),0xbd9f78)
        m.box((0,y,z+.015),(1.83,.442,.07),RED)
        for s in (-1,1):
            m.box((s*.76,y,z+.055),(.074,.447,.029),GLINT)
    m.box((0,-3.23,1.99),(2.45,.35,2.68),WOOD)
    m.box((0,-3.43,1.94),(1.99,.11,2.37),INDIGO)
    for s in (-1,1):
        m.box((s*.44,-3.51,1.9),(.822,.075,2.1),RED)
        for z in (1.35,2.36):
            m.box((s*.43,-3.56,z),(.63,.033,.72),0x7a241a)
        m.beam((s*.19,-3.65,1.9),(s*.19,-3.44,1.9),.123,GLINT)
        for y in (-3.45,-4.94):
            x = s*1.38
            m.beam((x,y,.05),(x,y,3.81),.125,RED,10)
            for z,r in ((.58,.215),(.88,.169),(3.03,.17),(3.25,.211)):
                m.beam((x,y,z),(x,y,z+.15),r,GOLD)
        court.standard(m,s*4.34,-2.55,.0,5.32,court.CREAM,BLUE)
        mountains.silk(m,(s*4.34,-2.55,4.29),1.44,.29,SKY)
        m.box((s*2.42,-4.26,.22),(1.22,1.13,.62),0x716155)
        m.box((s*2.42,-4.26,.59),(1.33,1.24,.18),0xd2ad79)
        effigy = Mesh(m.fine)
        waters._effigy(effigy,0,0,0,0,1,s==-1)
        place(m,effigy,s*2.42,-4.26,.68,.382,-.48 if s==-1 else pi+.48)
    for i in range(17):
        x = (i-8)*.226
        row = [(x,-2.82-.31*j,4.02-.52*(1-(x/1.82)**4)-.20*sin(j*.41)) for j in range(9)]
        row.append((x,row[-1][1],row[-1][2]-.21-.22*(i%2)))
        if i:
            for j in range(9):
                c = GLINT if i in (1,16) or j==7 else (RED if j==8 else BLUE)
                m.quad(last[j],last[j+1],row[j+1],row[j],c)
        last = row


def exterior(m):
    """A compact skyline on a deep stepped plinth that meets the slope at the ford."""
    court.curb(m,0,0,9.46,1.5,-2.4,1.11,0x81664d,32)
    court.curb(m,0,0,9.17,1.7,1.06,1.35,0xb69a69,32)
    part = Mesh(m.fine)
    headquarters(part)
    place(m,part,0,1.36,1.32,1.46)
    for s in (-1,1):
        for y in (-3.58,3.95):
            x = s*(7.12 if y<0 else 6.89)
            tower = Mesh(m.fine)
            passgate.tower(tower,0)
            place(m,tower,x,y,1.3,.344)
        for j in range(4):
            x,y = s*(5.66-j*1.02),-5.60-j*.75
            m.box((x,y,1.85),(1.34,.61,1.46),0x995939,s*.634)
            m.box((x,y,2.65),(1.38,.78,.21),GOLD,s*.634)
            m.box((x,y,2.81),(.57,.72,.34),0xbe986a,s*.634)
            if m.fine:
                m.box((x,y,2.2),(.17,.72,.77),WOOD,s*.634)
        court.standard(m,2.39*s,-8.09,1.23,4.21,IVORY,INDIGO)
        for j in range(16 if m.fine else 6):
            a = -.98+j*.125
            x,y = s*9.42*cos(a),9.42*sin(a)
            base = -.3-.046*x
            d = m.rng.uniform(.31,.95)
            m.rock((x,y,base+.29),(d,.77*d,1.17*d),m.rng.choice((0x617230,0x8aa541,0x997d54)),a,6)
            if m.fine:
                waters._sedge(m,x,y,base+.48,1.54,True)
    court.carpet(m,2.81,-9.57,-6.52,1.47,RED,GLINT,2)
    for j in range(8):
        h = 1.36-j*.17
        y = -9.36-j*.38
        m.box((0,y,h-1.05),(4.58,.41,2.1),0xb89b6d)
        m.box((0,y,h+.025),(2.81,.417,.08),RED)
        for s in (-1,1):
            m.box((s*1.17,y,h+.074),(.118,.42,.04),GLINT)


# Half extents of the 48 × 36 playable tiles. Trees, stonework, and the walk
# belong outside this rectangle and never occupy a player's plot.
LAWN_EAST, LAWN_NORTH = 32, 24


def wall(m):
    """Pale limestone courses, glazed coping and a gold-trimmed gate at each end."""
    w,h = LAWN_EAST+8,LAWN_NORTH+8
    posts = [(-w+10,-h),(-2.4,-h),(2.4,-h),(w-10,-h),(w,-h+10),
             (w,h-10),(w-10,h),(2.4,h),(-2.4,h),(-w+10,h),(-w,h-10),(-w,-h+10)]
    glaze = 0x228cac
    for i,(x,y) in enumerate(posts):
        u,v = posts[(i+1)%len(posts)]
        if i in (1,7):
            continue
        a = atan2(v-y,u-x)
        length = hypot(u-x,v-y)
        def at(t,z,d=0):
            return x+t*cos(a)-d*sin(a),y+t*sin(a)+d*cos(a),z
        for z,height,width,c in ((.13,.5,1.30,0xc8ac8b),(.99,1.28,1.05,0xe8d4b6),
                                 (1.61,.15,1.16,0xdd9958),(1.73,.16,1.27,glaze)):
            m.box(at(length/2,z),(length,width,height),c,a)
        count = round(length/1.94)
        stride = length/count
        for j in range(count):
            t = (j+.5)*stride
            m.box(at(t,1.97),(.85,1.02,.4),IVORY,a)
            m.box(at(t,2.21),(.96,1.15,.13),glaze,a)
            if j%4==2:
                # Blue enamel shields with a gold lozenge face the inner walk.
                m.box(at(t,1.22,.57),(.56,.09,.99),BLUE,a)
                m.tri(at(t-.28,.75,.62),at(t+.28,.75,.62),at(t,.49,.62),BLUE)
                m.quad(at(t-.18,1.17,.63),at(t,1.42,.63),
                       at(t+.18,1.17,.63),at(t,.92,.63),GLINT)
            if m.fine:
                m.box(at(t,1.82),(stride-.03,1.30,.082),shade(glaze,m.rng.uniform(.97,1.19)),a)
        if m.fine:
            # Offset the middle course by half a stone, cutting the end blocks.
            for k in range(3):
                for j in range(count+k%2):
                    start = max(0,j-.5*(k%2))*stride
                    end = min(count,j+1-.5*(k%2))*stride
                    m.box(at((start+end)*.5,.56+.39*k),(end-start-.029,1.09,.362),
                          shade(0xffeaca,m.rng.uniform(.91,1.06)),a)
        if abs(x)>4:
            lookout = Mesh(False)
            passgate.tower(lookout,0)
            place(m,lookout,x,y,0,.278,a)
    for side in (-1,1):
        gate = Mesh(m.fine)
        _gate(gate,side)
        place(m,gate,0,side*h,0,.72)


def _gate(m,side):
    y = 0
    for s in (-1,1):
        x = 3.76*s
        m.box((x,y,1.88),(1.43,2.14,3.9),0x996443)
        for h in (.33,3.38,3.88):
            m.box((x,y,h),(1.59,2.26,.27),GOLD if h==3.38 else WOOD)
        m.beam((x*.73,y,3.6),(x,y,2.53),.23,RED)
        court.standard(m,s*5.45,y-side*1.24,0,5.53,IVORY,BLUE)
    m.box((0,y,3.83),(9.45,2.02,.58),RED)
    m.box((0,y,4.22),(9.66,2.37,.2),GLINT)
    m.box((0,y,4.39),(9.76,2.54,.23),INDIGO)
    for s in (-1,1):
        for j in range(40):
            x = (j-19.5)*.27
            rise = .53*(x/5.32)**6
            m.beam((x,y,5.60+rise*.07),(x,y+s*1.78,4.43+rise),.204,
                   shade(0x137da7,1+.14*sin(j*7.)),6)
    m.box((0,y,5.71),(10.23,.29,.29),GOLD)
    # The solar disc on the gate repeats the gilt crown on the audience ger.
    court.loop(m,0,y,6.41,.62,.091,GLINT,20 if m.fine else 10)
    m.beam((0,-.13,6.41),(0,.13,6.41),.397,GOLD,16)
    m.beam((0,y,5.76),(0,y,6.12),.12,GOLD,8)
    for s in (-1,1):
        m.beam((s*4.98,y,5.65),(s*5.65,y,6.26),.25,GLINT,7,.064)


def garden(m):
    """Wind-pruned trees, apricot blossom, and islands of feather grass."""
    rng = m.rng
    u = rng.uniform
    def tree(x,y,h,palette):
        dx,dy = u(-.48,.48),u(-.25,.25)
        m.beam((x,y,-.28),(x+dx,y+dy,h*.8),h*.049,WOOD,6,h*.014)
        for j in range(9 if m.fine else 5):
            a = j*2.4
            r = h*u(.09,.28) if j else 0
            pos = x+dx+r*cos(a),y+dy+r*sin(a),h*(u(.53,.77) if j else .87)
            m.beam((x+dx*.41,y+dy*.41,h*u(.26,.54)),pos,h*.022,WOOD,4,.015)
            d = h*u(.137,.219)
            m.rock(pos,(d,d*.97,d*.71),shade(rng.choice(palette),u(.91,1.15)),a,5)
            if m.fine:
                # Layer fans of drooping leaves and lighter tips over the shadow mass.
                for k in range(4):
                    b = a+k*1.61
                    p = add(pos,(d*cos(b)*.73,d*sin(b)*.73,d*u(-.15,.73)))
                    c = shade(rng.choice(palette),u(.96,1.19))
                    m.rock(p,(d*.57,d*.53,d*.43),c,k,4)
                    for f in range(17):
                        t = f*2.4
                        r = u(.24,.69)*d
                        q = add(p,(r*cos(t),r*sin(t),u(.07,.47)*d))
                        tip = add(q,(.42*d*cos(t),.42*d*sin(t),-u(.23,.83)*d))
                        wing = add(q,(-.32*d*sin(t),.32*d*cos(t),.085*d))
                        m.tri(q,tip,wing,shade(c,u(.91,1.24)),((41,0),(41,.62),(41,.14)))
    green = (0x489259,0x6ab449,0x92c83e,0xb6d459)
    pink = (0xea6881,0xff8caa,0xffc7d5,0xff99ac)
    amber = (0xed8240,0xffb543,0xf79c48,0xffcf59)
    # Keep the layout independent of detail level. Shorter south-side trees
    # keep the front row of the lawn visible from the tilted camera.
    layout = Random(635).uniform
    clumps = []
    for s in (-1,1):
        def grove(x,y,n,palette,size=1,vertical=False):
            for k in range(n):
                spread = 1.73*k
                xx = s*(x+layout(-.45,.45)+(0 if vertical else spread))
                yy = y+layout(-.45,.45)+(spread if vertical else 0)
                h = layout(3.35,5.15)*size
                tree(xx,yy,h,green if k==2 else palette)
                clumps.append((xx,yy))
        for x,n,palette in [(7,2,pink),(15,2,green),(23,3,amber)]:
            grove(x,29,n,palette)
        for y,n,palette in [(15,3,pink),(5,2,green),(-8,2,amber),(-18,3,green)]:
            grove(36.6,y,n,palette,vertical=True)
        for x,n,palette in [(8,2,green),(17,2,pink),(26,1,amber)]:
            grove(x,-29,n,palette,.56)
        # The formal rows give way to irregular groves outside the walls.
        for x,y,n,palette in [(45,17,4,green),(45,-11,4,amber),(13,38,3,pink),
                              (26,42,4,green),(36,-34,4,pink),(8,-39,3,green),
                              (48,1,3,green),(47,-27,3,green),(46,31,3,amber),
                              (30,-42,3,green),(7,48,4,green)]:
            grove(x+layout(-2,2),y+layout(-2,2),n,palette,1.38)
    for x,y in clumps:
        for j in range(7 if m.fine else 2):
            q = x+u(-1.35,1.35),y+u(-1.35,1.35),.19
            d = u(.31,.72)
            m.rock(q,(d,d*.94,d*.83),rng.choice(green if j%3 else (0xb29270,0xb3aea1)),j,5)
            if m.fine and j%3:
                waters._sedge(m,*q,d*1.15,True)
    # Low, flowering cushions against the foot of the walls.
    for s in (-1,1):
        for i in range(42 if m.fine else 14):
            x,y = ((s*37.78,u(-20,20)) if i%2==0 else (rng.choice((-1,1))*u(5,28),s*29.75))
            d = u(.42,.95)
            m.rock((x,y,.24),(d,d*.9,d*.61),rng.choice(green),i,5)
            if m.fine:
                col = rng.choice((0xffd445,0xffefcb,0xea639d,0xc592f3))
                for j in range(7):
                    a = j*2.4
                    q = x+d*cos(a)*.5,y+d*sin(a)*.5,.24+d*u(.37,.64)
                    m.rock(q,(.108,.108,.087),col,j,4)
    for i in range(2100 if m.fine else 340):
        x,y = u(-55,55),u(-51,51)
        if abs(x)<2.64 or (abs(x)<LAWN_EAST+2.8 and abs(y)<LAWN_NORTH+2.8):
            continue
        for k in range(7):
            a = k*2.4
            p = (x+u(-.4,.4),y+u(-.4,.4),-.03)
            m.tri(p,add(p,(.12*cos(a),.12*sin(a),0)),add(p,(.13*sin(a),.15*cos(a),u(.17,.48))),
                  rng.choice((0xa8c458,0xead475,0xc1d966,0x8faa42)),((41,0),(41,0),(41,.64)))
