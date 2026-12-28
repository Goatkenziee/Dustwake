"""Writes CREDITS.txt, the file that ships with every build:  python3 Docs/credits.py [--check]
What must be said by licence is written by hand below. The long lists come out of the download ledgers, so nothing that is used can be forgotten.
The older file with every edit of every single recording lies in Docs/History/Credits_until_December_2026.txt."""
import json, pathlib, re, sys, textwrap
root = pathlib.Path(__file__).resolve().parents[1]
CC0 = 'https://creativecommons.org/publicdomain/zero/1.0/'
BY = 'https://creativecommons.org/licenses/by/4.0/'
AUTHORS = {
    'barrel_03': 'Serhii Khromov', 'cement_bag': 'PierreB3D', 'concrete_debris': 'Amal Kumar', 'concrete_road_barrier_02': 'Amal Kumar',
    'corrugated_iron_03': 'Charlotte Baglioni', 'covered_car': 'MP', 'cracked_concrete_wall': 'Dimitrios Savva, Rico Cilliers',
    'denim_fabric_04': 'colormass, Rico Cilliers', 'fire_hydrant': 'Gonçalo Felício', 'grass_medium_01': 'Rob Tuytel, Rico Cilliers',
    'hand_truck': 'Mutanzom3D', 'industrial_pastic_container': 'Galo Benivegna', 'industrial_storage_cart': 'Jule Bielitz',
    'industrial_wall_lamp': 'Kuutti Siitonen', 'kloofendal_28d_misty_puresky': 'Greg Zaal, Jenelle van Heerden', 'metal_jerrycan': 'Sean Buckley',
    'metal_plate_02': 'Rob Tuytel', 'metal_plate_04': 'Amal Kumar', 'metal_tool_chest': 'Yann Kervran, John Hutcheson', 'metal_toolbox': 'Mateusz Sadek',
    'modular_chainlink_fence': 'James Ray Cock, Amal Kumar', 'modular_electric_cables': 'Kuutti Siitonen', 'modular_electricity_poles': 'James Ray Cock',
    'modular_factory_facade': 'James Ray Cock', 'modular_industrial_pipes_01': 'Jorge Camacho', 'old_military_crate': 'Jack Mava', 'old_tyre': 'MP',
    'overhead_crane': 'Timothy3D', 'portable_generator': 'James Ray Cock', 'portable_welding_cart': 'Georgii Gorbunov',
    'power_box_01': 'Rico Cilliers, Yann Kervran', 'road_damaged_2': 'Dimitrios Savva', 'rock_07': 'Jenelle van Heerden',
    'rusty_painted_metal': 'Amal Kumar', 'shrub_01': 'Rico Cilliers', 'shrub_03': 'Rico Cilliers', 'street_lamp_02': 'Josh Dean',
    'trashbag': 'Benny Weimer', 'tree_small_02': 'Rico Cilliers', 'utility_box_01': 'James Ray Cock', 'weed_plant_02': 'Rob Tuytel, Rico Cilliers',
    'wooden_crate_01': 'James Ray Cock', 'worn_metal_rack': 'Luca B'}
FREESOUND = """
Hydraulic Truck Brakes | Filmscore | people/Filmscore/sounds/823069
Parking lot metal elevator sounds | JoanCalsina | people/JoanCalsina/sounds/867596
Outdoor factory hum and birds | JW_Audio | people/JW_Audio/sounds/798045
Factory Ambience | JWS24 | people/JWS24/sounds/790753
Footsteps on Gravel | Colonnades | people/Colonnades/sounds/856190
Footsteps wearing walking shoes on gravel | felix.blume | people/felix.blume/sounds/779885
New Mexico village, metal roof | felix.blume | people/felix.blume/sounds/667755
Heavy gusts of wind | SamsterBirdies | people/SamsterBirdies/sounds/565140
Wind through trees | kyles | people/kyles/sounds/454358
Boot steps on concrete | fedsmoker | people/fedsmoker/sounds/208531
concrete_17c_boots_run | sturmankin | people/sturmankin/sounds/272301
Footsteps On Tile | IENBA | people/IENBA/sounds/834027
Walking up to Metal Stairs | bassimat | people/bassimat/sounds/838910
Firework Launch (1) | LukaCafuka | people/LukaCafuka/sounds/750684
July 4th 2024, raw recordings 10 | FOSSarts | people/FOSSarts/sounds/750690
Flame explosion | Thobias_Groove | people/Thobias_Groove/sounds/273718
Epic Metal Gate | qubodup | people/qubodup/sounds/184935
Factory Warning Buzzer | qubodup | people/qubodup/sounds/832414
Fire Hall Siren | greysound | people/greysound/sounds/769552
Metal gate opening and closing | ThabzMalik | people/ThabzMalik/sounds/767058
Handling recordings | serøutōnin--deprivəd | people/ser%C3%B8ut%C5%8Dnin--depriv%C9%99d/sounds/725403
Handling recordings | serøutōnin--deprivəd | people/ser%C3%B8ut%C5%8Dnin--depriv%C9%99d/sounds/674748
""".strip().splitlines()
MIT = """Permission is hereby granted, free of charge, to any person obtaining a copy of this software and associated documentation files (the "Software"), to deal in the Software without restriction, including without limitation the rights to use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies of the Software, and to permit persons to whom the Software is furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE."""


def book():
    packs = json.loads((root / 'Art/Milestone1/Sound/takes.json').read_text())['packs']
    code = (root / 'Art/Milestone1/Sound/shelf.py').read_text()
    pages = sorted({v['page'] for k, v in packs.items() if re.search("'" + re.escape(k) + "'", code)} - {'https://opengameart.org/content/the-free-firearm-sound-library'})
    haven, cg = set(AUTHORS), set()
    for f in ('supply.json', 'supply_extra.json'):
        s = json.loads((root / 'Art/World' / f).read_text())
        for k in ('tex', 'mod', 'sky'):
            haven |= set(s.get(k, {}))
        cg |= set(s.get('amb', {}))
    return pages, sorted(haven), sorted(cg)


def wrap(s, first='', rest=None):
    return textwrap.fill(' '.join(s.split()), 78, initial_indent=first, subsequent_indent=first if rest is None else rest, break_long_words=False, break_on_hyphens=False)


def names(list_, sep=', '):
    return wrap(sep.join(list_), '  ')


def write():
    pages, haven, cg = book()
    o = []
    head = lambda s: o.extend(['', s.upper(), '-' * len(s), ''])
    say = lambda *s: o.extend(wrap(x) for x in s)
    item = lambda name, *lines: o.extend([name] + ['  ' + l if l.startswith('http') else wrap(l, '  ') for l in lines] + [''])
    o += ['DUSTWAKE', 'Credits. This file ships with every build and may not be left out.', '']
    say('No models, recordings, names or code of any other game are in here. The people named below do not endorse this game.')
    head('Has to be named: Creative Commons Attribution 4.0')
    o += ['Licence: ' + BY, 'Whoever shows the game in a video names the music, too.', '']
    item('"Decoherence" and "Resonance"', 'Scott Buckley, www.scottbuckley.com.au. Music. Changed: cut, faded, looped, levels.', 'https://www.scottbuckley.com.au/library/decoherence/', 'https://www.scottbuckley.com.au/library/resonance/')
    item('Impulse responses of the Hoffmann Lime Kiln, Langcliffe, 2017', 'Jack Smith, Juan García, Hashim Riaz, Pau Rosell. www.openairlib.net, Audiolab, University of York. The echo inside older sounds. Changed: decoded, filtered, stretched, folded with our recordings.', 'https://www.openair.hosted.york.ac.uk/?page_id=518')
    item('The Free Firearm Sound Library', 'Ben Jaszczak, Brian Nelson, Kevin Heras, Matthew Nanney. Every gun in the game. Released as CC0; one mirror names CC BY 4.0, so they stand here. Changed: cut, retimed, filtered, layered.', 'https://opengameart.org/content/the-free-firearm-sound-library')
    item('Survival Guitar Backpack', 'Berk Gedik. The older backpack. Changed: materials, scale, fewer triangles, fitted to the courier.', 'https://sketchfab.com/3d-models/survival-guitar-backpack-799f8c4511f84fab8c3f12887f7e6b36')
    item('EMT uniform jacket and trousers (men)', 'elvaerwyn and punkduck, MakeHuman community. The older clothes. Changed: fit, triangles, seams, new cloth, bones.', 'https://static.makehumancommunity.org/assets/assetpacks/suits03.html')
    item('Shoes Biker Boots Male', 'Mindfront, MakeHuman community. The older boots. Changed: fit, triangles, bones.', 'https://static.makehumancommunity.org/assets/assetpacks/shoes03.html')
    item('fps animated smg', 'DJMaesen. The older motion of the hands. Changed: cropped, retimed, fitted to our sleeves. Taken over from "Operation Steel Tide" by Kwuang Tang, see "Notices of code".', 'https://sketchfab.com/3d-models/fps-animated-smg-ea3dad7478624495a5a46f40127b0579')
    head('Given away freely: CC0 1.0 and public domain')
    o += ['Licence: ' + CC0, 'Nobody asks for these lines. Thank you all the same.', '']
    o += ['RECORDINGS FROM OPENGAMEART.ORG, authors on each page', ''] + pages + ['']
    o += ['RECORDINGS FROM FREESOUND.ORG, in the older sound set', '']
    for l in FREESOUND:
        a, b, c = (x.strip() for x in l.split('|'))
        o.append(f'{a}, {b}')
        o.append('  https://freesound.org/' + c + '/')
    o += ['', 'Breathing Tired, mikeask', '  https://opengameart.org/content/breathing-tired', 'Impact Sounds 1.0 and Particle Pack 1.1, Kenney', '  https://kenney.nl/assets/impact-sounds', '  https://kenney.nl/assets/particle-pack', '']
    o += ['SCANS, MODELS AND SKIES FROM POLYHAVEN.COM', '']
    say('Each has its page at polyhaven.com/a/NAME, and its authors there.')
    o += ['', names([h for h in haven if h not in AUTHORS]), '']
    o += [f'{a}  |  https://polyhaven.com/a/{n}' for n, a in sorted(AUTHORS.items())] + ['']
    o += ['SURFACES FROM AMBIENTCG.COM, Lennart Demes', '', names(cg), '']
    item('The human body under the couriers and guards', 'The MakeHuman team. Data files only; none of the program\'s code.', 'https://static.makehumancommunity.org')
    item('Universal Animation Library', 'Quaternius. Rolling and crouching.', 'https://quaternius.com/packs/universalanimationlibrary.html')
    item('Flight Helmet', 'Khronos glTF sample assets. The older helmet.', 'https://github.com/KhronosGroup/glTF-Sample-Assets/tree/main/Models/FlightHelmet')
    item('Running, subject 09, trials 08 and 09', 'Carnegie Mellon University Graphics Lab Motion Capture Database, created with funding from NSF EIA-0196217. Free for all uses.', 'https://mocap.cs.cmu.edu/')
    head('Type: SIL Open Font License 1.1')
    item('Barlow Condensed', 'Copyright 2017 The Barlow Project Authors', 'https://github.com/jpt/barlow')
    item('Courier Prime', 'Copyright 2015 The Courier Prime Project Authors', 'https://github.com/quoteunquoteapps/CourierPrime')
    say('The full licence lies beside the files in Content/Type and at https://openfontlicense.org')
    head('Notices of code')
    item('AMD FidelityFX Super Resolution 1.0 (EASU and RCAS)', 'Copyright (c) 2021 Advanced Micro Devices, Inc. All rights reserved. Used in the browser preview only, carried over to GLSL.', 'https://github.com/GPUOpen-Effects/FidelityFX-FSR')
    item('Operation Steel Tide, reload motion', 'Copyright (c) 2026 Kwuang Tang', 'https://github.com/cktang88/3d-fps')
    o += ['Both under the MIT licence:', '']
    for p in MIT.split('\n\n'):
        o += [wrap(p, '  '), '']
    head('Engine')
    say('Dustwake uses Unreal Engine. Unreal is a trademark or registered trademark of Epic Games, Inc. in the United States of America and elsewhere. Unreal Engine, Copyright 1998 - 2026, Epic Games, Inc. All rights reserved.')
    o.append('')
    say('The skeleton and some animations come from the mannequin of the Unreal Engine templates, and the burst NS_Damage from the template Variant_Combat. They belong to Epic and are not part of our public repository.')
    o += ['  https://www.unrealengine.com/eula/unreal']
    head('Made for Dustwake')
    say('Everything not named above: the guns, people and machines, the hospital and its light, the mixes and the synthetic parts of the sounds, the letters, the code.')
    text = '\n'.join(x.rstrip() for x in o)
    return re.sub(r'\n{3,}', '\n\n', text).strip() + '\n'


if __name__ == '__main__':
    t = write()
    f = root / 'CREDITS.txt'
    if '--check' in sys.argv:
        same = f.read_text() == t
        print('CREDITS.txt is up to date' if same else 'CREDITS.txt is old: run python3 Docs/credits.py')
        sys.exit(0 if same else 1)
    f.write_text(t)
    print(len(t.splitlines()), 'lines, longest', max(len(l) for l in t.splitlines()))
