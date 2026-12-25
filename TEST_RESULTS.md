# Test results

**Read this first.** Everything under "Bench" was measured with our own stand-in for Unreal (`Bench/`, no graphics, simulated network). It runs the real game code against real collision, so it proves the rules of the game. It does **not** prove that Unreal agrees, how the game looks, how it sounds or how fast it is. The version of 25 December has **not been compiled or started in Unreal yet**.

## Bench, 25 December 2026

366 tests, about four minutes on four cores: `bash Bench/bench.sh run`. The rows below are what they print.

### Damage at a distance

What was wrong: a round was checked against the place where the target *had been*, falloff and shield and rounding ate the rest, bursts climbed off their target, and the body one saw was not the body that was hit. Every shot now writes its whole life into the log (`LogWeaponDamage`: fired, passed or rejected with a reason, flown, met, damage before and after).

| Test | Result |
|---|---|
| T1 alone, ten rounds at the chest and ten at the head, 10 / 50 / 100 / 200 m | 10 of 10 everywhere inside a gun's reach, 0 of 10 beyond it, on purpose. Reach: VESPERS 60 m, LITANY 55, RIPSAW-9 120, RUSH-9 160, all others 240 to 250 |
| T2 server and two people | 10 of 10 |
| T3 with 150 ms more delay | 10 of 10 |
| T4 target walks, runs, both move | 10 of 10 |
| T5 life of a round | Ends at its reach, within a frame of the due time |
| T6 damage is the table | 89 rounds compared with a table written by hand, 0 wrong |
| T7 one metre before and behind the end of the reach | 10 of 10, 0 of 10 |

The head shots were fired with the gun's own scatter taken out: at 200 m that alone is wider than a head, and the test asks about aim and reach. T2 to T4 play the network here, not over a real line.

Time until somebody with the light plate is down, every round a hit at the body, and rounds needed:

| Gun | 10 m | 25 m | 50 m | 75 m |
|---|---|---|---|---|
| TIMMY II | 1.47 s, 16 | 1.48 | 1.53 | 1.97 |
| WREN | 1.45 s, 21 | 1.47 | 1.57 | 4.17 |
| RUSH-9 | 1.52 s, 30 | 1.52 | 4.12 | not with two magazines |
| CINDER | 1.62 s, 13 | 1.62 | 1.65 | 1.75 |
| KNELL | 2.15 s, 3 | 2.15 | 2.15 | 2.18 |
| OXIDE | 1.52 s, 7 | 1.52 | 1.55 | 1.58 |
| RIPSAW-9 | 1.17 s, 20 | not with two magazines | | |
| TOCSIN | 1.65 s, 10 | 1.65 | 1.68 | 1.70 |
| VESPERS | 1.52 s, 3 | not with one tube | | |
| LITANY | 2.02 s, 6 | not with one drum | | |
| PRISM | 2.21 s, 3 (open) | | 3.17 s, 3 (line) | |
| VIGIL | 2.02 s, 4 | 2.02 | 2.05 | 2.72 |
| HARROW | 1.47 s, 14 | 1.47 | 1.62 | 1.87 |

### The chain

| Test | Result |
|---|---|
| 88 throws at whatever was in front, from random places of the whole building | 66 pulled the courier (7 m on average), 15 pulled something here, 4 ended after a step at something tall, 3 found no way (a corner between fence and pier, inside a belt frame). Never stuck, never lost |
| Loose things | 439 pieces of 45 kinds can be torn out, held and hurled. 110 random throws, none lost |
| Hurled at a guard | School chair 84 points, crate 121, barrel 127, trolley bed 115 |
| Held crate as a shield | Stops nine rifle rounds, then breaks |
| Hanging, X held | Three seconds without moving, 8 breath a second, the gun works with one hand |

### Movement

Sprint 636 cm/s for 10 s, walk 414, crouch 163; with the gun on the back 668; with 26 kg 538. A course of 45 m with rail, slide, crate and drop: 8.9 s.

| Doing | Heard up to | | Falling | Costs | With a roll |
|---|---|---|---|---|---|
| Creeping | 1.5 m | | 3.5 m | 0 | 0 |
| Walking | 6.4 m | | 4.8 m | 11 | 3 |
| Running | 25 m | | 5.4 m | 21 | 6 |
| Jump and landing | 8.4 m | | 6.5 m | 45 | 13 |
| Slide | 11.8 m | | 8.0 m | 87 | 26 |
| Roll | 12.9 m | | 9.5 m | down | |
| Over a rail, up a crate | 11 to 12 m | | | | |
| The chain | 17.7 m | | | | |

### Healing

| | Hands busy | Gives | Heard |
|---|---|---|---|
| Black strip | 1.6 s | 20 health in 4 s | 4.2 m |
| Black dressing | 2.1 s | 35 in 6 s | 5.2 m |
| Field dressing | 2.8 s | 50 in 8 s | 6.1 m |
| Red stim | 0.9 s | 40 at once and all breath | 7.6 m |
| Spray | up to 7.5 s | 12 a second, for oneself or a friend | 9.8 m |
| Plate cell | 1.5 s | 50 plate in 5 s, a hit ends it | 6.9 m |
| Heart spike | 1.6 s | raises somebody with 50 health | 14 m |

Down: 30 seconds to bleed, then 20, then 12. Stopping the blood 1.6 s, raising by hand 5 s with 30 health.

### Raids and rules

| Test | Result |
|---|---|
| Six crews in the line-up at every gate and corner | Every crew complete in the picture, both mates ready |
| First minute of a raid, for somebody who stays where the crew set off | Nobody loses health at any of the six gates, the first shot nearby falls after 18 seconds at the earliest |
| Lifts | Open until the end; the screen says what is true at every minute |
| Armoury, 2,000 random clicks | Nothing lost, nothing doubled |
| Story | All twelve letters can be played from the first to the last |

### Greybox: whole raids with computer couriers

Eighteen couriers of the computer play for eighteen people, six crews of three, on the bare building, with no protection for anybody. Eight raids with fixed seeds for every step. **They are not people**: they show where the map is broken, not whether it is fun. How to repeat it: `CLAUDE.md`, "Commands".

| | The first map | Now | Goal |
|---|---|---|---|
| Get out alive | 21 % | 47 % | 45 to 60 % |
| Dead within 90 seconds at their own gate | 0 | 0 | under 2 % |
| Typical death | 7:15 | 8:21 | 8:00 or later |
| Typical way out | not noted | 8:53 | |
| First shots between two crews | 2:58 | 3:01 | 2:30 to 5:00 |
| Killed by couriers / by machines | 24 / 33 | 42 / 34 (45 % machines) | machines 30 to 45 % |
| Fights a raid, how long, how far | 5, 60 s, 11 m | 8, 30 s, 12 m | |
| A third crew joins a fight | 35 % | 50 % | |
| Waiting beside a way out | 3 % of the time | 2.8 % of the time | under 5 % |
| Inside at minute 5, 7, 10, 14 | not noted | 17.4, 14.6, 6.4, 2.8 | 9 or more at minute 10 |
| Worth of what one brings home | not noted | 938 scrip | |

(The first map: four raids. Now: eight.) Two results closer than about ten points can be the same: crews live and die together, and eight raids are only 48 crews.

**Not reached:** nine people inside at minute 10 (6.4), no way out with more than half of all exits (ropeway 57 %).

By gate: Ward 3 13 of 24, Bay 12, Coal yard 12, Dock 11, Ramp 10, Chapel 10.

By way out: ropeway 39, goods lift 12, coal hoist 11, hatches 6, paternoster 0. In seven of the eight raids the dice opened the ropeway and the goods lift first; where the other pair opened first (steps 7 and 8, ten raids) the paternoster was used 22 times.

Machines: stoker 13, Vielle 9, host 7, carillon 5, the two new ones nobody.

Never entered by anybody: Cells 3, 4, 5, 8 and 10, five of 60 rooms.

What each step changed, eight raids each (the first two: four and six):

| Step | What was changed | Get out | Typical death |
|---|---|---|---|
| 0 | Two lifts, one of them asleep until minute 11 | 21 % | 7:15 |
| 1 | Four loud ways out that wake in pairs, slower reinforcements, bigger packs | 29 % | 5:50 |
| 2 | Crews that are losing run away | 54 % | 7:27 |
| 3 | 26 minutes instead of 20, bells warn before the end | 50 % | 6:39 |
| 4 | Crews share what they find, stay in their own corner for five minutes, search slowly and loudly | 51 % | 7:55 |
| 5 | Crews stay for more than the first full pack | 33 % | 8:20 |
| 6 | The two most careful crews of six may go home when they are full | 39 % | 8:02 |
| 7 | KETTLE and DIAPASON | 41 % | 8:07 |
| 8 | A case in every open cell, two cells that could not be reached opened up | 39 % | 8:41 |
| 9 | The sixth entrance moved from the cells to the south side of the warehouse | 47 % | 8:21 |

The entrance in Cell 7 was unfair: over 32 raids 18 % of its crews came out, against 34 to 52 % from the other five. From the ramp that replaced it 10 of 24 came out.

### Hospital for Unreal, rehearsed

`Bench/editor/run.sh` runs the import scripts against a stand-in of the editor and compiles every shader with both Microsoft compilers: 60 rooms, 3,854 pieces, 392 textures, 312 meshes, nothing missing. **Not Unreal.**

## Browser preview

A small renderer of our own draws the same game code in a browser. Checked with a headless browser **without a graphics card**: starts, walks, turns, pauses, no error, sound without gaps. Speed on a real card is not measured by us.

## Unreal, 22 December 2026

PC for all rows: Ryzen 5 5500, 16 GB, RX 6500 XT 4 GB, Windows 11, Direct3D 11. Development builds of the older street map.

| Build | Check | Result |
|---|---|---|
| M2 | route, rescue, proof, net (host and guest on one PC), without graphics | all pass, no faults, route 56.9 s |
| M2 | normal start to the menu, 28 s | opens, 1.1 GB memory, no errors |
| M3 | ten pictures of guns in hand and through the sights, 1920 x 1080 | pass |
| M3 | `line`, `boss` | **not run** with the new enemies |
| hospital, first version | level assembled by script: 60 rooms, 2,969 pieces, 365 lights | pass |
| GitHub version | leak check: no Epic files, tokens, e-mail addresses or home folders | clean |
| GitHub version | game target compiles | pass. The editor target has **not** been compiled since `Site.h` was added |
| GitHub version's program with M3's content | rescue, proof, net | pass |
| same | route | 1 fail, 1 pass: the scripted courier sometimes dies at the lift |

Frame times at 1920 x 1080, street map (milliseconds, lower is better):

| View | Before M1 | M1 |
|---|---|---|
| Approach | 23.9 | 25.3 |
| Perimeter | 10.5 | 11.8 |
| Horizon | 7.2 | 11.8 |
| Skyline | 12.9 | 14.5 |
| Interior | 17.5 | 18.8 |
| Choir | 11.9 | 14.9 |
| Host | 17.6 | 21.8 |

The target is 16.7 ms. **The street did not reach it.** Lumen measured about 200 ms and is not used. The hospital has not been measured. The game now writes one line every 20 seconds into its log (`PACE fps=… middle=… worst=…`), and `play_new.ps1` copies these lines into its report.

## Still to be tested

Compile and package in Unreal; frame times in the hospital; two real PCs with a real line between them; a game controller; a phone; anybody's ears.
