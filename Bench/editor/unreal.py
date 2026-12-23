"""A stand-in for the `unreal` module of the editor, so that the import scripts (forge.py, suits.py, world.py ...) can be run without Unreal.

It is not Unreal. It knows the names the scripts used when they last ran on a PC and those looked up in Epic's documentation since;
anything else stops the script with an error. It keeps the graphs of the materials, checks every wire, and hands the code of each
Custom node to Microsoft's shader compilers with inputs of the right types (Bench/editor/run.sh fetches them).
"""
import os
import pathlib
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


BlendMode = Names('BlendMode', 'BLEND_OPAQUE BLEND_MASKED BLEND_TRANSLUCENT BLEND_ADDITIVE')
MaterialShadingModel = Names('MaterialShadingModel', 'MSM_UNLIT MSM_DEFAULT_LIT')
TranslucencyLightingMode = Names('TranslucencyLightingMode', 'TLM_VOLUMETRIC_NON_DIRECTIONAL TLM_SURFACE TLM_SURFACE_PER_PIXEL_LIGHTING')
TextureGroup = Names('TextureGroup', 'TEXTUREGROUP_WORLD TEXTUREGROUP_WORLD_NORMAL_MAP')
TextureCompressionSettings = Names('TextureCompressionSettings', 'TC_DEFAULT TC_BC7 TC_NORMALMAP TC_MASKS TC_HDR TC_HDR_COMPRESSED')
CompositeTextureMode = Names('CompositeTextureMode', 'CTM_DISABLED CTM_NORMAL_ROUGHNESS_TO_GREEN')
MaterialSamplerType = Names('MaterialSamplerType', 'SAMPLERTYPE_COLOR SAMPLERTYPE_LINEAR_COLOR SAMPLERTYPE_NORMAL SAMPLERTYPE_MASKS')
CustomMaterialOutputType = Names('CustomMaterialOutputType', 'CMOT_FLOAT1 CMOT_FLOAT2 CMOT_FLOAT3 CMOT_FLOAT4')
MaterialProperty = Names('MaterialProperty', 'MP_BASE_COLOR MP_NORMAL MP_ROUGHNESS MP_METALLIC MP_AMBIENT_OCCLUSION MP_EMISSIVE_COLOR MP_OPACITY_MASK MP_OPACITY MP_SPECULAR MP_WORLD_POSITION_OFFSET')
MaterialUsage = Names('MaterialUsage', 'MATUSAGE_SKELETAL_MESH MATUSAGE_INSTANCED_STATIC_MESHES MATUSAGE_STATIC_LIGHTING')
MaterialVectorCoordTransformSource = Names('MaterialVectorCoordTransformSource', 'TRANSFORMSOURCE_LOCAL TRANSFORMSOURCE_INSTANCE')
MaterialVectorCoordTransform = Names('MaterialVectorCoordTransform', 'TRANSFORM_WORLD')
LocalPositionOrigin = Names('LocalPositionOrigin', 'INSTANCE')
WorldPositionIncludedOffsets = Names('WorldPositionIncludedOffsets', 'WPT_CAMERA_RELATIVE')
ComponentMobility = Names('ComponentMobility', 'STATIC STATIONARY MOVABLE')
LightmapType = Names('LightmapType', 'FORCE_SURFACE FORCE_VOLUMETRIC')
LightUnits = Names('LightUnits', 'CANDELAS')
AutoExposureMethod = Names('AutoExposureMethod', 'AEM_HISTOGRAM AEM_MANUAL')

# what each kind of object lets a script set
LETS = {
    'AssetImportTask': 'filename destination_path destination_name automated save replace_existing',
    'Texture2D': 'srgb never_stream compression_settings lod_group max_texture_size compression_no_alpha flip_green_channel composite_texture composite_texture_mode',
    'Material': 'tangent_space_normal blend_mode shading_model two_sided translucency_lighting_mode opacity_mask_clip_value dithered_lod_transition',
    'CustomInput': 'input_name', 'CustomOutput': 'output_name output_type',
    'MaterialExpressionCustom': 'code output_type description inputs additional_outputs',
    'MaterialExpressionScalarParameter': 'parameter_name default_value', 'MaterialExpressionVectorParameter': 'parameter_name default_value',
    'MaterialExpressionTextureObjectParameter': 'parameter_name texture sampler_type', 'MaterialExpressionTextureSampleParameter2D': 'parameter_name texture sampler_type',
    'MaterialExpressionConstant3Vector': 'constant', 'MaterialExpressionTextureCoordinate': 'coordinate_index', 'MaterialExpressionTransform': 'transform_source_type transform_type',
    'MaterialExpressionLocalPosition': 'local_origin', 'MaterialExpressionWorldPosition': 'world_position_shader_offset',
}
# outputs of each kind of node: name -> width; None: decided by the node itself
GIVES = {
    'TextureCoordinate': {'': 2}, 'VertexColor': {'': 3, 'RGB': 3, 'R': 1, 'G': 1, 'B': 1, 'A': 1, 'RGBA': 4}, 'WorldPosition': {'': 3}, 'VertexNormalWS': {'': 3}, 'PixelNormalWS': {'': 3},
    'CameraVectorWS': {'': 3}, 'Time': {'': 1}, 'EyeAdaptation': {'': 1}, 'ScalarParameter': {'': 1}, 'VectorParameter': {'': 3, 'RGB': 3, 'RGBA': 4, 'R': 1, 'G': 1, 'B': 1, 'A': 1},
    'TextureObjectParameter': {'': 'T'}, 'TextureSampleParameter2D': {'RGB': 3, 'R': 1, 'G': 1, 'B': 1, 'A': 1, 'RGBA': 4, '': 3}, 'PreSkinnedPosition': {'': 3}, 'PreSkinnedNormal': {'': 3},
    'Constant3Vector': {'': 3}, 'Transform': {'': 3}, 'LocalPosition': {'': 3}, 'VertexInterpolator': None, 'AppendVector': None, 'Multiply': None, 'Custom': None,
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
            if pin in ('', 'return'):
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
        LOG.append(('mesh', package, len(files), sorted(used)))
        return m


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
