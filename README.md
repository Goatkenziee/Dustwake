# DUSTWAKE

A first-person extraction shooter in Unreal Engine 5.8, made with C++ and our own asset tools. Crews go into the abandoned hospital of Saint Cecilia and the giant warehouse behind it, find people whose minds are kept in jars, and try to get out with them.

**State: in development.** The older street map plays in Unreal, alone or on a local network. The hospital with its six crews, fourteen guns, the live chain and the story runs on our own test bench and in a browser preview; its first build in Unreal is the next step. [HANDOFF.md](HANDOFF.md) says exactly what works, what is half done and what comes next.

| | |
|---|---|
| ![The hospital's main corridor, preview](Docs/throat.jpg) | ![The entrance hall, preview](Docs/admissions.jpg) |
| Main corridor, browser preview | Entrance hall, browser preview |

All eighteen important places: [Docs/places.jpg](Docs/places.jpg), described in [MAP_BIBLE.md](MAP_BIBLE.md).

## Start in five steps (Windows)

1. Install **Unreal Engine 5.8** from the Epic Games Launcher, with the option *Templates and Feature Packs* ticked.
2. Install **Visual Studio 2022** or its Build Tools with *Desktop development with C++* and a Windows SDK, plus **Git** and **Git LFS**.
3. Clone into a short folder:
   ```powershell
   git lfs install
   git clone https://github.com/Goatkenziee/Dustwake.git C:\Dustwake
   ```
4. Run the setup. It copies Epic's own template files out of your engine (they may not be published here) and compiles the editor:
   ```powershell
   powershell -ExecutionPolicy Bypass -File C:\Dustwake\setup.ps1 -Build
   ```
5. Open `C:\Dustwake\Dustwake.uproject` and press **Play**. For a build you can hand to somebody: `setup.ps1 -Package`.

## Documents

| File | What it answers |
|---|---|
| [HANDOFF.md](HANDOFF.md) | **Read first.** Where everything is, how to work, what to do next |
| [PROJECT_STATE.md](PROJECT_STATE.md) | What was done last and what is open right now |
| [GAME_BIBLE.md](GAME_BIBLE.md) | What the game is and why anybody plays it |
| [ART_DIRECTION.md](ART_DIRECTION.md) | How it should look, the guns, the machines |
| [MAP_BIBLE.md](MAP_BIBLE.md) | The hospital and the warehouse, room by room |
| [TECHNICAL_ARCHITECTURE.md](TECHNICAL_ARCHITECTURE.md) | How the code and the asset tools fit together |
| [DEVELOPMENT_ROADMAP.md](DEVELOPMENT_ROADMAP.md) | Order of work, known defects |
| [TEST_RESULTS.md](TEST_RESULTS.md) | What was measured, on which build |
| [ASSET_MANIFEST.md](ASSET_MANIFEST.md), [CREDITS.txt](CREDITS.txt) | Where every asset comes from and its licence |
| [CHANGELOG.md](CHANGELOG.md) | What changed |
| [Bench/README.md](Bench/README.md) | How to test the game without Unreal |
| [Docs/SERVICES.md](Docs/SERVICES.md) | What online play needs and costs |

## Rights

The game's own code, models, sounds and texts belong to the owner of this repository; publishing them here does not license them to anybody. Third-party material keeps its own licence, see [ASSET_MANIFEST.md](ASSET_MANIFEST.md). Dustwake uses Unreal Engine. Unreal is a trademark or registered trademark of Epic Games, Inc. in the United States of America and elsewhere.
