# DUSTWAKE: rules for every agent

First-person extraction shooter, Unreal Engine 5, C++. Six crews of three go into the hospital of Saint Cecilia and the warehouse behind it. The feel of ARC Raiders is the benchmark. **Names, models, sounds, icons and the map are ours.**

Read this page first, then only your tier. Keep this page under 200 lines.

## Rules that do not bend

1. **Proof or the NOT-done list.** Nothing is called done because a picture looks right. Build it, run it, measure it, write the number down. A fake "done" counts as a failure.
2. **Nothing from other games.** No assets, names, silhouettes, sounds or trade dress. No licence that forbids selling (NC) or that spreads to our code (GPL, SA). No raw files from Fab, Megascans, Sonniss or Mixamo in this public repository.
3. **Every file has a line** in `Docs/ASSET_LEDGER.tsv`: source, date, licence, scale, pivot, triangles, texture, levels of detail. New asset: `python3 Docs/ledger.py`, then `python3 Docs/ledger.py --check`.
4. **The server decides**: hits, breath, loot, medicine, ways out. The client asks. No refusal without a reason in the log.
5. **Local variables must not hide class members, or constants of the file or of a namespace around it.** The Windows build treats that as an error.
6. No prone, no vehicles, no base building unless the owner says so. Money buys looks, never strength.
7. Never commit Epic's files, tokens, e-mail addresses or home folders. `python Docs/publish_check.py` is clean before every push.
8. Work on a branch. `main` always compiles. One commit per finished piece.

## Pinned versions

| What | Version | Note |
|---|---|---|
| Unreal Engine | 5.8.3, launcher build, Windows | 5.9 only to look at its editor server (MCP). Never move the project |
| Renderer | Direct3D 11, shader model 5, TAA | The target card has 4 GB. Lumen cost 200 ms a frame there, so: no Lumen, no Nanite |
| Target PC | Ryzen 5 5500, RX 6500 XT 4 GB, 16 GB | 60 frames per second at 1080p |
| Framework | Our own C++ on `ACharacter` and `AGameModeBase` | Same patterns as Lyra and GAS (server decides, tables of numbers, one verdict per shot), not the plugins |
| Movement | Our own, on `UCharacterMovementComponent` | ALS-Refactored (MIT) or Motion Matching only after a prototype with two PCs |
| Blender | 5.2 LTS when somebody needs it | Our models come from our own C++ workshop, the Forge |
| Tripo, Meshy | Not used so far | Only with a paid plan and a ledger line. Free results may not ship |

## What to read

| You work on | Read |
|---|---|
| anything | this page |
| rules, loot, balance, story | `GAME_BIBLE.md` |
| the building, entrances, ways out, light | `MAP_BIBLE.md` |
| models, textures, sounds, licences | `ASSET_MANIFEST.md`, `ART_DIRECTION.md`, `Art/Milestone1/Atelier/FORGE.md` |
| code | `TECHNICAL_ARCHITECTURE.md`, then only the files its table names |
| tests, preview, measuring | `Bench/README.md`, `TEST_RESULTS.md` |
| first day on a PC with Unreal | `HANDOFF.md` |

Do not read `Docs/History` unless you look for something old. Do not open `Bench/ue/*.h`, `CeciliaMarks.inl`, `Takes.h` or `ForgedMarks.inl` whole: search in them.

## Who writes where

One writer per folder at a time. Whoever needs a change next door asks for it.

| Folder | Owner of | Written by |
|---|---|---|
| `Source/Dustwake` | the game | hand |
| `Source/Dustwake/CeciliaMarks.inl` | positions in the building | `Art/World/Cecilia/cecilia.sh export` |
| `Source/Dustwake/Takes.h` | names of sounds | `Art/Milestone1/Sound/build.sh all` |
| `Source/Dustwake/ForgedMarks.inl`, `Bench/later.txt` | parts of guns and people | `Art/Milestone1/forged.py` |
| `Source/Dustwake/BadgeMarks.inl`, `BadgeSeats.inl` | dies of the badges, and where a badge sits | `Art/Milestone1/badges.py`, `Art/Milestone1/forged.py` |
| `Art/World` | the building, its furniture and light | hand |
| `Art/Milestone1/Atelier` | guns, people, machines | hand |
| `Art/Milestone1/Sound` | sounds | hand |
| `Bench` | tests, stand-in for Unreal, browser preview | hand |
| `Backend` | the online locker for a Nakama server. `rules.js` and `modules/` are written by tools | hand |
| `Saved`, `Supply` | results and downloads, not in Git | tools |

At most three to five agents at once, each in its own worktree. Architecture and review: the strongest model. Building: the middle one. Searching and reading logs: the small one.

**Budget per gate:** 1 million written tokens or 60 dollars, whichever comes first. Then stop, report, and let the owner decide. Save it by: scripts instead of clicking, short logs (`tail`, `cut`), cropped pictures, one question per run.

## Commands

Without Unreal, on Linux (this is where most work happens):

```bash
bash Bench/bench.sh build                 # game + tests against the stand-in
Saved/Bench/dustwake -only reach_t1 -v    # one test with its log
bash Bench/bench.sh check                 # strict: hidden names (needs pip install libclang), missing includes
bash Bench/windows.sh                     # the same with Windows sizes
bash Bench/editor/run.sh Art/World/world.py   # rehearses an import script
```

Greybox raids and team fights, and what they say:

```bash
GREY=raid SEED=1 Saved/Bench/dustwake -only greybox_record   # writes Saved/Flow/raid_1.txt
python3 Bench/flow/tape.py Saved/Flow/raid_*.txt             # numbers
python3 Bench/flow/heat.py heat.png Saved/Flow/raid_*.txt    # where people were and fell
python3 Bench/flow/film.py Saved/Flow/raid_1.txt raid.mp4    # film from above
```

The building, a gun, the sounds, the preview:

```bash
bash Art/World/Cecilia/cecilia.sh export                     # plan, furniture, lamps, marks
bash Art/Milestone1/Atelier/forge.sh arms_vigil size=1024 mesh bake paint look
bash Art/Milestone1/Sound/build.sh all
bash Bench/web/web.sh all
QUICK=1 node Bench/web/film.js Bench/web/film/fight.js try.mp4   # a film in first person, with sound
```

On the PC: `setup.ps1 -Build`, `setup.ps1 -Package`, `Art/Milestone1/make.sh code|editor|script NAME`, `Art\Milestone1\check.ps1 -Build Builds\Windows -Cases route,rescue,proof,net -Tag NAME`.

## Units

Centimetres, x forward, y right, z up. Characters face +y in their mesh. Guns: origin in the palm, barrel along x. The floor plan is in metres, x east, y south. Ranges in `Arsenal.h` are centimetres; every log line of a shot says so.

## The gates

| Gate | What has to be true | State |
|---|---|---|
| G1 | Bible, greybox raids, team fight. 45 to 60 % get out, no deaths at the start, every way out used | 62 % get out in 16 raids of computer couriers (63 % in the last 8), nobody dies at the start, machines take 33 %. Open: a little above the goal, 7.8 instead of 9 inside at minute 10, one of six ways out not used in the last 8. No people yet. `TEST_RESULTS.md`, "Greybox" |
| G2 | T1 to T7: 10 of 10 at 10, 50, 100 and 200 metres inside a gun's reach | Bench: 40 of 40, aim and reach without the gun's own scatter; the scatter has its own table (T9). Two PCs: not done |
| G3 | Movement course, noise table, breath on the server, prediction for guests | Bench, without prediction |
| G4 | Courier in parts, gear changes what one sees, readable at 50 m | Ten parts on one skeleton, four sizes of the pack and four plates that everybody sees, in the colour of the crew: seven bench tests. At 50 m the two big packs can be told apart from every side, the two small ones not. Open: coats, masks and hoods one can swap; Unreal |
| G5 | Role and time-to-kill table for every gun | Fourteen guns, the pistol COMPLINE included, table done. Bench only |
| G6 | Patrol, roller, sniper, brute, giant | All five and the Vielle: model, voice, code, bench tests. Not seen in Unreal |
| G7 | Free kit, stash, bench, trader, requests; nothing lost or doubled | Built: the lost property office trades and asks, every raid has a number and is paid once. Bench: 2,244 random deeds, nothing lost or doubled. The same locker for a server (`Backend/`, Nakama) passes against the real thing: 24 players at once, 61 tricks, eight crashes. The game does not talk to it yet |
| G8 | Dedicated server, voice, reconnect, checks | Listen server only. Whoever loses the line finds their courier again for three minutes (nine bench tests), and twenty holes a fresh reviewer found around it are closed (`trust_*`, 24 tests). No real broken line yet. Target file for a dedicated server is there, it needs an engine built from source |
| G9 | Everything in its final look and sound | Guards have their new bodies, the ways out come when called and carry the crew. The building has no hole left one could walk out of (`tight_*`). Seen in the browser preview, not in Unreal. Guards still carry the old guns, no scans on the street |
| G10 | Numbers of real raids, 60 frames on the target PC | Not measurable here |

**A report has five lines:** cost (tokens and dollars), frames per second, film, numbers, and what is NOT done.

## Traps that cost us days

- `UPROPERTY` or class changed: build **both** the game and the editor target.
- `GetPawn()` and `GetStaticMesh()` hand out wrapped pointers: write `APawn* P=`, not `auto* P=`. `FVector4` cannot be made from plain braces. `bench.sh check` finds both.
- `Listen server` controllers of the computer return true for `IsLocallyControlled()`.
- With `bUseSeparateBrakingFriction` the braking friction also works in the air.
- `TeleportTo` moves nothing if the place is taken, and says so only in its return value.
- Shaders: no `texture()` with automatic gradients inside a loop, at most 13 pictures in one material.
- Line traces hit only the front faces of triangle meshes.
- A piece of furniture moved: its room needs new light (`ROOMS=Name cecilia.sh light`).
- `District.cpp` builds the street from one random stream. Do not add or remove random calls in the middle.
- Measurements: check the time of the log before believing it.
