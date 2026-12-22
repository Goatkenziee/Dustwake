# Test results

PC for all rows: Ryzen 5 5500, 16 GB, RX 6500 XT 4 GB, Windows 11, Direct3D 11. Development builds.

## Scripted checks

| Date | Build | Check | Result |
|---|---|---|---|
| 22 Dec 2026 | M2 | route, rescue, proof, net (host and guest on one PC), without graphics | all pass, no faults, route 56.9 s |
| 22 Dec 2026 | M2 | normal start to the menu, 28 s | opens, 1.1 GB memory, no errors |
| 22 Dec 2026 | M3 | ten pictures of guns in hand and through the sights, 1920 x 1080 | pass |
| 22 Dec 2026 | M3 | `line`, `boss` | **not run** with the new enemies |
| 22 Dec 2026 | hospital | level assembled by script: 60 rooms, 2,969 pieces, 365 lights | pass |
| 22 Dec 2026 | hospital | crews, loot and enemies stand free of furniture (24 starts, 53 caches, 27 enemies) | pass |
| 22 Dec 2026 | hospital | quick light bake, half density, preview quality | finishes in 2 min 44 s with 20.5 MB of light maps and no failed materials. The lit rooms have **not** been looked at in Unreal yet |
| 22 Dec 2026 | GitHub version | leak check: no Epic files, tokens, e-mail addresses or home folders | clean |
| 22 Dec 2026 | GitHub version | fresh clone, `setup.ps1 -Build`, start | **not tested yet** |
| 22 Dec 2026 | GitHub version | game target compiles | pass. The editor target has **not** been compiled since `Site.h` was added |
| 22 Dec 2026 | GitHub version's program with M3's packaged content (*) | rescue, proof, net | pass |
| 22 Dec 2026 | same (*) | route | **1 fail, 1 pass**. The scripted courier stands still under fire at the lift for ten seconds, so it sometimes dies. M3's own program passed beside it |
| 22 Dec 2026 | GitHub version | fresh packaging (`setup.ps1 -Package`) | **not tested yet** |

(*) Started with `-DisablePlugins=AndroidFileServer`, because the older package still asks for that plugin. A fresh package does not need it.

## Frame times at 1920 x 1080, street map (milliseconds, lower is better)

| View | Before M1 | M1 |
|---|---|---|
| Approach | 23.9 | 25.3 |
| Perimeter | 10.5 | 11.8 |
| Horizon | 7.2 | 11.8 |
| Skyline | 12.9 | 14.5 |
| Interior | 17.5 | 18.8 |
| Choir | 11.9 | 14.9 |
| Host | 17.6 | 21.8 |

M3 gun close-ups took 40 to 45 ms, but another copy of the game was open, so that is not a fair number. The target is 16.7 ms. **The street does not reach it yet.** Lumen measured about 200 ms and is not used.

The hospital has not been measured yet.
