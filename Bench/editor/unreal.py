"""A stand-in for the `unreal` module of the editor, so that the import scripts (forge.py, suits.py, world.py ...) can be run without Unreal.

It is not Unreal. It knows the names the scripts used when they last ran on a PC and those looked up in Epic's documentation since;
anything else stops the script with an error. It keeps the graphs of the materials, checks every wire, and hands the code of each
Custom node to Microsoft's shader compilers with inputs of the right types (Bench/editor/run.sh fetches them).
"""
import math
import os
import pathlib
import random
import struct
import subprocess
import sys

PROJECT = pathlib.Path(os.environ.get('DW_PROJECT', pathlib.Path(__file__).resolve().parents[2]))
ASSETS, LOG = {}, []
DXC, FXC = os.environ.get('DXC'), os.environ.get('FXC')
SEEN = set()


class Unknown(Exception):
    pass


class Names:
    """An enumeration: only the names that are listed exist."""
    def __init__(self, kind, names):
        self.__dict__.update({n: f'{kind}.{n}' for n in names.split()}, kind_=kind)

    def __getattr__(self, n):
        raise Unknown(f'{self.kind_} has no {n} (that this stand-in knows of)')


BlendMode = Names('BlendMode', 'BLEND_OPAQUE BLEND_MASKED BLEND_TRANSLUCENT BLEND_ADDITIVE BLEND_MODULATE BLEND_ALPHA_COMPOSITE')
MaterialShadingModel = Names('MaterialShadingModel', 'MSM_UNLIT MSM_DEFAULT_LIT')
TranslucencyLightingMode = Names('TranslucencyLightingMode', 'TLM_VOLUMETRIC_NON_DIRECTIONAL TLM_SURFACE TLM_SURFACE_PER_PIXEL_LIGHTING')
TextureGroup = Names('TextureGroup', 'TEXTUREGROUP_WORLD TEXTUREGROUP_WORLD_NORMAL_MAP')
TextureCompressionSettings = Names('TextureCompressionSettings', 'TC_DEFAULT TC_BC7 TC_NORMALMAP TC_MASKS TC_HDR TC_HDR_COMPRESSED TC_VECTOR_DISPLACEMENTMAP')
TextureMipGenSettings = Names('TextureMipGenSettings', 'TMGS_NO_MIPMAPS TMGS_FROM_TEXTURE_GROUP')
TextureAddress = Names('TextureAddress', 'TA_CLAMP TA_WRAP')
CompositeTextureMode = Names('CompositeTextureMode', 'CTM_DISABLED CTM_NORMAL_ROUGHNESS_TO_GREEN')
MaterialSamplerType = Names('MaterialSamplerType', 'SAMPLERTYPE_COLOR SAMPLERTYPE_LINEAR_COLOR SAMPLERTYPE_NORMAL SAMPLERTYPE_MASKS')
CustomMaterialOutputType = Names('CustomMaterialOutputType', 'CMOT_FLOAT1 CMOT_FLOAT2 CMOT_FLOAT3 CMOT_FLOAT4')
MaterialProperty = Names('MaterialProperty', 'MP_BASE_COLOR MP_NORMAL MP_ROUGHNESS MP_METALLIC MP_AMBIENT_OCCLUSION MP_EMISSIVE_COLOR MP_OPACITY_MASK MP_OPACITY MP_SPECULAR MP_WORLD_POSITION_OFFSET')
MaterialUsage = Names('MaterialUsage', 'MATUSAGE_SKELETAL_MESH MATUSAGE_INSTANCED_STATIC_MESHES MATUSAGE_STATIC_LIGHTING')
MaterialVectorCoordTransformSource = Names('MaterialVectorCoordTransformSource', 'TRANSFORMSOURCE_LOCAL TRANSFORMSOURCE_INSTANCE TRANSFORMSOURCE_TANGENT')
MaterialVectorCoordTransform = Names('MaterialVectorCoordTransform', 'TRANSFORM_WORLD')
LocalPositionOrigin = Names('LocalPositionOrigin', 'INSTANCE')
WorldPositionIncludedOffsets = Names('WorldPositionIncludedOffsets', 'WPT_CAMERA_RELATIVE')
ComponentMobility = Names('ComponentMobility', 'STATIC STATIONARY MOVABLE')
LightmapType = Names('LightmapType', 'FORCE_SURFACE FORCE_VOLUMETRIC')
LightUnits = Names('LightUnits', 'CANDELAS')
AutoExposureMethod = Names('AutoExposureMethod', 'AEM_HISTOGRAM AEM_MANUAL')
DynamicGlobalIlluminationMethod = Names('DynamicGlobalIlluminationMethod', 'NONE LUMEN SCREEN_SPACE PLUGIN')

# what each kind of object lets a script set
LETS = {
    'AssetImportTask': 'filename destination_path destination_name automated save replace_existing',
    'Texture2D': 'srgb never_stream compression_settings lod_group max_texture_size compression_no_alpha flip_green_channel composite_texture composite_texture_mode mip_gen_settings address_x address_y',
    'Material': 'tangent_space_normal blend_mode shading_model two_sided translucency_lighting_mode opacity_mask_clip_value dithered_lod_transition',
    'CustomInput': 'input_name', 'CustomOutput': 'output_name output_type',
    'MaterialExpressionCustom': 'code output_type description inputs additional_outputs',
    'MaterialExpressionScalarParameter': 'parameter_name default_value', 'MaterialExpressionVectorParameter': 'parameter_name default_value use_custom_primitive_data primitive_data_index',
    'MaterialExpressionTextureObjectParameter': 'parameter_name texture sampler_type', 'MaterialExpressionTextureSampleParameter2D': 'parameter_name texture sampler_type',
    'MaterialExpressionDepthFade': 'opacity_default fade_distance_default',
    'MaterialExpressionConstant3Vector': 'constant', 'MaterialExpressionTextureCoordinate': 'coordinate_index', 'MaterialExpressionTransform': 'transform_source_type transform_type',
    'MaterialExpressionLocalPosition': 'local_origin', 'MaterialExpressionWorldPosition': 'world_position_shader_offset',
    'StaticMeshComponent': 'mobility cast_shadow_as_two_sided cast_shadow component_tags lightmap_type',
    'RectLightComponent': 'mobility intensity_units intensity source_width source_height attenuation_radius cast_shadows component_tags barn_door_angle barn_door_length',
    'ExponentialHeightFogComponent': 'fog_density fog_height_falloff start_distance fog_max_opacity enable_volumetric_fog volumetric_fog_extinction_scale volumetric_fog_scattering_distribution volumetric_fog_distance',
    'PostProcessVolume': 'unbound priority settings',
    'PostProcessSettings': ' '.join(f'{k} override_{k}' for k in 'auto_exposure_method auto_exposure_bias auto_exposure_apply_physical_camera_exposure bloom_intensity vignette_intensity film_grain_intensity ambient_occlusion_intensity '
                                    'ambient_occlusion_radius scene_fringe_intensity screen_space_reflection_intensity dynamic_global_illumination_method'.split()),
}
# outputs of each kind of node: name -> width; None: decided by the node itself
GIVES = {
    'TextureCoordinate': {'': 2}, 'VertexColor': {'': 3, 'RGB': 3, 'R': 1, 'G': 1, 'B': 1, 'A': 1, 'RGBA': 4}, 'WorldPosition': {'': 3}, 'VertexNormalWS': {'': 3}, 'PixelNormalWS': {'': 3},
    'CameraVectorWS': {'': 3}, 'Time': {'': 1}, 'EyeAdaptation': {'': 1}, 'ScalarParameter': {'': 1}, 'VectorParameter': {'': 3, 'RGB': 3, 'RGBA': 4, 'R': 1, 'G': 1, 'B': 1, 'A': 1},
    'TextureObjectParameter': {'': 'T'}, 'TextureSampleParameter2D': {'RGB': 3, 'R': 1, 'G': 1, 'B': 1, 'A': 1, 'RGBA': 4, '': 3}, 'PreSkinnedPosition': {'': 3}, 'PreSkinnedNormal': {'': 3},
    'Constant3Vector': {'': 3}, 'Transform': {'': 3}, 'LocalPosition': {'': 3}, 'VertexInterpolator': None, 'AppendVector': None, 'Multiply': None, 'Custom': None, 'PerInstanceRandom': {'': 1}, 'DepthFade': {'': 1},
}
TAKES = {'TextureSampleParameter2D': ['UVs'], 'AppendVector': ['A', 'B'], 'Multiply': ['A', 'B'], 'VertexInterpolator': [''], 'Transform': ['']}


class Thing:
    def __init__(self, kind, path=None):
        self.kind, self.path, self.set, self.wires, self.nodes = kind, path, {}, {}, []

    def set_editor_property(self, k, v):
        lets = LETS.get(self.kind)
        if lets is None or k not in lets.split():
            raise Unknown(f'{self.kind} has no property {k} (that this stand-in knows of)')
        self.set[k] = v

    def get_editor_property(self, k):
        return self.set[k]

    def get_class(self):
        return Thing('Class', self.kind)

    def get_name(self):
        return (self.path or self.kind).split('/')[-1]

    def get_path_name(self):
        return f'{self.path}.{self.get_name()}'

    def width(self, pin):
        kind = self.kind.replace('MaterialExpression', '')
        if kind == 'Custom':
            if pin == '' or pin == 'return' and self.set.get('additional_outputs'):   # alone it has no name: the editor finds nothing under return then
                return int(self.set['output_type'][-1])
            for o in self.set.get('additional_outputs', []):
                if o.set['output_name'] == pin:
                    return int(o.set['output_type'][-1])
            return None
        if kind == 'VertexInterpolator':
            return self.wires['']
        if kind == 'AppendVector':
            return self.wires['A'] + self.wires['B']
        if kind == 'Multiply':
            return max(self.wires['A'], self.wires['B'])
        return GIVES[kind].get(pin)


class Component(Thing):
    """A part of a thing in the level. It remembers what a check may want to know."""
    def __init__(self, kind):
        super().__init__(kind)
        self.mesh, self.own, self.skins, self.spots, self.component_tags = None, {}, {}, 1, []

    def set_static_mesh(self, m):
        if m is None or m.kind not in ('StaticMesh', 'BasicShape'):
            raise Unknown('no mesh for a component')
        self.mesh = m

    def set_default_custom_primitive_data_vector4(self, k, v):
        if not isinstance(v, Vector4) or not 0 <= k <= 32:
            raise Unknown(f'custom data {k}: {v}')
        self.own.update({k + i: v[i] for i in range(4)})

    def set_material(self, i, m):
        if m is None:
            raise Unknown(f'no material for slot {i} of {self.mesh.path}')
        self.skins[i] = m

    def get_material_index(self, name):
        return next((i for i, s in enumerate(self.mesh.static_materials) if s.material_slot_name == name), -1)

    def set_collision_profile_name(self, name):
        if name not in ('NoCollision', 'BlockAll'):
            raise Unknown(f'no collision profile {name}')

    def set_light_color(self, c, srgb=True):
        if not isinstance(c, LinearColor):
            raise Unknown('a light wants a LinearColor')
    set_fog_inscattering_color = set_directional_inscattering_color = set_light_color


class Actor(Thing):
    HAS = {'StaticMeshActor': 'StaticMeshComponent', 'RectLight': 'RectLightComponent', 'ExponentialHeightFog': 'ExponentialHeightFogComponent'}

    def __init__(self, kind='Actor'):
        super().__init__(kind)
        self.parts = [Component(self.HAS[kind])] if kind in self.HAS else []
        if kind == 'StaticMeshActor':
            self.static_mesh_component = self.parts[0]
        if kind == 'PostProcessVolume':
            self.settings = Thing('PostProcessSettings')
        LEVEL.append(self)

    def set_actor_label(self, s):
        self.label = s

    def set_folder_path(self, s):
        self.folder = s

    def set_actor_scale3d(self, v):
        self.scale = v

    def get_component_by_class(self, cls):
        return next((p for p in self.parts if p.kind == cls), None)


LEVEL = []
StaticMeshActor, RectLight, ExponentialHeightFog, PostProcessVolume = 'StaticMeshActor', 'RectLight', 'ExponentialHeightFog', 'PostProcessVolume'
StaticMeshComponent, RectLightComponent, ExponentialHeightFogComponent = 'StaticMeshComponent', 'RectLightComponent', 'ExponentialHeightFogComponent'


class EditorActorSubsystem:
    @staticmethod
    def spawn_actor_from_class(cls, at, rot=None, transient=False):
        if not isinstance(at, Vector) or not isinstance(rot, Rotator):
            raise Unknown('a place and a turn are wanted')
        a = Actor(cls if isinstance(cls, str) else 'Actor')
        a.at, a.rot = at, rot
        return a


get_editor_subsystem = staticmethod(lambda cls: cls)


class EditorLoadingAndSavingUtils:
    @staticmethod
    def new_blank_map(save):
        LEVEL.clear()
        return Thing('World')

    @staticmethod
    def save_map(world, path):
        LOG.append(('map', path, len(LEVEL)))
        return world is not None and path.startswith('/Game/')


def new(kind):
    return lambda *a: Thing(kind)


AssetImportTask, CustomInput, CustomOutput = new('AssetImportTask'), new('CustomInput'), new('CustomOutput')
MaterialFactoryNew, MaterialInstanceConstantFactoryNew = new('MaterialFactoryNew'), new('MaterialInstanceConstantFactoryNew')
Material, MaterialInstanceConstant = 'Material', 'MaterialInstanceConstant'


class LinearColor(tuple):
    def __new__(cls, r=0., g=0., b=0., a=1.):
        for v in (r, g, b, a):
            float(v)
        return tuple.__new__(cls, (r, g, b, a))


def __getattr__(n):
    if n.startswith('MaterialExpression') and n[18:] in GIVES:
        return n
    raise Unknown(f'unreal has no {n} (that this stand-in knows of)')


class Paths:
    project_dir = staticmethod(lambda: str(PROJECT) + '/')
    convert_relative_path_to_full = staticmethod(lambda p: str(pathlib.Path(p).resolve()))


class SystemLibrary:
    collect_garbage = staticmethod(lambda: None)


class EditorAssetLibrary:
    does_asset_exist = staticmethod(lambda p: p in ASSETS)
    load_asset = staticmethod(lambda p: ASSETS.get(p))
    save_loaded_asset = staticmethod(lambda a, only=True: a is not None)

    @staticmethod
    def delete_asset(p):
        return ASSETS.pop(p, None) is not None


class Tools:
    def import_asset_tasks(self, tasks):
        for t in tasks:
            f = pathlib.Path(t.set['filename'])
            head = f.read_bytes()[:8]
            if f.suffix == '.ies':
                rows = f.read_text('ascii').split('TILT=NONE')[1].split()
                up, round_ = int(rows[3]), int(rows[4])
                if len(rows) != 13 + up + round_ + up * round_ or not head.startswith(b'IESNA'):
                    raise Unknown(f'{f}: {len(rows)} numbers do not fit {up} x {round_}')
                p = t.set['destination_path'] + '/' + t.set['destination_name']
                ASSETS[p] = Thing('TextureLightProfile', p)
                LOG.append(('profile', p, f.name))
                continue
            if not (head.startswith(b'\x89PNG') or head.startswith(b'\xff\xd8\xff')):
                raise Unknown(f'{f} is neither a PNG nor a JPEG')
            p = t.set['destination_path'] + '/' + t.set['destination_name']
            ASSETS[p] = Thing('Texture2D', p)
            LOG.append(('texture', p, f.name))

    def create_asset(self, name, folder, cls, factory):
        p = f'{folder}/{name}'
        if p in ASSETS:
            raise Unknown(f'{p} is there already')
        ASSETS[p] = Thing(cls, p)
        return ASSETS[p]


class AssetToolsHelpers:
    get_asset_tools = staticmethod(Tools)


TYPE = {1: 'float', 2: 'float2', 3: 'float3', 4: 'float4'}
PRELUDE = '''
#define MaterialFloat float
#define MaterialFloat3 float3
struct FMaterialPixelParameters{float3 A;};
struct FView{float4x4 InvFirstPersonTransform;float GameTime,RealTime;};static FView ResolvedView,View;
float4 Texture2DSample(Texture2D T,SamplerState S,float2 U){return T.Sample(S,U);}
float4 Texture2DSampleLevel(Texture2D T,SamplerState S,float2 U,float L){return T.SampleLevel(S,U,L);}
float4 Texture2DSampleGrad(Texture2D T,SamplerState S,float2 U,float2 X,float2 Y){return T.SampleGrad(S,U,X,Y);}
'''


def compile_(node, name):
    """The code of a Custom node inside a function like the one Unreal writes for it."""
    ins = [i.set['input_name'] for i in node.set['inputs']]
    lack = [i for i in ins if i not in node.wires]
    if lack:
        raise Unknown(f'{name}: nothing goes into {lack}')
    outs = [(o.set['output_name'], int(o.set['output_type'][-1])) for o in node.set.get('additional_outputs', [])]
    args, call, extra, n = ['FMaterialPixelParameters Parameters'], ['P'], '', 0
    for i in ins:
        w = node.wires[i]
        if w == 'T':
            args += [f'Texture2D {i}', f'SamplerState {i}Sampler']
            call += [f't{n}', f's{n}']
            extra += f'Texture2D t{n};SamplerState s{n};\n'
            n += 1
        else:
            args.append(f'{TYPE[w]} {i}')
            call.append(f'({TYPE[w]})V.{"xyzw"[:w]}')
    args += [f'inout {TYPE[w]} {o}' for o, w in outs]
    call += [f'o{k}' for k in range(len(outs))]
    out = int(node.set['output_type'][-1])
    text = (PRELUDE + extra + f'{TYPE[out]} CustomExpression0({",".join(args)})\n{{\n#line 1 "{name}"\n{node.set["code"]}\n}}\n'
            + 'float4 main(float4 V:TEXCOORD0):SV_Target{FMaterialPixelParameters P;P.A=0;' + ''.join(f'{TYPE[w]} o{k}=0;' for k, (_, w) in enumerate(outs))
            + f'{TYPE[out]} r=CustomExpression0({",".join(call)});return float4(dot(r,1).xxx' + ''.join(f'+dot(o{k},1)' for k in range(len(outs))) + ',1);}')
    if text in SEEN:
        return
    SEEN.add(text)
    f = PROJECT / 'Saved' / 'Bench' / f'custom_{os.getpid()}.hlsl'
    f.write_text(text)
    try:
        for who, call in (('dxc', DXC and [DXC, '-T', 'ps_6_0', '-E', 'main', '-Wno-conversion', '-Fo', '/dev/null', str(f)]),
                          ('fxc', FXC and ['/usr/lib/wine/wine64', FXC + '/fxc.exe', '/nologo', '/T', 'ps_5_0', '/E', 'main', '/O3', '/Gec', '/Fo', 'NUL', f.name])):
            if not call:
                continue
            clean = {'HOME': '/root', 'PATH': '/usr/bin:/bin', 'WINEPREFIX': f'{FXC}/prefix', 'WINEDEBUG': '-all', 'WINEDLLOVERRIDES': 'd3dcompiler_47=n;mscoree=;mshtml=;winemenubuilder.exe='}
            r = subprocess.run(call, capture_output=True, text=True, errors='replace', cwd=f.parent, env=clean if who == 'fxc' else None)
            said = [l for l in (r.stderr + r.stdout).splitlines() if l.strip() and 'save succeeded' not in l and not l.startswith('wine:')]
            if r.returncode:
                raise Unknown(f'{name} does not compile ({who}):\n' + '\n'.join(said)[:1500])
            for l in said:
                if 'warning' in l and 'X4717' not in l:   # that one is about the switch for old code itself
                    print('HLSL', who, name, l[-220:])
    finally:
        f.unlink()


class MaterialEditingLibrary:
    @staticmethod
    def delete_all_material_expressions(m):
        m.nodes, m.wires = [], {}

    @staticmethod
    def create_material_expression(m, cls, x=0, y=0):
        n = Thing(cls)
        m.nodes.append(n)
        return n

    @staticmethod
    def connect_material_expressions(a, out, b, pin):
        w, kind = a.width(out), b.kind.replace('MaterialExpression', '')
        takes = [i.set['input_name'] for i in b.set.get('inputs', [])] if kind == 'Custom' else TAKES.get(kind, [])
        if w is None or pin not in takes:
            return False
        b.wires[pin] = w
        return True

    @staticmethod
    def connect_material_property(a, pin, prop):
        return a.width(pin) is not None

    @staticmethod
    def set_base_material_usage(m, usage):
        m.set.setdefault('usage', []).append(usage)

    @staticmethod
    def recompile_material(m):
        many = sum('Texture' in n.kind and 'Coordinate' not in n.kind for n in m.nodes)
        if many > 13:   # of the 16 a D3D11 shader may have, light maps and shadows take the rest
            raise Unknown(f'{m.path}: {many} pictures in one material')
        for n in m.nodes:
            if n.kind == 'MaterialExpressionCustom':
                compile_(n, f'{m.get_name()}:{n.set.get("description")}')
        LOG.append(('material', m.path, len(m.nodes)))

    @staticmethod
    def names(m, kinds):
        return {n.set['parameter_name'] for n in m.nodes if any(k in n.kind for k in kinds)}

    @staticmethod
    def set_material_instance_parent(mi, parent):
        if parent is None or parent.kind != 'Material':
            raise Unknown(f'{mi.path} has no parent')
        mi.wires['parent'] = parent

    @staticmethod
    def check(mi, k, kinds):
        have = MaterialEditingLibrary.names(mi.wires['parent'], kinds)
        if have and k not in have:
            raise Unknown(f'{mi.path}: its parent has no {k}')

    @staticmethod
    def set_material_instance_texture_parameter_value(mi, k, v):
        if v is None:
            raise Unknown(f'{mi.path}: no picture for {k}')
        MaterialEditingLibrary.check(mi, k, ('TextureObjectParameter', 'TextureSampleParameter2D'))

    @staticmethod
    def set_material_instance_vector_parameter_value(mi, k, v):
        MaterialEditingLibrary.check(mi, k, ('VectorParameter',))

    @staticmethod
    def set_material_instance_scalar_parameter_value(mi, k, v):
        float(v)
        MaterialEditingLibrary.check(mi, k, ('ScalarParameter',))

    @staticmethod
    def update_material_instance(mi):
        LOG.append(('instance', mi.path))


class WorldKit:
    """Checks what the C++ side would refuse."""
    STEP = {0x4D4F4F52: 14, 0x3154494B: 12, 0x32544C46: 16}

    @staticmethod
    def mesh(package, files, slots, keep, sizes, light, collide, first=1.):
        used = set()
        for f in files:
            f = f[:-2] if f.endswith('|L') else f
            raw = pathlib.Path(f).read_bytes()
            magic, points, faces, _ = struct.unpack_from('<4i', raw, 0)
            step = WorldKit.STEP.get(magic)
            if not step or points <= 0 or faces <= 0 or 16 + points * step * 4 + faces * 16 > len(raw):
                print('WORLDKIT cannot read', f)
                return None
            used |= set(struct.unpack_from(f'<{faces * 4}i', raw, 16 + points * step * 4)[3::4])
        for s in used:
            if s >= len(slots) or slots[s] is None:
                raise Unknown(f'{package}: no material for slot {s}')
        if len(sizes) < len(files) or any(a <= b for a, b in zip(sizes, sizes[1:])):
            raise Unknown(f'{package}: screen sizes {sizes}')
        m = ASSETS[package] = Thing('StaticMesh', package)
        step = WorldKit.STEP[struct.unpack_from('<i', pathlib.Path(files[0][:-2] if files[0].endswith('|L') else files[0]).read_bytes(), 0)[0]]
        raw = pathlib.Path(files[0][:-2] if files[0].endswith('|L') else files[0]).read_bytes()
        spots = [struct.unpack_from('<3f', raw, 16 + i * step * 4) for i in range(0, struct.unpack_from('<i', raw, 4)[0], 7)]
        half = [(max(p[k] for p in spots) - min(p[k] for p in spots)) / 2 for k in range(3)]
        m.get_bounds = lambda: type('Bounds', (), {'box_extent': Vector(*half)})
        m.static_materials = [type('Slot', (), {'material_interface': slots[s], 'material_slot_name': f'S{s}'}) for s in sorted(used)]
        LOG.append(('mesh', package, len(files), sorted(used)))
        return m

    @staticmethod
    def stand(owner, mesh, at, solid, shadow, far):
        if owner.kind != 'Actor' or mesh.kind != 'StaticMesh' or not at or not all(isinstance(t, Transform) for t in at):
            raise Unknown('WorldKit.stand: wrong things')
        c = Component('StaticMeshComponent')
        c.mesh, c.spots, c.solid = mesh, len(at), solid
        owner.parts.append(c)
        return c


class Vector(tuple):
    """Three numbers with names."""
    def __new__(cls, *a):
        a = tuple(float(q) for q in a)
        if len(a) != cls.SIZE or not all(math.isfinite(q) for q in a):
            raise Unknown(f'{cls.__name__} of {a}')
        return super().__new__(cls, a)
    SIZE = 3
    x, y, z = (property(lambda self, k=k: self[k]) for k in range(3))


class Vector2D(Vector):
    SIZE = 2


class IntVector(Vector):
    pass


class Vector4(Vector):
    SIZE = 4
    w = property(lambda self: self[3])


class Rotator(Vector):
    def __new__(cls, *a):
        return super().__new__(cls, *(a or (0, 0, 0)))


class Quat(Vector):
    SIZE = 4
    w = property(lambda self: self[3])

    def rotator(self):
        if abs(sum(q * q for q in self) - 1) > .01:
            raise Unknown(f'a crooked turn {self}')
        return Rotator()


class Transform:
    """Place, turn and size."""
    def __init__(self):
        self.translation, self.rotation, self.scale3d = Vector(0, 0, 0), Quat(0, 0, 0, 1), Vector(1, 1, 1)


class Struct:
    """A thing of which the script may only set what is listed."""
    MAY = ''

    def set_editor_property(self, k, v):
        if k not in self.MAY.split():
            raise Unknown(f'{type(self).__name__} has no {k}')
        self.__dict__[k] = v


def _struct(name, may):
    return type(name, (Struct,), {'MAY': may})


GeometryScriptSimpleMeshBuffers = _struct('GeometryScriptSimpleMeshBuffers', 'vertices normals uv0 vertex_colors triangles')
GeometryScriptBoneWeight = _struct('GeometryScriptBoneWeight', 'bone_index weight')
GeometryScriptCreateNewSkeletalMeshAssetOptions = _struct('GeometryScriptCreateNewSkeletalMeshAssetOptions', 'enable_recompute_normals enable_recompute_tangents materials use_mesh_bone_proportions')


class DynamicMesh:
    def __init__(self):
        self.points, self.normals, self.pictures, self.faces, self.along, self.over, self.weights, self.bones = [], [], [], [], None, None, None, None


class SkeletalMesh(Thing):
    def __init__(self, path):
        super().__init__('SkeletalMesh', path)


def new_object(cls, *a):
    return cls()


class Place:
    def __init__(self, p, q):
        self.translation, self.rotation, self.scale3d = Vector(*p), Quat(*q), Vector(1, 1, 1)


class Bone:
    def __init__(self, i, name, parent, p, q):
        self.index, self.name, self.parent_index, self.world_transform = i, name, parent, Place(p, q)


def _bones():
    """The skeleton of this stand-in is nobody's: the workshop's own with every limb a little longer and every joint a little turned.
    A script that takes the workshop's body for the real one is found out by that."""
    raw = (PROJECT / 'Saved' / 'Crew' / 'manny.body').read_bytes()
    _, _, nb, _ = struct.unpack_from('<4i', raw, 0)
    out, dice = [], random.Random(5)
    for i in range(nb):
        name, parent, *f = struct.unpack_from('<32si10f', raw, 16 + 76 * i)
        axis, a = [dice.uniform(-1, 1) for _ in range(3)], .5 * math.radians(6)
        n = math.sqrt(sum(c * c for c in axis))
        x, y, z, w = *(c / n * math.sin(a) for c in axis), math.cos(a)
        X, Y, Z, W = f[3:7]
        q = (w * X + x * W + y * Z - z * Y, w * Y - x * Z + y * W + z * X, w * Z + x * Y - y * X + z * W, w * W - x * X - y * Y - z * Z)
        out.append(Bone(i, name.split(b'\0')[0].decode(), parent, [f[k] * (1.03, .97, 1.02)[k] for k in range(3)], q))
    return out


class GeometryScript_List:
    convert_array_to_vector_list = staticmethod(lambda a: list(a))


class GeometryScript_MeshEdits:
    @staticmethod
    def append_buffers_to_mesh(m, b, material=0, **_):
        at, n = len(m.points), len(b.vertices)
        if len(b.normals) != n or len(b.uv0) != n or any(min(t) < 0 or max(t) >= n for t in b.triangles):
            raise Unknown('the buffers do not fit together')
        m.points += b.vertices
        m.normals += b.normals
        m.pictures += b.uv0
        m.faces += [(int(t[0]) + at, int(t[1]) + at, int(t[2]) + at, material) for t in b.triangles]
        return m


class GeometryScript_Normals:
    @staticmethod
    def set_mesh_per_vertex_tangents(m, x, y, debug=None):
        if len(x) != len(m.points) or len(y) != len(m.points):
            raise Unknown('as many tangents as points are wanted')
        m.along, m.over = x, y
        return m


class GeometryScript_BoneWeights:
    @staticmethod
    def copy_bones_from_skeleton(skeleton, m, *a):
        if skeleton is None:
            raise Unknown('no skeleton')
        m.bones = _bones()
        return m

    get_all_bones_info = staticmethod(lambda m: (m, list(m.bones)))

    @staticmethod
    def mesh_create_bone_weights(m, replace=False, **_):
        m.weights = {}
        return m, True

    @staticmethod
    def set_vertex_bone_weights(m, i, w, *a):
        if m.weights is None or not 0 <= i < len(m.points) or not w or any(not 0 <= q.bone_index < len(m.bones) for q in w) or abs(sum(q.weight for q in w) - 1) > .02:
            raise Unknown(f'weights of point {i}: {[(q.bone_index, q.weight) for q in w]}')
        m.weights[i] = w
        return m, True


class GeometryScript_NewAssetUtils:
    @staticmethod
    def create_new_skeletal_mesh_asset_from_mesh_lods(ms, skeleton, path, options, *a):
        if path in ASSETS:
            raise Unknown(f'{path} is there already')
        for k, m in enumerate(ms):
            dot = lambda a, b: sum(p * q for p, q in zip(a, b))
            crooked = sum(abs(dot(n, n) - 1) > .01 for n in m.normals) + (0 if m.along is None else sum(abs(dot(t, t) - 1) > .01 or abs(dot(t, n)) > .30 for t, n in zip(m.along, m.normals)))
            if len(m.weights) != len(m.points) or crooked > len(m.points) * .001:
                raise Unknown(f'{path} level {k}: {len(m.points) - len(m.weights)} points without bones, {crooked} crooked ones')
            if {f[3] for f in m.faces} - set(range(len(options.materials))):
                raise Unknown(f'{path}: a face without a material')
        ASSETS[path] = SkeletalMesh(path)
        ASSETS[path].levels = ms
        LOG.append(('skinned mesh', path, len(ms)))
        return ASSETS[path], 'SUCCESS'


# pictures of the project that lie in Git as finished assets
for _f in sorted((PROJECT / 'Content/World/Maps').glob('T_*.uasset')):
    ASSETS['/Game/World/Maps/' + _f.stem] = Thing('Texture2D', '/Game/World/Maps/' + _f.stem)
ASSETS['/Engine/BasicShapes/Sphere'] = Thing('BasicShape', '/Engine/BasicShapes/Sphere')
ASSETS['/Game/Characters/Mannequins/Meshes/SK_Mannequin'] = Thing('Skeleton', '/Game/Characters/Mannequins/Meshes/SK_Mannequin')


def report():
    kinds = {}
    for l in LOG:
        kinds[l[0]] = kinds.get(l[0], 0) + 1
    print('STAND-IN made', ', '.join(f'{v} {k}' for k, v in kinds.items()))


def main(script):
    sys.modules['unreal'] = sys.modules['__main__']
    try:
        exec(compile(pathlib.Path(script).read_text('utf-8'), script, 'exec'), {'__name__': '__main__', '__file__': script})
    finally:
        report()


if __name__ == '__main__':
    main(sys.argv[1])
