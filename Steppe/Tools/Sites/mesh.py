"""Mesh primitives in east, north, up coordinates. Lengths are metres."""
from math import cos, sin, tau, sqrt
from random import Random


def add(a, b):
    return (a[0]+b[0], a[1]+b[1], a[2]+b[2])


def sub(a, b):
    return (a[0]-b[0], a[1]-b[1], a[2]-b[2])


def mul(a, t):
    return (a[0]*t, a[1]*t, a[2]*t)


def cross(a, b):
    return (a[1]*b[2]-a[2]*b[1], a[2]*b[0]-a[0]*b[2], a[0]*b[1]-a[1]*b[0])


def unit(a):
    return mul(a, 1/max(1e-10, sqrt(a[0]**2+a[1]**2+a[2]**2)))


def rgb(c):
    if isinstance(c, int):
        return (c >> 16, (c >> 8) & 255, c & 255)
    return c


def shade(c, t):
    return tuple(min(255, max(0, round(k*t))) for k in rgb(c))


class Mesh:
    def __init__(self, fine=True):
        self.fine = fine
        self.rng = Random(1206)
        self.triangles = []
        self.colors = []
        self.uvs = []
        # Keep random surface chips independent of the layout's random sequence.
        self.chip = Random(193)

    def tri(self, a, b, c, col, uv=None):
        self.triangles.append((a, b, c))
        self.colors.append(rgb(col))
        self.uvs.append(uv or ((0, 0),)*3)

    def quad(self, a, b, c, d, col, uv=None):
        self.tri(a, b, c, col, uv[:3] if uv else None)
        self.tri(a, c, d, col, (uv[0], uv[2], uv[3]) if uv else None)

    def connect(self, lo, hi, col):
        for i in range(len(lo)):
            self.quad(lo[i-1], lo[i], hi[i], hi[i-1], col)

    def box(self, center, size, col, angle=0):
        x, y, z = center
        w, d, h = mul(size, .5)
        cs, sn = cos(angle), sin(angle)
        lower, upper = [[(x+i*cs-j*sn, y+i*sn+j*cs, z+k)
                         for i, j in ((-w,-d),(w,-d),(w,d),(-w,d))] for k in (-h, h)]
        self.connect(lower, upper, col)
        self.quad(*upper, col)
        self.quad(*reversed(lower), col)

    def beam(self, start, end, r, col, n=8, r2=None):
        axis = unit(sub(end, start))
        u = unit(cross(axis, (0,0,1) if abs(axis[2]) < .98 else (1,0,0)))
        v = cross(axis, u)
        rim = [add(mul(u,cos(tau*i/n)), mul(v,sin(tau*i/n))) for i in range(n)]
        low = [add(start, mul(p,r)) for p in rim]
        high = [add(end, mul(p,r if r2 is None else r2)) for p in rim]
        self.connect(low, high, col)
        for i in range(2, n):
            self.tri(low[0], low[i], low[i-1], col)
            self.tri(high[0], high[i-1], high[i], col)

    def lathe(self, center, profile, col, n=32):
        prev = None
        for radius, z in profile:
            row = [add(center, (radius*cos(tau*i/n), radius*sin(tau*i/n), z)) for i in range(n)]
            if prev is not None:
                self.connect(prev, row, col)
            prev = row

    def rock(self, center, radii, col, angle=0, n=8):
        # Rough-hewn, tilted, broken bevels rather than regular spheres.
        rx, ry, rz = radii
        noise = self.chip.uniform
        a, b = cos(angle), sin(angle)
        tilt, pitch = noise(-.21,.21), noise(-.15,.15)
        rim = []
        for i in range(n):
            t = (i+noise(-.23,.23))*tau/n
            rim.append((cos(t)*noise(.85,1.12), sin(t)*noise(.84,1.12)))
        rows = [(-.92,.66), (-.24,1.0), (.54,.89), (.89,.60)] if self.fine and n>=6 else [(-.92,.72), (.08,1.), (.82,.55)]
        prev = None
        for z, w in rows:
            row = []
            for u, v in rim:
                x = rx*(u*w*noise(.86,1.08)+tilt*z)
                y = ry*(v*w*noise(.89,1.09)+pitch*z)
                h = rz*(z+u*tilt+v*pitch+noise(-.11,.11))
                row.append(add(center, (a*x-b*y,a*y+b*x,h)))
            if prev is None:
                for i in range(2, n):
                    self.tri(row[0], row[i], row[i-1], col)
            else:
                self.connect(prev, row, shade(col, .94+.10*z))
            prev = row
        for i in range(2, n):
            self.tri(row[0], row[i-1], row[i], shade(col,1.04))

    def rope(self, points, r, col, n=5):
        for p, q in zip(points, points[1:]):
            self.beam(p, q, r, col, n)

    def ribbon(self, points, width, col):
        # A strip with a folded weft, pinned at the knot and free at the tip.
        prev = None
        for i, p in enumerate(points):
            t = i/(len(points)-1)
            v = unit(sub(points[min(i+1,len(points)-1)], points[max(0,i-1)]))
            side = unit(cross(v, (.12, -1, .24)))
            side = mul(side, width*.5*min(1, .6+t*4))
            row = [sub(p,side), add(p, mul(cross(v,side),.18)), add(p,side)]
            if prev:
                for j in range(2):
                    self.quad(prev[j], row[j], row[j+1], prev[j+1], shade(col,1-.11*j),
                              [(40, (i-1)/(len(points)-1)), (40,t), (40,t), (40,(i-1)/(len(points)-1))])
            prev = row
