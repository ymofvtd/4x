"""Offline review of exported Steppe residents or a separate commander candidate.

Run Blender with --background --factory-startup --python-exit-code 1 --python
Tools/Characters/studio.py -- Worker3. See docs/CharacterAudit.md for other modes.
"""
import argparse
import json
from math import pi
import struct
import sys
from pathlib import Path

import bpy
from mathutils import Vector

PROJECT = Path(__file__).resolve().parents[2]
EXCHANGE = PROJECT / 'Saved/Exchange/Sites/City'
POINT = struct.Struct('<3f3f4B2f')


def read_lods(path):
    """Read the same FPoint buffers that BuildSteppeCommandlet feeds to Unreal."""
    with path.open('rb') as f:
        for lod in range(2):
            count, = struct.unpack('<i', f.read(4))
            points = list(POINT.iter_unpack(f.read(count * POINT.size)))
            indices, = struct.unpack('<i', f.read(4))
            faces = list(struct.iter_unpack('<3i', f.read(indices * 4)))
            # Restored modelling frame with +Y facing the front camera.
            # Blender uses the opposite winding from Unreal after reflection.
            body = [tri[::-1] for tri in faces if points[tri[0]][10] < 6]
            print(path.stem, lod, len(faces), 'triangles,', len(body), 'visible at rest')
            yield points, body, len(faces)
        assert not f.read(1), 'Unexpected data after second LOD'


def resident(path, lod):
    points, body, count = list(read_lods(path))[lod]
    positions, indices = {}, []
    faces = []
    for tri in body:
        face = []
        for i in tri:
            x, y, z = points[i][:3]
            face.append(positions.setdefault((y, x, z), len(positions)))
            indices.append(i)
        faces.append(face)
    mesh = bpy.data.meshes.new(path.stem)
    mesh.from_pydata(list(positions), [], faces)
    mesh.update()
    pigment = mesh.color_attributes.new(name='Pigment', type='BYTE_COLOR', domain='CORNER')
    for corner, i in enumerate(indices):
        r, g, b = points[i][6:9]
        pigment.data[corner].color_srgb = (r/255, g/255, b/255, 1)
    uv = mesh.uv_layers.new(name='Motion data')
    for corner, i in enumerate(indices):
        uv.data[corner].uv = points[i][10:]
    mesh.normals_split_custom_set([(points[i][4], points[i][3], points[i][5]) for i in indices])
    mesh.shade_smooth()
    mat = material('Pigment preview')
    color = mat.node_tree.nodes.new('ShaderNodeVertexColor')
    color.layer_name = 'Pigment'
    mat.node_tree.links.new(color.outputs[0], surface(mat).inputs['Base Color'])
    mesh.materials.append(mat)
    obj = link(path.stem + ' LOD' + str(lod), mesh)
    obj['Source'] = str(path.relative_to(PROJECT))
    obj['Exported triangles including work tools'] = count
    obj['Visible triangles'] = len(body)
    return obj


def link(name, data):
    obj = bpy.data.objects.new(name, data)
    scene.collection.objects.link(obj)
    return obj


def surface(mat):
    return next(node for node in mat.node_tree.nodes if node.type == 'BSDF_PRINCIPLED')


def material(name):
    mat = bpy.data.materials.new(name)
    surface(mat).inputs['Roughness'].default_value = .7
    return mat


def wireframe():
    mat = material('Topology')
    graph = mat.node_tree
    edge = graph.nodes.new('ShaderNodeWireframe')
    edge.use_pixel_size = True
    edge.inputs['Size'].default_value = 1.05
    mix = graph.nodes.new('ShaderNodeMixRGB')
    mix.inputs[1].default_value = (.43, .69, .71, 1)
    mix.inputs[2].default_value = (.012, .02, .037, 1)
    graph.links.new(edge.outputs[0], mix.inputs[0])
    graph.links.new(mix.outputs[0], surface(mat).inputs['Base Color'])
    return mat


def showcase(path, provenance):
    """Import into a review scene only. Preserve weights and local transforms."""
    readers = {'.fbx': bpy.ops.import_scene.fbx, '.glb': bpy.ops.import_scene.gltf,
               '.gltf': bpy.ops.import_scene.gltf, '.obj': bpy.ops.wm.obj_import}
    readers[path.suffix.lower()](filepath=str(path))
    incoming = list(scene.objects)
    meshes = [o for o in incoming if o.type == 'MESH']
    if not meshes:
        raise ValueError('Candidate has no mesh geometry')
    bounds = [o.matrix_world @ Vector(p) for o in meshes for p in o.bound_box]
    lo = Vector([min(p[k] for p in bounds) for k in range(3)])
    hi = Vector([max(p[k] for p in bounds) for k in range(3)])
    root = link('Commander candidate', None)
    root['Source'] = path.name
    root['Provenance'] = provenance
    for obj in incoming:
        if obj.type in ('LIGHT', 'CAMERA'):
            obj.hide_render = True
        if not obj.parent:
            obj.parent = root
    # FBX can retain a vertex color layer but lose Blender's shader connection.
    # Opt in explicitly because other assets may use color layers as masks.
    if args.pigment:
        connected = False
        for obj in meshes:
            if args.pigment not in obj.data.color_attributes:
                continue
            if not obj.data.materials:
                obj.data.materials.append(material('Vertex color preview'))
            for mat in obj.data.materials:
                if not mat:
                    continue
                graph = mat.node_tree
                bsdf = next((n for n in graph.nodes if n.type == 'BSDF_PRINCIPLED'), None)
                if not bsdf or bsdf.inputs['Base Color'].is_linked:
                    continue
                pigment = graph.nodes.new('ShaderNodeVertexColor')
                pigment.layer_name = args.pigment
                graph.links.new(pigment.outputs[0], bsdf.inputs['Base Color'])
                connected = True
        if not connected:
            raise ValueError(f'No unconnected base color for layer {args.pigment}')
    if hi.z-lo.z <= 1e-6:
        raise ValueError('Candidate has no vertical extent')
    size = 2 / (hi.z - lo.z)
    root.scale = (size,) * 3
    root.rotation_euler.z = {'+Y': 0, '-Y': pi, '+X': pi/2, '-X': -pi/2}[args.facing]
    pivot = Vector(((hi.x+lo.x)/2, (hi.y+lo.y)/2, lo.z))
    root.location = -size * (root.rotation_euler.to_matrix() @ pivot)
    meta = {
        'source': path.name, 'provenance': provenance,
        'triangles': sum(len(o.data.loop_triangles) for o in meshes),
        'materials': len({m.name for o in meshes for m in o.data.materials if m}),
        'meshes_missing_uv': [o.name for o in meshes if not o.data.uv_layers],
        'color_layers': {o.name: list(o.data.color_attributes.keys()) for o in meshes},
        'rigs': {o.name: len(o.data.bones) for o in incoming if o.type == 'ARMATURE'},
        'textures': {i.name: list(i.size) for i in bpy.data.images if i.filepath or i.packed_file},
        'animations': [a.name for a in bpy.data.actions],
    }
    (out / 'candidate.json').write_text(json.dumps(meta, indent=2), encoding='utf-8')
    print(meta)
    return meshes, max(2.28, 1.12 * size * (hi-lo).xy.length)


def setup():
    scene.render.engine = 'CYCLES'
    scene.cycles.samples = 8
    scene.cycles.use_denoising = True
    scene.cycles.max_bounces = 3
    scene.render.resolution_percentage = 100
    scene.render.image_settings.file_format = 'PNG'
    scene.render.resolution_x = scene.render.resolution_y = args.size
    bg = next(n for n in scene.world.node_tree.nodes if n.type == 'BACKGROUND')
    bg.inputs['Color'].default_value = (.86, .86, .86, 1)
    mat = material('Soft gray sweep')
    surface(mat).inputs['Base Color'].default_value = (.72, .72, .72, 1)
    surface(mat).inputs['Emission Color'].default_value = (.19, .19, .19, 1)
    surface(mat).inputs['Emission Strength'].default_value = 1
    bpy.ops.mesh.primitive_plane_add(size=200, location=(0, 0, -.009))
    floor = bpy.context.object
    floor.name = 'Seamless floor'
    floor.data.materials.append(mat)
    centre = Vector((0, 0, 1))
    for name, location, energy, size, color in [
        ('Key', (2.6, 3, 4.1), 180, 2.7, (1, .90, .80)),
        ('Fill', (-2.7, 3, 2.5), 115, 3.1, (.78, .9, 1)),
        ('Rim', (-.8, -3, 4), 200, 2.1, (1, .96, .83)),
    ]:
        emitter = bpy.data.lights.new(name, 'AREA')
        emitter.energy, emitter.size, emitter.color = energy, size, color
        lamp = link(name, emitter)
        lamp.location = location
        lamp.rotation_euler = (centre - lamp.location).to_track_quat('-Z', 'Y').to_euler()


def camera(name, direction, centre=(0, 0, 1), width=2.28):
    lens = bpy.data.cameras.new(name)
    lens.type = 'ORTHO'
    lens.ortho_scale = width
    obj = link(name, lens)
    obj.location = Vector(centre) + Vector(direction).normalized()*6
    obj.rotation_euler = (Vector(centre)-obj.location).to_track_quat('-Z', 'Y').to_euler()
    return obj


def render(name, view):
    if args.views and name not in args.views:
        return
    scene.camera = view
    if args.review:
        previews = PROJECT.parent / 'docs/Characters'
        previews.mkdir(exist_ok=True)
        scene.render.image_settings.file_format = 'JPEG'
        scene.render.image_settings.quality = 93
        scene.render.filepath = str(previews / f'{args.subject}-{name}.jpg')
    else:
        scene.render.filepath = str(out / (name + '.png'))
    bpy.ops.render.render(write_still=True)


def inspect():
    if args.commander:
        if not args.provenance:
            raise ValueError('Provide source, author and license record via --provenance')
        if args.review:
            raise ValueError('External model previews stay in Saved/CharacterStudio')
        meshes, width = showcase(args.commander.resolve(), args.provenance)
    else:
        meshes, width = [resident(EXCHANGE / (args.subject + '.bin'), 0)], 2.28
    setup()
    quarter = camera('ThreeQuarter', (.77, 1, .13), width=width)
    for name, direction in [('Front', (0, 1, .022)), ('Side', (1, 0, .022)), ('Back', (0, -1, .022))]:
        render(name, camera(name, direction, width=width))
    render('ThreeQuarter', quarter)
    render('Face', camera('Face', (.15, 1, .012), (0, 0, args.face_height), .73))
    original = [(o, list(o.data.materials)) for o in meshes]
    wire = wireframe()
    wire.use_fake_user = True
    for obj, slots in original:
        for k in range(len(slots)):
            obj.data.materials[k] = wire
        if not slots:
            obj.data.materials.append(wire)
    render('Wire', quarter)
    for obj, slots in original:
        if not slots:
            obj.data.materials.clear()
        for k, mat in enumerate(slots):
            obj.data.materials[k] = mat
    if not args.commander:
        far = resident(EXCHANGE / (args.subject + '.bin'), 1)
        meshes[0].hide_render = True
        render('Distance', quarter)
        far.hide_render = far.hide_viewport = True
        meshes[0].hide_render = False
    scene.camera = quarter
    scene.render.image_settings.file_format = 'PNG'
    scene.render.filepath = '//Review.png'
    for area in bpy.context.screen.areas:
        if area.type == 'VIEW_3D':
            area.spaces.active.region_3d.view_perspective = 'CAMERA'
            area.spaces.active.overlay.show_overlays = False
            area.spaces.active.shading.color_type = 'VERTEX' if not args.commander else 'MATERIAL'
    bpy.context.preferences.filepaths.save_version = 0
    bpy.ops.wm.save_as_mainfile(filepath=str(out / 'Studio.blend'), check_existing=False)


if __name__ == '__main__':
    if not bpy.app.background or bpy.data.filepath or '--factory-startup' not in sys.argv:
        raise RuntimeError('Use a new Blender process with --background --factory-startup')
    parser = argparse.ArgumentParser()
    parser.add_argument('subject', choices=[f'{p}{i}' for p in ('Worker', 'Resident') for i in range(4)],
                        default='Worker3', nargs='?')
    parser.add_argument('--commander', type=Path)
    parser.add_argument('--provenance')
    parser.add_argument('--pigment', help='Preview this vertex color layer on materials without linked base color')
    parser.add_argument('--facing', choices=['+Y', '-Y', '+X', '-X'], default='+Y')
    parser.add_argument('--face-height', type=float, default=1.66)
    parser.add_argument('--review', action='store_true', help='Render the resident examples for the audit')
    parser.add_argument('--size', type=int, default=768)
    parser.add_argument('--views', nargs='+')
    args = parser.parse_args(sys.argv[sys.argv.index('--')+1:])
    label = args.commander.stem if args.commander else args.subject
    out = PROJECT / 'Saved/CharacterStudio' / ('Commanders' if args.commander else 'Residents') / label
    out.mkdir(parents=True, exist_ok=True)
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene
    scene.world = bpy.data.worlds.new('Studio')
    inspect()
