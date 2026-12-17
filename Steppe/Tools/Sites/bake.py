# /// script
# requires-python = ">=3.11"
# dependencies = ["numpy>=2.1,<3", "embreex==4.4.0.post1", "scipy>=1.15,<2"]
# ///
"""uv run Tools/Sites/bake.py. All outputs go under Saved/Exchange/Sites."""
import io
import argparse
import re
import struct
from pathlib import Path

import numpy as np
from embreex.mesh_construction import TriangleMesh
from embreex.rtcore_scene import EmbreeScene

from approaches import verge
import court
import mountains
import passgate
import waters
import zones
from mesh import Mesh, rgb

ROOT = Path(__file__).resolve().parents[2]
BASE = ROOT/'Saved/Exchange'
OUT = BASE/'Sites'
POINT = np.dtype([('p','<3f'), ('n','<3f'), ('color','4u1'), ('uv','<2f')])
SAMPLE = np.dtype([('h','<f'), ('heat','<f'), ('color','4u1')])
SUN = (-.62, -.25, .74)
SOILS = dict(Heaven=0x988566, Peak=0x777676, Gate=0x938877, Spring=0x758554,
             Lake=0x628366, Ancestors=0xa09364, Wolf=0x777672, Golden=0xa2704c,
             White=0xc29d62, Palace=0xb48b56, Flame=0x73483a, Black=0x675b52)


def read_int(src):
    return struct.unpack('<i',src.read(4))[0]


def placements(grid):
    table = (ROOT/'Source/Steppe/Sites.inl').read_text(encoding='utf-8')
    sites = re.findall(r'^PLACE\("([^"]+)",\s*(\w+),\s*([.\d]+)\)',table,re.M)
    src = io.BytesIO(grid)
    assert struct.unpack('<ii',src.read(8)) == (0x53545001,1206)
    src.seek(8+4*1025**2)
    assert read_int(src)==384**2
    src.seek(384**2*14,1)
    assert read_int(src)==len(sites)==43
    result = {kind: [] for kind in SOILS}
    count = 0
    for key, kind, size in sites:
        x,y,tier = struct.unpack('<ffi',src.read(12))
        label = src.read(read_int(src)).decode()
        if label=='Ovoo':
            count += 1
            label += f'{count:02d}'
        assert label==key, (label,key)
        result[kind].append((x,y,float(size)))
    assert all(result.values()) and len(result['Flame'])==len(result['Heaven'])==1
    return result


def legacy_kit(out, moved, steep, rocks, grid, shadows):
    # Retain offsets of the legacy instance buffers for re-seating after grading.
    src = io.BytesIO((BASE/'Kit.bin').read_bytes())
    heights = np.frombuffer(grid,dtype='<f',count=1025**2,offset=8).reshape(1025,1025)
    count = read_int(src)
    # Four old site meshes become twelve. One river bridge becomes one gatehouse.
    out.write(struct.pack('<i',count-4+len(SOILS)))
    removed = []
    offsets = []
    for i in range(count):
        start = src.tell()
        name = src.read(read_int(src)).decode()
        for _ in range(read_int(src)):
            src.seek(read_int(src)*POINT.itemsize,1)
            src.seek(read_int(src)*4,1)
        instances = read_int(src)
        pos = src.tell()
        transforms = np.frombuffer(src.read(instances*40),dtype='<f').reshape(-1,10).copy()
        if name.startswith('Site'):
            removed.append(name)
        else:
            transforms = zones.scenery(name,transforms,moved,steep,heights,shadows)
            if transforms is None:
                removed.append(name)
                continue
            if name in rocks:
                transforms = np.vstack((transforms,rocks[name]))
            if name.startswith('Node'):
                data = name.encode()
                out.write(struct.pack('<i',len(data))+data+struct.pack('<i',2))
                # Keep the mesh path in the original kit. The generated worksite is iron.
                worksite = 'NodeIron' if name=='NodeMetal' else name
                out.write((OUT/(worksite+'.bin')).read_bytes())
            else:
                out.write(src.getbuffer()[start:pos-4])
            out.write(struct.pack('<i',len(transforms)))
            if len(transforms):
                offsets.append((out.tell(),len(transforms)))
            out.write(transforms.tobytes())
    assert len(removed)==5 and 'RiverGate' in removed and not src.read(1)
    return offsets


def reseat(out, offsets, grid, surface):
    # Same triangle diagonal and graded spacing as FSteppeGrid::Height.
    delta = surface - np.frombuffer(grid,dtype='<f',count=1025**2,offset=8).reshape(1025,1025)
    for pos,count in offsets:
        out.seek(pos)
        transforms = np.fromfile(out,dtype='<f',count=count*10).reshape(count,10)
        xy = transforms[:,:2].astype(float)
        coords = np.clip(np.where(xy<=512,(xy+512)/2,512+(xy-512)/4),0,1024)
        ij = np.minimum(coords.astype(int),1023)
        j,i = ij.T
        v,u = (coords-ij).T
        lift = np.where(u+v<1,
                        delta[j,i]*(1-u-v)+delta[j,i+1]*u+delta[j+1,i]*v,
                        delta[j+1,i+1]*(u+v-1)+delta[j,i+1]*(1-v)+delta[j+1,i]*(1-u))
        if np.any(lift):
            transforms[:,2] += lift
            out.seek(pos)
            out.write(transforms.tobytes())


def rays(scene, pos, direction):
    return scene.run(np.ascontiguousarray(pos,dtype='f'), np.array([direction],dtype='f'), query='DISTANCE')


def light(scene, points):
    # Hemisphere visibility, with a shorter reach for the contact term.
    ao = np.zeros(len(points),dtype='f')
    for i in range(10):
        z = (i+.5)/10
        r = (1-z*z)**.5
        d = rays(scene,points,(r*np.cos(i*2.4),r*np.sin(i*2.4),z))
        ao += np.maximum(0,1-d/3.3)
    sun = rays(scene,points,SUN)
    return 1-.033*ao-.25*(sun<50)


def write_mesh(out, m, kind):
    tris = np.array(m.triangles,dtype='f')
    normals = np.cross(tris[:,1]-tris[:,0],tris[:,2]-tris[:,0])
    valid = np.linalg.norm(normals,axis=1)>1e-5
    tris, normals = tris[valid], normals[valid]
    assert np.isfinite(tris).all() and len(tris)>0
    normals /= np.linalg.norm(normals,axis=1,keepdims=True)
    uvs = np.array(m.uvs,dtype='f')[valid]
    assert (uvs[:,:,0] < -1.5).any() == (kind=='Flame')
    # Flame tongues transmit light and don't cast solid shadows.
    scene = EmbreeScene()
    casts = uvs[:,0,0]>=0
    if kind.startswith('Node') and np.any(uvs[:,0,0]>=64):
        from activity import UNBAKED
        casts &= ~np.isin(np.floor(uvs[:,0,0]),UNBAKED)
    mesh = TriangleMesh(scene, tris[casts])
    colors = np.array(m.colors,dtype='f')[valid]
    a = np.zeros((len(tris),3),dtype=POINT)
    # Sample just inside each triangle so edges and corners get soft occlusion.
    samples = .89*tris+.11*np.mean(tris,axis=1,keepdims=True)
    samples[:,:,2] += .016 if kind.startswith('Node') else .045
    intensity = light(scene,samples.reshape(-1,3)).reshape(-1,3)
    a['color'][:,:,:3] = np.clip(colors[:,None,:]*intensity[:,:,None],0,255)
    # Reflect the basis from ENU into Unreal. Reverse winding on export.
    a['p'] = tris[:,:,[1,0,2]]
    a['n'] = normals[:,None,[1,0,2]]
    a['uv'] = uvs
    a['uv'][:,:,0][uvs[:,:,0]==0] = 30
    # Stalks use the loose-cloth wind channel with a smaller tip excursion.
    stalks = uvs[:,:,0]==41
    a['uv'][:,:,0][stalks] = 40
    a['uv'][:,:,1][stalks] *= .32
    out.write(struct.pack('<i',a.size))
    out.write(a.tobytes())
    out.write(struct.pack('<i',a.size))
    out.write(np.arange(a.size,dtype='<i4').reshape(-1,3)[:,::-1].tobytes())
    return scene,len(tris)


def ease(v):
    v = np.clip(v,0,1)
    return v*v*(3-2*v)


def ground(terrain,shadows,kind,scene,x,y,scale):
    # Regrade only the reserved footprint. The camera/picking lattice is derived
    # from this same surface below. Terrain has a 64-sample apron on each side.
    axis = np.arange(1025)
    axis = np.where(axis<=512,axis*2-512,axis*4-1536)
    def span(coord):
        gap = scale*30+4
        return slice(*np.searchsorted(axis,[coord-gap,coord+gap]))
    a,b = span(x),span(y)
    patch = terrain[64:-64,64:-64][b,a]
    u,v = np.meshgrid((axis[a]-x)/scale,(axis[b]-y)/scale)
    r = np.hypot(u,v)
    height = float(patch['h'][np.unravel_index(r.argmin(),r.shape)])
    grade = ease((22-r)/4.2)
    if kind in ('White','Palace'):
        # Extend the level verge on the tethering side only.
        grade = np.maximum(grade, ease((11-np.hypot(u+15,v+12.5))/5))
    patch['h'] += (height-patch['h'])*grade
    patch['heat'] *= 1-grade
    # An uneven transition from local soil to worn approaches and paths.
    t = np.arctan2(v,u)
    lip = 1.5*np.sin(t*5+y)+.9*np.cos(t*9+x)
    influence = ease((22+lip-r)/9)
    path = np.abs(u-.55*np.sin(v*.38))
    if kind=='Peak':
        path = np.abs(u-3*np.sin(v*.42))
    if kind not in ('Wolf','Gate'):
        path += np.maximum(v,0)
    wear = ease((4-path)/3)
    if kind not in ('Wolf','Gate','Lake','Peak','Spring'):
        wear = np.maximum(wear,ease((3.4-np.abs(r-12.8))/2.9))
    color = patch['color']
    tint = influence[...,None]*.91
    color[:,:,:3] = np.rint(color[:,:,:3]*(1-tint)+np.array(rgb(SOILS[kind]))*tint)
    color[:,:,3] = np.rint(color[:,:,3]*(1-influence)+198*wear*influence)
    # Replace the legacy round fire-platform shadow by a soft projected silhouette.
    w = int(np.ceil(scale*29))
    cx,cy = round(x+512),round(y+512)
    tile = shadows[cy-w:cy+w,cx-w:cx+w]
    u,v = np.meshgrid((np.arange(-w,w,.25)+cx-x-512+.125)/scale,
                      (np.arange(-w,w,.25)+cy-y-512+.125)/scale)
    samples = np.stack((u,v,u*0+.05),axis=-1).reshape(-1,3)
    shade = (rays(scene,samples,SUN)<50)*.74+(rays(scene,samples,(0,0,1))<4)*.24
    mask = shade.reshape(2*w,4,2*w,4).mean(axis=(1,3))
    old = 1-(1-tile/255.)*ease((np.hypot(u[::4,::4],v[::4,::4])-17)/4)
    tile[:] = np.round(255*np.minimum(old,1-mask))
    return y,x,height,0,0,0,1,scale,scale,scale


def worksites():
    import harvest
    import materials
    import metals
    for name, build in [('NodeFood',harvest.farm), ('NodeWood',materials.wood),
                        ('NodeStone',materials.stone), ('NodeIron',metals.iron), ('NodeGold',metals.gold)]:
        data = io.BytesIO()
        counts = []
        for fine in (True,False):
            mesh = Mesh(fine)
            build(mesh)
            _, count = write_mesh(data,mesh,name)
            counts.append(count)
        assert 0 < counts[1] < counts[0]
        (OUT/(name+'.bin')).write_bytes(data.getvalue())
        print(f'{name:10} {counts[0]:6}/{counts[1]:6} triangles',flush=True)


def main():
    args = argparse.ArgumentParser()
    args.add_argument('--nodes-only',action='store_true')
    options = args.parse_args()
    OUT.mkdir(parents=True,exist_ok=True)
    worksites()
    if options.nodes_only:
        return
    grid = bytearray((BASE/'Steppe.grid').read_bytes())
    terrain = np.fromfile(BASE/'Terrain.bin',offset=4,dtype=SAMPLE).reshape(1153,1153)
    shadows = np.fromfile(BASE/'Shadows.raw',dtype='u1').reshape(3072,3072)
    sites = placements(grid)
    land = terrain[64:-64,64:-64]
    moved,steep,rocks = zones.prepare(grid,land,shadows,sites,OUT)
    with (OUT/'Kit.bin').open('w+b') as out:
        offsets = legacy_kit(out,moved,steep,rocks,grid,shadows)
        name = b'MountainPass'
        out.write(struct.pack('<i',len(name))+name+struct.pack('<i',2))
        scene,near = write_mesh(out,passgate.build(True),'MountainPass')
        _,far = write_mesh(out,passgate.build(False),'MountainPass')
        out.write(struct.pack('<i',len(zones.GATES)))
        for gate in zones.GATES:
            transform = zones.saddle(land,shadows,scene,*gate,rays,SUN)
            out.write(struct.pack('<10f',*transform))
        print(f'Passes: {len(zones.GATES)} placements, {near}/{far} triangles',flush=True)
        for kind, locations in sites.items():
            generate = next(getattr(module,kind.lower()) for module in (mountains,court,waters)
                            if hasattr(module,kind.lower()))
            name = ('Site_'+kind).encode()
            out.write(struct.pack('<i',len(name))+name+struct.pack('<i',2))
            m = Mesh()
            generate(m)
            verge(m,kind)
            scene,near = write_mesh(out,m,kind)
            lod = Mesh(False)
            generate(lod)
            verge(lod,kind)
            _,far = write_mesh(out,lod,kind)
            out.write(struct.pack('<i',len(locations)))
            for x,y,size in locations:
                transform = ground(terrain,shadows,kind,scene,x,y,size)
                out.write(struct.pack('<10f',*transform))
            print(f'{kind:10} {len(locations)} placements, {near:6}/{far:6} triangles',flush=True)
        surface = np.maximum(0,terrain['h'][64:-64,64:-64])
        reseat(out,offsets,grid,surface)
    (OUT/'Terrain.bin').write_bytes(struct.pack('<i',terrain.size)+terrain.tobytes())
    grid[8:8+1025**2*4] = surface.tobytes()
    (OUT/'Steppe.grid').write_bytes(grid)
    shadows.tofile(OUT/'Shadows.raw')


if __name__=='__main__':
    main()
