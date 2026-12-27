# Handoff for the developer

You need about half an hour: 10 minutes to read this page, the rest for the first build. Then start with "The very first thing".

## The goal in four lines

A top-quality extraction shooter with its own style: realistic weapons with one signature design each, a dystopian hospital and a giant warehouse, horror-film sound, machines that hunt you. Six crews of three load in, loot, and get out. Players build communities, each with one badge that its founder hands out.

## The very first thing

**Build it and repair what breaks.** The branch `claude/hospital-chain-crews` was written for five days in a cloud session that has no Unreal. The newest `main` is merged into it. It compiles there against a stand-in for the engine, with strict warnings and a second compiler set to Windows sizes, and its 520 tests are in [TEST_RESULTS.md](TEST_RESULTS.md). Epic's own compiler and editor have not seen it.

```powershell
powershell -ExecutionPolicy Bypass -File setup.ps1 -Build
```

Send every fix back as its own commit, so the stand-in can learn from it (`Bench/ue/*.h` is where the engine is imitated).

## What works

"Bench" means: proven by tests that play the real game code without Unreal, and visible in the browser preview. Not yet proven in Unreal.

| Part | State |
|---|---|
| Street map `/Game/Choir`, local network game, scripted tests | Works in Unreal (22 December), before this branch |
| Hospital and warehouse, 60 rooms, own light | Bench. Import script rehearsed |
| Raid with six crews, computer couriers, guards, the Vielle | Bench |
| Fourteen guns, armoury, shooting range | Bench |
| Live chain: pull, hang, grab, hurl | Bench |
| Movement, breath, weight, falls, noise | Bench |
| Health, plate, medicine, going down | Bench |
| Story in twelve letters | Bench |
| Quiet way out with a key, sewn-in pocket, peace bell | Bench |
| Ways out that come when called and carry the crew | Bench and browser preview |
| Finding one's own courier again after a lost line | Bench |
| Real fire, green flares, dust in the lamp's beam | Bench and browser preview. `M_Flame` is made by `Art/Milestone1/forge.py`; if the editor refuses it, the game keeps its older flames |
| Locker, lost property office, book of raids | Bench. Lies on the player's own PC |
| Posts and badges: founding, wearing, losing, bringing back | Bench and browser preview. `M_Badge` is made by `Art/Milestone1/forge.py` |
| The same locker on a server (`Backend/`) | Tested against a real Nakama with a real database. The game does not talk to it yet |
| Sound: 833 takes, rooms, walls, doors | Bench, judged by measurements only |

## What is missing

Open microphone, online play for strangers, prediction for joining players, doors that move, a courier whose clothes can be changed piece by piece, new guns for the guards. Details in [PROJECT_STATE.md](PROJECT_STATE.md), order in [DEVELOPMENT_ROADMAP.md](DEVELOPMENT_ROADMAP.md).

## Where things are

| Folder | Content |
|---|---|
| `Source/Dustwake` | The whole game, one C++ module, about 20,500 lines. Map in [TECHNICAL_ARCHITECTURE.md](TECHNICAL_ARCHITECTURE.md) |
| `Bench` | Compiles, tests and rehearses the game without Unreal, builds the browser preview and records films of it. See [Bench/README.md](Bench/README.md) |
| `Backend` | The online locker for a Nakama server. See [Backend/README.md](Backend/README.md) |
| `Art/Milestone1/Atelier` | Guns, people and machines as C++ programs that sculpt, unwrap, bake and paint. `FORGE.md` explains it |
| `Art/Milestone1/Sound` | The sound foundry: cuts recordings, builds the bank |
| `Art/World` | The hospital: floor plan, furniture, lamps, light, Unreal importer |
| `Package` | What the owner downloads: two archives, one double-click |
| `Content/Relay`, `Content/World` | Unreal assets |
| `Content/Cecilia` | Written by script, not in the repository. See "Rebuild the hospital" |
| `Content/FieldTakes`, `Content/Performances`, `Content/Wardrobe`, `Content/Light` | Files the game loads itself. They ship as loose files |
| `Docs/SERVICES.md` | What online play needs and costs |
| `Docs/History` | Notes of earlier milestones, partly outdated |

## Files that are not in Git

They are large and can be made again. The owner's two downloads contain all of them.

| File | Made by |
|---|---|
| `Content/FieldTakes/Foundry.dwr` (sounds, 60 MB) | `bash Art/Milestone1/Sound/build.sh all` |
| `Content/Light/Cecilia.dwl` (light for moving things, 6 MB) | `cecilia.sh light`, then `python Art/World/light.py` |
| `Saved/Forge/<set>` (surfaces, about 30 MB each) | `forge.sh PROGRAM size=4096 mesh bake paint` |
| `Saved/World` (hospital, 500 MB) | See "Rebuild the hospital" |
| `Supply` (free scans, bodies, recordings, 2.4 GB) | `python Art/World/supply.py mirror`, `person.py`, `takes.py` |

Without them the game still starts: it falls back to the older sounds, guns and bodies.

## Build

- **In the editor:** `setup.ps1 -Build`, open `Dustwake.uproject`.
- **Playable build:** `setup.ps1 -Package`, result in `Builds\Windows`. It also imports the forged guns and the hospital if their files are there, and packs the street alone if the hospital fails.
- **Fast loop from Git Bash:** `Art/Milestone1/make.sh code` compiles the game, `cook M4` packages into `Builds/M4`, `exe M4` swaps only the program, `editor` compiles the editor module.
- After changing a class or a `UPROPERTY`, compile **both** the game and the editor target, otherwise the cook uses old code.

## Test

Without Unreal, on Linux or in WSL with clang (a few minutes):

```bash
bash Bench/bench.sh check
bash Bench/bench.sh build
bash Bench/bench.sh run
```

With a finished build on the PC:

```powershell
powershell -ExecutionPolicy Bypass -File Art\Milestone1\check.ps1 -Build 'Builds\Windows' -Cases route,rescue,proof,net -Tag mine
```

`route` plays a complete raid, `rescue` frees a mind, `proof` loses one on purpose, `net` runs a host and a guest. They need no graphics and take about a minute side by side. `line`, `boss` and `plates` render and measure frame times; close other games first.

## Rebuild the hospital

Only needed when you change the building.

1. `python Art/World/supply.py mirror` (2 GB of free scans), Python 3 with Pillow and NumPy, Bash and a C++20 compiler.
2. `python Art/World/scans.py`, `python Art/World/surfaces.py`, `python Art/World/outside.py`, then `Art/World/Kit/kit.sh NAME` for each `.cpp` in that folder that makes pieces.
3. `Art/World/Cecilia/cecilia.sh export` writes the level and the game's position table, and prints every room, door or piece that does not fit.
4. `SPP=14 THREADS=4 Art/World/Cecilia/cecilia.sh light` calculates the light (hours; `ROOMS=Bay,Dock` for single rooms), `python Art/World/light.py` packs it.
5. `python Art/World/pictures.py`, then `make.sh script` with `Art/World/world.py` writes `/Game/Cecilia`. `bash Bench/editor/run.sh Art/World/world.py` rehearses that without Unreal in half a minute.

`cecilia.sh look throat` draws a room in 30 seconds without Unreal, which is the quickest way to judge a change.

## Working rules

- **Never commit Epic's files.** `Content/Characters/Mannequins` and `Content/Variant_Combat` come out of your engine through `setup.ps1` and are ignored by Git. The same goes for anything from Fab: check the licence before it enters a public repository.
- **Every new asset gets a line** in [ASSET_MANIFEST.md](ASSET_MANIFEST.md): source, author, licence. Attribution assets also go into `CREDITS.txt`, which ships with the game. Nothing from other games, nothing non-commercial.
- **Storage:** GitHub includes 10 GB of large-file storage and 10 GB of download a month. Every changed `.uasset` counts again in full, so commit binary files when they are finished, not at every step.
- **Say what was tested.** A result belongs into [TEST_RESULTS.md](TEST_RESULTS.md) with build, date and PC. Screenshots alone are not proof of quality.
- Work on a branch, open a pull request, keep `main` compiling. `python Docs/publish_check.py` must be clean before every push.

## Things that cost us time

- The project runs on **Direct3D 11 with screen-space lighting**. Lumen took about 200 ms per frame on the owner's RX 6500 XT. The hospital carries its own calculated light inside its materials; there is nothing to bake in Unreal.
- The street is generated at runtime from one random stream with a fixed seed (`District.cpp`). One extra random call moves everything after it, including loot and enemies.
- Characters and guns are not made in Blender. See `Art/Milestone1/Atelier/FORGE.md`.
- Unreal's Python reports success for shaders that do not compile. Look at the cook log for `Failed to compile Material`.
- Microsoft's shader compiler unrolls loops with texture reads. No `texture()` with automatic gradients inside a loop.
- Windows shrinks a test window that does not fit the screen. `check.ps1` forces and verifies the size; timings from other tools may be for a smaller picture.
- Local names that hide a class member are compile errors in this project. `ARunner` has hundreds of members: search first.
