"""Small landscape groups on the edge of each holy site."""
from math import sin, cos, tau, pi, hypot
from mesh import add, shade
from mountains import polar, cairn, silk
from horses import tether


def tree(m,x,y,h):
    # Short, wind-pruned larch. Staggering the whorls keeps the sky visible.
    u = m.rng.uniform
    m.beam((x,y,-.5),(x+.28,y,h),h*.032,0x5c402d,7,h*.006)
    n = 42 if m.fine else 22
    for i in range(n):
        t = i/n
        a = i*2.4
        p = (x+.28*t,y,h*(.16+.79*t))
        length = h*(.27-.17*t)*u(.76,1.18)
        q = add(p,polar(length,a,length*u(-.21,.21)))
        if m.fine:
            m.beam(p,q,.071,0x4e4233,4,.018)
        col = shade(0x476352,u(.78,1.36)*(.89+.35*t))
        mid = add(p,polar(.56*length,a,length*.06))
        tip = add(mid,(0,0,length*.24))
        sides = 9 if m.fine else 5
        rim = [add(mid,polar(length*u(.37,.66),a+tau*j/sides,length*u(-.37,-.06))) for j in range(sides)]
        for j in range(sides):
            m.tri(rim[j-1],rim[j],tip,col)
            if m.fine:
                tuft = add(rim[j],polar(.27*length,a+tau*j/sides,-length*.19))
                m.tri(rim[j-1],tuft,tip,shade(col,1.13))


def verge(m, kind):
    water = kind in ('Lake','Spring')
    crags = kind in ('Wolf','Peak','Gate')
    char = kind in ('Flame','Black')
    regal = kind in ('White','Palace')
    u = m.rng.uniform
    # An asymmetric treeline on the two sheltered banks.
    if water:
        for x,y,h in [(13.4,8,10.6),(15.9,5.4,6.8),(9.6,13.1,8.7),(-14,-6.2,6.62)]:
            tree(m,x,y,h)
    if crags:
        for x,y,h in [(-13.6,9.2,8.3),(-15.3,5.5,11.5),(14.6,-6.7,7.6)]:
            tree(m,x,y,h)
    if regal:
        tether(m,white=kind=='White')
    if kind=='Golden':
        # Frame the tables with two tall streamers on gilt-banded hitching posts.
        for s in (-1,1):
            x,y = s*8.6,-13.1
            m.beam((x,y,-.23),(x,y,7.3),.27,0x623626,9,.2)
            for z in (1.1,4.8,6.55,7):
                m.beam((x,y,z),(x,y,z+.24),.3,0xe6b956,10)
            silk(m,(x,y,6.53),3.56,.91,0xd48d2d,-.23)
            silk(m,(x,y,5.9),2.3,.43,0x28688f,.2)
            cairn(m,(x,y,0),1.21,1.13,3)
    if kind=='Heaven':
        # Loose stacks of unworked stone at the end of the circumambulation path.
        for a in (-.82,.47,2.92,3.82):
            x,y,_ = polar(16.9,a,0)
            for j in range(3):
                x += u(-.65,.76)
                y += u(-.53,.51)
                for k in range(4-j):
                    r = .82-.13*k
                    m.rock((x,y,k*.32+.13),(r,r*.78,.24),0x998f7a,a+k,n=6)

    rock = (0x56575b if crags else 0x583c36 if char else 0x7e7a63 if water else 0x9c866a)
    stalk = (0x86a55a if water else 0x9b743e if char else 0xb6a263 if not crags else 0x727c53)
    # Broken shelves extend into both sides of a pass. Omit loose rock on the
    # ceremonial aisle and regular seating. The outermost chips can sink into hills.
    if crags or char:
        for s in (-1,1):
            for j in range(9):
                a = ((j-4)*.246 if s==1 else pi+(j-4)*.26)
                x,y,_ = polar(u(15.7,18.3),a,0)
                h = u(.76,3.9) if crags else u(.52,1.27)
                for k in range(4 if m.fine else 1):
                    m.rock((x+u(-1.6,1.6),y+u(-1,1),.38*h),
                           (u(.75,2.5),u(.8,1.44),h),shade(rock,u(.73,1.37)),a+k)
                    h *= .72
    if not m.fine:
        return
    for i in range(61):
        a = i*2.4+u(-.12,.12)
        r = u(13.6,18.8) if not regal else u(16.7,18.5)
        x,y,_ = polar(r,a,0)
        if abs(x)<3.8 or (kind=='Lake' and x>8 and -5<y<1):
            continue
        if regal and (x>16 or (x<-10 and y<-4)):
            continue
        for j in range(6):
            xx,yy = x+u(-2,2),y+u(-2.7,2.7)
            if hypot(xx,yy)>19.1:
                continue
            if not regal and j<3 and kind!='Ancestors':
                d=u(.16,.9)
                m.rock((xx,yy,d*.15),(d,d*.72,d*.66),shade(rock,u(.6,1.36)),u(-pi,pi),5)
            if char and u(0,1)<.63:
                continue
            h = u(.38,1.29)*(1.28 if water else .88)
            c = shade(stalk,u(.72,1.18))
            for k in range(14):
                phi = k*2.4
                p = add((xx,yy,-.06),polar(.32*h,phi,0))
                q = add(p,polar(.14*h,phi+1.52,0))
                tip = add(p,polar(h*u(.22,.61),phi,h*u(.47,1.2)))
                m.tri(p,q,tip,shade(c,u(.81,1.17)))
                if k==1 and (water or regal or kind=='Ancestors'):
                    m.rock(tip,(.12,.12,.14),m.rng.choice((0xe7ddc0,0x7873af,0xd4a753)),n=4)
