# Map bible: Saint Cecilia

*Who reads this: whoever works on the building, the entrances, the ways out, the light or the flow of a raid. The rules of the game are in `GAME_BIBLE.md`.*

A hospital for lost voices, and the warehouse where the voices were kept.

People who could not speak came to Saint Cecilia. The doctors learned to take a voice out, keep it in glass and put it back. Then they stopped putting them back. The jars went down the pneumatic tubes, through the Sorting Hall, into **the Stacks**: a warehouse the size of a cathedral, forty thousand shelves deep. When the staff left, the voices were still in there, and after some years they had taught themselves to sing. That was the first Choir.

Everything a player sees follows from that: brass tubes run along every ceiling and always lead towards the Stacks. Follow the tubes and you find the jars. Every machine that hunts you was once hospital equipment or a church instrument.

Benchmarks for quality, not to copy: the grimy, tiled, badly lit state hospital of 1970s crime films; the huge indoor halls of current extraction shooters.

## The five pictures this map must deliver

1. **The Throat.** Sixty metres of vaulted corridor. Green glazed tile to shoulder height, cream paint peeling above it, chequered floor, half of the tube lights dead, cold white light at the far end. Something is standing in it.
2. **Admissions.** Two storeys, a glass lantern in the roof with snow lying on it, a grand stair, and in the middle a statue nobody has unwrapped: Saint Cecilia under a dust sheet.
3. **The Theatre.** A steep round operating theatre in white tile, one huge lamp still burning over an empty table, rows of wooden benches above it in the dark.
4. **The Nave.** The central aisle of the Stacks: eighty metres long, seventeen high, racks on both sides glowing amber with jars like candles in a church, hard cold beams from the roof, and across the whole far wall an organ built out of the tube mains.
5. **The nursery.** Small beds, painted animals, one window. The tune starts here.

## Light

| Place | Light |
|---|---|
| Corridors and wards | Sick green-white tubes, one in three dead, some failing. Cold blue-white through tall windows |
| Admissions, courtyard | Snow light from above, no lamps |
| Theatre | One white pool, everything else falls into black |
| Morgue | Teal, wet, a single lamp left on |
| Laundry | Red and orange, steam |
| Boiler house | Black, with the light of one open fire door low on the floor, cold windows high up, and four lamps at the hoist |
| Sorting Hall | Warm brass, dusty |
| The Stacks | Amber from the jars, cold beams from the ridge light |

The light is calculated once by our own tool (`Art/World/Cecilia/bake.inl`) and lies inside the materials, so walls bounce colour the way real walls do, and nothing has to be baked in Unreal. 370 lamps, windows and glowing jars, 66 of the lamps dead, 14 flicker. Moving things and people take their light from the same calculation, room by room. Twenty rooms are marked dark: there one needs the lamp, and whoever switches it off is hard to see.

## Plan

Metres. x runs east, y runs south, z up. The numbers come from the game's own table, `Source/Dustwake/CeciliaMarks.inl`; the floor plan itself is `Art/World/Cecilia/plan.inl`. 60 rooms, 207 doors, windows and gaps, 3,935 pieces of 213 kinds, 370 lamps and windows, 181 places to search.

![Both floors with gates, ways out, loot, posts and rounds](Docs/plan.jpg)

The sheet is drawn from the tables of the game: `python3 Bench/flow/plan.py`. After a change of the building, draw it again.

### Ground floor

| Room | x | y | Floor | Height | Notes |
|---|---|---|---|---|---|
| Bay | -105 to -93.6 | -10 to 10 | 0 | 6.4 | Ambulance bay. **Gate 1**, open to the graveyard on the west: iron fence, arch SAINT CECILIA, a covered car in the snow |
| Admissions | -93 to -67 | -12 to 12 | 0 | 11.6 | Entrance hall. Gallery at 4.8 on three sides, stair on the east, glass lantern in the roof. The saint under her sheet at -80.6, 0 |
| Registry | -93 to -80 | -21.6 to -12.4 | 0 | 4.2 |  |
| Waiting | -79.6 to -67 | -21.6 to -12.4 | 0 | 4.2 |  |
| Matron | -93 to -81 | 12.4 to 21.6 | 0 | 4.2 | Matron's office |
| Porters | -80.6 to -67 | 12.4 to 21.6 | 0 | 4.2 |  |
| Throat | -66.4 to -5.6 | -2.2 to 2.2 | 0 | 4.2 | Main corridor, vaulted. Windows on the north side to the court |
| Court | -66.2 to -30 | -21.6 to -2.8 | 0 | 10.6 | Open air. Snow, dead trees, dry fountain. **Ropeway, way out 2**, at -57.5, -13: its rope runs over the roofs |
| DayRoom | -29.4 to -13 | -21.6 to -2.6 | 0 | 4.2 | Piano, chairs facing a dead television |
| Kitchen | -12.6 to -5.6 | -12 to -2.6 | 0 | 4.2 | Dark |
| NightOffice | -12.6 to -5.6 | -21.6 to -12.4 | 0 | 4.2 | Dark |
| NorthWay | -93 to -5.6 | -26 to -22 | 0 | 4.2 | North corridor |
| Ward1 | -92.6 to -68 | -37.4 to -26.4 | 0 | 4.2 | Tall windows north, beds on both sides |
| Ward2 | -67.6 to -43 | -37.4 to -26.4 | 0 | 4.2 | Curtained beds |
| Ward3 | -42.6 to -18 | -37.4 to -26.4 | 0 | 4.2 | The floor above has fallen in: a way up. **Gate 3** at the east end |
| StairNW | -99.4 to -93.4 | -33 to -22 | 0 | 9 |  |
| StairNE | -15.68 to -7.68 | -36.6 to -26.4 | 0 | 9 |  |
| PassN | -53.41 to -51.01 | 2.6 to 4.95 | 0 | 2.6 | Passage to the theatre |
| PassS | -53.41 to -51.01 | 19.85 to 21.6 | 0 | 2.6 | Passage to the theatre |
| Theatre | -59.81 to -44.61 | 4.8 to 20 | 0 | 10.9 | Eight-sided, centre at -52.21, 12.4. Benches rise in steps |
| Scrub | -66.4 to -60.4 | 2.6 to 21.6 | 0 | 4.2 | Sinks and lockers |
| XRay | -43.6 to -32 | 2.6 to 12 | 0 | 4.2 |  |
| Records | -43.6 to -32 | 12.4 to 21.6 | 0 | 4.2 | Shelves to the ceiling, paper on the floor |
| Dispensary | -31.6 to -13 | 2.6 to 21.6 | 0 | 4.2 | Barred counter, medicine |
| Linen | -12.6 to -5.6 | 2.6 to 12 | 0 | 4.2 |  |
| LiftLobby | -12.6 to -5.6 | 12.4 to 21.6 | 0 | 4.2 |  |
| SouthWay | -93 to -5.6 | 22 to 26 | 0 | 4.2 | South corridor, the darkest route |
| Mortuary | -92.6 to -76 | 26.4 to 38 | 0 | 4 | Cold drawers |
| Autopsy | -75.6 to -65 | 26.4 to 38 | 0 | 4 |  |
| Laundry | -64.6 to -42 | 26.4 to 41 | 0 | 5.4 | Drums, steam, hanging sheets |
| Boiler | -41.6 to -16.1 | 26.4 to 41 | 0 | 10.4 | Two boilers behind one iron front, MARTHA and AGNES. Martha burns with her door open, and somebody has chalked WHO FEEDS HER? on it. **Coal hoist, way out 1**, at -33.5, 36.6: red headframe, cage, steam winch, rails with tubs |
| StairSE | -15.68 to -7.68 | 26.4 to 36.6 | 0 | 9 |  |

### Upper floor

| Room | x | y | Floor | Height | Notes |
|---|---|---|---|---|---|
| MiddleUp | -66.4 to -5.6 | -2.2 to 2.2 | 4.8 | 4 | Glass roof, broken. Holes down into the main corridor |
| LinkN | -82.59 to -78.59 | -21.6 to -12.4 | 4.8 | 3.2 |  |
| LinkS | -82.59 to -78.59 | 12.4 to 21.6 | 4.8 | 3.2 |  |
| NorthUp | -93 to -5.6 | -26 to -22 | 4.8 | 4 |  |
| SouthUp | -93 to -5.6 | 22 to 26 | 4.8 | 4 |  |
| Cell 1 to 12 | -92.6 to -52.2 | -31 to -26.4 | 4.8 | 3.2 | Twelve padded cells, each 3 wide |
| Nursery | -51.6 to -28 | -37.4 to -26.4 | 4.8 | 4 | Small beds, one window. The Vielle sleeps here |
| QuietRoom | -92.6 to -80 | 26.4 to 38 | 4.8 | 5.6 | Foam wedges on every side. Sound dies here |
| Labs | -79.6 to -65 | 26.4 to 36 | 4.8 | 4 |  |
| RingN | -53.21 to -51.21 | 2.6 to 4.95 | 4.8 | 2.4 | Way in to the top benches of the theatre |
| RingS | -53.21 to -51.21 | 19.85 to 21.6 | 4.8 | 2.4 | Way in to the top benches of the theatre |
| Terrace | -64.6 to -42 | 26.4 to 41 | 6 | 3.4 | Open air, over the laundry. Steps from SouthUp |
| Chapel | -55.6 to -28 | 41.4 to 56 | 6 | 9 | Reached over the terrace. An organ one can play. **Gate 4** |

### Sorting Hall and the Stacks

| Room | x | y | Floor | Height | Notes |
|---|---|---|---|---|---|
| Sorting | -5 to 25 | -28 to 28 | 0 | 13 | The tubes meet in a brass manifold. Balcony at 4.8 on the west side |
| Stacks | 25.6 to 105 | -38 to 38 | 0 | 12.5 | The warehouse. 21 at the ridge, trusses at 16. Central aisle 16 wide, racks 12 high on both sides. **Gate 2**, the ramp: a roller door in the south wall at 61.6, with goods inwards beside it. **Paternoster, way out 3**, at 98.5, 34.2. **Goods lift, way out 4**, at 97, -31 |
| Dock | 40 to 90 | -47 to -38.6 | 0 | 6 | Rail dock with boxcars, open to the graveyard on the north. **Gate 5** |
| CoalYard | -4 to 14 | 28.6 to 42 | 0 | 9 | Open air. **Gate 6**, a covered car |

Walks run at 5.4 along both long walls of the Stacks, with a stair at every end and a bridge across the nave at x = 71.6. The foreman's office stands in the south-east, and the Great Organ covers the east wall.

## Rules for the space

- Three routes run from west to east (north, middle, south) and cross every twenty metres. No dead end longer than fifteen metres, except the cells.
- Each route has its own light and its own sound, so a player knows where they are with their eyes closed.
- The live chain matters: gallery edges, broken floors, rack tops, truss nodes and the crane are all in reach.
- Long views (Throat, Nave) are dangerous on purpose. There is always a side door.
- Six crews start at six edges. Three lie in the west and three in the east, like the ways out. No gate sees another one, and every crew is at least 73 metres on foot from the next.
- No loud way out lies closer than 40 metres on foot to a gate. The hatch in the Stacks is 29 metres from the ramp, but it wants a key.

## Lanes, sight and height

Measured on the walk map of the game: 61,843 squares of half a metre, 72 looks from every fifth of them at the height of the eyes (`Saved/Bench/dustwake -only greybox_shape`).

| Lane | From gate to gate | What it asks for |
|---|---|---|
| North | Bay, NorthWay, wards, Sorting, Stacks | 60 to 118 m of straight corridor with a ward door every ten metres. Long gun, or cross fast |
| Middle | Admissions, Throat, Sorting, Nave | The famous view, up to 140 m. Whoever uses it is seen |
| South | Admissions, SouthWay, laundry, boiler house, Sorting | Dark. Up to 117 m, but nobody sees the other end without a lamp |
| Upper | Cells, NorthUp, MiddleUp, SouthUp, terrace, chapel | Over the heads of the others. Broken floors to drop through, the chain gets one back up |
| Roof | Truss nodes, crane, rack tops, walks at 5.4 | Only with the chain. No loot, a view of everything |

| How far one sees (middle value) | Rooms | Guns that like it |
|---|---|---|
| under 15 m | Cells, Records, X-ray, Labs, Quiet Room, Linen, stairs | VESPERS, LITANY, RIPSAW-9, PRISM wide |
| 20 to 40 m | Wards, Court, Theatre, Dispensary, Laundry, Admissions, Chapel | CINDER, TOCSIN, TIMMY II, WREN, RUSH-9, HARROW |
| 50 to 96 m | Throat, the three long corridors, Dock, Sorting, Stacks | VIGIL, KNELL, OXIDE, PRISM lance |

One place sees 58 m on average, half of all places more than 60 m, one in ten more than 99 m.

## Gates and ways out

A raid has six gates and six ways out. The four loud ones wake in two pairs: coal hoist and paternoster, or ropeway and goods lift. Which pair is first is thrown at the start and shown on the map. The two hatches open at any time for whoever has a porter's key.

Metres on foot:

| Gate | 1 Coal hoist | 2 Ropeway | 3 Paternoster | 4 Goods lift | Lodge hatch | Stacks hatch |
|---|---|---|---|---|---|---|
| 1 Bay | 85 | 68 | 215 | 211 | 40 | 156 |
| 2 Ramp | 110 | 140 | 41 | 98 | 148 | 29 |
| 3 Ward 3 | 91 | 46 | 169 | 152 | 95 | 112 |
| 4 Chapel | 136 | 131 | 215 | 221 | 117 | 154 |
| 5 Dock | 128 | 131 | 118 | 57 | 163 | 86 |
| 6 Coal yard | 58 | 93 | 113 | 126 | 97 | 52 |

| From gate to gate | Ramp | Ward 3 | Chapel | Dock | Coal yard |
|---|---|---|---|---|---|
| Bay | 180 | 96 | 125 | 173 | 131 |
| Ramp | | 135 | 178 | 105 | 75 |
| Ward 3 | | | 168 | 113 | 96 |
| Chapel | | | | 186 | 136 |
| Dock | | | | | 102 |

The two ways of a pair lie 147 m (hoist and paternoster) and 169 m (ropeway and goods lift) apart on foot, so nobody can watch both.

What one sees after the call. The seconds are measured on the bench, `Bench/tests/lifts.cpp`; the machine and the clock of the ride are in `Lifts.cpp`.

| Way out | What happens | It stands there after | The ride | Out after |
|---|---|---|---|---|
| 1 Coal hoist | The cage climbs out of its pit, the gate folds open | 8.2 s | Down, until the floor of the boiler house is above one's eyes | 3.2 s |
| 2 Ropeway | The car glides down the rope from the mast, the other car goes out against it | 7.5 s | Out over the court, up along the rope, 13 m | 5.6 s |
| 3 Paternoster | It runs as soon as it has power. After the call it changes its pace so that a cabin is level with the floor in the tenth second | 10 s | Up behind the lintel | 3.5 s |
| 4 Goods lift | The platform is there. The engine warms up, everything trembles | at once | Up towards the roof, 2.6 m a second at the end | 4.3 s |
| 5, 6 Hatches | Two leaves fold up from a black hole with a ladder | 4 s | Down the ladder, one after the other | 1.9 s, and half a second for each one more |

The gates of hoist and paternoster stay shut until there is something to step into, so nobody falls into the pit. Whoever runs away stops it, and it turns round. Once a crew has stepped in nobody can hurt them, and they cannot shoot any more. After a ride the platform of the goods lift comes down by itself after a quarter of a minute, sooner when somebody calls.

## Loot heat

181 places to search. The better the place, the farther it lies from the gates: within sixteen metres of a gate there is only what nobody wanted. What lies within thirty metres of a gate always holds something; farther in every third place of the lower two ranks is empty. Every cell that is not locked holds one case, so nobody walks along that corridor for nothing.

| Heat | Rooms and places | Why one hesitates |
|---|---|---|
| Red (rank 4 and 5) | Nursery 1, archive in Records 1 | She sleeps in the Nursery. The archive has the raid's best papers and one door |
| Orange (rank 3) | Stacks 11 of 31, Labs 6, Matron 3, Dispensary 3, Theatre 2, Cells 2, Autopsy 1, Quiet Room 1 | Long views, single doors, brutes |
| Yellow (rank 2) | Sorting 12, Stacks 12, Records 9, Terrace 7, Ward 2 6, Chapel 4, Dock 4, Ward 3, Mortuary, Boiler, the upper corridors and the Cells 3 each | In the middle of everybody's way |
| Pale (rank 1) | Stacks 8, all of them at the ramp, Chapel 8, NorthWay 6, Registry 5, Dock 5, Coal yard 5, Cells 5, Ward 1 4, Admissions 3, SouthWay 3, Laundry 3 and the rest | Next to the gates: the quiet first minutes |

What a crew finds near its own entrance in the first five minutes, all three together:

| Gate | Places within 15 m on foot | 28 m | 42 m | 56 m |
|---|---|---|---|---|
| 1 Bay | 1 | 6 | 20 | 32 |
| 2 Ramp | 8 | 9 | 10 | 14 |
| 3 Ward 3 | 2 | 6 | 14 | 25 |
| 4 Chapel | 7 | 15 | 19 | 21 |
| 5 Dock | 4 | 8 | 11 | 15 |
| 6 Coal yard | 5 | 7 | 14 | 30 |

A computer crew keeps to its own corner for the first five minutes, and careful ones walk around the place where others shoot.

## What the raids say

Sixteen raids with eighteen couriers of the computer each, 26 December 2026, on the building as it is now. The table with goals and all steps is in `TEST_RESULTS.md`, "Greybox".

| | |
|---|---|
| Get out | 62 %. By gate, of 48 each: Bay 42, Chapel 30, Ramp 30, Ward 3 27, Coal yard 26, Dock 23 |
| Ways out | Ropeway 87, coal hoist 41, lodge hatch 23, paternoster 16, stacks hatch 6, goods lift 5. The hoist and the paternoster opened first in six of the sixteen raids |
| Where people spend their time | Stacks 22 %, Sorting Hall 8, Admissions 6, Throat 6, the two long corridors 5 each, Chapel and coal yard 4 each, Court, upper south corridor, Dock and Bay 3 each |
| Where they fall | Stacks 20, Throat 13, Admissions 12, South corridor 12, Sorting Hall 9, Court 6, Boiler House 5, Laundry 4 |
| Never entered | Cells 4, 7, 8, 10 and 12 |

For the time people spend there the Throat is the deadliest place, together with the South corridor, and on purpose: it is the shortest way between the two halves and offers little cover. The Court took 17 lives in eight raids before it was changed, and 4 and 2 in the two times eight since: whoever boards the ropeway there is out of reach now, instead of standing in the open until the time is up.

## Where things are

| What | Where (metres) |
|---|---|
| Ways out | 1 COAL HOIST in the Boiler house (-33.5, 36.6), 2 ROPEWAY in the Court (-57.5, -13), 3 PATERNOSTER in the Stacks (98.5, 34.2), 4 GOODS LIFT in the Stacks (97, -31) |
| Radio posts | Throat wall (-50.7, 10.9), upstairs (-84.6, 10.9), the Stacks (35, 0) |
| The Vielle | Asleep in the Nursery (-39.9, -32.4), upstairs |
| Places of the story | Chart in Ward 2, X-ray plates, routing card in Sorting, film in the Theatre, open book in Matron's office, blackboard in the Nursery, tape in the Quiet Room, organ in the Chapel |
| DIAPASON, the sniper | One in the hospital, one in the Stacks, thrown at the start of a raid. Hospital: the end of the south corridor (-9.8, 23.8) or of the north one (-9.5, -24). Stacks: between the racks at the organ (103.4, 21.8) or at the western end (36.3, 5.8). It sees 76 to 90 m, and never a gate |
| KETTLE, the roller | Two from minute 5, two more with the bells at 18. Eight straight rounds: SouthWay, NorthWay, Throat, five aisles of the Stacks |
| BELLMOTHER, the giant | North of the central aisle (68, -13), between the dock and the nave |
| Quiet way out | Two porters' hatches in the floor, each with a post, a sign and a red lamp: Porters' Lodge (-69, 17) and Stacks (30, 35). They need a key |
| Wireless sets | At the three radio posts, with a handset and a frame aerial: Records (-50.7, 11.7), the room above the Lodge (-84.6, 11.7), Stacks (35, 2.5) |
| Shooting range | The Stacks, stand at (27.6, 0). Opened from the armoury, no raid |
| Loose furniture | 439 pieces of 45 kinds: beds, trolleys, chairs, crates, barrels, gas bottles. The chain tears them out, people push them, and they are back for the next raid |

A patch of ground near (-88.1, 29.9) is not connected with the rest of the walk map.

## Eighteen places

![Eighteen places of the map, browser preview, no people](Docs/places.jpg)

Taken in the browser preview on 26 December with a free camera, no hands, no people, and the light the game itself measures there. Not pictures from Unreal. The camera stands at (x, y, height in metres) and looks along the given angle (0 = east, 90 = south).

| | Place | Camera | What it is for |
|---|---|---|---|
| 1 | Ambulance bay | -103.2, -4.2, 1.9; 16 | First gate. From bright snow into the dark house |
| 2 | Admissions | -92, 1.2, 1.7; -3 | Two storeys, stairs left and right, the statue in the middle as cover |
| 3 | The Throat | -65.6, 0.35, 1.7; 1 | Shortest way, longest sight, least cover |
| 4 | Theatre | -52.2, 6, 1.7; 90 | One lamp, one table, rows of seats above |
| 5 | Ropeway | -53.5, -7, 1.7; 235 | Loud way out under the open sky |
| 6 | Boiler house | -37.6, 30.2, 1.7; 54 | Loud way out: the coal hoist behind the folding gate. MARTHA and AGNES |
| 7 | Chapel | -48, 48.7, 7.7; 0 | Upstairs, a gate of its own, the organ |
| 8 | Nursery | -33, -32, 6.5; 180 | Upstairs, the Vielle sleeps here |
| 9 | Ward 3 | -41.5, -34, 1.7; 14 | The hole in the ceiling leads up to the nursery |
| 10 | Sorting | -3, 0, 6.4; 0 | Heart of the map, seen from the gallery |
| 11 | Stacks, the nave | 27, 0, 1.7; 0 | Eighty metres of sight between the racks |
| 12 | Goods lift | 90, -24, 1.7; -45 | Loud way out, open to two sides |
| 13 | Paternoster | 93.3, 30.5, 1.65; 30 | Loud way out that never stands still. Left of it the barred yard gate |
| 14 | Dock | 86, -40, 1.7; 180 | Gate behind the goods train |
| 15 | Coal yard | 6, 39, 1.7; -90 | Gate in the snow |
| 16 | Ramp | 55, 34, 1.65; 40 | Gate with the roller door |
| 17 | Porters' hatch, Lodge | -72.5, 15.2, 1.65; 30 | Quiet way out, needs a key |
| 18 | Porters' hatch, Stacks | 32.5, 33.3, 1.65; 140 | Quiet way out, needs a key |

## The world outside

Two openings in the outer wall lead nowhere: the hearse door of the mortuary (-92.9, 32) and the yard gate beside the paternoster (105.3, 34.5). Both have barred gates, chained from the inside: one sees the graveyard, the daylight comes in, a round goes through, a person does not.

A photograph of a winter graveyard (Poly Haven, CC0), turned so that its sun stands where the level's sun stands, greyed and hazed. Real pieces stand in front of it: fence, stone piers, the gate, covered cars, the chimney of the boiler house. Page and Unreal use the same picture.

## Still missing in the building

- Broken floors end in a clean cut. They need ragged slab edges with bent steel.
- Doors do not move yet.
- Some ceiling pipes read as gold instead of old brass.
