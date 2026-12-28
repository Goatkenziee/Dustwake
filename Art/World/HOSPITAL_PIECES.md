# Hospital pieces

Every piece is `Saved/Kit/h_<name>_<level>.kit` with its `.json`. Format, slots and palette are in `KIT.md`. This table is written by `Kit/h_table.py` from the built pieces.

- Centimetres, left-handed like the engine: x along the piece or out of the wall, y to the right of x, z up. A positive turn about z takes +x towards +y.
- Size is x by y by z. Lowest corner says where the piece lies around its origin.
- Lettering is real, thin raised shapes in the Paint, Enamel or Brass slot. Nothing depends on a texture with words. Only the blank cards and labels use Paper.
- Leaves and gates are separate from their frames so that they can move. Everything else is one still piece.
- Pieces bring no lights unless the last column says so.

## Doors

| Piece | Size | Lowest corner | Origin and how to place it | Triangles | Lights |
|---|---|---|---|---|---|
| `h_leaf_a` | 100 x 7 x 250 | -3, -3, 0 | steel-faced swing leaf, good. Pair: left at x -97.15 turned 0, right at x 97.15 turned 180, both in h_frame_double. Moves: turns on z at the origin, both ways, 0 to 100 degrees | 9250 / 2895 / 818 | none |
| `h_leaf_b` | 102 x 11 x 250 | -3, -4, 0 | the same leaf after a crowbar and fifteen years. Moves: turns on z at the origin, both ways, 0 to 100 degrees | 12560 / 4434 / 926 | none |
| `h_frame_double` | 212 x 43 x 316 | -106, -22, 0 | steel frame for a hole 200 x 310 in a wall 40 thick. x along the wall, y through it, origin on the floor in the middle | 8016 / 1664 / 632 | none |
| `h_ward_leaf` | 106 x 17 x 226 | -1, -11, 1 | oak ward door. Stands at x -52.4, y 20.5 in h_ward_frame. Moves: turns on z at the origin (the hinge pin), 0 to 110 degrees, towards +y | 7380 / 2312 / 292 | none |
| `h_ward_frame` | 126 x 46 x 237 | -63, -23, 0 | oak lining and architraves for a hole 110 x 230 in a wall 40 thick. x along the wall, the door on the +y side | 4530 / 1066 / 262 | none |
| `h_cell_leaf` | 94 x 17 x 205 | -1, -12, 1 | riveted cell door, canvas inside. Stands at x -46.9, y 21 in h_cell_frame. Moves: turns on z at the origin (the hinge pin), 0 to 110 degrees, towards +y | 20472 / 7441 / 1295 | none |
| `h_cell_frame` | 112 x 46 x 216 | -56, -21, 0 | steel lining for a hole 95 x 210 in a wall 40 thick. x along the wall, corridor on the +y side | 8480 / 2194 / 150 | none |

## Windows

| Piece | Size | Lowest corner | Origin and how to place it | Triangles | Lights |
|---|---|---|---|---|---|
| `h_window_ward` | 22 x 150 x 260 | -32, -75, 0 | steel window 150 x 260, hopper hanging open, two panes out; origin in the middle of the opening's bottom edge on the room's wall face, x into the room; glass 30 back | 4683 / 1154 / 192 | none |
| `h_window_ward_b` | 168 x 186 x 260 | -84, -92, 0 | the same boarded up from inside, planks 175 wide on the wall face; origin in the middle of the opening's bottom edge on the room's wall face, x into the room; glass 30 back | 10540 / 1678 / 264 | none |
| `h_window_court` | 12 x 170 x 270 | -32, -85, 0 | steel window 170 x 270 with a flat arch, springing at 235; origin in the middle of the opening's bottom edge on the room's wall face, x into the room; glass 30 back | 5936 / 2379 / 332 | none |
| `h_window_150_420` | 39 x 162 x 427 | -33, -81, -7 | steel window 150 by 420, the arch rises by 35; origin in the middle of the opening's bottom edge on the room's wall face, x into the room; glass 30 back | 1940 / 1004 / 368 | none |
| `h_window_170_440` | 39 x 182 x 447 | -33, -91, -7 | steel window 170 by 440, the arch rises by 35; origin in the middle of the opening's bottom edge on the room's wall face, x into the room; glass 30 back | 1990 / 1012 / 348 | none |
| `h_window_190_420` | 39 x 202 x 427 | -33, -101, -7 | steel window 190 by 420, the arch rises by 60; origin in the middle of the opening's bottom edge on the room's wall face, x into the room; glass 30 back | 1996 / 1056 / 416 | none |
| `h_window_200_360` | 39 x 212 x 367 | -33, -106, -7 | steel window 200 by 360, the arch rises by 35; origin in the middle of the opening's bottom edge on the room's wall face, x into the room; glass 30 back | 2176 / 1196 / 400 | none |
| `h_window_200_440` | 39 x 212 x 447 | -33, -106, -7 | steel window 200 by 440, the arch rises by 35; origin in the middle of the opening's bottom edge on the room's wall face, x into the room; glass 30 back | 2180 / 1186 / 460 | none |
| `h_window_240_420` | 39 x 252 x 427 | -33, -126, -7 | steel window 240 by 420, the arch rises by 60; origin in the middle of the opening's bottom edge on the room's wall face, x into the room; glass 30 back | 2244 / 1236 / 492 | none |
| `h_sill` | 34 x 150 x 5 | -30, -75, -3 | tiled sill for h_window_ward, same origin | 1540 / 1032 / 32 | none |
| `h_sill_court` | 34 x 170 x 5 | -30, -85, -3 | tiled sill for h_window_court, same origin | 1664 / 1140 / 32 | none |

## Radiators

| Piece | Size | Lowest corner | Origin and how to place it | Triangles | Lights |
|---|---|---|---|---|---|
| `h_radiator_8` | 68 x 29 x 71 | -34, -16, 0 | cast iron radiator, 8 sections. x along the wall, origin on the floor in the middle, the wall is at y -16, front towards +y. Pipe tails go into the floor | 10866 / 4999 / 128 | none |
| `h_radiator_14` | 105 x 29 x 71 | -52, -16, 0 | cast iron radiator, 14 sections, valve wheel gone. x along the wall, origin on the floor in the middle, the wall is at y -16, front towards +y. Pipe tails go into the floor | 14922 / 6364 / 200 | none |

## Theatre

| Piece | Size | Lowest corner | Origin and how to place it | Triangles | Lights |
|---|---|---|---|---|---|
| `h_oplamp` | 208 x 136 x 237 | -87, -68, -237 | theatre lamp for a ceiling at 420. Origin at the ceiling; the dish, 110 wide, hangs 62 towards +x, its rim about 200 to 215 above the floor. Five of seven bulbs alive. Moves: boom turns on z at the origin; the dish tips on y at (62, 0, -212) | 19853 / 10766 / 2397 | spot at (63, 0, -215) |
| `h_optable` | 198 x 120 x 149 | -104, -38, 0 | operating table, head towards +x, origin on the floor in the middle; pads at 83. Stand it with its middle under the lamp's dish | 15669 / 7238 / 2347 | none |
| `h_tray` | 61 x 47 x 107 | -28, -24, 0 | instrument stand, tray at 97, instruments on it; the open side of the foot towards +x | 9751 / 4836 / 614 | none |
| `h_gas` | 101 x 58 x 152 | -46, -24, 0 | anaesthetic machine, front towards +y, origin on the floor in the middle | 21020 / 10276 / 2344 | none |

## Ward

| Piece | Size | Lowest corner | Origin and how to place it | Triangles | Lights |
|---|---|---|---|---|---|
| `h_gurney` | 219 x 68 x 103 | -109, -34, 0 | hospital trolley, rails up, strapped; head towards +x, origin on the floor in the middle | 14278 / 5925 / 1573 | none |
| `h_gurney_b` | 219 x 122 x 103 | -109, -88, 0 | the same trolley, one rail down, a sheet dragged half off; for one lying on its side turn it 90 about x; head towards +x, origin on the floor in the middle | 18964 / 7192 / 1876 | none |
| `h_drip` | 51 x 50 x 197 | -25, -25, 0 | drip stand 197 high with its bottle, origin on the floor under the pole | 4776 / 2744 / 804 | none |
| `h_screen` | 151 x 93 x 169 | -80, -49, 0 | ward screen, three frames 60 wide and 168 high, folded; origin on the floor under the middle frame, which runs along x | 9798 / 4024 / 810 | none |
| `h_curtain_rail` | 203 x 10 x 202 | 0, -5, -2 | curtain rail, 200 long from the origin along +x, repeats every 200. Hang it 220 above the floor: the drop rod is 200 for a ceiling at 420 | 598 / 307 / 62 | none |
| `h_curtain_a` | 66 x 12 x 195 | -5, -6, -194 | cubicle curtain pushed open, 52 along the rail; origin on the rail's axis at its start, hangs to 190 below, comes with its rings. Fits h_curtain_rail | 10830 / 4366 / 672 | none |
| `h_curtain_b` | 144 x 12 x 195 | -4, -6, -194 | cubicle curtain half drawn, 142 along the rail; origin on the rail's axis at its start, hangs to 190 below, comes with its rings. Fits h_curtain_rail | 10432 / 4234 / 640 | none |
| `h_curtain_c` | 169 x 15 x 198 | -1, -6, -196 | cubicle curtain torn and half off its hooks, 175 along the rail; origin on the rail's axis at its start, hangs to 190 below, comes with its rings. Fits h_curtain_rail | 10430 / 4234 / 638 | none |

## Pneumatic post

| Piece | Size | Lowest corner | Origin and how to place it | Triangles | Lights |
|---|---|---|---|---|---|
| `h_tube_run` | 400 x 18 x 69 | 0, -9, -9 | pneumatic tube, 400 from the origin along +x, repeats every 400, flanges at 100 and 300, hangers at 130 and 330. Tube 11 outside, axis on the origin's height; hang it 60 under the ceiling | 7618 / 2640 / 708 | none |
| `h_tube_bend` | 66 x 69 x 17 | 0, -9, -9 | quarter bend, centre line radius 60: enters at the origin along +x, leaves at (60, 60, 0) along +y; turn it about x for a bend up or down | 2952 / 1092 / 368 | none |
| `h_tube_twin` | 400 x 45 x 70 | 0, -22, -10 | two tubes at y -8.3 and +8.3 on one trapeze, 400 from the origin along +x, repeats every 400. Tube 11 outside, axis on the origin's height; hang it 60 under the ceiling | 12627 / 3744 / 1456 | none |
| `h_tube_glass` | 120 x 17 x 17 | 0, -9, -9 | 120 of glass between brass rings, from the origin along +x; the bore is 10 wide and empty, a carrier fits through | 3744 / 1652 / 496 | none |
| `h_carrier` | 25 x 10 x 10 | -13, -5, -5 | post capsule, 25 long and 10 across the felt, along x, origin in its middle; fits h_tube_glass | 2436 / 1376 / 470 | none |
| `h_station` | 36 x 68 x 141 | 0, -34, 91 | wall station, x out of the wall, origin on the floor at the wall. Both tubes end at z 232, 14 off the wall: arrivals at y +15, sending at y -15 | 22364 / 7950 / 2328 | none |

## Washing

| Piece | Size | Lowest corner | Origin and how to place it | Triangles | Lights |
|---|---|---|---|---|---|
| `h_sink` | 61 x 190 x 133 | 0, -95, 0 | scrub sink for three, 190 long, rim at 88, elbow taps. x out of the wall, origin on the floor at the wall, in the middle | 14846 / 8212 / 1877 | none |
| `h_basin` | 42 x 53 x 49 | 0, -26, 47 | wash basin, 52 wide, rim at 83, one tap head gone. x out of the wall, origin on the floor at the wall, in the middle | 6564 / 3711 / 866 | none |
| `h_bath` | 209 x 83 x 94 | -111, -41, 0 | treatment bath with its canvas restraint sheet strapped on, hole for the head towards +x, mixing valve at -x; origin on the floor in the middle of the tub | 18574 / 8648 / 1443 | none |
| `h_toilet` | 66 x 55 x 216 | 0, -24, 0 | closet with cast cistern at 216 and a chain, seat askew. x out of the wall, origin on the floor at the wall, in the middle | 7691 / 3488 / 956 | none |

## Mortuary

| Piece | Size | Lowest corner | Origin and how to place it | Triangles | Lights |
|---|---|---|---|---|---|
| `h_drawers` | 253 x 226 x 230 | -222, -113, 0 | mortuary cabinet, nine doors, 224 wide, 230 high; x out of the front, front plane at x = 0, origin on the floor in the middle; the body reaches back to x -222 (sink it into a niche or let it stand free). Door 5 is missing: its opening is 62 x 56 with the bottom edge at z 81 | 24747 / 13034 / 2612 | none |
| `h_drawer_open` | 290 x 64 x 53 | -96, -30, -19 | tray run out 193 with a covered shape on it; origin in the middle of an opening's bottom edge on the front plane, x out: for the empty opening of h_drawers put it at (0, 0, 81) of the cabinet | 11276 / 4660 / 1014 | none |
| `h_slab` | 225 x 106 x 228 | -118, -66, 0 | ceramic table, 214 x 80, top at 88, head towards +x, waste and hose at -x, scale on a post behind it at y -53; origin on the floor in the middle | 21327 / 8176 / 2483 | none |

## Reception and corridor

| Piece | Size | Lowest corner | Origin and how to place it | Triangles | Lights |
|---|---|---|---|---|---|
| `h_reception` | 264 x 422 x 170 | -54, -211, 0 | half round reception desk, 200 out of its middle, counter at 106, open towards -x; origin on the floor at its centre | 6889 / 4516 / 1344 | none |
| `h_nurses` | 168 x 312 x 205 | -118, -156, 0 | night desk of a ward, 300 along y, back wall at x -118, counter towards +x; origin on the floor | 7022 / 5736 / 915 | none |

## X-ray, children, music

| Piece | Size | Lowest corner | Origin and how to place it | Triangles | Lights |
|---|---|---|---|---|---|
| `h_xray` | 141 x 220 x 239 | -86, -110, -3 | X-ray table 210 along y and its column at x -52; origin on the floor in the middle | 8364 / 3798 / 1074 | none |
| `h_lightbox` | 12 x 92 x 116 | 0, -46, -90 | viewing box for X-ray films, 92 by 52, x out of the wall, origin in its middle | 2576 / 1916 / 130 | none |
| `h_bed_child` | 142 x 72 x 113 | -72, -36, 0 | iron cot, 140 by 72, head towards -x, the side at -y let down; origin on the floor in the middle | 5540 / 2864 / 388 | none |
| `h_mobile` | 92 x 92 x 144 | -50, -50, -144 | tin beasts on strings, z = 0 is the ceiling, 142 down | 1116 / 1076 / 322 | none |
| `h_piano` | 64 x 162 x 135 | -33, -81, 0 | upright piano without its upper panel, 158 along y, back at x -33, keys towards +x; origin on the floor | 12720 / 3186 / 406 | none |
| `h_organ` | 194 x 428 x 622 | -78, -214, 0 | organ of the chapel, 428 along y, 150 deep, 622 high, keys towards +x; origin on the floor in the middle | 11940 / 5094 / 1816 | none |

## Lift

| Piece | Size | Lowest corner | Origin and how to place it | Triangles | Lights |
|---|---|---|---|---|---|
| `h_lift_gate` | 309 x 270 x 418 | -8, -134, 0 | gate of the passenger lift at x 0 and the cage behind it, 260 wide, 300 deep, 418 high; one enters along +x | 5925 / 4706 / 732 | none |
| `h_lift_car` | 196 x 206 x 476 | -98, -103, -14 | lift car 190 by 200, open towards -x, floor at z 0, ropes to 462; its middle at the origin | 5056 / 3544 / 790 | none |

## Admissions

| Piece | Size | Lowest corner | Origin and how to place it | Triangles | Lights |
|---|---|---|---|---|---|
| `h_saint` | 208 x 191 x 278 | -90, -106, -1 | the statue nobody unwrapped, plinth 118 square, 277 high, looks along +x, the sheet lies out to about 100; origin on the floor in the middle | 40323 / 15136 / 3171 | none |
