# Handoff for the developer

You need about 20 minutes: 10 for `setup.ps1 -Build` and 10 to read this page. Then pick the first item under "What to do next".

## The goal in four lines

A top-quality extraction shooter with its own style: realistic weapons with one signature design each, a dystopian hospital and a giant automated warehouse, horror-film sound, machines that hunt you. Six crews of three or four load in, loot, and get out. Players build communities, each with one badge that its founder hands out. Open-microphone proximity voice. The owner rejects anything that looks cheap or toy-like, so a smaller amount of excellent work beats a lot of average work.

## What works today

| Part | State |
|---|---|
| Street map `/Game/Choir` | Playable: loot, six contracts, two lifts, boss, money and stash that persist |
| Local network game | Host and guest join and play (tested on one PC). No online service |
| Seven guns | New models, recoil, spread, falloff, reloads. See `Source/Dustwake/Arsenal.h` |
| Four enemy types | Host, Stoker, Carillon (walking bell), Bellmother. Two of them have a full attack set |
| First and third person | Both; **V** switches |
| Scripted tests | Seven, see "Test" below |

## What is half done

| Part | State | Where |
|---|---|---|
| Hospital and warehouse map | 60 rooms, 2,969 pieces and 365 lights are assembled into `/Game/Cecilia/Cecilia` by script. Light bake, navigation and performance are open. The game code gets its positions from `CeciliaMarks.inl` | `Art/World`, `Source/Dustwake/Site.h` |
| Gun surfaces ("Forge") | Pipeline that sculpts, unwraps, bakes and paints 4K textures. First gun: OXIDE | `Art/Milestone1/Atelier/forge*` |
| The Vielle, a horror hunter | Model and skeleton in progress | `Art/Milestone1/Atelier/vielle*` |
| New sounds | Real gun recordings cut into a new bank, not yet wired into the mixer | `Art/Milestone1/Sound`, `Source/Dustwake/Takes.h` |

## What is only planned

Chain hook with red voltage, six crews with computer-controlled couriers, badges, open microphone, online play for strangers, motion-matched movement. Design in [GAME_DESIGN_DOCUMENT.md](GAME_DESIGN_DOCUMENT.md), order in [DEVELOPMENT_ROADMAP.md](DEVELOPMENT_ROADMAP.md).

## Where things are

| Folder | Content |
|---|---|
| `Source/Dustwake` | The whole game, one C++ module, about 8,400 lines. Map in [TECHNICAL_ARCHITECTURE.md](TECHNICAL_ARCHITECTURE.md) |
| `Content/Relay`, `Content/World` | Unreal assets of the street, characters, guns and materials |
| `Content/Cecilia` | Written by script. **Not in the repository yet**: it is rebuilt often and would eat the storage. See "Rebuild the hospital" |
| `Content/FieldTakes`, `Content/Performances`, `Content/Wardrobe` | Raw sound banks and models the game loads itself. They ship as loose files |
| `Art/World` | Generator for the hospital: floor plan, walls, furniture, lamps, Unreal importer |
| `Art/Milestone1` | Our modelling workshop (C++), Unreal import scripts, materials, build and test scripts |
| `Art/<other names>` | Editable sources of the earlier milestones |
| `Docs/History` | Notes of earlier milestones. Useful for background, partly outdated |

## Build

- **In the editor:** `setup.ps1 -Build`, open `Dustwake.uproject`.
- **Playable build:** `setup.ps1 -Package`, result in `Builds\Windows`.
- **Fast loop from Git Bash:** `Art/Milestone1/make.sh code` compiles the game, `cook M4` packages into `Builds/M4`, `exe M4` swaps only the program, `editor` compiles the editor module. Set `JOBS=8` if your PC has the memory. The commands are explained at the top of each function.
- After changing a class or a `UPROPERTY`, compile **both** the game and the editor target, otherwise the cook uses old code.

## Test

```powershell
powershell -ExecutionPolicy Bypass -File Art\Milestone1\check.ps1 -Build 'Builds\M3\Windows' -Cases route,rescue,proof,net -Tag mine
```

`route` plays a complete raid, `rescue` frees a mind, `proof` loses one on purpose, `net` runs a host and a guest. They need no graphics and take about a minute side by side. `line`, `boss` and `plates` render and measure frame times; close other games first.

## Rebuild the hospital

Only needed when you change the building, or to get `Content/Cecilia` at all.

1. `setup.ps1 -Scans` (2 GB, free scans from Poly Haven), Python 3 with `pip install pillow`, and Git Bash.
2. `python Art/World/scans.py`, `python Art/World/surfaces.py`, then `Art/World/Kit/kit.sh NAME` for each `.cpp` in that folder that makes pieces.
3. `Art/World/Cecilia/cecilia.sh export` writes the level description, the game's position table and prints every room, door or piece that does not fit.
4. `STAGES=tex,mat,mesh,map Art/Milestone1/make.sh world` writes `/Game/Cecilia`.
5. `Art/Milestone1/make.sh bake Preview` bakes the light. `cecilia.sh look throat` draws a room in 30 seconds without Unreal, which is the quickest way to judge a change.

## What to do next

Good first tasks, each on its own:

1. **Menu entry is wired wrong.** MULTIPLAYER / CONTROLS opens the Audio Studio, so nobody can reach the host page or revive a teammate (`Pilot.cpp` `Pick`, `Display.cpp` `Lobby`, `Recovery.cpp`). Small and important.
2. **Unreadable save wipes the profile** (`Pilot.cpp`, `Commit` and the load in `BeginPlay`): keep a backup and never overwrite a file that failed to load.
3. **Loot inside a lift circle cannot be picked up** (`Runner.cpp`, `DoInteract`).
4. **The hook can climb the outer wall** (`Reel.inl`, `PickPoint`).
5. **See-through sights:** `make.sh script lens`, then cook. Until then the round sights are black glass in first person.

After that follow [DEVELOPMENT_ROADMAP.md](DEVELOPMENT_ROADMAP.md).

## Working rules

- **Never commit Epic's files.** `Content/Characters/Mannequins` and `Content/Variant_Combat` come out of your engine through `setup.ps1` and are ignored by Git. The same goes for anything from Fab: check the licence before it enters a public repository.
- **Every new asset gets a line** in [ASSET_MANIFEST.md](ASSET_MANIFEST.md): source, author, licence. Attribution assets also go into `CREDITS.txt`, which ships with the game.
- **Storage:** GitHub includes 10 GB of large-file storage and 10 GB of download a month. Every changed `.uasset` counts again in full, so commit binary files when they are finished, not at every step.
- **Say what was tested.** A result belongs into [TEST_RESULTS.md](TEST_RESULTS.md) with build, date and PC. Screenshots alone are not proof of quality.
- Work on a branch, open a pull request, keep `main` compiling.

## Things that cost us time

- The project runs on **Direct3D 11 with screen-space lighting**. Lumen took about 200 ms per frame on the owner's RX 6500 XT. The new map uses baked light instead.
- The street is generated at runtime from one random stream with a fixed seed (`District.cpp`). One extra random call moves everything after it, including loot and enemies.
- Characters and guns are not made in Blender. They are C++ programs in `Art/Milestone1/Atelier` that sculpt, reduce, skin and export. `build.sh NAME` runs one, `view.sh NAME` shows it, `make.sh script cast` imports it.
- Unreal's Python reports success for shaders that do not compile. Look at the cook log for `Failed to compile Material`.
- Windows shrinks a test window that does not fit the screen. `check.ps1` forces and verifies the size; timings from other tools may be for a smaller picture.
- Local names that hide a class member are compile errors in this project.
