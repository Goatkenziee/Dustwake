# Technical architecture

Unreal Engine 5.8.3, Windows, one C++ runtime module (`Source/Dustwake`, about 25,000 lines). No Blueprints: maps, characters, screens and rules are C++; assets are written by scripts.

## Who does what at runtime

| Class or file | Job | Files |
|---|---|---|
| `ARelayMode` | Server only: starts, crews, loot, guards, the hunter, reinforcements, the shooting range | `District.cpp`, `Raid.cpp`, `Lineup.cpp`, `Range.cpp` |
| `ARaidState` | The clock everybody sees: doors, lifts, bells, last call, who is inside, who is home | `Raid.h/.cpp` |
| `ADistrict` | Builds the street map, and is the service for effects on every map: sparks, streaks, muzzle light, marks in walls | `District.cpp`, `Street.cpp`, `Station.inl`, `Cinders.cpp` |
| `ARunner` | A courier, driven by a person or by the computer | see the next table |
| `UTransitMesh` | Poses the body every frame: blending, foot placement, hands on the gun, flinching | `Transit.cpp`, `Motion.cpp`, `Carry.cpp`, `Flinch.cpp`, `Grasp.inl` |
| `ARelayPilot` | Input, menus' decisions, save file, voice, test scripts | `Pilot.cpp`, `Locker.cpp`, `Studio.inl`, `FieldCheck.cpp`, `CrownTest.cpp`, `Plates.inl` |
| `ACourierMind` | A courier of the computer: loot, fight, hide, heal, leave | `Mind.h/.cpp` |
| `ASentry` | Machines: senses, steering, attacks, death. Grade 0 Host, 1 Stoker, 2 Carillon, 3 Queen | `Sentries.cpp`, `Host.inl`, `HostArt.inl`, `Carillon.cpp` |
| `AVielle` | The hunter: brain, seventeen joints, strings one can cut | `Vielle.cpp`, `VielleForm.cpp`, `VielleRig.cpp` |
| `ABoxCache` | Everything one can search: furniture, cases, bags of the fallen, freed minds | `Haul.h/.cpp`, `Sentries.cpp` |
| `ALoose` | A piece of furniture that has been torn loose | `Loose.h/.cpp`, `Tumble.h/.cpp` |
| `ULifts` | The ways out that move: cage, car, cabins, platform, gates, hatch leaves. Only a picture, every computer draws its own | `Lifts.h/.cpp` |
| `AKettle`, `ADiapason` | The rolling drum and the organ pipe that shoots a note: brains, weak spots, moving parts | `Kettle.h/.cpp`, `Diapason.h/.cpp` |
| `Counter` | The lost property office: slips, goods, the book of raids that pays every raid once | `Counter.h/.cpp`, `FrontCounter.inl` |
| `UWalkMap` | Walkable squares measured from the real collision at load, 3 ms a frame. Routes for machines and couriers, and how far sound has to travel | `Walk.h/.cpp`, `Astray.cpp` |
| `URoomLight` | Gives moving things the light of the room they are in, and sets the eye's exposure | `RoomLight.h/.cpp` |
| `ARelayHUD` | Everything drawn on screen | `Field.cpp` (in the raid), `Front.cpp` (menus), `Press.cpp` (type and shapes), `Gallery.cpp` (sound room), `Showcase.cpp` (gun on the page) |
| `UHearing`, `Earshot` | The sound player: 96 voices with a place, walls, doors, rooms. `Earshot` decides what each event sounds like | `Hearing.cpp`, `Mixer.inl`, `Earshot.cpp`, `Takes.h` |
| `UWrenTrack` | The older sampler, still there behind a switch | `WrenTrack.cpp`, `ChoirMix.cpp`, `FieldSound.cpp` |
| `URelayProfile` | Save game `DustwakeV2`, written twice and checked | `Relay.h`, `Vault.h` |
| `UWorldKit` | Editor only: turns the generators' files into static meshes | `WorldKit.cpp` |

A courier in detail:

| What | Files |
|---|---|
| Orders, damage, firing, searching, leaving | `Runner.cpp` |
| Walking, sliding, rolling, climbing over things | `Kinetics.cpp`, `Flow.h/.cpp` |
| Breath, weight, falls, noise, gun on the back | `Strain.h/.cpp` |
| Medicine, going down, helping | `Physic.h/.cpp`, `Recovery.cpp`, `Nurse.cpp` (the hands), `Ember.cpp` (red flare) |
| Rounds in flight, verdicts, the picture the shooter saw | `Rounds.h/.cpp` |
| The chain: what it catches, the pull, hanging, its look | `Chain.h/.cpp`, `Reel.inl`, `ChainRig.cpp`, `Kitbag.cpp` |
| The bell that means peace, who believes it | `Parley.h/.cpp`, clocks in `FCrewPlan` (`Raid.h`) |
| Moving parts of guns, kick and sway in the hand | `Works.h/.cpp`, `Weight.h/.cpp`, `Dynamo.cpp`, `Prism.cpp` |
| Clothes, first-person arms, lamp | `Draper.cpp`, `Lamp.cpp`, `Forged.h/.cpp` |
| The courier in parts: coat first, all other meshes follow its bones (leader pose), pack sizes and plates | `Garb.cpp`, cut by `Art/Milestone1/tailor.py`; plates, mattress and stretcher from `crew_plates.cpp` |
| Posts and badges: the look, the book, who has whose badge, the page | `Badge.h/.cpp` (what a badge is and how the screen draws it), `BadgeMarks.inl` (dies, written by `badges.py`), `Founder.cpp`, `FrontPost.inl` |
| The badge as a thing: mesh, places on the coat, the loop on a pipe | `Enamel.cpp`, `BadgeSeats.inl` (written by `seats.py`), material `Shaders/badge.hlsl` |
| What the fallen leave | `ABoxCache::Lays` in `Garb.cpp`, `Haul.cpp` |
| The story | `Story.h/.cpp`, `FieldStory.inl`, `FrontStory.inl` |

Tables worth knowing: `Arsenal.h` (every number of every gun), `Smith.h` (parts and prices), `Strain.h` (what costs breath and how far it is heard), `Physic.h` (medicine), `Haul.h` (61 things), `Site.h` with `CeciliaMarks.inl` (positions per map, written by a tool), `Look.h` (light and colour values, overridable with `-Look=file`).

## A raid, step by step

1. The map loads. `UWalkMap::Initialize` recognises the hospital by its name, `ARelayMode::InitGame` creates the starts, `Furnish()` puts loot, guards and the sleeping hunter in their places.
2. **Go in** calls `ARunner::Enter` on the server with suit, pack, task and crew. `Seat()` finds a crew and a place in the line at its gate; free places go to couriers of the computer after a moment. When everybody is ready, the raid clock starts.
3. Firing: the client sends its own line, time and gun (`Fired`). `Judge` checks rate, rounds, angle and state, and answers with a reason. `UWakes` rewinds bodies to the picture the shooter saw (at most .30 s), `FFlight` flies the round, `TakeHit` or `Strike` applies the damage. Every step can be logged: `LogWeaponDamage`.
4. **E** at a lift starts ten seconds and wakes the neighbourhood. `ULifts` moves the machine on every computer for itself, from two clocks that travel anyway: how long ago the lift was called (`Lift`) and how long ago the crew stepped in (`Rides`). `Depart()` puts everybody aboard (`Boards`); during the ride of two to six seconds nobody can do anything, or have anything done to them. At the end `Finish(true)` pays out through `Debrief` on the owning client, which writes the save file. Where nothing can move (the street) they are out at once.
5. When the last person has left, the building is swept, furniture goes back to its place, and it is filled again.

**Network:** listen server, standard Unreal replication, server-authoritative hits, breath, loot and medicine. Loadout and payout still trust the client: that ends when the game talks to the online locker (`Backend/`). Twenty ways to cheat, to block or to lose something, found by a fresh reader, are closed, each with a test in `Bench/tests/trust.cpp`. Slides, climbs and chain pulls of a joining player have no prediction yet. Whoever loses the line leaves their courier behind for three minutes: `Comeback.cpp` hands the body to an `ACourierMind` that stays with its crew, and whoever comes back with the number and the secret word of that raid gets the same body again (`ARelayMode::Knock`), or the sum if it is over by then. Voice is raw 16 kHz audio over push-to-talk and will be replaced.

## Rendering

- Direct3D 11, shader model 5, TAA, screen-space reflections, no Lumen, no virtual shadow maps. Reference PC: Ryzen 5 5500, RX 6500 XT 4 GB, 16 GB.
- **Street:** one movable sun, movable sky light, volumetric fog, screen-space global illumination.
- **Hospital:** no lights for the building itself. Our own tool calculates the light of every room (light on walls, light in the air in a grid, one small mirror ball per room), `light.py` packs it into three pictures and one file, the materials read it. `URoomLight` tells moving things what light they stand in, lets dying tubes flicker and sets the exposure. Lamps of players, muzzle light and fire are ordinary Unreal lights.
- Materials are written by Python (`Art/Milestone1/materials.py`, `forge.py`, `Art/World/world.py`) around HLSL files in `Shaders`. Vertex colours carry wear, grime, wetness and shade.
- First-person arms and guns use Unreal's first-person rendering: own field of view, scaled towards the eye so they do not poke through walls.

## Asset tools

**Forge** (`Art/Milestone1/Atelier`, `forge.sh PROGRAM size=4096 mesh bake paint look`): guns, couriers, arms, medicine and the hunter are C++ programs. Shapes are signed distance fields, turned into meshes, reduced to three levels, unwrapped (xatlas, MIT), baked and painted over scanned materials. Clothes are cut from patterns and hung with a cloth simulation. `grasp.cpp` closes the hands round every gun, `forged.py` writes the joints into `ForgedMarks.inl`, `forge.py` imports into Unreal.

**World** (`Art/World`):

```
supply.py   → Supply/               downloads CC0 scans, checks each file
scans.py    → Saved/World/scan      scanned furniture as .kit
surfaces.py → Saved/World/surface   wall and floor textures
outside.py  → Saved/World/picture   the graveyard outside
Kit/kit.sh  → Saved/Kit             our own furniture as .kit
Cecilia/cecilia.sh export           floor plan + furniture + lamps
            → Saved/World/shell     one shell per room, with light-map layout
            → Saved/World/cecilia.json, Source/Dustwake/CeciliaMarks.inl
Cecilia/cecilia.sh light → light.py → light pictures, Content/Light/Cecilia.dwl
pictures.py → Saved/World/picture   textures for Unreal
world.py    → /Game/Cecilia         textures, materials, meshes, level
```

The generator checks itself: doors without a wall, crews or loot that would stand inside furniture and pieces that do not exist yet are printed.

`.kit` file: three-detail static mesh, `int32 {magic, vertices, triangles, used slots}`, 48-byte vertices (position, normal, colour, uv in metres), 16-byte triangles with a material slot. `.room` adds the light-map coordinates. `.fmd` and `.fms` are the Forge's hard and soft parts (`FORGE.md`).

**Sound** (`Art/Milestone1/Sound`, `build.sh all`): cuts recordings into layers (`shelf.py`, `tool_cut.cpp`), builds 833 takes in 274 groups, sets them by measured loudness, packs them into `Content/FieldTakes/Foundry.dwr`, and writes their names into `Takes.h`. `judge.py` asks a sound recogniser (YAMNet) what it hears; it is a help, not an ear.

**Bench** (`Bench`): the game without Unreal, the rehearsal of the import scripts, and the browser preview. See its own page.

**Package** (`Package`): the owner's two downloads. `play_new.ps1` puts a new copy beside the old project, imports, builds, starts, and writes a report.

## Units and axes

Centimetres, x forward, y right, z up. Character meshes face +y with +x to their left, attached at −94 cm and −90° yaw. Guns: origin in the palm, x along the barrel, bore at z 6.4. The generator's floor plan is in metres, x east, y south.
