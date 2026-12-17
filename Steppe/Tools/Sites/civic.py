"""Portable courts, settled halls and sacred precincts. One local plot per building."""
from math import cos, sin, pi, tau
import activity as act
from mesh import add, rgb, shade, mul, Mesh
from court import polar, loop, disk, carpet, standard, ger, table, drum, COAL, CREAM, WOOL, FELT
from horses import _horse
from mountains import larch, line, silk, cairn
from waters import _birch, _stele


TEAL, JADE, LAGOON, AQUA = 0x135d65, 0x148673, 0x237f92, 0x73d9cf
INK, BLUE, LAPIS, SKY = 0x182d41, 0x1b537f, 0x2265ae, 0x5cbad8
RED, CINNABAR, DARK_RED = 0x9b2d27, 0xce4931, 0x67222a
GOLD, GILT, HONEY, METAL = 0xe7a035, 0xffdf90, 0xc37a32, 0x77777b
WOOD, LARCH, BARK, SHADE = 0x894a2a, 0xb47340, 0x492c25, 0x211b20
STONE, SAND, IVORY = 0x888178, 0xc6ad87, 0xfff5d9
SIGNS = (-1, 1)


def place(m, func, p, scale, *args, yaw=0, palette=None):
    """Scale existing landmark details down to city size."""
    prefab = Mesh(m.fine)
    prefab.rng, prefab.chip = m.rng, m.chip
    func(prefab, *args)
    tints = {rgb(k): rgb(v) for k,v in (palette or {}).items()}

    def transform(x, y, z):
        return add(p, mul((x*cos(yaw)-y*sin(yaw), x*sin(yaw)+y*cos(yaw), z), scale))

    for verts, color, uv in zip(prefab.triangles, prefab.colors, prefab.uvs):
        m.tri(*(transform(*v) for v in verts), tints.get(color, color), uv)


def tent(m, x, y, r, roof, band, wall=FELT, yaw=0, z=0, royal=False):
    colors = {0x842a26:band, 0xdec299:wall, 0xd99e4d:roof, 0xf6d891:GILT}
    if not royal:
        colors = {0x18384b:band, 0x28648b:roof, WOOL:GOLD}
    start = len(m.triangles)
    place(m, ger, (x,y,z), r, 0,0,0,1,royal, yaw=yaw, palette=colors)
    if not royal:
        for i in range(start, len(m.triangles)):
            if m.colors[i] == rgb(FELT):
                m.colors[i] = rgb(roof if max(p[2] for p in m.triangles[i]) > z+.7*r else wall)


def bunting(m, left, right, drop, colors, count, size=.65):
    """Gravity-draped rope and independently creased pennants."""
    def pos(t):
        return add(add(mul(left,1-t),mul(right,t)),(0,0,-4*drop*t*(1-t)))

    m.rope([pos(i/count) for i in range(count+1)],.029,BARK,4)
    for j in range(count):
        a,b,c = [pos((j+t)/count) for t in (.07,.5,.93)]
        d = add(b,(size*(.28+.12*sin(j*6)),size*.17,-size*(1+.13*sin(j))))
        b = add(b,(0,-.056,-.02))
        color = colors[j%len(colors)]
        m.tri(a,d,b,color, [(40,0),(40,.6),(40,0)])
        m.tri(b,d,c,shade(color,.81), [(40,0),(40,.6),(40,0)])


def flag(m, x, y, h, c, length=2.45, width=1.08, drift=.55):
    """Painted hanging silk with three split tails and sun medallion."""
    m.beam((x,y,-.1),(x,y,h),.1,WOOD,7,.07)
    m.beam((x,y,h-.06),(x,y,h+.29),.14,GOLD,7,.026)
    m.beam((x-width*.65,y,h-.24),(x+width*.65,y,h-.24),.066,GILT,6)
    start = len(m.triangles)
    def pos(u,t):
        return (x+width*u+drift*t*t, y-.14*sin(8*t+3*u)-.08*t,
                h-.25-t*length+.036*sin(9*t+4*u))
    n = 10 if m.fine else 4
    for i in range(n):
        for j, col in enumerate((GOLD,c,shade(c,.87),GOLD)):
            a,b = (-.5,-.41,0,.41,.5)[j:j+2]
            u,v = i/n,(i+1)/n
            m.quad(pos(a,u),pos(a,v),pos(b,v),pos(b,u),col)
    for j in range(3):
        m.tri(pos(-.5+j/3,1),pos(-.33+j/3,1.14),pos(-.17+j/3,1),c)
    a,b,d = pos(0,.47)
    m.beam((a,b-.19,d),(a,b+.19,d),.27*width,GOLD,12)
    if m.fine:
        m.beam((a,b-.2,d),(a,b-.18,d),.14*width,c,12)
    act.rig(m,start,act.WIND,lambda a,b,z:(0,max(0,(h-.25-z)/length)))


def column(m, x, y, z, h, color=RED):
    m.box((x,y,z+.11),(.55,.55,.26),STONE)
    n = 10 if m.fine else 6
    m.beam((x,y,z+.2),(x,y,z+h),.17,color,n,.152)
    if m.fine:
        m.lathe((x,y,z),[(.24,.18),(.24,.36),(.18,.45)],SAND,n)
        for t in (.47,h-.54,h-.41):
            m.lathe((x,y,z),[(.18,t),(.18,t+.065)],GOLD,n)
        m.box((x,y,z+h-.27),(.68,.43,.15),TEAL)
        m.box((x,y,z+h-.14),(.52,.75,.14),GOLD)
    m.box((x,y,z+h-.04),(.86,.68,.16),color)


def roof(m, x, y, z, w, d, h, color, ridge=GOLD, lift=.42):
    """Hipped roof with swept corner beams, glazed pan tiles and ridge caps."""
    top = w*.22
    def pos(i,j,t):
        u = i*((1-t)*w*.5+t*top)
        v = j*(1-t)*d*.5
        return x+u, y+v, z+lift*(i*j)**4*(1-t)**3+h*(.55*t+.45*t*t)
    def edge(k,a,t):
        ij = ((a,-1),(1,a),(-a,1),(-1,-a))[k]
        return pos(*ij,t)
    levels = (0,.22,.47,.73,1) if m.fine else (0,.48,1)
    for k in range(4):
        count = round((d if k%2 else w)*3) if m.fine else 6
        for j in range(count):
            a,b = 2*j/count-1, 2*(j+1)/count-1
            col = shade(color,1+.072*sin(j*4.3+k))
            for t,u in zip(levels,levels[1:]):
                p,q,r,s = edge(k,a,t),edge(k,b,t),edge(k,b,u),edge(k,a,u)
                if k%2 and u==1:
                    m.tri(p,q,r,col)
                else:
                    m.quad(p,q,r,s,col)
                if m.fine and j and (not k%2 or t<.48):
                    m.beam(p,s,.043,shade(col,1.23),4,.028)
            p,q = edge(k,a,0),edge(k,b,0)
            for t,col in ((.115,shade(color,.65)),(.18,ridge),(.32,DARK_RED)):
                r,s = [add(edge(k,v,0),(0,0,-t)) for v in (a,b)]
                m.quad(r,s,q,p,col)
                p,q = r,s
            m.tri(p,(x,y,z-.32),q,BARK)
        a = edge(k,-1,0)
        m.rope([add(a,(.14*(a[0]-x)/w,.14*(a[1]-y)/d,.25))]+
               [edge(k,-1,t) for t in levels],.092,ridge,6)
    m.beam((x-top-.17,y,z+h),(x+top+.17,y,z+h),.149,ridge,8)
    for side in SIGNS:
        p = x+side*top
        m.rope([(p-side*.41,y,z+h),(p,y,z+h+.11),(p+side*.18,y,z+h+.49)],.117,ridge,6)


def stairs(m, x, y, z, width, count=4, cloth=None):
    for i in range(count):
        h = z*(1-i/count)
        m.box((x,y-i*.36,h/2-.025),(width,.39,h+.05),SAND if i%2 else STONE)
        if cloth:
            m.box((x,y-i*.36,h-.075),(.67*width,.405,.20),cloth)
            if m.fine:
                for s in SIGNS:
                    m.box((x+s*.28*width,y-i*.36,h-.064),(.061,.414,.2),GILT)


def doors(m,x,y,z,w,h,wood=RED):
    m.box((x,y,z+h*.5),(w+.38,.24,h+.14),BARK)
    m.box((x,y-.06,z+h+.11),(w+.6,.39,.16),GOLD)
    for side in SIGNS:
        start = len(m.triangles)
        dx = x+side*w*.25
        m.box((dx,y-.13,z+h*.49),(w*.48,.11,h*.965),wood)
        for level in (.18,.79):
            m.box((dx,y-.19,z+h*level),(w*.5,.07,.115),HONEY)
        if m.fine:
            for j in range(3):
                for k in range(4):
                    a,b = dx+(j-1)*w*.177,z+h*(.28+k*.13)
                    m.beam((a,y-.17,b),(a,y-.23,b),.043,GOLD,6)
        a,b = x+side*w*.093,z+h*.51
        m.beam((a,y-.18,b),(a,y-.26,b),.117,GOLD,8)
        loop(m,a,y-.29,b-.087,.104,.023,GILT,9)
        act.hinge(m,start,side,x+side*w*.5,y-.13)


def hall(m, x, y, z, w, d, h, paint, wall, entrance=True):
    """Raised timber bay with plaster infill and lattice shutters."""
    m.box((x,y,z*.5-.07),(w+.83,d+.8,z+.14),STONE)
    m.box((x,y,z-.083),(w+1,d+.97,.19),SAND)
    m.box((x,y,z+h*.5),(w-.51,d-.42,h),wall)
    m.box((x,y,z+h-.27),(w+.33,d+.32,.5),BARK)
    for side in SIGNS:
        for k in (-1,-.4,.4,1):
            column(m,x+k*w*.5,y+side*d*.5,z,h,paint)
        for k in range(3):
            m.box((x+side*w*.35,y-d*.5,z+.65+k*.47),(w*.23,.13,.36),SHADE)
        if m.fine:
            for k in range(7):
                m.box((x+side*w*(.245+k*.035),y-d*.5-.071,z+1.15),(.045,.06,1.5),HONEY)
    if entrance:
        doors(m,x,y-d*.5,z,w*.27,h*.81,paint)


def jar(m, x, y, z, r, color):
    n = 12 if m.fine else 7
    m.lathe((x,y,z),[(a*r,b*r) for a,b in ((.58,0),(.99,1),(.94,1.55),(.54,1.97),
            (.6,2),(.59,2.16),(.47,2.16),(.47,1.91))],color,n)
    disk(m,x,y,z+1.92*r,.49*r,SHADE,n)
    if m.fine:
        m.lathe((x,y,z),[(1.01*r,.98*r),(.99*r,1.23*r)],GILT,n)


def chest(m,x,y,z,size,paint):
    def part(a,b,c,w,d,h,col):
        m.box((x+a*size,y+b*size,z+c*size),(w*size,d*size,h*size),col)
    part(0,0,.34,1.16,.78,.69,paint)
    part(0,0,.69,1.19,.82,.11,BARK)
    part(0,0,.77,1.11,.78,.09,shade(paint,1.31))
    for side in SIGNS:
        part(.4*side,0,.44,.078,.84,.8,GOLD)
    part(0,-.41,.62,.15,.09,.24,GILT)


def canopy(m,x,y,z,w,d,colors):
    """Cloth arcade held by four poles and a high central spine."""
    for s in SIGNS:
        for t in SIGNS:
            a,b = x+s*w*.5,y+t*d*.46
            m.beam((a,b,-.04),(a,b,z+.27),.087,WOOD,6)
            m.beam((a,b,z+.15),(a,b,z+.41),.14,GOLD,7,.04)
    def pt(u,v):
        return x+w*u*.5, y+d*v*.5, z+.034*cos(13*pi*u)+.85*(1-abs(u))**2-.27*(1-v*v)
    n = 24 if m.fine else 12
    start = len(m.triangles)
    for i in range(n):
        a,b = 2*i/n-1,2*(i+1)/n-1
        color = colors[(i*12//n)%len(colors)]
        for j in range(4 if m.fine else 2):
            u,v = [k/(2 if m.fine else 1)-1 for k in (j,j+1)]
            m.quad(pt(a,u),pt(b,u),pt(b,v),pt(a,v),color)
        p,q = pt(a,-1),pt(b,-1)
        m.quad(add(p,(0,0,-.28)),add(q,(0,0,-.28)),q,p,shade(color,.81))
        m.tri(add(p,(0,0,-.27)),add(pt(.5*(a+b),-1),(0,0,-.44)),add(q,(0,0,-.27)),GOLD)
    act.rig(m,start,act.CLOTH,lambda a,b,h:(0,1-abs(a-x)*2/w))


def war_council(m):
    """Black standard and vermilion ger behind a relief map with wooden counters."""
    tent(m,0,1.33,3.89,0x9d3028,COAL,0xc6976c,royal=True)
    for s in SIGNS:
        # Leave room for the eastward gust at the edge of the plot.
        flag(m,s*4.86,1.92,4.48,RED,2.83,drift=.16)
        standard(m,s*4.05,-1.96,0,5.65,COAL,CINNABAR)
        place(m, drum, (s*3.32,-4.25,0),.52,0,0,yaw=s*.32)
    carpet(m,3.63,-5.53,-2.59,.031,DARK_RED,GOLD,3)
    m.box((0,-3.94,.52),(3.31,1.55,.92),WOOD)
    m.box((0,-3.94,1.04),(3.67,1.88,.18),BARK)
    m.box((0,-3.94,1.15),(3.44,1.62,.085),0xd5b678)
    if m.fine:
        m.rope([(-1.68+i*.21,-3.95+.24*sin(i*.6),1.193) for i in range(17)],.049,BLUE)
        for j in range(15):
            x,y = m.rng.uniform(-1.52,1.52),m.rng.choice((-3.45,-4.46))
            m.rock((x,y,1.19),(.18,.14,.14),SAND,0,5)
    for j in range(6):
        x,y = -1.39+.49*j,-4.05+.45*(1-j%2*2)
        start = len(m.triangles)
        m.beam((x,y,1.19),(x,y,1.56),.149,RED if j%2 else BLUE,8,.079)
        m.beam((x,y,1.53),(x,y,1.62),.134,GILT,8)
        act.rig(m,start,act.MOVE_PIECE,lambda a,b,h:(j*.94,1 if j%2 else -1))


def embassy(m):
    """Two matching guest gers, common reception gateway and gifts from both camps."""
    for s,c in ((-1,LAPIS),(1,RED)):
        tent(m,s*2.78,1.86,2.58,IVORY,c,yaw=-s*.31)
        flag(m,s*4.75,-1.33,4.48,c,2.9,1.33,drift=.4)
        column(m,s*1.88,-2.62,0,3.49)
        chest(m,s*3.85,-3.22,0,1.18,c)
        chest(m,s*3.45,-4.36,0,.78,WOOD)
        jar(m,s*4.59,-4.18,0,.41,TEAL)
        bunting(m,(s*4.78,-1.33,4.23),(s*1.88,-2.62,3.35),.38,[c,GILT,FELT],6,.54)
    m.box((0,-2.62,3.22),(4.37,.52,.49),RED)
    roof(m,0,-2.62,3.56,5.04,2.31,1.18,TEAL)
    carpet(m,2.83,-5.69,1.17,.038,LAPIS,GILT,5)
    m.box((0,-2.92,3.14),(1.62,.13,.68),GOLD)
    m.box((0,-3,3.14),(1.5,.05,.57),TEAL)
    m.beam((0,-3,3.14),(0,-3.09,3.14),.23,GILT,14)
    act.villager(m,0,-3.59,.044,LAPIS,load=True)


def academy(m):
    """Celestial study with nested meridian rings and scroll desks."""
    hall(m,0,1.8,.54,7.88,4.4,2.74,RED,CREAM)
    roof(m,0,1.8,3.31,9.72,6.27,1.93,0x175983)
    stairs(m,0,-1.05,.55,3.86,3,BLUE)
    for s in SIGNS:
        x,y = s*3.36,-3.52
        m.box((x,y,.47),(2.38,1.55,.9),BARK)
        m.box((x,y,.98),(2.55,1.76,.17),LARCH)
        for j in range(3):
            a = x+s*(.29+j*.29)
            m.beam((a,y-.68,1.17),(a,y+.68,1.17),.143,FELT,8)
            m.beam((a,y-.12,1.17),(a,y+.12,1.17),.15,RED,8)
        m.box((x-s*.594,y,1.084),(.96,1.25,.043),IVORY)
        if m.fine:
            for j in range(5):
                m.box((x-s*(.28+j*.155),y+.053*j,1.11),(.03,.88-j*.09,.018),INK)
    m.lathe((0,-3.84,0),[(1.24,-.07),(1.24,.24),(.96,.36),(.66,.59),(.48,.95),(.25,1.24)],TEAL,16)
    m.lathe((0,-3.84,0),[(1.27,.14),(1.27,.23),(.98,.39)],GOLD,16)
    start = len(m.triangles)
    for angle in (0,pi*.37):
        loop(m,0,-3.84,2.29,1.23,.088,GOLD,24 if m.fine else 12,angle)
    m.rope([(1.32*cos(tau*i/24),-3.84+1.18*sin(tau*i/24),2.29+.6*sin(tau*i/24))
            for i in range(25)],.073,GILT,6)
    m.beam((-.64,-3.84,.96),(.64,-3.84,3.62),.049,BARK,6)
    m.rock((0,-3.84,2.29),(.46,.46,.49),GOLD,0,11)
    act.rig(m,start,act.SPIN,lambda a,b,h:(a,b+3.84))


def commanders_hall(m):
    """Open reviewing gallery with a raised saddle throne beneath two dark eaves."""
    m.box((0,1.35,.45),(8.82,5.91,1.11),STONE)
    m.box((0,1.35,1.01),(9.08,6.16,.18),0xb99167)
    m.box((0,3.71,2.49),(7.72,.34,2.94),RED)
    for s in SIGNS:
        for j in range(3):
            column(m,s*3.72,3.79-2.43*j,1.08,2.83,BARK)
        column(m,s*1.83,-1.07,1.08,2.83,RED)
        flag(m,s*4.37,-3.07,4.27,DARK_RED,2.73)
        place(m, drum, (s*3.4,-4.48,0),.56,0,0,yaw=s*.39)
        m.box((s*.87,1.19,1.92),(.31,1.44,.86),RED)
        m.box((s*.87,1.19,2.34),(.33,1.47,.12),GOLD)
    m.box((0,1.31,1.5),(2,1.37,.81),RED)
    m.box((0,1.86,2.45),(2.06,.39,1.64),GOLD)
    m.box((0,1.31,1.93),(1.51,1.52,.22),DARK_RED)
    stairs(m,0,-1.91,1.1,4.14,6,DARK_RED)
    carpet(m,2.78,-5.82,-3.85,.035,DARK_RED,GOLD,2)
    roof(m,0,1.35,3.92,10.29,7.59,1.66,0x374656,HONEY)
    m.box((0,1.35,5.29),(5.44,2.14,.78),RED)
    roof(m,0,1.35,5.72,6.99,3.94,1.03,INK)
    loop(m,0,-.68,5.93,.61,.1,GOLD)
    m.beam((0,-.76,5.93),(0,-.61,5.93),.32,GILT,16)
    for s in SIGNS:
        m.rope([(s*.49,-.6,5.58),(s*1.13,-.53,5.87),(s*1.74,-.48,6.49)],.136,GOLD,7)
        act.hanging_lamp(m,s*2.89,-2.28,3.92)


def treasury(m):
    """Bronze seal over a stone vault, trays of ingots and bound tribute chests."""
    hall(m,0,1.17,1.17,6.42,5.19,2.58,TEAL,0x757678,entrance=False)
    m.box((0,-1.43,2.23),(2.11,.25,2.21),BARK)
    roof(m,0,1.17,3.82,8.67,7.4,1.9,0xb97624,GILT)
    stairs(m,0,-2.1,1.18,3.55,6,TEAL)
    start = len(m.triangles)
    for r,d,c in ((.87,0,BARK),(.78,.08,GOLD),(.62,.17,HONEY),(.49,.25,GILT)):
        m.beam((0,-1.68-d,2.3),(0,-1.84-d,2.3),r,c,20)
    m.box((0,-2.1,2.3),(.48,.084,.48),BARK)
    for j in range(8):
        a = j*tau/8
        x,z = .691*cos(a),2.3+.691*sin(a)
        m.beam((x,-1.91,z),(x,-2.043,z),.07,GILT,6)
    act.rig(m,start,act.WHEEL,lambda a,b,h:(a,h-2.3))
    for s in SIGNS:
        for j in range(3):
            x = s*(4.35,2.72,3.54)[j]
            chest(m,x,-2.63,0 if j<2 else 1.11,1.36,RED if j==2 else WOOD)
        m.box((s*3.55,-4.32,.29),(2.44,1.54,.64),BARK)
        m.box((s*3.55,-4.32,.61),(2.51,1.62,.12),RED)
        start = len(m.triangles)
        for k in range(2):
            for j in range(4-k):
                for i in range(3):
                    x = s*3.55+(j-1.5+.5*k)*.56
                    m.box((x,-4.32+(i-1)*.41,.78+k*.19),(.52,.37,.18),
                          (GILT,GOLD,0xeab344)[(i+j+k)%3])
        act.rig(m,start,act.GLINT)
        if m.fine:
            for j in range(3):
                m.box((s*3.83,1.19,.18+j*.36),(.56,5.96,.31),shade(STONE,1.13-.1*j))


def warehouse(m):
    """Twin raised grain stores, timber ribs, tied bales and large clay vessels."""
    for s in SIGNS:
        x = s*2.61
        for a in SIGNS:
            for b in (-1,0,1):
                column(m,x+a*1.58,1.47+b*2.34,0,.88,BARK)
        m.box((x,1.47,.91),(4.07,5.76,.23),BARK)
        for j in range(9):
            m.box((x,1.47,1.14+.24*j),(3.73,5.32,.222),shade(LARCH,.85+.11*sin(3*j)))
        for a in SIGNS:
            for b in SIGNS:
                m.box((x+a*1.75,1.47+b*2.56,2.1),(.21,.34,2.32),BARK)
        doors(m,x,-1.21,1,1.53,1.81,BARK)
        roof(m,x,1.47,3.3,4.96,6.87,1.61,0x676055,WOOD,.145)
        stairs(m,x,-1.56,1,2.38,4)
    for i in range(2):
        for j in range(3-i):
            x = -4.18+1.42*j+.71*i
            m.box((x,-4.12,.58+1.08*i),(1.39,1.69,1.05),0xc38d4d)
            for s in SIGNS:
                m.box((x+s*.37,-4.12,.58+1.08*i),(.11,1.73,1.098),BARK)
    for i in range(6):
        jar(m,1.36+1.37*(i%3),-3.47-1.31*(i//3),0,.63-.063*(i%3),[RED,WOOD,TEAL][i%3])
    for s in SIGNS:
        jar(m,s*4.71,-1.96,0,.63,WOOD)
    act.villager(m,0,-2.89,0,TEAL,load=True)


def hospital(m):
    """Felt infirmary with a herb drying porch and raised medicinal garden."""
    tent(m,-1.63,1.58,3.18,IVORY,JADE)
    tent(m,3.23,1.8,2.17,0xc9e6ce,TEAL,yaw=-.33)
    canopy(m,-1.63,-2.66,2.18,4.79,2.4,[TEAL,JADE,IVORY])
    place(m,carpet,(-1.63,0,0),1,1.58,-5.66,-1.72,.027,JADE,CREAM,4)
    for s in SIGNS:
        x = -1.63+s*1.56
        m.box((x,-3.37,.37),(1.14,1.83,.8),LARCH)
        m.box((x,-3.37,.79),(1,1.67,.12),IVORY)
        for i in range(3):
            jar(m,x,-3.93+.5*i,.85,.206,[TEAL,WOOD,RED][i])
    for i in range(2):
        x = 2.22+i*1.85
        y = -2.97
        m.box((x,y,.22),(1.67,4.52,.52),LARCH)
        m.box((x,y,.48),(1.52,4.35,.082),BARK)
        for j in range(5):
            for k in SIGNS:
                p = (x+k*.34,y+(j-2)*.85,.5)
                start = len(m.triangles)
                m.rock(add(p,(0,0,.21)),(.39,.41,.44),0x578043 if i else 0x84a947,j,5)
                if m.fine:
                    for a in range(7):
                        end = add(p,polar(.31,a*2.4,.54+.22*sin(a)))
                        m.tri(p,add(end,(-.21,.05,-.12)),end,0xa3c760)
                        m.rock(end,(.12,.12,.17),0xffcc47 if i else 0xcbb5ff,a,4)
                act.rig(m,start,act.WIND,lambda a,b,h:(0,max(0,h-.5)*.63))
    # A jacquard flower over the roof, threaded in the same green as the herb beds.
    for j in range(10):
        a = j*tau/10
        def leaf(r,t):
            return polar(r,t,4.15-r*.558,-1.63,1.58)
        m.quad(leaf(2.59,a),leaf(1.75,a+.21),leaf(1.23,a),leaf(1.75,a-.21),JADE)


def sacred_ovoo(m):
    """An open circle for walkers around the offering mound and its wind-blown ties."""
    cairn(m,(0,0,0),2.95,2.59,8)
    larch(m,(0,0,1.37),5.63,.19,(.07,.09))
    for j in range(16 if m.fine else 8):
        h = 5.63+.52*sin(j*4)
        p = polar(.68,j*2.4,h)
        m.beam(polar(1.53,j*2.4+pi,.84),p,.102,WOOD,6,.031)
        silk(m,p,1.84,.24,(BLUE,SKY,LAPIS,IVORY)[j%4],.45*sin(j))
    for j in range(6):
        z = 3.11+j*.65
        r = .57-j*.058
        m.lathe((0,0,z),[(r,0),(r+.06,.17),(r,.3)],(BLUE,LAPIS,SKY)[j%3],12)
        silk(m,(0,-r,z+.12),2.66,.53,SKY if j%2 else LAPIS,.53*sin(j))
    for j in range(6):
        a = j*tau/6
        x,y,_ = polar(4.52,a,0)
        cairn(m,(x,y,0),.83,.84,3)
        tip = larch(m,(x,y,.34),2.39,.112,(.1,.08))
        line(m,(0,0,5.67+j%2*.41),tip,.78,8,1.13)
        silk(m,tip,1.31,.28,LAPIS)
    place(m,table,(0,-3.94,0),.77,0,0,0,RED)
    act.villager(m,-3.24,-1.26,0,LAPIS)


def festival_grounds(m):
    """Open wrestling ring flanked by colour-coded competitors’ stands."""
    for i,c in enumerate((BARK,RED,GOLD,0xd7ac6d)):
        disk(m,0,-.4,.026+i*.014,3.73-.135*i,c,48)
    for j in range(24):
        a = tau*j/24
        m.quad(polar(3.52,a,.082,0,-.4),polar(3.28,a+.093,.082,0,-.4),
               polar(3.05,a,.082,0,-.4),polar(3.28,a-.093,.082,0,-.4),CREAM)
    canopy(m,0,3.98,3.22,5.53,2.55,[CINNABAR,GOLD,IVORY,LAPIS])
    place(m,table,(0,3.77,.21),.87,0,0,0,RED)
    m.box((0,3.95,.11),(5.34,2.42,.32),WOOD)
    for s,c in ((-1,RED),(1,LAPIS)):
        for j in range(5):
            a = -.71+j*.37
            for k in range(2):
                r = 4.12+k*.79
                x,y = s*r*cos(a),r*sin(a)-.38
                h = .66+.54*k
                m.box((x,y,h*.5),(.91,1.63+k*.29,h),LARCH,s*a)
                m.box((x,y,h+.055),(.88,1.54+k*.29,.14),c,s*a)
                if m.fine:
                    m.box((x,y,h+.139),(.91,.23,.05),GILT,s*a)
        flag(m,s*4.12,3.77,4.23,c)
        flag(m,s*3.14,-4.26,3.93,c,2.49)
        bunting(m,(s*4.12,3.78,4.12),(s*3.14,-4.26,3.76),1.03,[c,IVORY,GOLD,JADE],13)
        place(m,drum,(s*1.89,-4.77,0),.46,0,0,yaw=s*.26)
    act.wrestlers(m,-.4,.087)


def tavern(m):
    """Roadside drinking ger, striped shade cloth and a hanging copper jug sign."""
    tent(m,-1.11,1.69,3.57,0xe9a44c,RED,0xfce1a8)
    canopy(m,-1.11,-2.62,2.44,5.64,2.78,[RED,CINNABAR,IVORY])
    m.box((-1.11,-3.77,.49),(5.76,.76,.99),WOOD)
    m.box((-1.11,-3.77,1.03),(5.84,.82,.14),LARCH)
    for j in range(6):
        x = -3.44+j*.93
        m.beam((x,-4.83,-.05),(x,-4.83,.54),.19,BARK,8)
        m.beam((x,-4.83,.49),(x,-4.83,.65),.39,LARCH,12)
        jar(m,x,-3.77,1.1,.15,CREAM if j%2 else TEAL)
    for j in range(3):
        jar(m,3.16+1.4*(j%2),1.47-1.54*(j//2),0,.72,RED if j==0 else WOOD)
    m.beam((4.7,-3.65,-.1),(4.7,-3.65,4.67),.17,BARK,8)
    m.beam((2.49,-3.65,4.36),(5.24,-3.65,4.36),.146,WOOD,8)
    start = len(m.triangles)
    m.rope([(2.93,-3.65,4.36),(3.27,-3.65,3.44),(3.68,-3.65,4.36)],.039,BARK,5)
    jar(m,3.28,-3.65,1.72,.82,GOLD)
    loop(m,3.92,-3.65,2.75,.44,.118,HONEY,14)
    act.pendulum(m,start,3.27,4.36)
    for s in SIGNS:
        m.beam((3.39,-3.65,s*.55+.64),(3.39,-3.65,s*.55+.76),.81,BARK,14)
    m.beam((3.39,-3.65,.21),(3.39,-3.65,1.22),.72,WOOD,14)


def ancestral_shrine(m):
    """A dedicatory stone on a carved turtle, with deer stones sheltering the path."""
    m.box((0,1.34,.32),(6.39,4.65,.74),STONE)
    m.box((0,1.34,.74),(6.58,4.82,.15),SAND)
    stairs(m,0,-1.24,.79,3.44,4)
    for s in SIGNS:
        for t in SIGNS:
            column(m,2.7*s,1.34+1.96*t,.8,3.89)
            m.rock((s*1.13,1.36+t*.86,.989),(.52,.68,.29),STONE,-s*t*.54)
        _stele(m,s*3.27,-3.33,2.69,-s*.48)
        place(m,_birch,(s*4.28,2.48,0),.27,0,0,14,-s*1.4,yaw=pi if s>0 else 0)
    roof(m,0,1.34,4.7,7.84,5.76,1.56,JADE,HONEY)
    m.rock((0,1.23,1.29),(1.54,1.71,.71),0x827e6c,0,12)
    m.rock((0,-.56,1.49),(.61,.71,.53),SAND,0,10)
    for s in SIGNS:
        m.rock((s*.47,-.96,1.59),(.13,.16,.14),SHADE,0,7)
    m.box((0,1.24,2.98),(1.78,.62,2.35),0x514d47)
    m.box((0,1.24,4.16),(1.93,.72,.21),SAND)
    for i in range(7):
        for j in range(9 if m.fine else 3):
            m.box(((i-3)*.209,.919,2.15+j*.207),(.09,.027,.09+.1*sin(3*j+i)**2),SAND)
    place(m,table,(0,-3.65,0),.85,0,0,0,RED)
    for s in SIGNS:
        x = s*1.76
        m.lathe((x,-4.53,0),[(.47,0),(.22,.29),(.17,.91),(.56,1.19),(.58,1.31)],GOLD,10)
        act.flame(m,x,-4.53,1.21,.49)


def great_assembly(m):
    """Gathering of delegates on a felt carpet beneath a fan of silk shelters."""
    for j,c in enumerate((INK,GOLD,RED,IVORY,TEAL,GILT,TEAL)):
        disk(m,0,0,.02+j*.011,(4.19,4.08,3.93,3.16,2.97,1.44,1.31)[j],c,48)
    for j in range(24):
        a = j*tau/24
        m.quad(polar(3.95,a,.09),polar(3.56,a+.098,.09),polar(3.16,a,.09),
               polar(3.56,a-.098,.09),GILT)
    for j in range(-2,3):
        a = pi*.5+j*.677
        x,y,z = polar(4.41,a,0)
        c = (BLUE,RED,TEAL,RED,BLUE)[2+j]
        place(m,canopy,(x,y,z),1,0,0,3.06+.46*cos(j),2.82,2.23,[c,c,GOLD],yaw=a-pi*.5)
        m.box((x,y,.29),(1.71,2.72,.64),WOOD,a)
        m.box((x,y,.64),(1.71,2.74,.18),FELT,a)
        m.box((x,y,.76),(1.75,.94,.09),c,a)
    for s in SIGNS:
        flag(m,s*4.28,-3.04,4.61,LAPIS)
        place(m,table,(s*2.53,-3.47,0),.67,0,0,0,WOOD,yaw=s*.72)
    m.beam((0,0,.09),(0,0,.78),1.34,BARK,20,.97)
    m.beam((0,0,.77),(0,0,1.01),1.57,RED,24)
    m.beam((0,0,.94),(0,0,1.08),1.36,GOLD,24)
    for j in range(8):
        jar(m,*polar(1.06,j*tau/8,1.08),.16,IVORY)
    act.villager(m,0,-2.94,.106,RED)


def great_kurultai(m):
    """Grand white assembly pavilion with a second golden roof and two standards."""
    m.beam((0,.77,-.13),(0,.77,.57),4.62,STONE,32)
    m.beam((0,.77,.54),(0,.77,.77),4.47,SAND,32)
    tent(m,0,.77,4.06,IVORY,LAPIS,CREAM,z=.75,royal=True)
    m.lathe((0,.77,0),[(2.12,4.79),(2.12,5.43),(2.47,5.45),(2.47,5.66)],BLUE,32)
    m.lathe((0,.77,0),[(2.49,5.58),(2.49,5.79),(1.41,6.21),(.66,6.71),(.44,6.73),
                       (.33,7.08),(.057,7.46)],GOLD,32)
    for j in range(16):
        a = tau*j/16
        m.beam(polar(2.12,a,4.85,0,.77),polar(2.12,a,5.44,0,.77),.087,GOLD,6)
        m.rope([polar(r,a,z,0,.77) for r,z in ((2.48,5.78),(1.41,6.24),(.61,6.75))],.042,GILT,5)
    stairs(m,0,-3.96,.78,3.96,5,RED)
    for s in SIGNS:
        standard(m,s*4.17,-2.99,0,5.68,CREAM,LAPIS)
        start = len(m.triangles)
        _horse(m,s*3.59,-4.98,pi if s>0 else 0,0x9c5631,BARK,RED,.48)
        act.graze(m,start,s*3.59,-4.98,pi if s>0 else 0,.48)


def sanctuary(m):
    """Lotus-banded white stupa with a mirror pool and gilded prayer wheels."""
    for i in range(3):
        w = 6.38-.77*i
        m.box((0,1.29,.25+.49*i),(w,w,.56),CREAM)
        m.box((0,1.29,.47+.49*i),(w+.11,w+.11,.13),TEAL)
    m.lathe((0,1.29,1.53),[(2.61,-.04),(2.61,.26),(2.18,.41),(2.28,.58),
            (1.92,.75),(2.13,1.52),(2.04,1.99),(1.76,2.38),(1.29,2.72),(.77,2.83)],IVORY,32)
    for j in range(22):
        a = tau*j/22
        m.rock(polar(2.14,a,2.04,0,1.29),(.33,.31,.41),GOLD,a,6)
    m.box((0,1.29,4.44),(1.75,1.75,.43),RED)
    for i in range(10):
        r = 1.17-.092*i
        m.lathe((0,1.29,4.66+i*.198),[(r,-.06),(r,.04),(r-.19,.16),(r-.18,.21)],GOLD,20)
    m.beam((0,1.29,6.58),(0,1.29,7.14),.57,GILT,12,.09)
    m.beam((0,-3.63,-.04),(0,-3.63,.34),2.16,STONE,32)
    start = len(m.triangles)
    disk(m,0,-3.63,.351,1.98,AQUA,32)
    for i in range(start,len(m.triangles)):
        m.uvs[i] = ((50,.15),)*3
    for j in range(12):
        a = tau*j/12
        disk(m,*polar(1.62,a,.365,0,-3.63),.249,JADE,8)
        if j%3==0:
            m.rock(polar(1.61,a,.446,0,-3.63),(.21,.21,.24),0xffb0b7,0,7)
    for s in SIGNS:
        x = s*4.36
        for j in range(3):
            y = (j-1)*2.17-.57
            column(m,x,y,0,2.93)
            if j<2:
                m.beam((x,y+1.09,.45),(x,y+1.09,2.57),.126,BARK,8)
                start = len(m.triangles)
                m.beam((x,y+1.09,.63),(x,y+1.09,2.35),.71,GOLD,16)
                for z in (.78,1.45,2.08):
                    m.beam((x,y+1.09,z),(x,y+1.09,z+.14),.744,RED,16)
                for k in range(6):
                    a = k*tau/6
                    m.box((x+.71*cos(a),y+1.09+.71*sin(a),1.85),(.08,.24,.29),LAPIS,a)
                act.rig(m,start,act.SPIN,lambda a,b,h:(a-x,b-y-1.09))
        roof(m,x,-.57,2.99,2.42,5.77,.98,TEAL)
        place(m,table,(x,-4.21,0),.65,0,0,0,RED)


BUILDINGS = {
    "WarCouncil":war_council, "Embassy":embassy, "Academy":academy,
    "CommandersHall":commanders_hall, "Treasury":treasury, "Warehouse":warehouse,
    "Hospital":hospital, "SacredOvoo":sacred_ovoo, "FestivalGrounds":festival_grounds,
    "Tavern":tavern, "AncestralShrine":ancestral_shrine, "GreatAssembly":great_assembly,
    "GreatKurultai":great_kurultai, "Sanctuary":sanctuary,
}

