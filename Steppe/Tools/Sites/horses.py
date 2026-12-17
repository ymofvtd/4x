"""Saddled horses and a hitching rail at the edge of the court."""
from math import cos, sin, tau, hypot, pi


def _horse(m,x,y,a,coat,hair,cloth,scale):
    def p(u,v,h):
        return (x+scale*(u*cos(a)-v*sin(a)), y+scale*(u*sin(a)+v*cos(a)), scale*h)

    def form(v, sections, color, n=10):
        # Sweep cross sections perpendicular to the top line or limb joint path.
        n = n if m.fine else 5
        for i,(u,h,ry,rz) in enumerate(sections):
            before = sections[max(i-1,0)]
            after = sections[min(i+1,len(sections)-1)]
            du,dh = after[0]-before[0],after[1]-before[1]
            length = hypot(du,dh)
            row = []
            for j in range(n):
                t = tau*j/n
                d = sin(t)*rz/length
                row.append(p(u-dh*d,v+cos(t)*ry,h+du*d))
            if i:
                m.connect(last,row,color)
            if i in (0,len(sections)-1):
                for j in range(2,n):
                    if i:
                        m.tri(row[0],row[j-1],row[j],color)
                    else:
                        m.tri(row[0],row[j],row[j-1],color)
            last = row

    hide, brass, hoof = 0x422620,0xedbc67,0x2a2021
    form(0,[(-1.82,2.21,.22,.36),(-1.61,2.23,.52,.69),(-1.15,2.22,.66,.82),
            (-.83,2.17,.60,.75),(-.18,2.07,.67,.79),(.48,2.13,.68,.83),(.98,2.2,.58,.81),
            (1.38,2.28,.42,.58),(1.49,2.36,.23,.38)],coat,14)
    form(0,[(.72,2.46,.55,.64),(1.08,2.79,.5,.64),(1.38,3.2,.41,.55),
            (1.64,3.52,.34,.44),(1.9,3.78,.28,.36)],coat,12)
    form(0,[(1.64,3.92,.24,.25),(1.92,3.68,.39,.46),(2.16,3.49,.32,.38),
            (2.33,3.24,.26,.26),(2.56,2.99,.24,.23)],coat,12)
    form(0,[(2.42,3.13,.25,.26),(2.6,2.96,.245,.22),(2.68,2.89,.18,.14)],hair)
    form(0,[(-1.62,2.66,.2,.21),(-1.96,2.53,.23,.26),(-2.1,2.04,.21,.24),
            (-2.08,1.51,.26,.25),(-2.27,.85,.24,.21),(-2.53,.48,.05,.07)],hair)
    form(0,[(.44,2.91,.12,.09),(.93,3.36,.18,.17),(1.34,3.86,.18,.22),
            (1.74,4.01,.16,.15),(2.16,3.97,.06,.05)],hair)
    for side in (-1,1):
        v = side*.365
        u = 1.04+.21*side
        b = -1.49-.24*side
        form(v,[(.86,2.71,.2,.28),(1,2.23,.30,.39),(.91,1.66,.21,.25),
                (u,1.09,.14,.16),(u,.83,.106,.109),(u,.45,.116,.13),(u+.13,.21,.12,.14)],coat,8)
        form(v,[(-1.28,2.67,.21,.29),(-1.3,2.12,.32,.45),(-1.01,1.6,.27,.34),
                (b,1.02,.152,.16),(b+.02,.51,.108,.12),(b+.16,.2,.112,.14)],coat,8)
        for foot in (u,b):
            form(v,[(foot,.64,.114,.124),(foot,.4,.144,.14),(foot+.13,.18,.14,.14)],hair,7)
            form(v,[(foot+.12,.28,.145,.15),(foot+.18,.02,.19,.22)],hoof,7)
        form(.19*side,[(1.83,3.94,.10,.13),(1.78,4.2,.1,.135),(1.86,4.44,.018,.024)],coat,7)
        if m.fine:
            for j in range(6):
                i = j*.145
                form(side*(.24+.2*i),[(1.62-i,3.98-.97*i,.1,.098),
                     (1.54-i,3.75-i,.16,.18),(1.56-i,3.30-i,.039,.035)],hair,6)
            for u,v,h,r in [(2.11,.332,3.68,.073),(2.62,.211,3.02,.059)]:
                m.rock(p(u,v*side,h),(r,)*3,0x170f10,n=5)
            m.rope([p(1.72,side*.23,4.02),p(1.95,side*.42,3.53),
                    p(2.43,side*.279,3.08),p(2.53,0,3.32)],.047,hide,5)
            m.rope([p(2.43,side*.28,3.08),p(1.65,side*.47,2.54),p(.34,side*.52,3.02)],.029,hide,5)
            m.rock(p(1.97,side*.429,3.53),(.099,)*3,brass,n=5)
        # The felt pad follows the barrel. Border and lozenges remain clear from above.
        m.box(p(-.18,side*.67,2.38),(1.46*scale,.09,.94*scale),cloth,a)
        if m.fine:
            def pad(u,h):
                return p(u,side*.729,h)
            m.rope([pad(-.85,2.75),pad(-.85,1.99),pad(.49,1.99),pad(.49,2.75)],.043,brass,5)
            for u in (-.58,-.16,.26):
                m.quad(pad(u+.18,2.37),pad(u,2.65),pad(u-.18,2.37),pad(u,2.09),brass)
            m.rope([p(.18,side*.46,3.16),p(.14,side*.79,2.27),p(.24,side*.78,1.83),
                    p(-.11,side*.78,1.83),p(.14,side*.79,2.27)],.038,hide,5)
    m.box(p(-.18,0,2.842),(1.46*scale,1.38*scale,.15),cloth,a)
    form(0,[(-.86,3.32,.49,.11),(-.65,3.04,.54,.153),(-.18,2.99,.42,.13),
            (.21,3.05,.52,.15),(.43,3.44,.39,.086)],0x8b3924)
    if m.fine:
        for u,h in [(-.86,3.32),(.43,3.44)]:
            m.beam(p(u,-.44,h),p(u,.44,h),.074,brass,8)
    return p(2.47,0,2.91)


def tether(m, white=False):
    """A pair stands nose to nose on opposite sides of a low wooden hitching rail."""
    first = _horse(m,-16.4,-10.15,-.42,0xdeb988 if white else 0x9e5231,0x372627,0x1f6084,1)
    second = _horse(m,-13.65,-14.87,pi-.34,0x754430 if white else 0xd4b280,0x28232a,0x973b26,.96)
    for x in (-16.74,-13.43):
        m.beam((x,-12.63,-.4),(x,-12.63,2.52),.149,0x68432e,7)
        if m.fine:
            m.beam((x,-12.63,2.15),(x,-12.63,2.37),.17,0xb08759,7)
    m.beam((-17,-12.63,1.95),(-13.22,-12.63,1.95),.128,0x885537,7)
    for start in (first,second):
        x,y,h = start
        m.rope([start,(x-.1,(y-12.63)/2,1.82),(x,-12.63,1.97)],.044,0xb39465,5)

