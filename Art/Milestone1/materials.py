"""Builds the world materials inside Unreal. Run through the editor commandlet:

  UnrealEditor-Cmd.exe Dustwake.uproject -run=pythonscript -script=Art/Milestone1/materials.py

Imports Maps/*.png to /Game/World/Maps and writes the masters and their variants to /Game/World.
Safe to run again: it rebuilds the graphs in place.
"""
import hashlib
import json
import os
import traceback
from pathlib import Path

import unreal as u

BASE = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
HERE = BASE / 'Art' / 'Milestone1'
ROOT = '/Game/World'
A = u.EditorAssetLibrary
T = u.AssetToolsHelpers.get_asset_tools()
M = u.MaterialEditingLibrary
OUTS = u.CustomMaterialOutputType
PIN = {'COLOR': 'MP_BASE_COLOR', 'NORMAL': 'MP_NORMAL', 'ROUGH': 'MP_ROUGHNESS', 'METAL': 'MP_METALLIC', 'OCC': 'MP_AMBIENT_OCCLUSION',
       'GLOW': 'MP_EMISSIVE_COLOR', 'MASK': 'MP_OPACITY_MASK', 'FADE': 'MP_OPACITY', 'SPEC': 'MP_SPECULAR'}


def put(x, **kw):
    for k, v in kw.items():
        x.set_editor_property(k, v)
    return x


def load(path):
    return A.load_asset(path) if A.does_asset_exist(path) else None


def picture(name, linear=False):
    path = f'{ROOT}/Maps/{name}'
    if load(path) and os.environ.get('FRESH') != '1':   # the finished picture lies in Git beside its source. FRESH=1 brings a changed source in
        return load(path)
    src = HERE / 'Maps' / f'{name}.png'
    task = put(u.AssetImportTask(), filename=str(src), destination_path=f'{ROOT}/Maps', destination_name=name, automated=True, save=False, replace_existing=True)
    T.import_asset_tasks([task])
    t = load(path)
    if not t:
        raise RuntimeError('No texture ' + name)
    put(t, srgb=not linear, compression_settings=u.TextureCompressionSettings.TC_BC7, lod_group=u.TextureGroup.TEXTUREGROUP_WORLD, never_stream=False)
    A.save_loaded_asset(t, False)
    return t


# ------------------------------------------------------------------------------------- the finished light of the hospital
LIGHT, LIGHT_SIZES = '/Game/World/Light', {}


def light_pictures():
    """Brings the packed light (Art/World/light.py) into the project. False when there is none: then materials are made without it, as before."""
    src = BASE / 'Saved/World/light/out'
    if not (src / 'rooms.json').exists():
        return False
    LIGHT_SIZES.update({k: tuple(v) for k, v in json.loads((src / 'rooms.json').read_text('utf-8'))['sizes'].items()})
    note = src / 'imported.json'
    have = json.loads(note.read_text('utf-8')) if note.exists() else {}
    C = u.TextureCompressionSettings
    for n, how in (('Light', C.TC_BC7), ('Air', C.TC_VECTOR_DISPLACEMENTMAP), ('Ball', C.TC_BC7)):
        f, path = src / f'{n}.png', f'{LIGHT}/T_{n}'
        mark = hashlib.sha256(f.read_bytes()).hexdigest()
        if have.get(n) == mark and load(path):
            continue
        T.import_asset_tasks([put(u.AssetImportTask(), filename=str(f), destination_path=LIGHT, destination_name=f'T_{n}', automated=True, save=False, replace_existing=True)])
        t = load(path)
        if not t:
            raise RuntimeError(f'No light picture {n}')
        put(t, srgb=False, compression_settings=how, mip_gen_settings=u.TextureMipGenSettings.TMGS_NO_MIPMAPS, lod_group=u.TextureGroup.TEXTUREGROUP_WORLD, never_stream=True, address_x=u.TextureAddress.TA_CLAMP, address_y=u.TextureAddress.TA_CLAMP)
        A.save_loaded_asset(t, False)
        have[n] = mark
        note.write_text(json.dumps(have), 'utf-8')
        print('WORLD light picture', n)
    return True


def first(pin):
    """No name means the first output. Unreal calls it return only when a shader block has others beside it: alone it has no name at all."""
    return '' if pin == 'return' else pin


class Graph:
    def __init__(self, name, **settings):
        self.name = name
        path = f'{ROOT}/{name}'
        self.mat = load(path) or T.create_asset(name, ROOT, u.Material, u.MaterialFactoryNew())
        M.delete_all_material_expressions(self.mat)
        put(self.mat, **settings)
        self.y = -900
        self.params = {}

    def node(self, kind, x=-900, **kw):
        n = M.create_material_expression(self.mat, getattr(u, 'MaterialExpression' + kind), x, self.y)
        self.y += 90
        return put(n, **kw)

    def link(self, a, out, b, pin):
        if not M.connect_material_expressions(a, first(out), b, pin):
            raise RuntimeError(f'{self.name}: {a.get_class().get_name()}.{out} -> {pin}')

    def out(self, a, pin, prop):
        if not M.connect_material_property(a, first(pin), getattr(u.MaterialProperty, PIN[prop])):
            raise RuntimeError(f'{self.name}: {pin} -> {prop}')

    def scalar(self, name, value):
        n = self.params.get(name) or self.node('ScalarParameter', parameter_name=name, default_value=value)
        self.params[name] = n
        return n, ''

    def vector(self, name, value, wide=False):
        n = self.params.get(name) or self.node('VectorParameter', parameter_name=name, default_value=u.LinearColor(*(list(value) + [1.] * (4 - len(value)))))
        self.params[name] = n
        return n, 'RGBA' if wide else 'RGB'

    def image(self, name, texture, linear):
        kind = u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR if linear else u.MaterialSamplerType.SAMPLERTYPE_COLOR
        return self.node('TextureObjectParameter', parameter_name=name, texture=texture, sampler_type=kind), ''

    def code(self, file, inputs, kind, extra=(), x=-350, on=''):
        n = self.node('Custom', x)
        home = lambda f: next(d for d in (HERE / 'Shaders' / f, BASE / 'Art/Milestone1/Shaders' / f) if d.exists())
        text = ''.join(home(f).read_text('utf-8') for f in (file if isinstance(file, list) else [file]))
        text = text.replace(on, '') if on else text   # lines that only some materials need
        put(n, code=text, output_type=getattr(OUTS, 'CMOT_FLOAT%d' % kind), description=(file[0] if isinstance(file, list) else file).split('.')[0],
            inputs=[put(u.CustomInput(), input_name=k) for k in inputs],
            additional_outputs=[put(u.CustomOutput(), output_name=k, output_type=getattr(OUTS, 'CMOT_FLOAT%d' % v)) for k, v in extra])
        for k, (src, pin) in inputs.items():
            self.link(src, pin, n, k)
        return n

    def own(self, name, index):
        """Four numbers that belong to the thing itself, not to its material: nothing until the level or the game fills them in."""
        n = self.params.get(name) or self.node('VectorParameter', -900, parameter_name=name, default_value=u.LinearColor(0., 0., 0., 0.), use_custom_primitive_data=True, primitive_data_index=index)
        self.params[name] = n
        return n, 'RGBA'

    def daylight(self, moves, base, normal, rough, metal=None, occ=None, spec=.5, glow=None, wall=None, off=22., dark=.3):
        """The finished light of the building on this surface (Shaders/light*.hlsl), to go into the glow.
        moves: the light comes from the game, else from the picture with the points of the room. normal: in the world. wall: (texture coordinate of the light map)."""
        one = lambda v: self.scalar(('Fixed%g' % v).replace('.', '_'), v)
        parts = ['light.hlsl', 'light_here.hlsl' if moves else 'light_room.hlsl', 'light_give.hlsl']
        inputs = {'P': self.place(), 'Ng': self.facing(), 'N': normal, 'V': (self.node('CameraVectorWS'), ''), 'C': base, 'Rough': rough, 'Metal': metal or one(0.), 'Occ': occ or one(1.),
                  'Spec': spec if isinstance(spec, tuple) else one(spec), 'Glow': glow or self.vector('NoGlow', (0., 0., 0., 1.)), 'Dark': one(dark),
                  'Ball': self.image('Ball', load(LIGHT + '/T_Ball'), True), 'BallSize': self.vector('BallSize', LIGHT_SIZES['Ball'], True)}
        for k, i in (('D0', 0), ('D1', 4), ('D2', 8), ('M0', 12), ('M1', 16), ('M2', 20)):
            if k != 'D2' or moves:
                inputs[k] = self.own(k, i)
        if not moves:
            inputs.update({'Air': self.image('Air', load(LIGHT + '/T_Air'), True), 'AirSize': self.vector('AirSize', LIGHT_SIZES['Air'], True), 'Off': one(off)})
        if wall:
            inputs.update({'Bake': self.image('Bake', load(LIGHT + '/T_Light'), True), 'BakeSize': self.vector('BakeSize', LIGHT_SIZES['Light'], True), 'UV1': wall})
        return self.code(parts, inputs, 3, x=-120, on='//wall ' if wall else ''), 'return'

    def lit_by(self, file, inputs, off=22.):
        """Code of its own that asks for the finished light at its place: Day.On(direction). Nothing when M2.w is 0."""
        ask = {'P': self.place(), 'Ng': self.facing(), 'Air': self.image('Air', load(LIGHT + '/T_Air'), True), 'AirSize': self.vector('AirSize', LIGHT_SIZES['Air'], True), 'Off': self.scalar('Fixed%g' % off, off),
               **{k: self.own(k, i) for k, i in (('D0', 0), ('D1', 4), ('M0', 12), ('M1', 16), ('M2', 20))}}
        return self.code(['light.hlsl', 'light_room.hlsl', file], {**ask, **inputs}, 3, x=-240), 'return'

    def world(self, normal):
        """A normal from a normal map, turned into the world."""
        t = self.node('Transform', -240, transform_source_type=u.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_TANGENT, transform_type=u.MaterialVectorCoordTransform.TRANSFORM_WORLD)
        self.link(*normal, t, '')
        return t, ''

    def frame(self):
        """Size-true measuring frame, worked out per vertex."""
        axis = []
        for v in ((1, 0, 0), (0, 1, 0), (0, 0, 1)):
            c = self.node('Constant3Vector', -1700, constant=u.LinearColor(*v, 0))
            t = self.node('Transform', -1500, transform_source_type=u.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_INSTANCE,
                          transform_type=u.MaterialVectorCoordTransform.TRANSFORM_WORLD)
            self.link(c, '', t, '')
            axis.append((t, ''))
        p = self.node('LocalPosition', -1500, local_origin=u.LocalPositionOrigin.INSTANCE)
        n = self.node('VertexNormalWS', -1500)
        uv = self.node('TextureCoordinate', -1500)
        f = self.code('frame.hlsl', {'P': (p, ''), 'X': axis[0], 'Y': axis[1], 'Z': axis[2], 'N': (n, ''), 'UV': (uv, ''), 'Shape': self.scalar('Shape', 0.)}, 4, [('Along', 3)], -1200)
        a = self.node('VertexInterpolator', -1000)
        self.link(f, 'return', a, '')
        b = self.node('VertexInterpolator', -1000)
        self.link(f, 'Along', b, '')
        return (a, ''), (b, '')

    def place(self):
        return self.node('WorldPosition'), ''

    def facing(self):
        return self.node('VertexNormalWS'), ''

    def finish(self, *usage):
        for k in usage or ('INSTANCED_STATIC_MESHES',):
            M.set_base_material_usage(self.mat, getattr(u.MaterialUsage, 'MATUSAGE_' + k))
        M.recompile_material(self.mat)
        A.save_loaded_asset(self.mat, False)
        print('WORLD material', self.name)
        return self.mat


def variant(name, parent, textures, vectors, scalars=None):
    path = f'{ROOT}/{name}'
    mi = load(path) or T.create_asset(name, ROOT, u.MaterialInstanceConstant, u.MaterialInstanceConstantFactoryNew())
    M.set_material_instance_parent(mi, parent)
    for k, v in textures.items():
        M.set_material_instance_texture_parameter_value(mi, k, v)
    for k, v in vectors.items():
        M.set_material_instance_vector_parameter_value(mi, k, u.LinearColor(*(list(v) + [1.] * (4 - len(v)))))
    for k, v in (scalars or {}).items():
        M.set_material_instance_scalar_parameter_value(mi, k, v)
    M.update_material_instance(mi)
    A.save_loaded_asset(mi, False)
    print('WORLD variant', name)
    return mi


def main():
    C, S = {}, {}
    for n in ('Plaster', 'Paint', 'Sheet', 'Gravel', 'Dirt', 'Form', 'Road', 'Sand'):
        C[n], S[n] = picture(f'T_{n}_C'), picture(f'T_{n}_S', True)
    noise, cloud, cracks = picture('T_Weather', True), picture('T_Cloud', True), picture('T_Cracks', True)
    lit = dict(tangent_space_normal=False)
    skin = [('NormalW', 3), ('Rough', 1), ('Metal', 1), ('Occ', 1)]

    # Tile: size cm, paint key, bump, paint 0/1.  Edge: rounding cm, chip width cm, chip amount, on.  Grit: macro, streaks, dust, soil height cm.
    # Rust: paint fails below x, sound above y, bloom, chips rust.  Gloss: roughness scale, add, metal.  Panel: width, height, groove cm.
    g = Graph('M_Built', **lit)
    f, t = g.frame()
    n = g.code('built.hlsl', {
        'F': f, 'T': t, 'WP': g.place(), 'VN': g.facing(), 'Seed': (g.node('PerInstanceRandom'), ''), 'Shape': g.scalar('Shape', 0.),
        'Base': g.image('Base', C['Form'], False), 'Surf': g.image('Surf', S['Form'], True), 'Noise': g.image('Noise', noise, True),
        'Tint': g.vector('Tint', (1, 1, 1)), 'Tile': g.vector('Tile', (340, .28, 1, 0), True), 'Edge': g.vector('Edge', (2.2, 9, .8, 1), True),
        'Grit': g.vector('Grit', (.22, .8, .5, 60), True), 'Rust': g.vector('Rust', (0, .001, 0, 0), True), 'Gloss': g.vector('Gloss', (1, 0, 0, 0), True),
        'Dust': g.vector('Dust', (.30, .235, .165)), 'Chip': g.vector('Chip', (.34, .32, .29)), 'Panel': g.vector('Panel', (0, 0, 0, 0), True),
        'Soft': g.scalar('Soft', 0.)}, 3, skin)
    g.out(n, 'return', 'COLOR')
    for a, b in (('NormalW', 'NORMAL'), ('Rough', 'ROUGH'), ('Metal', 'METAL'), ('Occ', 'OCC')):
        g.out(n, a, b)
    built = g.finish()
    sets = lambda k: {'Base': C[k], 'Surf': S[k]}
    variant('B_Form', built, sets('Form'), {'Tile': (352, .28, 1.0, 0), 'Edge': (2.6, 11, .85, 1), 'Grit': (.24, .85, .52, 85)})
    variant('B_Panel', built, sets('Form'), {'Tile': (352, .28, 1.0, 0), 'Edge': (3.2, 14, .9, 1), 'Grit': (.26, 1.0, .55, 120), 'Panel': (412, 1e5, 3.4, 0)})
    variant('B_Plaster', built, sets('Plaster'), {'Tile': (640, .40, 1.0, 0), 'Edge': (1.4, 9, .7, 1), 'Grit': (.24, .62, .45, 95), 'Gloss': (.9, .28, 0, 0)}, {'Soft': .52})
    variant('B_Floor', built, sets('Form'), {'Tile': (520, .28, .7, 0), 'Edge': (.6, 2, .2, 0), 'Grit': (.30, 0, .62, 1), 'Gloss': (.62, .02, 0, 0), 'Panel': (300, 300, 1.1, 0)})
    variant('B_Paint', built, sets('Paint'), {'Tile': (150, .072, 1.0, 1), 'Edge': (1.0, 4.6, .9, 1), 'Grit': (.20, .34, .48, 45), 'Rust': (.012, .040, .30, .9), 'Gloss': (.66, .02, .12, 0)})
    variant('B_Sheet', built, sets('Sheet'), {'Tile': (232, .172, 1.25, 1), 'Edge': (1.6, 9, .9, 1), 'Grit': (.20, .46, .50, 80), 'Rust': (.0, .02, .37, .95), 'Gloss': (.72, .0, .22, 0)})

    g = Graph('M_Earth', **lit)
    inputs = {'WP': g.place(), 'Noise': g.image('Noise', noise, True), 'Cracks': g.image('Cracks', cracks, True)}
    for k in ('Road', 'Sand', 'Gravel'):
        inputs[k + 'C'] = g.image(k + 'C', C[k], False)
        inputs[k + 'S'] = g.image(k + 'S', S[k], True)
    inputs.update(Road=g.vector('Road', (1, 1, 1)), Gravel=g.vector('Gravel', (.80, .76, .70)), Dust=g.vector('Dust', (.86, .80, .72)), Mark=g.vector('Mark', (.62, .50, .30)),
                  Drift=g.scalar('Drift', .0), Loose=g.scalar('Loose', .0), Wet=g.scalar('Wet', .30))
    n = g.code('earth.hlsl', inputs, 3, [('NormalW', 3), ('Rough', 1), ('Occ', 1)])
    g.out(n, 'return', 'COLOR')
    for a, b in (('NormalW', 'NORMAL'), ('Rough', 'ROUGH'), ('Occ', 'OCC')):
        g.out(n, a, b)
    g.finish()

    g = Graph('M_Heaven', shading_model=u.MaterialShadingModel.MSM_UNLIT, two_sided=True)
    away = g.node('Subtract')
    w, _ = g.place()
    g.link(w, '', away, 'A')
    g.link(g.node('CameraPositionWS'), '', away, 'B')
    n = g.code('heaven.hlsl', {
        'Dir': (away, ''), 'Clock': (g.node('Time'), ''), 'Cloud': g.image('Cloud', cloud, True), 'Sun': g.vector('Sun', (.8, .5, .3)),
        'Zenith': g.vector('Zenith', (.085, .150, .235)), 'Middle': g.vector('Middle', (.42, .46, .46)), 'Near': g.vector('Near', (1.25, .72, .33)), 'Far': g.vector('Far', (.46, .44, .42)),
        'Glow': g.vector('Glow', (1.6, .98, .50)), 'Lit': g.vector('Lit', (1.15, .84, .60)), 'Shade': g.vector('Shade', (.165, .178, .205)),
        'Cover': g.scalar('Cover', .47), 'Gain': g.scalar('Gain', 1.)}, 3)
    g.out(n, '', 'GLOW')
    g.finish()

    g = Graph('M_Ruin', **lit)
    f, t = g.frame()
    n = g.code('ruin.hlsl', {
        'T': t, 'WP': g.place(), 'VN': g.facing(), 'Seed': (g.node('PerInstanceRandom'), ''), 'Base': g.image('Base', C['Form'], False), 'Noise': g.image('Noise', noise, True),
        'Tint': g.vector('Tint', (.80, .76, .70)), 'Bay': g.vector('Bay', (330, 345, .62, 0), True), 'Dust': g.vector('Dust', (.30, .235, .165))}, 3, [('NormalW', 3), ('Rough', 1)])
    g.out(n, 'return', 'COLOR')
    g.out(n, 'NormalW', 'NORMAL')
    g.out(n, 'Rough', 'ROUGH')
    ruin = g.finish()
    variant('R_Tower', ruin, {}, {'Bay': (330, 345, .60, 0)})
    variant('R_Office', ruin, {}, {'Bay': (210, 372, .80, 0), 'Tint': (.58, .60, .60)})
    variant('R_Plant', ruin, {}, {'Bay': (860, 1280, .22, 0), 'Tint': (.70, .62, .54)})

    g = Graph('M_Hulk', **lit)
    f, t = g.frame()
    paint = g.node('VertexColor')
    n = g.code('hulk.hlsl', {
        'T': t, 'WP': g.place(), 'VN': g.facing(), 'Seed': (g.node('PerInstanceRandom'), ''), 'Paint': (paint, ''), 'Shade': (paint, 'A'), 'Base': g.image('Base', C['Form'], False),
        'Noise': g.image('Noise', noise, True), 'Dust': g.vector('Dust', (.30, .235, .165)), 'Fade': g.scalar('Fade', .62), 'Grain': g.scalar('Grain', 690.)}, 3, [('NormalW', 3), ('Rough', 1), ('Occ', 1)])
    g.out(n, 'return', 'COLOR')
    for a, b in (('NormalW', 'NORMAL'), ('Rough', 'ROUGH'), ('Occ', 'OCC')):
        g.out(n, a, b)
    hulk = g.finish('INSTANCED_STATIC_MESHES')
    variant('K_Rubble', hulk, {}, {}, {'Grain': 260., 'Fade': .5})

    # Pane: width and height in cm, share missing, how clean.
    g = Graph('M_Glass', **lit)
    f, t = g.frame()
    n = g.code('glass.hlsl', {
        'T': t, 'WP': g.place(), 'VN': g.facing(), 'Noise': g.image('Noise', noise, True), 'Tint': g.vector('Tint', (.055, .070, .075)), 'Dust': g.vector('Dust', (.36, .30, .22)),
        'Pane': g.vector('Pane', (62, 78, .16, 0), True)}, 3, skin)
    g.out(n, 'return', 'COLOR')
    for a, b in (('NormalW', 'NORMAL'), ('Rough', 'ROUGH'), ('Metal', 'METAL'), ('Occ', 'OCC')):
        g.out(n, a, b)
    g.finish('INSTANCED_STATIC_MESHES')

    weave, knit = picture('T_Weave_C'), picture('T_Weave_S', True)
    g = Graph('M_Crew')
    up = g.node('PreSkinnedPosition', -1500)
    z = g.node('ComponentMask', -1300, r=False, g=False, b=True, a=False)
    g.link(up, '', z, '')
    hold = g.node('VertexInterpolator', -1000)
    g.link(z, '', hold, '')
    paint = g.node('VertexColor')
    n = g.code('crew.hlsl', {
        'UV': (g.node('TextureCoordinate'), ''), 'Bake': (paint, ''), 'Shade': (paint, 'A'), 'VN': g.facing(), 'Rise': (hold, ''), 'Weave': g.image('Weave', weave, False), 'Knit': g.image('Knit', knit, True),
        'Scuff': g.image('Scuff', S['Paint'], True), 'Noise': g.image('Noise', noise, True), 'Tint': g.vector('Tint', (.12, .11, .09)), 'Dust': g.vector('Dust', (.30, .235, .165)),
        'Kind': g.vector('Kind', (0, .34, .74, .8), True), 'Mean': g.scalar('Mean', .15)}, 3, [('NormalT', 3), ('Rough', 1), ('Metal', 1), ('Occ', 1)])
    g.out(n, 'return', 'COLOR')
    for a, b in (('NormalT', 'NORMAL'), ('Rough', 'ROUGH'), ('Metal', 'METAL'), ('Occ', 'OCC')):
        g.out(n, a, b)
    g.finish('SKELETAL_MESH', 'INSTANCED_STATIC_MESHES')
    print('WORLD complete')


try:
    main()
except Exception:
    traceback.print_exc()
    print('WORLD failed')
