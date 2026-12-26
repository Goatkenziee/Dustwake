# Bench: the game without Unreal

`Bench` lets anybody check a change to `Source/Dustwake` on a machine that has no Unreal: a laptop, a cloud session, a Linux server.
It needs `clang++` (17 or newer), `make` and `python3`, and nothing from Epic. The headers in `Bench/ue` are our own stand-ins for the part of
the engine that Dustwake uses. They were written for this project and hold no engine code.

```bash
bash Bench/bench.sh check          # compile every file twice, as the game and as the editor, check the includes and look for hidden names
bash Bench/windows.sh              # once more with the sizes of Windows (a long is 4 bytes) and every warning
bash Bench/bench.sh build          # build the game as a program
bash Bench/bench.sh run            # play every test raid (485)
bash Bench/bench.sh run street -v  # only the tests with "street" in the name, with the game's own log
```

What it finds:

- errors the Windows compiler would stop at: wrong types, a local name hiding a member, `%s` without a star, whole numbers mixed into `FMath::Max`;
- mistakes Unreal's header tool would refuse: a remote call without `Reliable`, a replicated field that nobody registers;
- a missing `#include` (the project builds without unity files, so each file needs its own);
- mistakes in play: the tests spawn the real game mode, couriers, machines and loot, and walk, shoot and loot in real collision, on the street and in the hospital.

What it cannot tell you: how fast the game runs in Unreal, whether an asset really imports, and whether the engine agrees with
the stand-in in some corner. A change is only finished when it has also been built and played with Unreal.

- `headers.txt` lists the engine headers the game may include. Add one only when it is certain that it exists in 5.8.
- `later.txt` lists assets the code asks for that are made on the PC and are not in Git.
- `uht.py` does what the header tool does, `includes.py` checks the includes.
- `hides.py` finds local names that hide a name of the file or of any namespace around it (C4459 on Windows). clang and gcc only look at the innermost one. Needs `pip install libclang`; without it the check says that it was skipped.
- The stand-in is as strict as the engine where it hurts: `GetPawn()` and `GetStaticMesh()` return wrapped pointers (so `auto*` does not fit), and a vector of four numbers cannot be made from plain braces.
- `hospital.py` turns the level into collision for the tests. Run it after every `cecilia.sh export`. The walk map is measured once and kept in `Saved/Bench/walk`.

## Tests

One file per subject in `Bench/tests`. `stage.h` sets a raid up:

```cpp
TEST(a_name){Stage::Raid R(NM_ListenServer,true);auto* P=R.Join(true);R.Run(.6);P->Pick(0);R.Run(1);
    R.Press(P,EKeys::X);R.Run(.2);EXPECT(R.Man(0)->ChainKind!=0);}
```

The start options are those of the game: `?Bots=1`, `?Muster=11`, `?Gate=0`, `?Guns=1`, `?Vielle=1`. Without them a test raid has no couriers of the computer and no waiting line.
`reach.cpp` is the damage test at 10, 50, 100 and 200 metres. `soak.cpp` plays whole raids (`SOAK=1200` for the full time).

## Rehearsing the import

`Bench/editor/unreal.py` stands in for the editor's Python. It checks every property and wire of a material and compiles the finished shader code with Microsoft's two compilers (through `wine`, if they are there).

```bash
bash Bench/editor/run.sh Art/World/world.py
SETS="vigil harrow" bash Bench/editor/run.sh Art/Milestone1/forge.py
```

A good end reads `WORLD complete`. Read the line `missing` as well.

## The browser preview

`Bench/web` compiles the same game code to WebAssembly and draws it with a small renderer of its own (WebGL 2). It is a preview, not Unreal: the shaders are written after those of the game, the sound mixer is the game's own.

```bash
EMSDK=/path/to/emsdk JOBS=4 bash Bench/web/web.sh all      # code, data, walk map, page
EMSDK=/path/to/emsdk JOBS=4 bash Bench/web/web.sh code     # after a change in Source
python3 Bench/web/sounds.py                                # after a new sound bank
python3 Bench/web/pack.py forge                            # after a new gun
```

The result lies in `Saved/Web/page` and can be served by any web server. `node Bench/web/ear.js` listens to it in a headless browser and measures loudness and dropouts.

## Films of the game

`Bench/web/film.js` opens the page without a screen, steps the game one sixtieth of a second at a time, takes a picture every second step and asks the game's own mixer for exactly the sound that belongs to it. So a film runs smoothly and in time, however slowly the pictures are drawn.

```bash
QUICK=1 node Bench/web/film.js Bench/web/film/fight.js try.mp4     # rehearsal: small, ten pictures a second
node Bench/web/film.js Bench/web/film/fight.js fight.mp4           # 1280 x 720, thirty a second, about two seconds of work per picture without a graphics card
```

A scene is a list of wishes for a scripted player (`act.js`): where to look, where to walk, when to pull the trigger. They go through the same keys and the same mouse a player has. What the machines do about it is up to them. A film made this way shows the real rules, movements and sounds, drawn by the preview. It is not a film of Unreal, and nobody is playing.
