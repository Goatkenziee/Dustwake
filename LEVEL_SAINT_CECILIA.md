# Saint Cecilia: the map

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
| Laundry, boiler house | Red and orange, steam |
| Sorting Hall | Warm brass, dusty |
| The Stacks | Amber from the jars, cold beams from the ridge light |

The light is calculated once by our own tool (`Art/World/Cecilia/bake.inl`) and lies inside the materials, so walls bounce colour the way real walls do, and nothing has to be baked in Unreal. 360 lamps and windows, 66 of the lamps dead, 14 flicker. Moving things and people take their light from the same calculation, room by room. Twenty rooms are marked dark: there one needs the lamp, and whoever switches it off is hard to see.

## Plan

Metres. x runs east, y runs south, z up. The numbers come from the game's own table, `Source/Dustwake/CeciliaMarks.inl`; the floor plan itself is `Art/World/Cecilia/plan.inl`. 60 rooms, 207 doors, windows and gaps, 3,854 pieces of 202 kinds, 129 places to search.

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
| Court | -66.2 to -30 | -21.6 to -2.8 | 0 | 10.6 | Open air. Snow, dead trees, dry fountain |
| DayRoom | -29.4 to -13 | -21.6 to -2.6 | 0 | 4.2 | Piano, chairs facing a dead television |
| Kitchen | -12.6 to -5.6 | -12 to -2.6 | 0 | 4.2 | Dark. **Gate 3** |
| NightOffice | -12.6 to -5.6 | -21.6 to -12.4 | 0 | 4.2 | Dark |
| NorthWay | -93 to -5.6 | -26 to -22 | 0 | 4.2 | North corridor |
| Ward1 | -92.6 to -68 | -37.4 to -26.4 | 0 | 4.2 | Tall windows north, beds on both sides |
| Ward2 | -67.6 to -43 | -37.4 to -26.4 | 0 | 4.2 | Curtained beds |
| Ward3 | -42.6 to -18 | -37.4 to -26.4 | 0 | 4.2 | The floor above has fallen in: a way up |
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
| Boiler | -41.6 to -16.1 | 26.4 to 41 | 0 | 10.4 | Two boilers. **Hoist, way out 1**, at -33.5, 36.6 |
| StairSE | -15.68 to -7.68 | 26.4 to 36.6 | 0 | 9 |  |

### Upper floor

| Room | x | y | Floor | Height | Notes |
|---|---|---|---|---|---|
| MiddleUp | -66.4 to -5.6 | -2.2 to 2.2 | 4.8 | 4 | Glass roof, broken. Holes down into the main corridor |
| LinkN | -82.59 to -78.59 | -21.6 to -12.4 | 4.8 | 3.2 |  |
| LinkS | -82.59 to -78.59 | 12.4 to 21.6 | 4.8 | 3.2 |  |
| NorthUp | -93 to -5.6 | -26 to -22 | 4.8 | 4 |  |
| SouthUp | -93 to -5.6 | 22 to 26 | 4.8 | 4 |  |
| Cell 1 to 12 | -92.6 to -52.2 | -31 to -26.4 | 4.8 | 3.2 | Twelve padded cells, each 3 wide. **Gate 2** in Cell 12 |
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
| Stacks | 25.6 to 105 | -38 to 38 | 0 | 12.5 | The warehouse. 21 at the ridge, trusses at 16. Central aisle 16 wide, racks 12 high on both sides. **Goods lift, way out 2**, at 97, -31 |
| Dock | 40 to 90 | -47 to -38.6 | 0 | 6 | Rail dock with boxcars, open to the graveyard on the north. **Gate 5** |
| CoalYard | -4 to 14 | 28.6 to 42 | 0 | 9 | Open air. **Gate 6**, a covered car |

Walks run at 5.4 along both long walls of the Stacks, with a stair at every end and a bridge across the nave at x = 71.6. The foreman's office stands in the south-east, and the Great Organ covers the east wall.

## Rules for the space

- Three routes run from west to east (north, middle, south) and cross every twenty metres. No dead end longer than fifteen metres, except the cells.
- Each route has its own light and its own sound, so a player knows where they are with their eyes closed.
- The live chain matters: gallery edges, broken floors, rack tops, truss nodes and the crane are all in reach.
- Long views (Throat, Nave) are dangerous on purpose. There is always a side door.
- Six crews start at six edges and cannot see each other for the first twenty seconds.

## Where things are

| What | Where (metres) |
|---|---|
| Ways out | 1 COAL HOIST in the Boiler house (-33.5, 36.6), 2 GOODS LIFT in the Stacks (97, -31) |
| Radio posts | Throat wall (-50.7, 10.9), upstairs (-84.6, 10.9), the Stacks (35, 0) |
| The Vielle | Asleep in the Nursery (-39.9, -32.4), upstairs |
| Places of the story | Chart in Ward 2, X-ray plates, routing card in Sorting, film in the Theatre, open book in Matron's office, blackboard in the Nursery, tape in the Quiet Room, organ in the Chapel |
| Quiet way out | Two porters' hatches in the floor, each with a post, a sign and a red lamp: Porters' Lodge (-69, 17) and Stacks (30, 35). They need a key |
| Wireless sets | At the three radio posts, with a handset and a frame aerial: Records (-50.7, 11.7), the room above the Lodge (-84.6, 11.7), Stacks (35, 2.5) |
| Shooting range | The Stacks, stand at (27.6, 0). Opened from the armoury, no raid |
| Loose furniture | 439 pieces of 45 kinds: beds, trolleys, chairs, crates, barrels, gas bottles. The chain tears them out, people push them, and they are back for the next raid |

A patch of ground near (-88.1, 29.9) is not connected with the rest of the walk map.

## The world outside

A photograph of a winter graveyard (Poly Haven, CC0), turned so that its sun stands where the level's sun stands, greyed and hazed. Real pieces stand in front of it: fence, stone piers, the gate, covered cars, the chimney of the boiler house. Page and Unreal use the same picture.

## Still missing in the building

- Broken floors end in a clean cut. They need ragged slab edges with bent steel.
- Doors do not move yet.
- Some ceiling pipes read as gold instead of old brass.
