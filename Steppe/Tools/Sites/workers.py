# /// script
# requires-python = ">=3.11"
# dependencies = ["numpy>=2.1,<3", "embreex==4.4.0.post1", "scipy>=1.15,<2"]
# ///
"""City residents. Run Tools/Steppe.ps1 Workers to bake and import both LODs."""
import struct
from math import sin, cos, tau

import numpy as np
import bake
from mesh import Mesh, add, shade

OUT = bake.OUT/'City'
# UV0 is (joint, side) for WorkerMotion.hlsl. In the modelling frame +Y is forward.
BODY, HEM, LEG, UPPER, LOWER, TOOL, WOOD, CHIP = range(1, 9)
HAIR, BOOT, BRASS = 0x231a24, 0x462332, 0xffc557
# Skin, deel, contrasting trim, sash.
DYES = [(0xd78750,0x1556ae,0x42bce1,0xfa4a1d), (0xf8b781,0xb0223f,0xffb15c,0x38d8d8),
        (0xe49961,0x74314a,0xff7731,0xffc027), (0xe89a65,0x087e96,0x8ff2dd,0xff9e21)]


def resident(m, style):
    woman = style % 2
    skin, coat, edge, sash = DYES[style]
    n = 12 if m.fine else 7
    start = 0

    def joint(tag, side=0):
        nonlocal start
        end = len(m.triangles)
        m.uvs[start:end] = [((tag, side),)*3]*(end-start)
        start = end

    def shape(center, rings, color, sides=n):
        # Each ring is (height, width radius, depth radius, optional forward shift).
        last = None
        for h, w, d, *offset in rings:
            row = [add(center, (w*cos(tau*i/sides),d*sin(tau*i/sides)+(offset or [0])[0],h))
                   for i in range(sides)]
            if last:
                m.connect(last,row,color)
            last = row

    def oval(p, w, d, h, color, sides=8):
        layers = [(-1,.14),(-.6,.8),(.13,1),(.72,.75),(1,.08)] if m.fine else [(-1,.22),(0,1),(1,.22)]
        shape(p,[(z*h,r*w,r*d) for z,r in layers],color,sides if m.fine else 5)

    for s in (-1,1):
        x = s*.13
        m.beam((x,0,.31),(x,0,.89),.115,0x3a3042,7,.135)
        shape((x,0,0),[(.04,.104,.108),(.27,.097,.104),(.42,.122,.12)],BOOT,7)
        oval((x,.065,.086),.115,.185,.091,BOOT)
        if m.fine:
            m.beam((x,0,.36),(x,0,.404),.124,0xb15c2c,8)
            m.beam((x,.14,.08),(x,.255,.138),.094,BOOT,6,.033)
        joint(LEG,s)

    hem = .29 if woman else .545
    width = .35 if woman else .326
    shape((0,0,0),[(hem,width,.274),(.745,.292,.206),(.98,.224,.175)],coat)
    shape((0,0,0),[(hem,width+.006,.28),(hem+.04,width,.276)],edge)
    if m.fine:
        m.beam((.041,.26,hem),(.16,.156,.88),.017,BRASS,5)
        m.beam((-.18,.18,.91),(-.24,.22,hem+.08),.048,sash,5,.06)
        m.beam((-.18,.18,.91),(-.124,.252,hem+.155),.036,sash,5,.047)
    joint(HEM)

    if woman:
        shape((0,0,0),[(.86,.236,.177),(1.02,.212,.158),(1.24,.27,.216,.022),
              (1.36,.285,.174),(1.445,.148,.136)],coat)
        m.beam((0,0,1.383),(0,0,1.477),.143,edge,9)
        if m.fine:
            m.rope([(-.116,.091,1.443),(.02,.197,1.31),(.145,.198,1.21),(.205,.08,.95)],.021,BRASS)
            for i in range(3):
                oval((.174,.184-.025*i,1.21-.066*i),.021,.028,.021,BRASS,5)
    else:
        # Broad shoulders, tapered waist, folded top of the deel over the sash.
        shape((0,0,0),[(.86,.257,.193),(1.04,.25,.182),(1.29,.35,.219),
              (1.374,.325,.178),(1.472,.142,.122)],skin)
        if m.fine:
            for s in (-1,1):
                oval((s*.144,.146,1.272),.166,.098,.118,skin)
                oval((s*.127,-.124,1.29),.176,.096,.153,skin)
        m.beam((0,0,.945),(0,0,1.024),.243,edge,9,.259)
    m.beam((0,0,.85),(0,0,.968),.267 if woman else .283,sash,10,.258 if woman else .272)
    m.box((-.06,.265,.91),(.112,.05,.103),BRASS)
    m.beam((0,0,1.35),(0,.017,1.576),.115,skin,9)
    # Jaw, cheekbones and hairline. Keep the eyes visible from above.
    shape((0,.026,0),[(1.428,.084,.092,.06),(1.531,.18,.187,.027),(1.684,.211,.205),
          (1.8,.182,.161),(1.85,.01,.01)],skin)
    shape((0,0,0),[(1.56,.193,.146,-.08),(1.713,.226,.226),
          (1.839,.182,.19),(1.9,.047,.055)],HAIR)
    oval((0,-.134,1.673),.208,.121,.19,HAIR)
    if style != 2:
        oval((0,-.133,1.871),.133,.121,.134,HAIR)
        m.beam((0,-.122,1.848),(0,-.122,1.895),.135,sash,9,.127)
    if style == 2:
        m.beam((0,0,1.719),(0,0,1.774),.232,coat,10)
        m.beam((0,-.19,1.746),(.23,-.3,1.57),.049,coat,5,.04)
    if style == 1:
        m.beam((-.195,-.134,1.871),(.195,-.134,1.871),.025,BRASS,6)
    for s in (-1,1):
        oval((s*.189,.007,1.575),.044,.056,.064,skin,6)
        if woman:
            m.beam((s*.2,.03,1.565),(s*.218,.054,1.449),.029,BRASS,6,.019)
            oval((s*.218,.054,1.449),.034,.034,.044,0x15dbdf,6)
            if style == 3:
                m.rope([(s*.156,-.138,1.73),(s*.175,-.204,1.46),(s*.159,-.24,1.11)],.056,HAIR)
                m.beam((s*.159,-.24,1.14),(s*.147,-.236,1.065),.057,sash,6)
        if m.fine:
            oval((s*.089,.23,1.607),.032,.017,.031,HAIR,6)
            m.beam((s*.049,.239,1.647),(s*.135,.203,1.665),.014,HAIR,5)
    if m.fine:
        oval((0,.24,1.563),.032,.036,.044,shade(skin,1.04),6)
        m.beam((-.046,.207,1.503),(.046,.207,1.503),.012,0x9b3e39,5)
    joint(BODY)

    for s in (-1,1):
        x = s*.32
        sleeve = coat if woman else skin
        oval((x,0,1.324),.111 if woman else .147,.139,.14,sleeve)
        m.beam((x,0,1.329),(x,0,.994),.123,sleeve,8,.106)
        if not woman and m.fine:
            oval((x,.022,1.151),.124,.129,.168,skin)
        joint(UPPER,s)
        m.beam((x,0,1.042),(x,0,.721),.111,sleeve,8,.073)
        m.beam((x,0,.809),(x,0,.734),.095,edge if woman else BOOT,8,.083)
        if m.fine:
            m.beam((x,0,.776),(x,0,.749),.096,BRASS,8)
        oval((x,0,.683),.085,.092,.107,skin)
        joint(LOWER,s)

    # Tool and chopping block are folded away in the vertex shader until arrival.
    m.beam((0,-.215,0),(0,.593,0),.044,0xb36324,7)
    m.beam((0,-.222,0),(0,-.157,0),.052,BOOT,7)
    if woman:
        m.box((0,.535,0),(.205,.212,.367),0xa55321)
        for s in (-1,1):
            m.box((0,.535,s*.133),(.217,.226,.044),0x374050)
    else:
        m.box((0,.535,.04),(.147,.164,.22),0x344358)
        shape((0,.56,0),[(-.196,.025,.186),(-.142,.048,.17),(.05,.079,.078)],0x56758a,6)
        shape((0,.56,0),[(-.209,.021,.19),(-.154,.057,.181)],0xd6eef4,6)
    joint(TOOL)
    for x in (-.29,.29):
        m.beam((x,.98,0),(x,.98,.32),.164,0x794022,7,.136)
    m.beam((-.475,.98,.351),(.475,.98,.351),.157,0xb46122,9)
    for s in (-1,1):
        m.beam((.477*s,.98,.351),(.49*s,.98,.351),.136,0xffce7b,8)
    joint(WOOD)
    for s in (-1,1):
        m.box((0,.98,.515),(.088,.047,.042),0xffc565)
        joint(CHIP,s)


def shadow():
    # Soft multiplicative contact patch with a short tail pointing away from the sun.
    vertices = np.zeros((13,17),dtype=bake.POINT)
    x,y = np.meshgrid(np.linspace(-.64,1.33,17),np.linspace(-.68,.99,13))
    strength = .65*np.exp(-7*(x*x+y*y))+.34*np.exp(-4*(x-.54)**2-9*(y-.21)**2)
    vertices['p'] = np.stack((y,x,x*0+.016),axis=-1)
    vertices['n'][:,:,2] = 1
    vertices['color'][:,:,:3] = np.round(255*(1-strength[:,:,None]*[.92,.82,.61]))
    indices = (np.arange(x.size).reshape(x.shape)[:-1,:-1,None]+[0,17,1,1,17,18]).astype('<i4')
    (OUT/'WorkerShade.bin').write_bytes(struct.pack('<i',x.size)+vertices.tobytes()+
                                       struct.pack('<i',indices.size)+indices.tobytes())


if __name__ == '__main__':
    OUT.mkdir(parents=True,exist_ok=True)
    shadow()
    for style in range(len(DYES)):
        with (OUT/f'Worker{style}.bin').open('wb') as out:
            for fine in (True,False):
                model = Mesh(fine)
                resident(model,style)
                assert all(1 <= tri[0][0] <= CHIP for tri in model.uvs)
                _,count = bake.write_mesh(out,model,'Worker')
                print(f'Worker {style} {"near" if fine else "far"}: {count} triangles')
