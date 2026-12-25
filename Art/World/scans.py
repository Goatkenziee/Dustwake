"""Turns the photo scans in Supply/scans into pieces for Saint Cecilia. Plain Python, no Unreal.

  python -I Art/World/scans.py            everything that is missing
  python -I Art/World/scans.py wheel bed  only pieces whose name contains one of the words, again

Writes Saved/World/scan/<piece>.kit (the format in KIT.md, slot = material of the scan), Saved/World/scan/pieces.json
with sizes and texture names, and small colour maps in Saved/World/tex for the preview.
A scan's front looks along +x, its right side is -y, centimetres. Origin: middle of the floor, or the hanging point.
"""
import array
import ctypes
import json
import math
import struct
import sys
from pathlib import Path

from PIL import Image

if sys.platform == 'win32':
    ctypes.windll.kernel32.SetPriorityClass(-1, 0x4000)
ROOT = Path(__file__).resolve().parents[2]
SCANS, OUT, TEX = ROOT / 'Supply/scans', ROOT / 'Saved/World/scan', ROOT / 'Saved/World/tex'
SMALL = 512

# piece: scan, words that a part's name must start with (empty: all), words that rule a part out, how to set the origin
F, H, K = 'floor', 'hang', 'keep'
PIECES = {
    'bed': ('old_bed_frame', '', '', F), 'daybed': ('vintage_day_bed', '', '', F), 'wheelchair': ('wheelchair_01', '', '', F), 'crutch': ('vintage_crutches_01', 'vintage_crutches_01_crutch01', '', F),
    'barber': ('BarberShopChair_01', '', '', F), 'schoolchair': ('SchoolChair_01', '', '', F), 'plasticchair': ('plastic_monobloc_chair_01', '', '', F), 'stool_a': ('metal_stool_01', '', '', F), 'stool_b': ('metal_stool_02', '', '', F),
    'bench': ('painted_wooden_bench', '', '', F), 'desk': ('metal_office_desk', '', '', F), 'cabinet_glass': ('vintage_cabinet_01', '', '', F), 'cabinet_file': ('drawer_cabinet', '', '', F), 'cabinet_wood': ('painted_wooden_cabinet', '', '', F),
    'drawers': ('vintage_wooden_drawer_01', '', '', F), 'chalkboard': ('standing_chalkboard_01', '', '', F), 'tv_a': ('Television_01', '', '', F), 'tv_b': ('television_02', '', '', F), 'screen': ('projector_screen', '', '', F),
    'projector': ('filmstrip_projector_8mm', '', '', F), 'microscope': ('vintage_microscope', '', '', F), 'radio': ('vintage_radio_transceiver', '', '', F), 'desklamp': ('desk_lamp_arm_01', '', '', F), 'clipboard': ('clipboard', '', '', F),
    'binder': ('binder_notebook', 'binder_notebook_closed', '', F), 'binder_open': ('binder_notebook', 'binder_notebook', 'closed', F), 'books': ('book_encyclopedia_set_01', '', '', F), 'medbox': ('medical_box', '', '', F), 'tape': ('medical_tape', '', '', F),
    'bleach': ('bleach_bottle', '', '', F), 'gasmask': ('old_gas_mask', '', '', H), 'megaphone': ('Megaphone_01', '', '', F), 'boots': ('rubber_boots', 'rubber_boots_dirt', '', F), 'wetsign': ('WetFloorSign_01', '', '', F),
    'bin': ('metal_trash_can', 'metal_trash_can_rust', '', F), 'extinguisher': ('korean_fire_extinguisher_01', '', '', F), 'alarm': ('fire_alarm', '', '', K), 'clock_a': ('wall_clock', '', '', K), 'clock_b': ('vintage_telephone_wall_clock', '', '', K),
    'camera': ('security_camera_01', '', '', K), 'fan': ('ceiling_fan', '', '', H), 'tube_a': ('mounted_fluorescent_lights', 'mounted_fluorescent_lights_b', '', H), 'tube_b': ('mounted_fluorescent_lights', 'mounted_fluorescent_lights_e', '', H),
    'tube_c': ('mounted_fluorescent_lights', 'mounted_fluorescent_lights_g', '', H), 'lamp_cage': ('caged_hanging_light', '', '', H), 'lamp_pendant': ('hanging_industrial_lamp', '', '', H), 'lamp_sconce': ('industrial_caged_sconce', 'industrial_caged_sconce_a', '', K),
    'lamp_wall': ('security_light', '', '', K), 'searchlight': ('portable_searchlight', '', '', F), 'duct_round': ('modular_airduct_circular_01', 'modular_airduct_circular_single', '', H), 'duct_fan': ('modular_airduct_circular_01', 'modular_airduct_circular_fan', '', H),
    'duct_3': ('modular_airduct_rectangular_01', 'modular_airduct_rectangular_01_tri', '', H), 'duct_2': ('modular_airduct_rectangular_01', 'modular_airduct_rectangular_01_dou', '', H), 'duct_1': ('modular_airduct_rectangular_01', 'modular_airduct_rectangular_01_sin', '', H),
    'shelf_a': ('steel_frame_shelves_01', '', '', F), 'shelf_b': ('steel_frame_shelves_02', '', '', F), 'shelf_c': ('steel_frame_shelves_03', '', '', F), 'crate_a': ('wooden_crate_01', '', '', F), 'crate_b': ('wooden_crate_02', '', '', F), 'crate_mil': ('wooden_military_crate', '', '', F),
    'crate_c': ('plastic_crate_01', '', '', F), 'crate_d': ('plastic_crate_02', '', '', F), 'tote': ('industrial_pastic_container', '', '', F), 'carton': ('cardboard_box_01', '', '', F), 'barrel_a': ('Barrel_01', '', '', F), 'barrel_b': ('Barrel_02', '', '', F), 'barrel_c': ('barrel_03', '', '', F),
    'car': ('covered_car', '', '', F), 'cement': ('cement_bag', '', '', F), 'trolley': ('hand_truck', '', '', F), 'cart': ('industrial_storage_cart', '', '', F), 'toolcart': ('tool_cart', '', '', F), 'drill': ('drill_press_01', '', '', F), 'generator': ('portable_generator', '', '', F),
    'compressor': ('old_military_compressor', '', '', F), 'propane': ('propane_tank', '', '', F), 'ladder': ('ladder_sectioned_01', 'ladder_section_01', '', F), 'stepladder': ('wooden_ladder', '', '', F), 'fusebox': ('power_box_01', '', '', K),
    'switchbox_a': ('utility_box_01', '', '', F), 'switchbox_b': ('utility_box_02', '', '', F), 'barrier': ('concrete_road_barrier', '', '', F), 'shutter_door': ('rollershutter_door', 'rollershutter_door', 'graffiti', F), 'hoist': ('overhead_crane', 'overhead_crane_winch', '', H),
    'beaker_a': ('chemistry_set', 'chemistry_set_beaker_large', '', F), 'beaker_b': ('chemistry_set', 'chemistry_set_beaker_med', '', F), 'chemistry': ('chemistry_set', '', '', F),
}


def node_matrix(n):
    if 'matrix' in n:
        m = n['matrix']
        return [m[0:4], m[4:8], m[8:12], m[12:16]]
    t, (x, y, z, w), s = n.get('translation', [0, 0, 0]), n.get('rotation', [0, 0, 0, 1]), n.get('scale', [1, 1, 1])
    r = [[1 - 2 * (y * y + z * z), 2 * (x * y + z * w), 2 * (x * z - y * w)], [2 * (x * y - z * w), 1 - 2 * (x * x + z * z), 2 * (y * z + x * w)], [2 * (x * z + y * w), 2 * (y * z - x * w), 1 - 2 * (x * x + y * y)]]
    return [[r[i][k] * s[i] for k in range(3)] + [0] for i in range(3)] + [list(t) + [1]]


def times(a, b):
    return [[sum(a[i][k] * b[k][j] for k in range(4)) for j in range(4)] for i in range(4)]


def accessor(j, blob, i):
    a = j['accessors'][i]
    v = j['bufferViews'][a['bufferView']]
    n = {'SCALAR': 1, 'VEC2': 2, 'VEC3': 3, 'VEC4': 4}[a['type']]
    code, size = {5121: ('B', 1), 5123: ('H', 2), 5125: ('I', 4), 5126: ('f', 4)}[a['componentType']]
    off, step = v.get('byteOffset', 0) + a.get('byteOffset', 0), v.get('byteStride') or n * size
    if step == n * size:
        out = array.array(code)
        out.frombytes(blob[off:off + a['count'] * step])
        return out, n
    out = array.array(code)
    for k in range(a['count']):
        out.frombytes(blob[off + k * step:off + k * step + n * size])
    return out, n


def convert(piece):
    scan, starts, without, mode = PIECES[piece]
    path = next((SCANS / scan).glob('*.gltf'))
    j = json.loads(path.read_text('utf-8'))
    blob = (path.parent / j['buffers'][0]['uri']).read_bytes()
    P, T, used, parts = [], [], {}, []

    def walk(i, m):
        n = j['nodes'][i]
        w = times(node_matrix(n), m)
        name = n.get('name', '')
        if 'mesh' in n and name.startswith(starts) and not (without and without in name):
            parts.append(name)
            det = sum(w[0][a] * (w[1][(a + 1) % 3] * w[2][(a + 2) % 3] - w[1][(a + 2) % 3] * w[2][(a + 1) % 3]) for a in range(3))
            for p in j['meshes'][n['mesh']]['primitives']:
                slot = used.setdefault(p.get('material', 0), len(used))
                pos, _ = accessor(j, blob, p['attributes']['POSITION'])
                nor, _ = accessor(j, blob, p['attributes']['NORMAL'])
                uv, _ = accessor(j, blob, p['attributes']['TEXCOORD_0'])
                idx, _ = accessor(j, blob, p['indices'])
                base = len(P)
                for k in range(len(pos) // 3):
                    a, b, c = pos[3 * k:3 * k + 3]
                    q = [a * w[0][r] + b * w[1][r] + c * w[2][r] + w[3][r] for r in range(3)]
                    a, b, c = nor[3 * k:3 * k + 3]
                    d = [a * w[0][r] + b * w[1][r] + c * w[2][r] for r in range(3)]
                    l = math.sqrt(sum(x * x for x in d)) or 1
                    P.append([q[2] * 100, -q[0] * 100, q[1] * 100, d[2] / l, -d[0] / l, d[1] / l, uv[2 * k], uv[2 * k + 1]])
                for k in range(0, len(idx), 3):
                    a, b, c = idx[k:k + 3]
                    T.append((base + a, base + (c if det < 0 else b), base + (b if det < 0 else c), slot))
        for c in n.get('children', []):
            walk(c, w)
    for r in j['scenes'][j.get('scene', 0)]['nodes']:
        walk(r, [[1, 0, 0, 0], [0, 1, 0, 0], [0, 0, 1, 0], [0, 0, 0, 1]])
    if not P:
        raise SystemExit(f'{piece}: no part of {scan} starts with "{starts}"')
    lo, hi = [min(p[k] for p in P) for k in range(3)], [max(p[k] for p in P) for k in range(3)]
    if scan == 'steel_frame_shelves_01':  # delivered ten times too large
        for p in P:
            p[0] *= .1; p[1] *= .1; p[2] *= .1
        lo, hi = [x * .1 for x in lo], [x * .1 for x in hi]
    o = [0, 0, 0] if mode == K else [(lo[0] + hi[0]) / 2, (lo[1] + hi[1]) / 2, lo[2] if mode == F else hi[2]]
    data = bytearray(struct.pack('<4i', 0x3154494B, len(P), len(T), (1 << len(used)) - 1))
    for p in P:
        data += struct.pack('<12f', p[0] - o[0], p[1] - o[1], p[2] - o[2], p[3], p[4], p[5], 1, 0, 0, 0, p[6], p[7])
    for t in T:
        data += struct.pack('<4i', *t)
    (OUT / f'{piece}.kit').write_bytes(data)
    mats = []
    for m in used:
        d = j['materials'][m]
        pbr = d.get('pbrMetallicRoughness', {})
        tex = lambda x: (f"{scan}/{j['images'][j['textures'][x['index']]['source']]['uri']}" if x else '')
        mats.append({'name': d.get('name', scan), 'color': tex(pbr.get('baseColorTexture')), 'normal': tex(d.get('normalTexture')), 'arm': tex(pbr.get('metallicRoughnessTexture')), 'glow': tex(d.get('emissiveTexture')),
                     'factor': pbr.get('baseColorFactor', [1, 1, 1, 1]), 'mode': d.get('alphaMode', 'OPAQUE'), 'double': d.get('doubleSided', False), 'see': d.get('extensions', {}).get('KHR_materials_transmission', {}).get('transmissionFactor', 0)})
    return {'scan': scan, 'low': [round(a - b, 1) for a, b in zip(lo, o)], 'high': [round(a - b, 1) for a, b in zip(hi, o)], 'triangles': len(T), 'parts': len(parts), 'materials': mats}


def small(src, name, size=SMALL):
    dst = TEX / f'{name}.rgb'
    if dst.exists() or not src.exists():
        return
    im = Image.open(src)
    im.draft('RGB', (size * 2, size * 2))
    im.convert('RGB').resize((size, size), Image.BOX).tobytes()
    dst.write_bytes(struct.pack('<2i', size, size) + im.convert('RGB').resize((size, size), Image.LANCZOS).tobytes())


def main():
    OUT.mkdir(parents=True, exist_ok=True)
    TEX.mkdir(parents=True, exist_ok=True)
    book = OUT / 'pieces.json'
    known = json.loads(book.read_text('utf-8')) if book.exists() else {}
    words = sys.argv[1:]
    for p in PIECES:
        if words and not any(w in p for w in words) or not words and p in known and (OUT / f'{p}.kit').exists():
            continue
        known[p] = convert(p)
        s = known[p]
        print(f"{p:14} {s['triangles']:6} triangles  {s['high'][0] - s['low'][0]:.0f} x {s['high'][1] - s['low'][1]:.0f} x {s['high'][2] - s['low'][2]:.0f} cm  {s['parts']} parts  " + ' '.join(m['mode'][0] + ('*' if m['see'] else '') for m in s['materials']))
        for m in s['materials']:
            if m['color']:
                small(SCANS / m['color'], Path(m['color']).stem, 256)
    book.write_text(json.dumps(known, indent=1), 'utf-8')
    for d in SCANS.iterdir():
        small(d / 'C.jpg', d.name)
        small(d / 'H.jpg', d.name + '_H', 256)
    print('SCANS complete', len(known), 'pieces')


main()
