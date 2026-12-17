"""Mountain divides and passes for the fixed 1206 map. Coordinates in metres ENU."""
from math import cos, radians, sin
import struct

import numpy as np
from scipy import ndimage as ndi
from scipy.spatial import cKDTree


# East, north and heading of the wall (counterclockwise from east).
# Each pair on the outer march belongs to one start, in atlas order A-D.
PASSES = (
    ((236,2092,48), (-44,1804,24), (1852,2036,-42), (2228,1740,-6),
     (116,60,-15), (300,-228,-46), (2164,252,8), (1812,-68,40)),
    ((332,1476,43), (1420,1724,-20), (1876,964,47), (1756,580,23),
     (748,268,0), (268,620,-39)),
    ((804,1220,32), (1220,1260,-32), (1188,772,14), (756,860,-44))
)
GATES = sum(PASSES, ())
CELL = np.dtype([('terrain','u1'), ('region','u1'), ('zone','u1'), ('settle','u1'),
                 ('travel','<f'), ('resource','u1'), ('level','u1'), ('capacity','<i')])
GRID = np.arange(384)*8-508
AXIS = np.r_[np.arange(-512,512,2), np.arange(512,2561,4)]
FIELD = np.arange(-512,2561,2)
ALPINE, PASS = 3, 8


def smooth(v):
    t = np.clip(v,0,1)
    return t*t*(3-2*t)


def patch(axis, x, y, radius):
    def span(p):
        return slice(*np.searchsorted(axis,[p-radius,p+radius+1]))
    i,j = span(x),span(y)
    return (j,i), axis[i][None,:]-x, axis[j][:,None]-y


def local(dx,dy,angle):
    c,s = cos(radians(angle)),sin(radians(angle))
    return c*dx+s*dy, c*dy-s*dx


def divides(sites):
    """Round off the old painted borders and wrap around the sacred grounds.
    Sample a single field at terrain vertices, cell centres and atlas texels.
    """
    x,y = FIELD[None,:], FIELD[:,None]
    u,v = abs(x-1024),abs(y-1024)
    wave = 27*np.sin(.014*x+.007*y)+23*np.sin(.019*y-.005*x)+9*np.cos(.047*x+.023*y)
    borders = (np.hypot(1536-u,1536-v)-879+wave,
               854-np.sqrt(.93*u*u+1.12*v*v)-wave, 310-np.hypot(u,v)-.48*wave)
    zone = np.ones((len(FIELD),)*2,dtype='u1')
    for d,passes in zip(borders,PASSES):
        d = ndi.gaussian_filter(d,7)
        for a,b,size in sites:
            area,dx,dy = patch(FIELD,a,b,125)
            side = np.sign(d[round((b+512)/2),round((a+512)/2)])
            clear = 24*size+38-np.hypot(dx,dy)
            # A smooth union with the reserved disk, on the site's own side.
            f = d[area]*side
            d[area] = side*(np.maximum(f,clear)+np.maximum(0,24-abs(f-clear))**2/96)
        for a,b,angle in passes:
            area,dx,dy = patch(FIELD,a,b,108)
            _,along = local(dx,dy,angle)
            side = np.sign(np.sum(along*d[area]))
            blend = smooth((108-np.hypot(dx,dy))/66)
            d[area] += (along*side-d[area])*blend
        zone += d>0
    # Euclidean distance keeps cliff width consistent even on hairpin bends.
    odd = zone%2==1
    signed = ndi.distance_transform_edt(odd)-ndi.distance_transform_edt(~odd)
    signed = ndi.gaussian_filter(2*signed-np.sign(signed),1.5)
    return zone, signed


def sample(field,axis):
    k = (axis+512)//2
    return field[np.ix_(k,k)]


def distance(signed,axis):
    edge = 1536-abs(axis-1024)
    return np.minimum(abs(sample(signed,axis)),np.minimum.outer(edge,edge))


def travel(cells,zones,signed):
    # A corridor is one cell wide at the throat. Even diagonal movement must
    # visit the pass cell. A closed pass can be modelled by removing that cell.
    cells['zone'] = sample(zones,GRID)
    dist = distance(signed,GRID)
    cells['settle'][dist<24] = 0
    wall = dist<=15
    cells['terrain'][wall] = ALPINE
    cells['travel'][wall] = 0
    for x,y,angle in GATES:
        area,dx,dy = patch(GRID,x,y,36)
        across,along = local(dx,dy,angle)
        # Use only the dominant axis for the first step. Two equally close
        # choices at a 45 degree door would let a diagonal slip past the jamb.
        forward = dx if abs(angle)>45 else dy
        road = (abs(across)<6.4)&(forward!=0)&wall[area]
        tile = cells[area]
        tile['terrain'][road] = 0
        tile['travel'][road] = 1
        mid = cells[(y+512)//8,(x+512)//8]
        assert x%8==y%8==4 and mid['terrain']==ALPINE
        mid['terrain'],mid['travel'] = PASS,1
        tile['settle'][np.hypot(dx,dy)<35] = 0


def validate(cells):
    """Test both four-way access and eight-way isolation on the baked grid."""
    gates = cells['terrain']==PASS
    land = cells['travel']>0
    assert gates.sum()==len(GATES) and not cells['settle'][gates].any()
    closed = land & ~gates
    z = cells['zone']
    # No pair of adjacent open cells may change tier outside a pass.
    assert not (closed & (ndi.maximum_filter(z*closed,3)>z)).any()
    for connectivity in (1,2):
        labels,_ = ndi.label(closed,ndi.generate_binary_structure(2,connectivity))
        areas = np.bincount(labels.ravel())
        exits = {}
        for i,passes in enumerate(PASSES,1):
            for x,y,_ in passes:
                area,_,_ = patch(GRID,x,y,8)
                adj = set(labels[area].flat)-{0}
                assert len(adj)==2 and min(areas[list(adj)])>2500, (x,y,adj,areas[list(adj)])
                assert set(z[area][closed[area]])=={i,i+1}, (x,y)
                for idx in adj:
                    exits[idx] = exits.get(idx,0)+1
        assert sorted(exits.values())==[2,2,2,2,4,10,14],exits
    open_map,_ = ndi.label(land)
    connected = open_map==open_map[192,192]
    for x,y in [(-146,2210),(2194,2210),(-10,4),(2220,-172)]:
        assert connected[(y+512)//8,(x+512)//8]
    return connected


def relocate(cells,old_zone,heights,sites,signed,connected):
    """Keep all yields, levels, capacities and tier populations. Move only
    conflicting worksites, preferring nearby open ground in the same biome.
    """
    node = cells['level']>0
    y,x = np.meshgrid(GRID,GRID,indexing='ij')
    xy = np.stack((x,y),axis=-1)
    dist = distance(signed,GRID)
    clear = (dist>=24)&connected&(cells['zone']==old_zone)
    clear &= cKDTree([g[:2] for g in GATES]).query(xy)[0]>32
    free = clear & ~node & (cells['settle']>0) & (cells['terrain']!=2)
    for a,b,size in sites:
        area,dx,dy = patch(GRID,a,b,80)
        free[area] &= np.hypot(dx,dy)>size*23+10
    # A worksite needs dry ground through the grading apron, not just at its pivot.
    k = np.searchsorted(AXIS,GRID)
    h = heights[np.ix_(k,k)]
    free &= (ndi.minimum_filter(h,3)>1.4)&(ndi.maximum_filter(h,3)<12)
    free &= (ndi.maximum_filter(h,3)-ndi.minimum_filter(h,3))<2
    free &= ndi.distance_transform_edt(~(node&clear))*8>=34
    moved = {}
    payload = ['resource','level','capacity']
    for j,i in np.argwhere(node&~clear):
        a,b = xy[j,i]
        zone = old_zone[j,i]
        js,ii = np.nonzero(free & (cells['zone']==zone))
        scores = np.hypot(GRID[ii]-a,GRID[js]-b)
        scores += (cells['region'][js,ii]!=cells['region'][j,i])*120
        which = np.argmin(scores)
        p,q = js[which],ii[which]
        cx,cy = xy[p,q]
        cells[payload][p,q] = cells[payload][j,i]
        cells[payload][j,i] = (5,0,0)
        cells['settle'][p,q] = 0
        moved[a,b] = (cx,cy)
        area,dx,dy = patch(GRID,cx,cy,36)
        free[area] &= np.hypot(dx,dy)>=34
    node = cells['level']>0
    assert node.sum()==2220 and connected[node].all()
    assert not cKDTree(xy[node]).query_pairs(33.999)
    print(f'{len(moved)} worksites re-sited, {node.sum()} reachable',flush=True)
    return moved


def grade_nodes(terrain,shadows,cells,moved):
    # Preserve the original contact stamps and erase the old soil wear.
    source = np.pad(shadows,7,constant_values=255)
    def footprint(x,y):
        return np.s_[y+505:y+519,x+505:x+519]
    stamps = []
    for (x,y),(a,b) in moved.items():
        stamps.append((a,b,source[footprint(x+7,y+7)]))
        shadows[max(0,y+505):y+519,max(0,x+505):x+519] = 255
        area,dx,dy = patch(AXIS,x,y,8)
        terrain['color'][area][...,3] = 0
    for a,b,stamp in stamps:
        shadows[b+503:b+521,a+503:a+521] = 255
        shadows[footprint(a,b)] = stamp
        area,dx,dy = patch(AXIS,a,b,12)
        tile = terrain[area]
        radius = np.hypot(dx,dy)
        height = terrain['h'][np.searchsorted(AXIS,b),np.searchsorted(AXIS,a)]
        tile['h'] += (height-tile['h'])*smooth((12-radius)/4)
        scale = .7+.012*cells['level'][(b+512)//8,(a+512)//8]
        tile['color'][...,3] = 255*smooth((7.4-radius/scale)/6.4)


def uplift(terrain,shadows,cells,signed):
    """Broken spines of slate and granite, scree fans and a high snow line."""
    dist = distance(signed,AXIS)
    rng = np.random.default_rng(1206)
    y,x = np.meshgrid(AXIS,AXIS,indexing='ij')
    def noise(period):
        pixels = rng.standard_normal((int(3072/period)+4,)*2)
        return ndi.map_coordinates(pixels,[(y+512)/period,(x+512)/period],order=1)
    massif,spur,facet,grit = (noise(p) for p in (58,19,8,4))
    width = np.clip(29+5*massif+4*spur+3*facet,20,42)
    height = np.clip(24+5*massif+7*spur+3*facet,15,40)
    ridge = np.clip(1-dist/width,0,1)
    rise = (height*ridge**1.25 + (2.8-3*abs(facet)+1.45*grit)*smooth(2.6*ridge))
    rise = np.maximum(rise,12*smooth((17-dist)/17))
    # Feather only the foot of a slope near a preserved worksite.
    for j,i in np.argwhere((cells['level']>0)&(distance(signed,GRID)<56)):
        area,dx,dy = patch(AXIS,GRID[i],GRID[j],16)
        rise[area] *= smooth((np.hypot(dx,dy)-8)/8)
    for a,b,angle in GATES:
        area,dx,dy = patch(AXIS,a,b,50)
        across,along = local(dx,dy,angle)
        # Shoulders butt into the ends of the masonry and rise behind the towers.
        slope = smooth((abs(across)-11)/24)
        rise[area] *= slope+(1-slope)*smooth((abs(along)-24)/15)
    height = terrain['h']
    height[:] = np.minimum(161,height+rise)
    # Where the old river meander ran along a divide, fill isolated water
    # slivers with talus. Preserve lakes and all surviving river channels.
    pools,_ = ndi.label(height<.1)
    fragments = (np.bincount(pools.ravel())[pools]<100)&(dist<57)
    height[fragments] = 1.25
    rise[fragments] = 4
    idx = np.searchsorted(AXIS,GRID)
    dry = height[np.ix_(idx,idx)]>.1
    old_bed = np.isin(cells['terrain'],[5,6]) & dry & (distance(signed,GRID)<57)
    cells['terrain'][old_bed] = ALPINE
    cells['travel'][old_bed] = 0
    terrain['heat'] *= 1-smooth(rise/4)
    color = terrain['color']
    color[...,3] = color[...,3]*(1-smooth(rise/2))
    tint = smooth((rise-.7+facet)/8)
    snow = smooth((rise+4*facet+2*grit-19)/12)
    # Cool clefts, warm sunlit rock, ledges of snow only on the tallest spurs.
    value = 13*facet+9*grit+8*spur
    for channel,(slate,ice) in enumerate(zip((109,120,139),(231,238,243))):
        rock = slate+value+(ice-slate)*snow
        color[...,channel] = np.clip(color[...,channel]*(1-tint)+rock*tint,0,255)
    # A soft cast shadow under the eastern face adds depth even at atlas scale.
    mask = rise>.18
    j,i = np.nonzero(ndi.maximum_filter(mask,17))
    shade = np.zeros(len(i))
    for step in (3,6,10,16,23,30):
        sx,sy = AXIS[i]-step, AXIS[j]-step*.403
        k,l = np.searchsorted(AXIS,sx),np.searchsorted(AXIS,sy)
        over = height[l,k]-height[j,i]-step*1.19
        shade = np.maximum(shade,smooth(over/7)*smooth(rise[l,k]/7))
    color[j,i,:3] = color[j,i,:3]*(1-shade[:,None]*[.36,.29,.19])
    # Remove baked tree shadows where the former valley floor became rock.
    pixels = np.arange(3072)-511.5
    k = np.searchsorted(AXIS,pixels)
    shadows[mask[np.ix_(k,k)]] = 255
    return mask


def outcrops(signed,heights,cells,shadows):
    """Scatter the existing fractured rock groups along the lower shoulders."""
    rng = np.random.default_rng(227)
    step = np.arange(8,3064,14)
    # Use lattice vertices so the same height delta as the old kit applies.
    j,i = np.searchsorted(AXIS,np.meshgrid(step,step)+rng.integers(-5,6,(2,len(step),len(step)))-512)
    dist = distance(signed,AXIS)[j,i]
    keep = (dist>10)&(dist<22)
    x,y = AXIS[i],AXIS[j]
    node_y,node_x = np.nonzero(cells['level'])
    for points,r in ((np.stack((GRID[node_x],GRID[node_y]),axis=1),12),([g[:2] for g in GATES],24)):
        keep &= cKDTree(points).query(np.stack([x,y],axis=-1),distance_upper_bound=r)[0]>=r
    j,i = j[keep],i[keep]
    groups = {}
    variant = rng.integers(0,4,len(j))
    slope_y,slope_x = np.gradient(sample(signed,AXIS))
    for k,name in enumerate(('Crag0','Crag2','Rock0','Rock4')):
        rows = []
        for b,a in zip(j[variant==k],i[variant==k]):
            x,y = AXIS[a],AXIS[b]
            theta = .5*(np.arctan2(slope_y[b,a],slope_x[b,a])+rng.uniform(-.65,.65))
            size = rng.uniform(.41,1.05) if k<2 else rng.uniform(.68,1.93)
            rows.append((y,x,heights[b,a],0,0,sin(theta),cos(theta),size,size,size))
            radius = size*(4.3 if k<2 else 1.2)
            xx,yy = x+512,y+512
            d = np.arange(-6,6)+.5
            tile = shadows[yy-6:yy+6,xx-6:xx+6]
            tile[:] = tile*(1-.5*smooth(1.4-np.hypot.outer(d,d)/radius))
        groups[name] = np.array(rows,dtype='<f')
    return groups


def prepare(grid,terrain,shadows,placements,out):
    sites = sum(placements.values(),[])
    zones,signed = divides(sites)
    cells = np.frombuffer(grid,dtype=CELL,count=384**2,offset=12+4*1025**2).reshape(384,384)
    old_zone = cells['zone'].copy()
    travel(cells,zones,signed)
    connected = validate(cells)
    moved = relocate(cells,old_zone,terrain['h'],sites,signed,connected)
    grade_nodes(terrain,shadows,cells,moved)
    steep = uplift(terrain,shadows,cells,signed)
    connected = validate(cells)
    assert connected[cells['level']>0].all()
    assert all(connected[int((b+512)//8),int((a+512)//8)] for a,b,_ in sites)
    original = np.frombuffer(grid,dtype='<f',count=1025**2,offset=8).reshape(1025,1025)
    rocks = outcrops(signed,original,cells,shadows)
    # One signed-distance texel per two metres. The zero contour stays on the
    # crest in the atlas, including detours around holy sites and pass saddles.
    center = (signed[1:,1:]+signed[:-1,:-1]+signed[1:,:-1]+signed[:-1,1:])*.25
    np.clip(127.5+center*2,0,255).round().astype('u1').tofile(out/'Divides.raw')
    struct.pack_into('<i',grid,0,0x53545002)
    assert struct.unpack_from('<i',grid,len(grid)-8*len(GATES)-4)[0]==len(GATES)
    for i,(a,b,_) in enumerate(GATES):
        struct.pack_into('<ff',grid,len(grid)-8*(len(GATES)-i),a,b)
    return moved,steep,rocks


def scenery(name,transforms,moved,steep,heights,shadows):
    """Filter the inherited instance buffers before reseating in Unreal axes."""
    y,x = transforms[:,:2].T
    if name=='RiverGate':
        # Remove the 18 shadows of the retired bridges. Leave the shallows.
        for t in transforms:
            a,b = round(t[1])+514,round(t[0])+514
            span = round(t[8]*20)+5
            u,v = (span,5) if t[5]==0 else (5,span)
            shadows[b-v:b+v,a-u:a+u] = 255
        return None
    if name.startswith('Node'):
        for t in transforms:
            target = moved.get((round(t[1]),round(t[0])))
            if target:
                a,b = target
                t[:3] = b,a,heights[np.searchsorted(AXIS,b),np.searchsorted(AXIS,a)]
        return transforms
    keep = ~steep[np.searchsorted(AXIS,y).clip(0,1024),np.searchsorted(AXIS,x).clip(0,1024)]
    for points,r in ((list(moved.values()),9),([g[:2] for g in GATES],24)):
        keep &= cKDTree(points).query(np.stack([x,y],axis=1),distance_upper_bound=r)[0]>=r
    return transforms[keep]


def saddle(terrain,shadows,scene,x,y,angle,rays,sun):
    area,dx,dy = patch(AXIS,x,y,44)
    u,v = local(dx,dy,angle)
    tile = terrain[area]
    base = terrain['h'][np.searchsorted(AXIS,y),np.searchsorted(AXIS,x)]
    assert base>1 and tile['h'][np.hypot(dx,dy)<29].min()>0
    grade = smooth((18-abs(u))/5)*smooth((32-abs(v))/20)
    tile['h'] += (base-tile['h'])*grade
    # Support both wings on uneven hillsides. This also stops a footpath
    # appearing to run behind the end of a wall when seen from a low angle.
    footing = smooth((25-abs(u))/7)*smooth((13-abs(v))/8)
    abutment = base+5*smooth((abs(u)-13)/6)
    tile['h'] += (abutment-tile['h'])*footing
    # Worn causeway tapers into the grass on both sides of the doors.
    apron = smooth((41-abs(v))/18)
    path = smooth((8+.9*np.sin(v*.4)-abs(u))/4.5)*apron
    color = tile['color']
    soil = (.7*path+.25*grade)[...,None]
    color[...,:3] = color[...,:3]*(1-soil)+np.array([169,137,95])*soil
    color[...,3] = np.maximum(color[...,3],217*path)
    # Shadow projection uses world sunlight transformed to local east/north.
    a,b = x+512,y+512
    crop = shadows[b-40:b+40,a-40:a+40]
    offsets = np.arange(-40,40,.25)+.125
    u,v = local(offsets[None,:],offsets[:,None],angle)
    p = np.stack((u,v,u*0+.05),axis=-1).reshape(-1,3)
    direction = (*local(sun[0],sun[1],angle),sun[2])
    shadow = .74*(rays(scene,p,direction)<50)+.24*(rays(scene,p,(0,0,1))<5)
    shade = 1-shadow.reshape(80,4,80,4).mean(axis=(1,3))
    crop[np.hypot(u[::4,::4],v[::4,::4])<24] = 255
    crop[:] = np.minimum(crop,255*shade)
    half = -.5*radians(angle)
    return y,x,base,0,0,sin(half),cos(half),1,1,1
