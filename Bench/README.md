# Bench: the game without Unreal

`Bench` lets anybody check a change to `Source/Dustwake` on a machine that has no Unreal: a laptop, a cloud session, a Linux server.
It needs `clang++` (17 or newer), `make` and `python3`, and nothing from Epic. The headers in `Bench/ue` are our own stand-ins for the part of
the engine that Dustwake uses. They were written for this project and hold no engine code.

```bash
bash Bench/bench.sh check          # compile every file twice, as the game and as the editor, and check the includes
bash Bench/bench.sh run            # build the game as a program and play every test raid
bash Bench/bench.sh run street -v  # only the tests with "street" in the name, with the game's own log
```

What it finds:

- errors the Windows compiler would stop at: wrong types, a local name hiding a member, `%s` without a star, whole numbers mixed into `FMath::Max`;
- mistakes Unreal's header tool would refuse: a remote call without `Reliable`, a replicated field that nobody registers;
- a missing `#include` (the project builds without unity files, so each file needs its own);
- mistakes in play: the tests spawn the real game mode, couriers, machines and loot, and walk, shoot and loot in real collision.

What it cannot tell you: how anything looks, how it sounds, how fast it runs, whether an asset imports, and whether the engine agrees with
the stand-in in some corner. A change is only finished when it has also been built and played with Unreal.

- `headers.txt` lists the engine headers the game may include. Add one only when it is certain that it exists in 5.8.
- `later.txt` lists assets the code asks for that are made on the PC and are not in Git.
- `uht.py` does what the header tool does, `includes.py` checks the includes.
