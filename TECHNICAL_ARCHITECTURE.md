# Technical architecture

Unreal Engine 5.8.3, Windows, one C++ runtime module (`Source/Dustwake`). No Blueprints: maps, characters, HUD and rules are C++; assets are written by scripts.

## Who does what at runtime

| Class | Job | Files |
|---|---|---|
| `ARelayMode` | Server only: player starts, loot and enemies, restock | `District.cpp` |
| `ADistrict` | Builds the street map, and is the service for effects: sparks, muzzle light, flares, wind | `District.cpp`, `Street.cpp`, `Station.inl`, `Cinders.cpp` |
| `ARunner` | The player: movement, health, stamina, guns, hook, inventory, extraction | `Runner.cpp`, `Kinetics.cpp`, `Reel.inl`, `Recovery.cpp`, `Draper.cpp`, `Carry.cpp` |
| `UTransitMesh` | Poses the body every frame: blending, foot placement, gun grip | `Transit.cpp`, `Motion.cpp`, `Carry.cpp` |
| `ARelayPilot` | Input, menus, save file, voice, test scripts | `Pilot.cpp`, `Studio.inl`, `FieldCheck.cpp`, `CrownTest.cpp`, `Plates.inl` |
| `ARelayHUD` | Everything drawn on screen, laid out for 1440 x 810 and scaled | `Display.cpp`, `StudioView.inl` |
| `ASentry` | Enemies: senses, steering, attacks, death. Grade 0 Host, 1 Stoker, 2 Carillon, 3 Bellmother | `Sentries.cpp`, `Host.inl`, `HostArt.inl` |
| `UCarillonRig` | Body of the walking bells, legs by inverse kinematics | `Carillon.cpp` |
| `ABoxCache` | One piece of loot; tier 6 and up is a freed mind | `Sentries.cpp` |
| `UWrenTrack` | Sampler: mixes every close sound on the audio thread | `WrenTrack.cpp`, `ChoirMix.cpp`, `FieldSound.cpp` |
| `URelayProfile` | Save game `DustwakeV2` | `Relay.h` |
| `UWorldKit` | Editor only: turns the generators' files into static meshes | `WorldKit.cpp` |

Tables worth knowing: `Arsenal.h` (every number of every gun), `Site.h` with `CeciliaMarks.inl` (positions per map), `Yard.h` and `Airwave.h` (the street), `Reclaim.h` (the nine minds), `Look.h` (light and colour values, overridable with `-Look=file`).

## A raid, step by step

1. The map loads. `ARelayMode::InitGame` creates player starts, `BeginPlay` spawns `ADistrict` and calls `Populate()`.
2. **Enter raid** in the menu calls `ARunner::Enter` on the server with suit, pack, contract and crew.
3. Firing: `Trigger` (server) → `Discharge` traces from the eye against cover, `ASentry::Strike` or `ARunner::TakeHit` applies damage, multicasts draw it.
4. **E** at a lift starts ten seconds; `Finish(true)` pays out through `Debrief` on the owning client, which writes the save file.

**Network:** listen server, standard Unreal replication, server-authoritative hits and loot. Loadout and payout still trust the client (defect 3). Voice is raw 16 kHz audio over reliable calls and will be replaced.

## Rendering

- Direct3D 11, shader model 5, TAA, screen-space global illumination and reflections, no Lumen, no virtual shadow maps. Reference PC: Ryzen 5 5500, RX 6500 XT 4 GB, 16 GB.
- **Street:** one movable sun, movable sky light, volumetric fog.
- **Hospital:** baked with CPU Lightmass. Walls carry light maps, furniture takes its light from the volumetric light map, the winter sun is stationary, lamps that flicker are movable without shadows and carry the tag `Flicker`.
- Materials are written by Python (`Art/Milestone1/materials.py`, `Art/World/world.py`) around HLSL files in `Shaders`. Vertex colours carry wear, grime, wetness and shade.
- First-person arms and guns use Unreal's first-person rendering: own field of view, scaled towards the eye so they do not poke through walls.

## Asset tools

**Atelier** (`Art/Milestone1/Atelier`): a modelling workshop in C++. Shapes are signed distance fields, turned into meshes by dual contouring, reduced to three detail levels, with cloth simulation, skin weights and a ray-traced preview. Characters, guns and bells come from here.

**Forge** (same folder, `forge*`): adds unwrapping, 4K baking and layered painting on top. Meant for everything close to the eye. Unwrapping uses xatlas (MIT).

**World** (`Art/World`):

```
supply.py   → Supply/scans          downloads CC0 scans, checks each file
scans.py    → Saved/World/scan      scanned furniture as .kit
surfaces.py → Saved/World/surface   packed wall and floor textures
Kit/kit.sh  → Saved/Kit             our own doors, windows, racks, lamps as .kit
Cecilia/cecilia.sh export           floor plan + furniture + lamps
            → Saved/World/shell     one shell per room, with light-map layout
            → Saved/World/cecilia.json, Source/Dustwake/CeciliaMarks.inl
world.py    → /Game/Cecilia         textures, materials, meshes, level
make.sh bake                        light
```

The generator checks itself: doors without a wall, crews or loot that would stand inside furniture and pieces that do not exist yet are printed.

`.kit` file: three-detail static mesh, `int32 {magic, vertices, triangles, used slots}`, 48-byte vertices (position, normal, colour, uv in metres), 16-byte triangles with a material slot. `.room` adds the light-map coordinates.

**Sound** (`Art/Milestone1/Sound`): a C++ synthesiser and editor that cuts real recordings into `Content/FieldTakes/*.dwpcm` (48 kHz stereo, read by `UWrenTrack`).

## Units and axes

Centimetres, x forward, y right, z up. Character meshes face +y with +x to their left, attached at −94 cm and −90° yaw. Guns: origin in the palm, x along the barrel, bore at z 6.4. The generator's floor plan is in metres, x east, y south.
