# /// script
# requires-python = ">=3.11"
# dependencies = ["numpy>=2.1,<3", "embreex==4.4.0.post1", "scipy>=1.15,<2", "pillow>=10"]
# ///
"""Bake the city independently of the world export. uv run Tools/Sites/city.py"""
import io
import re
import struct

import numpy as np
from PIL import Image, ImageDraw, ImageFont
from scipy.ndimage import gaussian_filter, zoom
from embreex.mesh_construction import TriangleMesh
from embreex.rtcore_scene import EmbreeScene

import bake
import activity
import ordo
from mesh import Mesh, rgb

OUT = bake.OUT/'City'
SRC = bake.ROOT/'Source/Steppe'
# Read only the asset key, placement and bilingual names. Rules and prices
# after these columns are interpreted by the game, never by the art bake.
CATALOG = re.findall(r'^BUILDING\(\s*(\w+),\s*\w+,\s*(\w+),\s*\d+,\s*"([^"]+)",\s*"([^"]+)",',
                     (SRC/'Buildings.inl').read_text(encoding='utf8'),re.M)


def shadows(scene, size, span):
    t = ((np.arange(size,dtype='f')+.5)/size-.5)*span
    x,y = np.meshgrid(t,t)
    pos = np.stack((x,y,x*0+.072),axis=-1).reshape(-1,3)
    sun = (bake.rays(scene,pos,bake.SUN)<38).astype('f').reshape(x.shape)
    contact = (bake.rays(scene,pos,(0,0,1))<3.25).astype('f').reshape(x.shape)
    return .33*gaussian_filter(sun,size/span*.071)+.28*gaussian_filter(contact,size/span*.32)


def landscape(tris):
    scene = EmbreeScene()
    geometry = TriangleMesh(scene,np.concatenate(tris))
    side = 2048
    shade = shadows(scene,side,128)
    t = ((np.arange(side,dtype='f')+.5)/side-.5)*128
    x,y = np.meshgrid(t,t)
    rng = np.random.default_rng(1206)
    def noise(n):
        return zoom(rng.standard_normal((n,n),dtype='f'),side/n,order=1)
    def color(c):
        return np.array(rgb(c),dtype='f')

    # Vary the turf from sunlit spring grass to a slightly cooler fringe. Ground
    # cover inside the playable rectangle stays flush under any player layout.
    grain = noise(side)
    speck = noise(512)
    cloud = noise(15)
    ax,ay = abs(x),abs(y)
    dx,dy = ax-ordo.LAWN_EAST,ay-ordo.LAWN_NORTH
    edge = np.hypot(np.maximum(dx,0),np.maximum(dy,0))+np.minimum(0,np.maximum(dx,dy))
    sun = bake.ease((4-edge+.85*cloud)/10)
    grass = .42*noise(47)+.32*cloud+.23*noise(180)+.16*speck
    meadow = color(0x87ad58)+sun[:,:,None]*color(0x171907)+grass[:,:,None]*color(0x221508)
    # Short, raked strokes catch light on the blade tips in close views.
    blades = grain+.76*np.roll(grain,1,0)+.56*np.roll(grain,(2,1),(0,1))
    meadow += blades[:,:,None]*color(0x090904)
    # Scattered daisies in loose patches rather than at each tile centre.
    flowers = (noise(96)>1.1) & (grain>2.06)
    meadow[np.roll(flowers,1,0)] *= .85
    meadow[flowers] = meadow[flowers]*.24+color(0xffeeac)*.76

    # A narrow sandstone walk around the buildable area. Only the two gates
    # connect it to the steppe. Its joints and border follow the curves.
    walk = abs(edge-1.28)-.78
    gate = np.maximum(ax-1.85,ordo.LAWN_NORTH+1.22-ay)
    dist = np.minimum(walk,gate)
    lip = speck*.09+grass*.12
    wear = bake.ease((.47-dist+lip)/.58)
    paving = bake.ease((.06-dist+lip*.22)/.14)
    # Flagstones run lengthwise on each side and turn around the corners.
    along = np.where(dx>dy,y,x)
    sy = np.where(walk<gate,edge,ax)/.52+.018*speck
    sx = np.where(walk<gate,along,y)/.81+.5*(np.floor(sy)%2)+.018*speck
    d = np.maximum(abs(sx%1-.5),abs(sy%1-.5))
    blocks = rng.random((256,256),dtype='f')[np.floor(sy).astype(int)%256,np.floor(sx).astype(int)%256]
    road = .9+.15*blocks-.22*bake.ease((d-.39)/.105)+.026*grain+.035*speck
    pavers = color(0xf7e0ba)*road[:,:,None]
    trim = abs(dist+.19)<.065
    pavers[trim] = color(0xc08250)*road[trim,None]
    ground = color(0xc9a671)*(.97+grain*.052+speck*.055)[:,:,None]
    ground += (pavers-ground)*paving[:,:,None]
    meadow += (ground-meadow)*wear[:,:,None]
    meadow *= 1-shade[:,:,None]*np.array([.96,.82,.41],dtype='f')
    return np.clip(meadow,0,255).astype('u1')


def map_shadow(scene):
    # Drape a multiplicative shadow over the actual starter slope, without replacing
    # the world material or editing the baked shadow field of the rest of the map.
    grid = np.fromfile(bake.ROOT/'Content/WorldData/Steppe.grid',dtype='<f',offset=8,
                       count=1025**2).reshape(1025,1025)
    x,y = np.meshgrid(np.arange(-14,18.1,.25),np.arange(-14,14.1,.25))
    u,v = (x+500)/2,(y+508)/2  # SteppeCity::Home on the two-metre lattice.
    a,b = np.floor(u).astype(int),np.floor(v).astype(int)
    u,v = u-a,v-b
    h = np.where(u+v<=1,(1-u-v)*grid[b,a]+u*grid[b,a+1]+v*grid[b+1,a],
                 (u+v-1)*grid[b+1,a+1]+(1-v)*grid[b,a+1]+(1-u)*grid[b+1,a])
    z = h-grid[254,250]+.028
    samples = np.stack((x,y,z),axis=-1).reshape(-1,3)
    direct = (bake.rays(scene,samples,bake.SUN)<34).reshape(x.shape)
    under = (bake.rays(scene,samples,(0,0,1))<8).reshape(x.shape)
    occlusion = .55*gaussian_filter(direct.astype(float),1.15)+.38*gaussian_filter(under.astype(float),2.8)
    vertices = np.zeros(x.shape,dtype=bake.POINT)
    vertices['p'] = np.stack((y,x,z),axis=-1)
    vertices['n'][:,:,2] = 1
    vertices['color'][:,:,:3] = np.round(255*(1-occlusion[:,:,None]*[.94,.82,.62]))
    vertices['color'][:,:,3] = 255
    vertices['uv'] = np.stack((x,y),axis=-1)
    stride = x.shape[1]
    keep = np.maximum.reduce((occlusion[:-1,:-1],occlusion[1:,:-1],occlusion[:-1,1:],occlusion[1:,1:]))>.002
    start = np.arange(x.size).reshape(x.shape)[:-1,:-1][keep]
    indices = (start[:,None]+[0,stride,1,1,stride,stride+1]).astype('<i4')
    (OUT/'MapShade.bin').write_bytes(struct.pack('<i',x.size)+vertices.tobytes()+
                                     struct.pack('<i',indices.size)+indices.tobytes())


def thumbnail(m):
    # Orthographic three-quarter illustration from the same geometry as the playable model.
    scene = EmbreeScene()
    triangles = np.asarray(m.triangles,dtype='f')
    geometry = TriangleMesh(scene,triangles)
    normal = np.cross(triangles[:,1]-triangles[:,0],triangles[:,2]-triangles[:,0])
    normal /= np.maximum(1e-6,np.linalg.norm(normal,axis=1,keepdims=True))
    eye = np.array([.33,-.74,.6],dtype='f')
    eye /= np.linalg.norm(eye)
    right = np.array([-eye[1],eye[0],0],dtype='f')
    right /= np.linalg.norm(right)
    up = np.cross(eye,right)
    pts = triangles.reshape(-1,3)
    box = np.stack((pts@right,pts@up),axis=1)
    center = (box.min(0)+box.max(0))/2
    t = ((np.arange(512,dtype='f')+.5)/512-.5)*np.ptp(box,axis=0).max()*1.05
    u,v = np.meshgrid(t+center[0],center[1]-t)
    pos = (u[:,:,None]*right+v[:,:,None]*up+eye*40).reshape(-1,3)
    ids = scene.run(pos,-eye[None,:])
    key = np.clip(normal@bake.SUN*.58+.54,.18,1.12)
    occlusion = bake.light(scene,triangles.mean(axis=1)+eye*.027)
    col = np.asarray(m.colors,dtype='f')*(.58+.5*key[:,None])*occlusion[:,None]
    rgba = np.zeros((len(pos),4),dtype='u1')
    rgba[ids>=0,:3] = np.clip(col[ids[ids>=0]]*1.09,0,255)
    rgba[ids>=0,3] = 255
    return Image.fromarray(rgba.reshape(512,512,4)).resize((256,256),Image.Resampling.LANCZOS)


def sheet(icons):
    """Only settlement buildings appear here. UVs still index the full atlas."""
    plans = [(i,en,mn) for i,(_,placement,en,mn) in enumerate(CATALOG) if placement=='Settlement']
    bold = ImageFont.truetype('segoeuib.ttf',23)
    body = ImageFont.truetype('segoeui.ttf',21)
    title = ImageFont.truetype('segoeuib.ttf',56)
    w,h = 342,313
    rows = (len(plans)+2+5)//6  # The heading occupies the first two spaces.
    page = Image.new('RGB',(w*6+48,h*rows+48),'#101e29')
    draw = ImageDraw.Draw(page)
    draw.text((58,86),'The Great Steppe',fill='#ffda8c',font=title)
    draw.text((60,169),f'Их Тал    /    {len(plans)} settlement buildings',fill='#f2e1bf',font=bold)
    draw.line((60,242,640,242),fill='#ae874d',width=2)
    for position,(i,english,mongolian) in enumerate(plans):
        row,col = divmod(position+2,6)
        x,y = 24+w*col,24+h*row
        draw.rectangle((x+3,y+3,x+w-3,y+h-3),fill='#193243')
        u,v = i%8*256,i//8*256
        icon = icons.crop((u,v,u+256,v+256)).resize((222,222),Image.Resampling.LANCZOS)
        page.paste(icon,(x+w//2-111,y+13),icon)
        draw.text((x+w//2,y+254),english,fill='#ffebbe',font=bold,anchor='mm')
        draw.text((x+w//2,y+284),mongolian,fill='#bbd5d4',font=body,anchor='mm')
    page.save(OUT/'Catalog.png')


def main():
    import civic, camps, trade
    builds = {'Headquarters':ordo.headquarters,**civic.BUILDINGS,**camps.BUILDINGS,**trade.BUILDINGS}
    slots = {key:i for i,(key,*_) in enumerate(CATALOG)}
    assert len(slots)==len(CATALOG)<=64 and set(builds)==set(slots), set(builds)^set(slots)
    OUT.mkdir(parents=True,exist_ok=True)
    icons = Image.new('RGBA',(2048,2048))
    light = np.zeros((2048,2048),dtype='u1')
    fixed = []
    for name,func in [*((key,builds[key]) for key in slots),
                      ('Exterior',ordo.exterior),('Wall',ordo.wall),('Garden',ordo.garden)]:
        data = io.BytesIO()
        counts = []
        for fine in [True,False]:
            m = Mesh(fine)
            func(m)
            if name=='Headquarters':
                for side in (-1,1):
                    activity.hanging_lamp(m,side*.94,-5.06,3.37)
            if name in builds:
                activity.check(m,name)
            scene,count = bake.write_mesh(data,m,'Node'+name)
            assert 0<count<333333
            counts.append(count)
            if not fine:
                continue
            if name in ('Garden','Wall'):
                fixed.append(np.asarray(m.triangles,dtype='f'))
            if name=='Exterior':
                map_shadow(scene)
            if name in builds:
                row,col = divmod(slots[name],8)
                icons.paste(thumbnail(m),(256*col,256*row))
                light[row*256:row*256+256,col*256:col*256+256] = np.rint(255*shadows(scene,256,24))
        assert counts[0]>counts[1],name
        (OUT/(name+'.bin')).write_bytes(data.getvalue())
        print(f'{name:24} {counts[0]:6}/{counts[1]:6} tris',flush=True)
    icons.save(OUT/'Icons.png')
    sheet(icons)
    np.asarray(icons)[:,:,[2,1,0,3]].tofile(OUT/'Icons.raw')
    light.tofile(OUT/'Shades.raw')
    terrain = landscape(fixed)
    Image.fromarray(terrain[::-1]).save(OUT/'Court.png')
    np.concatenate((terrain[:,:,::-1],np.full((2048,2048,1),255,dtype='u1')),axis=2).tofile(OUT/'Court.raw')
    print('City bake complete',flush=True)


if __name__=='__main__':
    main()
