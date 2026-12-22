# Forge

Turns sculpted distance fields into a finished game asset: clean meshes at three levels, one unwrap, one 4K texture set and pictures of the result. Everything runs on the processor, at low priority, with three threads.

```
./forge.sh forge_demo                       build, cut, bake, paint and photograph at 1024 (seconds)
./forge.sh forge_demo paint look            only repaint and look again (after changing colours)
./forge.sh forge_demo size=4096             the final set
./forge.sh forge_demo look shot=metals      one picture
```
Words: `mesh` `bake` `paint` `look` pick steps (none = all), `size=` is the map size, `shot=a,b` picks pictures, `fresh` forgets remembered shapes. Pieces are remembered on disk and only cut again when their field changes. Long jobs stop after 50 seconds and carry on in a new process by themselves.

## A small asset
```cpp
#include "forge.inl"                 // brings atelier.h with it
using namespace forge;
int main(int argc, char** argv) {
    Forge f("lamp", argc, argv);                                   // writes to Saved/Forge/lamp
    f.budget[0] = 20000; f.budget[1] = 6000; f.budget[2] = 1500;   // triangles of the whole asset at each level
    f.eyes = {V(-60, 0, 30)};                                      // where it is seen from: near faces that look there get more texels
    int body = f.part("body"), lid = f.part("lid", turn(V(0, 0, 6), 0), V(0, 1, 0), 0, 70);   // joint, axis in joint space, travel cm, angle degrees

    auto name = std::make_shared<Mark>(V(0, -3, 2), V(-1, 0, 0), V(0, 0, 1), .05f);           // place, reading direction, up, line width
    name->text("P-0417", 0, 0, .4f, 1).press();                                             // text, x, y, height, 0 left 1 middle 2 right

    Fn block = [](V p) { return max(Box(p - V(0, 0, 3), V(4, 3, 3), 0), (std::fabs(p.x) + std::fabs(p.y) - 6.96f) * .7071f); };
    f.add(body, "block", V(-4.3f, -3.3f, -.3f), V(4.3f, 3.3f, 6.3f), .03f, block)            // bounds with a little air, smallest cell
        .detail([=](V p) { return cut_in(block(p), (*name)(p), .03f); })                   // only the bake sees this
        .paint([=](const Spot& s, Matter& m) { m = enamel(s, V(.09f, .09f, .05f)); ink(m, s, (*name)(s.p), V(.5f, .45f, .35f)); grime(m, s, .5f); });
    f.shots = {{"front", V(0, -40, 15), V(0, 0, 3), 24}};                                   // name, eye, target, width in degrees
    return f.run();
}
```
`forge_demo.cpp` is a longer one: every material on the same tile.

## Shapes
- All fields are written in the asset's own space with every part at rest. A part is moved into its joint's space on export; `seats` lists the poses when the game shows it more than once.
- Build a machine from many pieces, not one big field: each piece is faster, has one material, and gets its own dirt line where it meets the next. Pieces may overlap: what lies deeper than 1.1 mm inside a neighbour is removed, and so is whatever no ray can reach from outside.
- `cell` .03 holds 0.4 mm chamfers. Flat ground costs nothing. Give edges a real chamfer: normals are weighted so that flat faces stay flat and the chamfer carries the light. Edges over 54 degrees stay hard.
- A fillet comes from `Us`/`Is`; a chamfer from `max(d, (a + b - c) * .7071f)`.
- `.tube({points}, hidden)` unrolls a piece around a line (barrels, wires, rods) with the seam toward `hidden`. `.dense(1.5f)` gives more texels, `.loose(.01f)` fewer triangles, `.glass()` puts it in the glass slot.
- Fields must be honest distances near the surface, or at least never too large. Bounds need air: the log says TOUCHES ITS BOX when they cut the shape.

## Paint
A coat gets a `Spot` (place `p`, direction `n`, `edge` and `bend` = curvature at 0.4 and 1.9 mm, `pit`, `sky`, `gap` to the next piece, `thick`) and fills a `Matter` (`col` linear, `rough`, `metal`, `high` in cm, `heat`, `glow`, `mask`). `high` becomes part of the normal map.
Materials: `raw_steel phosphate blued hot_steel bronze copper enamel walnut bakelite rubber leather tape ceramic glass paint_coat`.
On top: `grime dusting rain polish soot smear ink`, or your own with `lay(m, matter(colour, rough, metal), amount)`. Helpers: `rubbed(s, much)`, `hollow(s)`, `scratch`, `specks`, `pebbles`, `grit`, `cloud`, `ramp`.
Lettering: `Mark` holds text, lines, rings and frames; use it as `cut_in(field, mark(p), depth)` in the detail and `ink(m, s, mark(s.p), colour)` in the coat. Text reads along the second argument; on a left side (facing -y) that is `V(-1,0,0)`.

## What comes out
`Saved/Forge/<asset>/<part>_<level>.fmd` (positions in joint space, normals, MikkTSpace tangents, UVs; slot 0 = the set, 1 = glass), `BC.png` (sRGB), `N.png` (green down), `ORM.png` (occlusion, roughness, metal), `E.png` (R heats up, G glows, B dirt on glass or your own mask), `info.json` (joints, axes, seats and everything given to `f.note(...)`), `look/*.png`.
`Art/Milestone1/forge.py` brings it into Unreal.

The three-level meshes share the texture layout. Level 1 and 2 drop whole small pieces when that is the cheapest way down. The log's `folded`, `dead` numbers must be 0.
