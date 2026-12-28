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

## People, cloth and soft parts
A set may hold parts with bones (`.fms`: like `.fmd`, plus bone names and four weights a corner). Used by `crew_arms.cpp` (first-person arms), `crew_courier.cpp`, `crew_plates.cpp`, `crew_host.cpp`. `tailor.py` cuts the finished courier into ten parts; `crew_plates.cpp` builds on that courier (four chest plates, and the mattress and the stretcher of the big packs; `show=heavy+mattress+stretcher` puts several on for a picture), so make it again after the courier changed.
- **Cloth under a part that can be taken off is not there.** The workshop leaves out what no ray can reach, and it sees all parts at once. That is why pouches and wireless are on every pack: without them one looked through holes in the sack. The straps over the shoulders belong to `harness`, because the hood hides their middle.
- `seats.py` looks for the four places of a badge (hood, shoulder, pack, the pipe of a guard) on the finished meshes and writes `Source/Dustwake/BadgeSeats.inl`. `forged.py` calls it.
- `crew.inl` loads the CC0 body (`Art/Milestone1/person.py`) and takes a pose: `stand`, `aimed`, `run`, `rest`, or `hold_<gun>` written by `Bench/tests/pose.cpp`.
- `crew_cloth.inl` sews: a `Pattern` says which layer lies under the cloth, where it is cut, where it is pinned and how much air it has; `Robe::sew` hangs it with a cloth simulation and keeps the result in `Saved/Crew`. Delete that file when the body or the pattern changes.
- `Piece::sewn` takes a finished mesh instead of a field, `Piece::apart(group)` a piece in a place of its own.
- `E.png` on people: R the colour of the crew, G glow, B dye.
- `grasp.cpp` closes hands round guns and medicine by looking for contact, and writes `Source/Dustwake/Grasp.inl`.

## Real materials
`photos.py` prepares 30 scanned surfaces (`Saved/Forge/photo`). `real(Photo, spot, cm, along, seed)` lays one over a piece from three sides. Colour, roughness and height come from the scan, wear and dirt from the piece itself.

## A new gun, from file to game
1. `arms_NAME.cpp` with `arms.inl` (sights, grips, magazines, screws, gauge glass). Keep the joints listed in `Arsenal.h`.
2. `forge.sh arms_NAME size=1024 mesh bake paint look`, look at it, repeat. Then once with `size=4096`.
3. `forge.sh grasp only=NAME` and `only=NAME_mag` for the hands.
4. `python3 Art/Milestone1/forged.py` writes the joints and names into the game.
5. A row in `Arsenal.h`, `Weight.cpp`, `Smith.cpp`, a recipe in `Sound/guns.cpp`.
6. `python3 Bench/web/pack.py forge` for the preview, `make.sh script forge` with `SETS=NAME` for Unreal.
