# Building pieces for Saint Cecilia

How separate pieces are made so that they fit together, take the same materials and can be lit by the bake.

## File

`Saved/Kit/<name>_<level>.kit`, levels 0, 1 and 2, little endian:

```
int magic 0x3154494B, int vertices, int triangles, int slots_used
per vertex    float p[3], n[3], colour[4], uv[2]      48 bytes
per triangle  int a, b, c, slot                       16 bytes
```

- Centimetres. x along the piece's length (or towards the viewer for things on a wall), y to the right, z up. Winding: outward normal = (C-A) x (B-A), the same as `.mdl`.
- Origin where a level designer wants to grab it: on the floor in the middle for furniture, at the hinge for door leaves, on the wall plane for wall fittings, at the start of the run for things that repeat, at the ceiling for hanging lamps.
- uv in metres, real size, u along the grain, the bar or the long side. No stretching. Seams where a real joiner would have one.
- colour: R openness 0..1 (dark in corners), G edge wear 0..1 (1 on exposed corners and handles, 0 on flats; on snow its depth, so that the rim frays), B grime 0..1, A palette number / 15 for Paint and Enamel.
- One `Saved/Kit/<name>.json` beside it: `{"size":[x,y,z],"note":"...","joint":"what it turns or slides on, if it moves","lights":[{"at":[x,y,z],"kind":"tube|bulb|spot","aim":[x,y,z],"length":120}]}`.

## Slots

| Number | Name | Meaning |
|---|---|---|
| 0 | Paint | coated steel, colour from the palette |
| 1 | Steel | bare, worn |
| 2 | Chrome | old plating, pitted |
| 3 | Iron | cast, rough |
| 4 | Brass | |
| 5 | Copper | |
| 6 | Enamel | glazed ceramic and vitreous enamel, colour from the palette |
| 7 | Rubber | also bakelite |
| 8 | Linen | sheets, curtains, padding |
| 9 | Leather | cracked upholstery |
| 10 | Oak | varnished |
| 11 | Pine | raw crate wood |
| 12 | Glass | clear, dirty |
| 13 | Jar | thick glass with a voice in it, glows amber |
| 14 | Bulb | the part of a lamp that shines |
| 15 | Stone | marble, plaster, concrete |
| 16 | Paper | labels, files, posters |
| 17 | Mesh | steel grating and wire, cut out by its texture. Model the frame, use one flat face for the infill |

Palette: 0 hospital cream, 1 institution green, 2 machine grey, 3 black, 4 signal red, 5 ochre yellow, 6 navy, 7 white, 8 red-brown primer, 9 pale blue, 10 olive, 11 dark green, 12 orange, 13 bone, 14 dark grey, 15 teal.

## Programs

| Name begins with | What it makes |
|---|---|
| `c_` | things of Saint Cecilia that exist once: saint, stairs, glass roof, theatre benches |
| `d_` | decay: snow, rubble, plaster, cables |
| `h_` | the hospital: beds, trolleys, sinks, doors, windows, lamps, organ, piano |
| `s_` | the Stacks: racks, jars, belts, crane, tubes, lift |
| `o_` | outside: fence, piers, gate |

`bash Art/World/Kit/kit.sh NAME [look VIEW] [tell]` builds one program and draws it. Programs share `mason.inl` (bars, sheets, lathes, sweeps, screws, letters) and one of `h_common.inl` or `s_common.inl`, never both. Table of materials for Unreal and the preview: `STUFF` in `world.py`, `KIT` in `Bench/web/page/render.js`. Change both together.

Scanned furniture (Poly Haven and others, CC0) comes from `Art/World/scans.py` and stands beside the own pieces under its plain name (`barrel_a`, `wheelchair`).

## Quality

- Real sizes, taken from the real thing. Sheet metal is 1 to 2 mm, tube 25 to 32 mm, castings are thick and rounded.
- Every hard edge has a real chamfer whose normals flow from one flat face to the next. Flats stay perfectly flat.
- What holds it together is visible: hinges with pins, bolts with washers, weld beads, split pins, castor forks.
- Nothing is new, nothing is exactly straight: a bent leg, a sagging spring, a missing screw. Not the same damage twice, so give frequent pieces two or three versions.
- Triangles at level 0: small fittings 1 to 3 thousand, furniture 4 to 10 thousand, showpieces up to 25 thousand. Level 1 about 35 percent, level 2 about 8 percent and still the right outline. Level 2 is also what players collide with.
- Curves need enough sides to look round at arm's length: a 30 mm tube 10, a lamp dish 48.

## Openings

| | Width | Height | Sill |
|---|---|---|---|
| Double door | 2.0 | 2.5, glass above to 3.1 | |
| Ward door | 1.1 | 2.3 | |
| Cell door | 0.95 | 2.1 | |
| Wide arch | 3.0 | 3.2 | |
| Ward window | 1.5 | 2.6 | 0.95 |
| Court window | 1.7 | 2.7, round top with 0.35 rise | 0.6 |
| Goods door | 4.5 | 5.0 | |
