"""Writes Art/World/HOSPITAL_PIECES.md from the pieces in Saved/Kit, so the table always matches what is built.   python h_table.py"""
import json, struct
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
KIT = ROOT / 'Saved/Kit'
GROUPS = [
    ('Doors', 'leaf_a leaf_b frame_double ward_leaf ward_frame cell_leaf cell_frame'),
    ('Windows', 'window_ward window_ward_b window_court window_150_420 window_170_440 window_190_420 window_200_360 window_200_440 window_240_420 sill sill_court'),
    ('Radiators', 'radiator_8 radiator_14'),
    ('Theatre', 'oplamp optable tray gas'),
    ('Ward', 'gurney gurney_b drip screen curtain_rail curtain_a curtain_b curtain_c'),
    ('Pneumatic post', 'tube_run tube_bend tube_twin tube_glass carrier station'),
    ('Washing', 'sink basin bath toilet'),
    ('Mortuary', 'drawers drawer_open slab'),
    ('Reception and corridor', 'reception nurses handrail skirting capping cornice rib'),
    ('X-ray, children, music', 'xray lightbox bed_child mobile piano organ'),
    ('Lift', 'lift_gate lift_gate_b lift_car'),
    ('Signs', 'sign_ward_1 sign_ward_2 sign_ward_3 sign_theatre sign_xray sign_records sign_dispensary sign_mortuary sign_laundry sign_silence sign_way plate'),
    ('Admissions', 'saint'),
]
HEAD = """# Hospital pieces

Every piece is `Saved/Kit/h_<name>_<level>.kit` with its `.json`. Format, slots and palette are in `KIT.md`. This table is written by `Kit/h_table.py` from the built pieces.

- Centimetres, left-handed like the engine: x along the piece or out of the wall, y to the right of x, z up. A positive turn about z takes +x towards +y.
- Size is x by y by z. Lowest corner says where the piece lies around its origin.
- Lettering is real, thin raised shapes in the Paint, Enamel or Brass slot. Nothing depends on a texture with words. Only the blank cards and labels use Paper.
- Leaves and gates are separate from their frames so that they can move. Everything else is one still piece.
- Pieces bring no lights unless the last column says so.
"""


def cell(value):
    return ' x '.join(f'{v:.0f}' for v in value)


def triangles(name):
    out = []
    for level in range(3):
        with open(KIT / f'{name}_{level}.kit', 'rb') as f:
            out.append(struct.unpack('<4i', f.read(16))[2])
    return ' / '.join(map(str, out))


def lights(item):
    return '; '.join(f"{l['kind']} at ({', '.join(f'{v:.0f}' for v in l['at'])})" for l in item.get('lights', [])) or 'none'


text, count = [HEAD], 0
for title, names in GROUPS:
    rows = []
    for name in names.split():
        path = KIT / f'h_{name}.json'
        if not path.exists():
            continue
        item = json.loads(path.read_text(encoding='utf-8'))
        place = item['note'] + ('. Moves: ' + item['joint'] if item.get('joint') else '')
        rows.append(f"| `h_{name}` | {cell(item['size'])} | {', '.join(f'{round(v)}' for v in item['low'])} | {place} | {triangles('h_' + name)} | {lights(item)} |")
    if rows:
        text.append(f'## {title}\n\n| Piece | Size | Lowest corner | Origin and how to place it | Triangles | Lights |\n|---|---|---|---|---|---|\n' + '\n'.join(rows) + '\n')
        count += len(rows)
listed = {f'h_{n}' for _, names in GROUPS for n in names.split()}
for path in sorted(KIT.glob('h_*.json')):
    if path.stem not in listed:
        print('not in the table:', path.stem)
(ROOT / 'Art/World/HOSPITAL_PIECES.md').write_text('\n'.join(text), encoding='utf-8', newline='\n')
print(count, 'pieces')
