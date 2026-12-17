# /// script
# requires-python = ">=3.11"
# dependencies = ["numpy>=2.1,<3", "embreex==4.4.0.post1", "scipy>=1.15,<2"]
# ///
"""New city resident. Coordinates and joint centres follow WorkerMotion.hlsl."""
from math import cos, sin, tau
from pathlib import Path
import struct
import sys

import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'Sites'))
import workers
from mesh import Mesh, rgb

SKIN, HAIR, LOCKS, BROWN = 0xffb787, 0x251f37, 0x39304b, 0x301824
IVORY, GOLD, CORAL, DEEP = 0xfff3c5, 0xffbf43, 0xef5242, 0x162b56
DEEL, TIDE, LAPIS = 0x039aa6, 0x53e1cb, 0x055778
BOOT, SOLE = 0x532942, 0x240f26


def surface_curve(triangles):
    """Project trim and facial details onto the outermost triangle at x, z."""
    patches = np.asarray(triangles)
    origin, u, v = patches[:, 0], patches[:, 1]-patches[:, 0], patches[:, 2]-patches[:, 0]
    det = u[:, 0]*v[:, 2]-u[:, 2]*v[:, 0]
    det[np.abs(det) < 1e-10] = np.nan

    def curve(x, z, offset=0):
        dx, dz = x-origin[:, 0], z-origin[:, 2]
        a = (dx*v[:, 2]-dz*v[:, 0])/det
        b = (dz*u[:, 0]-dx*u[:, 2])/det
        valid = (a >= -1e-6) & (b >= -1e-6) & (a+b <= 1.000001)
        y = (origin[:, 1] + a*u[:, 1] + b*v[:, 1])[valid].max()
        return x, y+offset, z
    return curve


def resident(m, style):
    first = 0
    short = style in (0, 2)

    def joint(tag, side=0):
        nonlocal first
        end = len(m.triangles)
        m.uvs[first:end] = [((tag, side),)*3] * (end-first)
        first = end

    def profile(rows, sides, adjust=None, caps=False):
        """Cross-sections from sole to crown. Color applies to the preceding strip."""
        last = None
        for j, (z, x, y, width, depth, color) in enumerate(rows):
            ring = []
            for i in range(sides):
                a = tau*i/sides
                u, v = -sin(a), cos(a)
                p = (x+width*u, y+depth*v, z)
                ring.append(adjust(p, j, a) if adjust else p)
            if last:
                m.connect(last, ring, color)
            elif caps:
                for k in range(2, sides):
                    m.tri(ring[0], ring[k], ring[k-1], rows[1][-1])
            last = ring
        if caps:
            for k in range(2, sides):
                m.tri(last[0], last[k-1], last[k], color)

    fine = m.fine
    n = 16 if fine else 10
    for s in (-1, 1):
        # A continuous instep from the toes to the calf. Turn the toes up.
        x = s*.126
        def toe(p, j, a):
            u, v, z = p
            lift = max(0, (v-.135)/.13)
            return u+s*max(v, 0)*.14, v, z + .083*lift**3

        profile([
            (0, x, .059, .087, .164, SOLE),
            (.04, x, .074, .097, .189, SOLE),
            (.059, x, .074, .097, .19, GOLD),
            (.111, x, .043, .094, .153, BOOT),
            (.166, x, .008, .083, .105, BOOT),
            (.226, x, 0, .078, .087, BOOT),
            (.37, x, 0, .104, .11, BOOT),
            (.398, x, 0, .107, .11, CORAL),
            (.77, x, 0, .094, .092, DEEP),
        ], 10 if fine else 6, toe, True)
        joint(workers.LEG, s)

    # Fan the pleats from the high waist and cut an asymmetric hem.
    def pleats(p, j, a):
        x, y, z = p
        wave = .06*cos(7*a+z*.77)+.024*sin(4*a-.44)
        extent = max(0, 1-(z-.23)/.61)
        if short:
            x *= 1.14 - .21*extent
            z += (.212 if style == 2 else .276)*extent
        if style == 1:
            y *= 1.05
            z += .07*extent
        return (x*(1+extent*wave), y*(1+extent*wave)-extent*.035,
                z+extent*(.024*sin(3*a)+.03*cos(a)))

    profile([
        (.226, 0, 0, .356, .284, LAPIS),
        (.248, 0, 0, .36, .287, GOLD),
        (.304, 0, 0, .352, .283, LAPIS),
        (.32, 0, 0, .348, .28, TIDE),
        (.476, 0, 0, .303, .234, DEEL),
        (.74, 0, 0, .257, .182, DEEL),
        (.911, 0, 0, .201, .139, DEEL),
    ], 24 if fine else 12, pleats)
    joint(workers.HEM)

    torso = len(m.triangles)
    profile([
        (.855, 0, 0, .224, .16, DEEL),
        (.963, 0, 0, .198, .151, DEEL),
        (1.025, 0, 0, .233, .157, DEEL),
        (1.207, 0, .022, .27, .177, DEEL),
        (1.297, 0, .008, .289, .154, DEEL),
        (1.354, 0, 0, .281, .133, DEEL),
        (1.412, 0, 0, .132, .112, DEEL),
        (1.43, 0, 0, .122, .105, GOLD),
        (1.477, 0, 0, .119, .107, IVORY),
        (1.512, 0, 0, .095, .087, SKIN),
    ], n)
    coat = surface_curve(m.triangles[torso:])

    def fold(p, j, a):
        x, y, z = p
        return x, y, z+.015*sin(a*2+.8*j)

    profile([
        (.845, 0, 0, .244, .178, LAPIS),
        (.871, 0, 0, .247, .179, GOLD),
        (.908, 0, 0, .237, .173, CORAL),
        (.942, 0, 0, .231, .169, 0xdb2b38),
        (.963, 0, 0, .226, .166, GOLD),
    ], n, fold)
    # Curved piping follows the overlapping front of the deel.
    seam = [(-.087, 1.412), (-.081, 1.394), (-.076, 1.381), (-.056, 1.354), (.016, 1.297),
            (.089, 1.25), (.143, 1.207), (.167, 1.169), (.178, 1.111),
            (.182, 1.025), (.163, .963), (.16, .943)]
    last = None
    for x, z in seam:
        row = [coat(x+d, z, .011 if fine else .018) for d in (-.014, .014)]
        if last:
            m.quad(*last, *reversed(row), GOLD)
        last = row

    # A continuous jaw, cheek, eye socket and brow profile. Pull just the nose
    # bridge forward, keeping the neighbouring cheek and eyelid loops intact.
    face = [
        (1.43, .061, .074, .054, .00), (1.453, .114, .123, .044, .00),
        (1.496, .168, .158, .035, .00), (1.536, .202, .18, .024, .00),
        (1.558, .219, .19, .019, .017), (1.58, .231, .198, .017, .037),
        (1.609, .238, .201, .011, .022), (1.648, .244, .204, .004, .012),
        (1.7, .245, .212, 0, .00), (1.788, .228, .193, 0, .00),
        (1.861, .177, .14, 0, .00), (1.9, .089, .081, 0, .00),
    ]
    if not fine:
        face = [face[i] for i in (0, 2, 5, 7, 9, 11)]

    def nose(p, j, a):
        x, y, z = p
        jaw = max(0, (1.61-z)/.18)
        if short:
            x *= 1+.36*jaw
            y += .019*jaw
        if style == 1:
            x *= 1-.095*jaw
        return x, y+face[j][-1]*max(0, cos(a))**31, z

    face_start = len(m.triangles)
    profile([(z, 0, y, w, d, SKIN) for z, w, d, y, _ in face],
            24 if fine else 12, nose, True)
    # Project the eyelids and lips onto the actual triangular face surface.
    # A linearised oval left a visible gap in the profile camera.
    curve = surface_curve(m.triangles[face_start:])

    def line(points, color, offset=0):
        last = None
        for x, z, r in points:
            row = [curve(x, z-r, offset), curve(x, z+r, offset)]
            if last:
                m.quad(last[0], last[1], row[1], row[0], color)
            last = row

    def lens(cx, cz, rx, rz, color, offset, slant=0):
        count = 12 if fine else 8
        ring = []
        for i in range(count):
            a = tau*i/count
            ring.append(curve(cx+rx*cos(a), cz+rz*sin(a)+slant*cos(a), offset))
        centre = curve(cx, cz, offset+.001)
        for i in range(count):
            m.tri(centre, ring[i], ring[i-1], color)

    for s in (-1, 1):
        # Upper lid, sclera, iris and catchlight use different contours.
        x = s*.103
        lens(x, 1.629, .064, .037, BROWN, .006 if fine else .011, s*.009)
        lens(x, 1.624, .057, .031, 0xfff4e2, .0085 if fine else .016, s*.007)
        lens(x*.964, 1.625, .032, .032, BROWN, .011 if fine else .021)
        if fine:
            lens(x*.964, 1.621, .024, .022, 0xa55528, .013)
            lens(x*.964, 1.632, .022, .024, 0x150e1b, .015)
            lens(x*.964+.01, 1.644, .01, .01, 0xffffff, .017)
        if short:
            line([(s*.042, 1.686, .01), (s*.074, 1.692, .014),
                  (s*.113, 1.7, .015), (s*.151, 1.696, .011),
                  (s*.179, 1.68, .002)], HAIR, .007)
        else:
            line([(s*.046, 1.691, .005), (s*.068, 1.699, .01),
                  (s*.093, 1.707, .012), (s*.119, 1.71, .011), (s*.137, 1.708, .009),
                  (s*.175, 1.69, .001)], HAIR, .006)
        if style == 2:
            line([(0, 1.543, .006), (s*.023, 1.543, .013), (s*.05, 1.538, .015),
                  (s*.075, 1.531, .009), (s*.1, 1.536, .001)], HAIR, .008)
        if fine:
            profile([(1.514, s*.224, -.005, .011, .018, SKIN),
                     (1.568, s*.234, -.003, .035, .035, SKIN),
                     (1.613, s*.235, -.004, .028, .026, SKIN),
                     (1.629, s*.232, -.002, .012, .017, SKIN)], 7)
    line([(-.065, 1.523, .002), (-.042, 1.51, .007), (0, 1.505, .011),
          (.042, 1.51, .007), (.065, 1.523, .002)], 0x742f27 if short else 0xb53542, .005)

    # Side-parted hairline, swept towards the nape behind the ears.
    def hairline(p, j, a):
        x, y, z = p
        fringe = .27*max(0, cos(a))**.42 + .023*sin(3*a) - .021*cos(2*a)
        return x, y, z+fringe*max(0, 1-j*.25)

    profile([(1.51, 0, -.038, .24, .223, HAIR), (1.582, 0, -.032, .262, .254, HAIR),
             (1.699, 0, -.03, .274, .256, HAIR), (1.804, 0, -.021, .246, .227, HAIR),
             (1.899, 0, -.014, .187, .171, HAIR), (1.941, 0, -.015, .097, .097, HAIR),
             (1.953, 0, -.017, .029, .029, HAIR)], n, hairline, True)
    if style == 0:
        profile([(1.811, 0, -.144, .079, .067, HAIR),
                 (1.878, 0, -.147, .097, .08, CORAL),
                 (1.91, 0, -.142, .108, .091, GOLD),
                 (1.965, 0, -.148, .128, .099, HAIR),
                 (2.013, 0, -.135, .099, .071, HAIR),
                 (2.041, 0, -.128, .031, .023, LOCKS)], n, caps=True)
    elif style == 1:
        # A high knot with a woven wrap.
        profile([(1.767, 0, -.201, .11, .088, HAIR),
                 (1.816, 0, -.218, .146, .114, HAIR),
                 (1.892, 0, -.206, .172, .132, CORAL),
                 (1.931, 0, -.197, .167, .139, GOLD),
                 (1.993, 0, -.189, .138, .114, HAIR),
                 (2.031, 0, -.176, .069, .066, LOCKS)], n, caps=True)
        for s in (-1, 1):
            profile([(1.469, s*.245, .006, .009, .008, GOLD),
                     (1.51, s*.245, .006, .027, .026, TIDE),
                     (1.536, s*.243, .006, .012, .011, GOLD),
                     (1.565, s*.239, .006, .011, .01, GOLD)], 7, caps=True)
    elif style == 2:
        # A crimson wrap and a single plait falling from the nape.
        profile([(1.735, 0, -.023, .273, .26, DEEL),
                 (1.757, 0, -.024, .285, .269, GOLD),
                 (1.793, 0, -.02, .282, .269, DEEL),
                 (1.818, 0, -.019, .271, .257, CORAL),
                 (1.821, 0, -.019, .246, .214, CORAL)], n, fold)
    for s in {2: [0], 3: [-1, 1]}.get(style, []):
        # Alternate the two lobes crossing the centre seam of each plait.
        strands = 2 if fine else 1
        for k in range(strands):
            rows = []
            steps = 12 if fine else 6
            for j in range(steps+1):
                t = j/steps
                twist = tau*t*3.5 + k*tau/2
                x = s*(.172+.044*sin(tau*t*.71))+.026*sin(twist)
                y = -.179-.045*sin(tau*t*.48)+.018*cos(twist)+.064*t**6
                r = (.029 + t*.026) * (1 if fine else 1.41)
                rows.append((.938+t*.813, x, y, r, r*.95, HAIR if k == 0 else LOCKS))
            profile(rows, 5, caps=True)
        profile([(.797, s*.161, -.179, .014, .01, HAIR),
                 (.881, s*.168, -.18, .053, .045, HAIR),
                 (.943, s*.172, -.18, .04, .037, HAIR),
                 (.983, s*.179, -.188, .054, .052, GOLD)], 7 if fine else 5, caps=True)
    joint(workers.BODY)

    for s in (-1, 1):
        x = s*.32
        # Taper at the elbow and gather above the cuff. Both segments overlap
        # around the motion pivot so the sleeve stays closed during a swing.
        sides = 9 if fine else 6
        profile([(.96, x, 0, .072, .068, DEEL),
                 (1.017, x, 0, .094, .092, DEEL),
                 (1.145, x, 0, .097, .097, DEEL),
                 (1.293, s*.301, 0, .11, .13, DEEL),
                 (1.36, s*.277, 0, .098, .108, DEEL),
                 (1.391, s*.231, 0, .077, .081, DEEL),
                 (1.403, s*.193, 0, .046, .043, DEEL)], sides, caps=True)
        joint(workers.UPPER, s)
        profile([(.735, x, 0, .073, .076, LAPIS),
                 (.752, x, 0, .081, .083, GOLD),
                 (.811, x, 0, .095, .094, IVORY),
                 (.826, x, 0, .1, .098, GOLD),
                 (.871, x, .002, .108, .109, LAPIS),
                 (.927, x, .002, .1, .108, DEEL),
                 (1.037, x, 0, .088, .09, DEEL),
                 (1.067, x, 0, .06, .062, DEEL)], sides, caps=True)
        profile([(.646, x, .02, .044, .058, SKIN),
                 (.699, x, .016, .059, .079, SKIN),
                 (.752, x, 0, .054, .064, SKIN)], 8 if fine else 5, caps=True)
        if fine:
            for k in range(4):
                y = .063-k*.03
                z = [.59, .575, .58, .596][k]
                profile([(z, x-.022*s, y, .013, .011, SKIN),
                         (z+.016, x-.007*s, y, .023, .016, SKIN),
                         (.652, x+.009*s, y, .027, .017, SKIN),
                         (.678, x+.011*s, y, .026, .016, SKIN)], 5, caps=True)
        profile([(.636, x-.051*s, .072, .013, .016, SKIN),
                 (.661, x-.044*s, .084, .025, .022, SKIN),
                 (.716, x-.018*s, .049, .032, .033, SKIN)], 6, caps=True)
        joint(workers.LOWER, s)

    # The four profiles share pose tags and grip coordinates. Keep their
    # original costume families recognisable from above and at a distance.
    skin, coat_color, trim, belt = workers.DYES[style]
    colors = {
        rgb(SKIN): rgb(skin), rgb(DEEL): rgb(coat_color), rgb(TIDE): rgb(trim),
        rgb(CORAL): rgb(belt), rgb(0xdb2b38): rgb((0xdf371b, 0x108eac, 0xc47318, 0xdf651e)[style]),
        rgb(LAPIS): rgb((0x112854, 0x5b122e, 0x431329, 0x055778)[style]),
    }
    if style != 3:
        m.colors = [colors.get(c, c) for c in m.colors]
    if short:
        for i, (tri, uv) in enumerate(zip(m.triangles, m.uvs)):
            tag, side = uv[0]
            if tag == workers.BODY:
                m.triangles[i] = [(x*1.13, y*1.17, z) if z < 1.42 else (x, y, z)
                                  for x, y, z in tri]
            if tag == workers.UPPER:
                m.triangles[i] = [((x-.32*side)*1.11+.32*side, y*1.14, z) for x, y, z in tri]

    # Copy only the existing work prop channels. They share the original
    # contact point and timing, and cost no additional draw call.
    legacy = Mesh(fine)
    workers.resident(legacy, style)
    for tri, color, uv in zip(legacy.triangles, legacy.colors, legacy.uvs):
        if uv[0][0] >= workers.TOOL:
            m.tri(*tri, color, uv)
    assert all(1 <= uv[0][0] <= workers.CHIP for uv in m.uvs)


def write(out, m):
    """Keep normals continuous within a joint while preserving hard corners."""
    start = out.tell()
    workers.bake.write_mesh(out, m, 'Worker')
    data = out.getbuffer()
    count, = struct.unpack_from('<i', data, start)
    v = np.frombuffer(data, dtype=workers.bake.POINT, count=count, offset=start+4)
    body = v['uv'][:, 0] < workers.TOOL
    positions, ids = np.unique(np.hstack((v['p'][body], v['uv'][body])), axis=0,
                               return_inverse=True)
    normals = np.zeros_like(positions[:, :3])
    np.add.at(normals, ids, v['n'][body])
    normals /= np.maximum(1e-7, np.linalg.norm(normals, axis=1, keepdims=True))
    valid = np.sum(normals[ids]*v['n'][body], axis=1) > .57
    v['n'][np.flatnonzero(body)[valid]] = normals[ids[valid]]
    # The exporter samples occlusion inside each face. Average it back onto
    # shared positions to avoid abrupt light changes across cheeks and folds.
    tris = np.asarray(m.triangles)
    areas = np.cross(tris[:, 1]-tris[:, 0], tris[:, 2]-tris[:, 0])
    pigment = np.asarray(m.colors)[np.linalg.norm(areas, axis=1) > 1e-5].repeat(3, axis=0)[body]
    ao = v['color'][body, :3].sum(axis=1)/pigment.sum(axis=1)
    intensity = np.bincount(ids, weights=ao)/np.bincount(ids)
    v['color'][body, :3] = np.rint(pigment*intensity[ids, None])
    return count//3


if __name__ == '__main__':
    import io
    workers.OUT.mkdir(parents=True, exist_ok=True)
    for index in range(len(workers.DYES)):
        buf = io.BytesIO()
        for fine in (True, False):
            mesh = Mesh(fine)
            resident(mesh, index)
            total = write(buf, mesh)
            print(f'Resident{index}', 'near' if fine else 'far', total, 'triangles')
            assert 1000 <= total <= 4000
        (workers.OUT/f'Resident{index}.bin').write_bytes(buf.getvalue())
