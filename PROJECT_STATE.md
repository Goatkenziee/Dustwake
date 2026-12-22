# Project state, 22 December 2026

What was done last, and what is open right now. How to work with the project: [HANDOFF.md](HANDOFF.md). Order of work and known defects: [DEVELOPMENT_ROADMAP.md](DEVELOPMENT_ROADMAP.md).

## Newest

- The game is moving from the street to an indoor map: **Saint Cecilia**, an abandoned hospital with a giant warehouse. The street stays playable and stays the default map until the new one is ready.
- The whole building is generated and assembled in Unreal as `/Game/Cecilia/Cecilia`: 60 rooms, 2,969 pieces, 365 lights. A quick light bake is through (half density, preview quality). **Nobody has looked at the lit rooms inside Unreal yet**, and the final bake is still to do. The two pictures in the README come from the generator's own preview.
- `Site.h` and `CeciliaMarks.inl` give the game its positions per map: 24 starts at 6 entrances, 2 ways out, 53 loot places, 27 enemies.
- The project is on GitHub without Epic's files; `setup.ps1` restores them.

## Paused in the middle

None of this is finished or reviewed, and the game does not use any of it yet.

| Part | Where it stopped |
|---|---|
| Hospital pieces (`Art/World/Kit/h_*`) | 39 made: doors, windows, radiators, tubes, ward, wash rooms, theatre. Missing: mortuary, reception, statue, piano, X-ray, lift, laundry |
| Warehouse pieces (`Art/World/Kit/s_*`) | 53 made: columns, trusses, racks, crane. The jars, belts, sorter, railings and the organ are open |
| Gun surfaces (`Art/Milestone1/Atelier/forge*`, `arms_oxide.cpp`) | The pipeline runs. OXIDE is being painted and is not imported into Unreal |
| The Vielle (`Art/Milestone1/Atelier/vielle*`) | Sculpt and surfaces exist as offline previews. No game code |
| New sound bank (`Art/Milestone1/Sound`) | Most takes are cut, five scenes are missing. Not connected to the mixer (`Takes.h` lists the slots) |

## Needed before the hospital can be played

1. Recognise the map at load and switch `Site::Hospital` on, on server and clients (`Dustwake.cpp`).
2. Player starts, loot and enemies from the tables (`District.cpp`: `InitGame`, `Populate`). `ADistrict::BeginPlay` must skip the street but keep the effects.
3. Entering at a gate with the right direction (`Runner.cpp`: `Enter`, `Arrive`; `Pilot.cpp` sets the view to zero).
4. Enemies need the navigation mesh; today they walk straight lines (`Sentries.cpp`: `Pursue`). They also drop their jar at height 6, which is wrong upstairs.
5. Lamps tagged `Flicker` have to flicker. Step sounds per room (`FieldSound.cpp`). Flares rise through the ceiling.
6. A floor plan on the map screen (`Display.cpp`), and names for the two ways out.
7. A test that walks from every entrance to every loot place and way out.
8. The map in `DefaultGame.ini` (`MapsToCook`), final light bake, frame times.

## Decisions

- Seven guns stay, each with one clear job and one signature part.
- First person is the main view, third person stays on **V**.
- Baked light instead of Lumen: Lumen took about 200 ms a frame on the target PC.
- Epic's template files are never published.
