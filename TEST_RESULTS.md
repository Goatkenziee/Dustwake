# Test results

**Read this first.** Everything under "Bench" was measured with our own stand-in for Unreal (`Bench/`, no graphics, simulated network). It runs the real game code against real collision, so it proves the rules of the game. It does **not** prove that Unreal agrees, how the game looks, how it sounds or how fast it is. The version of 26 December has **not been compiled or started in Unreal yet**.

## Bench, 27 December 2026

520 tests, about seven minutes on four cores: `bash Bench/bench.sh run`. Last full run 27 December, 01:52: **520 passed, 0 failed.** Seven names were changed after it for the compiler of Microsoft; the 60 tests around them were run again. What the short tests did not see, whole raids did: three faults in one evening, all in the computer couriers, all repaired and each with a test of its own now. They are in the table "Raids and rules". The rows below are what they print.

### Damage at a distance

What was wrong: a round was checked against the place where the target *had been*, falloff and shield and rounding ate the rest, bursts climbed off their target, and the body one saw was not the body that was hit. Every shot now writes its whole life into the log (`LogWeaponDamage`: fired, passed or rejected with a reason, flown, met, damage before and after).

| Test | Result |
|---|---|
| T1 alone, ten rounds at the chest and ten at the head, 10 / 50 / 100 / 200 m | 10 of 10 everywhere inside a gun's reach, 0 of 10 beyond it, on purpose. Reach: VESPERS 60 m, LITANY 55, RIPSAW-9 120, RUSH-9 160, all others 240 to 250 |
| T2 server and two people | 10 of 10 |
| T3 with 150 ms more delay | 10 of 10 |
| T4 target walks, runs, both move | 10 of 10 |
| T5 life of a round | Ends at its reach, within a frame of the due time |
| T6 damage is the table | 95 rounds compared with a table written by hand, 0 wrong |
| T7 one metre before and behind the end of the reach | 10 of 10, 0 of 10 |
| T9 forty single rounds at the chest of somebody who stands, sights at rest, with everything the gun scatters by itself | 40 of 40 for eleven guns at 50 m, 40 of 40 at 100 m and at 200 m for all that reach so far |

T1 to T7 are fired with the gun's own scatter taken out, because they ask about aim, reach and delay. **Until 26 December the ten chest rounds still had it.** So the 10 of 10 of TIMMY II at 200 m were partly luck: over the sights its rounds land within 24 cm there, and a runner seen from the side is narrower than that. With the scatter it hits such a runner about nine times out of ten. T2 to T4 play the network here, not over a real line.

Time until somebody with the light plate is down, and how many rounds were fired for it, misses included. The crosshair is held on the chest of somebody who stands, a steady hand pulls against the climb, and the gun spreads as it does in the game. Where that is more than a magazine holds (WREN and RUSH-9, far away), the reload is in the time:

| Gun | 10 m | 25 m | 50 m | 75 m |
|---|---|---|---|---|
| TIMMY II | 1.47 s, 16 | 1.48 s, 16 | 1.53 s, 16 | 2.55 s, 27 |
| WREN | 1.45 s, 21 | 1.53 s, 22 | 1.57 s, 22 | 4.02 s, 32 |
| RUSH-9 | 1.52 s, 30 | 1.52 s, 30 | 4.07 s, 48 | 5.70 s, 80 |
| CINDER | 1.62 s, 13 | 1.68 s, 14 | 1.65 s, 14 | 1.75 s, 15 |
| KNELL | 2.15 s, 3 | 2.15 s, 3 | 2.15 s, 3 | 2.18 s, 3 |
| OXIDE | 1.52 s, 7 | 1.52 s, 7 | 1.55 s, 7 | 1.58 s, 7 |
| RIPSAW-9 | 1.17 s, 20 | not with two magazines | | |
| TOCSIN | 1.65 s, 10 | 1.65 s, 10 | 1.68 s, 10 | 1.70 s, 10 |
| VESPERS | 1.52 s, 3 | not with one tube | | |
| LITANY | 2.02 s, 6 | not with one drum | | |
| PRISM | 2.21 s, 3 (open) | | 3.17 s, 3 (line) | |
| VIGIL | 2.02 s, 4 | 2.02 s, 4 | 2.05 s, 4 | 2.72 s, 5 |
| HARROW | 1.47 s, 14 | 1.47 s, 14 | 1.95 s, 18 | 2.77 s, 25 |
| COMPLINE | 1.62 s, 7 | 2.18 s, 9 | not with 17 rounds | |

COMPLINE is the quiet one: 19 points at the body, 36 at the head, ten rounds. A guard hears it at 6 m and not at 15; WREN is heard at all three distances that were tried (6, 15, 26 m).

### The chain

| Test | Result |
|---|---|
| 93 throws at whatever was in front, from random places of the whole building | 72 pulled the courier (7.2 m on average, never slower than 6 m/s), 15 pulled something here, 2 ended after a step at something tall, 4 found no way. Never stuck, never lost. Until 26 December a ride could end after 3 m because the shoulder brushed a beam; now one is pushed aside by a finger's width and goes on |
| The same with ten times as many throws | 954 throws, 37 of them (3.9 %) found no way: each time the courier stood right in front of a shelf, a column or a door frame and aimed past it at something behind. The game says so ("No way through"). A step to the side, and it works |
| Loose things | 439 pieces of 45 kinds can be torn out, held and hurled. 110 random throws, none lost |
| Hurled at a guard | School chair 84 points, crate 121, barrel 127, trolley bed 115 |
| Held crate as a shield | Stops nine rifle rounds, then breaks |
| Hanging, X held | Three seconds without moving, 8 breath a second, the gun works with one hand |

### The ways out move

| Test | Result |
|---|---|
| Called, does it stand there in time? Ten seconds, a hatch four | Hoist after 8.2 s, ropeway 7.5 s, paternoster in the tenth second, goods lift is there |
| Two of one crew ride out | Hoist 3.2 s, ropeway 5.6, paternoster 3.5, goods lift 4.3, hatch 1.9 and half a second more for the second one. At most 10.4 cm from one picture to the next, the floor never slips more than .35 cm under one's boots, both are paid once |
| Hit, shoot, roll, throw the chain, press E during the ride | Nothing happens, and the log says ON_THE_WAY_OUT |
| Run away after the call | It turns round without a jump and is gone again after 7 to 8 seconds |
| Walk into the pit | The gate is shut until the cage is there, and shut again behind them |
| The line breaks during the ride | Out all the same, the host keeps the sum |
| The street | Has nothing that moves: out after ten seconds, as before |

### Fire and flares

| Test | Result |
|---|---|
| A jet of flame seen from the side | 47 tongues at once, each looks at the eye and lies along its flight, 6 cm wide where it comes out and up to 148 cm where it ends, nothing left a second later |
| A jet straight into the eye | No tongue covers the view: closer than 1.3 m the largest is .97 times as wide as it is far away |
| A guard with somebody inside falls | Its green flare lies on the floor after .85 s, lights the walls and is gone after 9 s. Before, a star 160 cm wide hung in the corridor: the rocket bumped into the falling guard itself |
| Seven of them within two seconds | At most four lights |
| Under the open sky | The rocket still goes up |
| `forge.py`, rehearsed | `M_Flame` compiles with both Microsoft compilers, no warning. Not seen in Unreal |

### The screen in the first minutes

A fault that sat in the game since 25 December, 21:35, and in every version of the browser link since then: an old line took a raid for twenty minutes long. When raids became 26 minutes long, it wiped the memory of the screen with every picture for the first six minutes. The gameplay film showed it.

| Test (`face_*`) | Before | After |
|---|---|---|
| First words of the raid ("The ways out sleep for another 6:59. Fill your pack.") | 0 % bright, nobody ever read them | 100 % |
| Name of the room one walks into | 0 % | 90 % |
| List of a case that is being searched | 31 % at 60 pictures a second | 100 % |
| Wheel with the medicine | 62 % | 100 % |
| Eight minutes into the raid | all right | all right |
| A second raid | | starts with a clean screen |

Hints for new players and what C. says about a room hang on the same memory and were missing too.

### The line breaks

Nine tests with a guest whose connection is cut: the body stays and goes along with its crew, the guest finds it again with the number and the word of that raid and with nothing else, within three minutes. If it is over by then the sum waits: dead, and only the sewn-in thing comes home, or out, with everything. Nobody gets out of a fight that way. Never tried with a real line between two computers.

### What a changed program, a bad line or bad manners can do to the others

On 26 December somebody fresh read the whole multiplayer code and found twenty weak spots. Each one got a test (`trust_*`, 24 tests), then the repair. The finished tests were run once more against the code as it was before: 22 of them fail there. Two pass there too, because they only make sure that nothing changes for honest players: a second gun is still faster than loading, and a friend who comes late still finds the crew in the line-up. (The second run was needed: four of the tests had failed the first time through mistakes of their own.)

| What could happen | Before | After |
|---|---|---|
| A changed program puts the gun away and takes it out again after every round | KNELL 8 rounds in one second, VESPERS 6, PRISM 8, VIGIL 8 | never more than somebody who holds the key |
| The guest's line dies unnoticed just before the lift takes them home | everything they carried was lost | the sum waits for them, and is paid once |
| A fifth person joins a crew in which one has lost the line | that one's courier was deleted | the place is theirs for three minutes |
| Somebody alone in a fight pulls the plug | the machines let go, blows counted 35 % | the machines go on, blows count in full |
| Somebody goes in and out of the line-up again and again | the raid never began, for all six crews | it begins 20 seconds late at most |
| The line breaks in the line-up | both guns at the counter for a fee, key and medicine gone | everything is back in the locker |
| A slow line: the second GO IN after eight seconds | a second raid number, the first one was never paid | the same number, paid |
| GO IN before the host has answered the knock | gave up the courier who was still in there | waits for the answer |
| Somebody shoots a gas bottle that another one holds on the chain | it flew to whoever shot at it | it stays where it is and bursts there |
| The one with the key walks away from the hatch | the others went down without a key | it closes |
| A program names no guns | all fourteen of them | the two lent ones |
| A program names no word and pulls the plug | no bag for whoever won | the bag lies there |
| A machine hits a gas bottle between two crews at peace | "They rang, and they shot", for good | the peace holds |
| A crew of people only is rung at | the computer threw dice for them and made them liars | they answer for themselves |
| Unplugging the hollow machines the lifts bring | 135 scrip and a saved person each time | nothing, nobody was in there |
| A full pack and the archive in the drawer | swapped like a candle, the errand failed | it always comes along |
| Leaving the line-up through a broken line | the crew went home as if one had fallen | nobody is missed |
| Calling the first courier while the second one is dying | two bodies for one person | the second one falls, with its pack |
| A round that ends in a courier | also broke the lens of the machine behind | ends there |
| The clock of a server after a week | a picture .1 s old counted as .10 to .13 | .1000 |
| 72 broken things in the building | nothing more came loose, gas bottles included | broken things do not count |

Not covered: a program that sees through walls or aims by itself. That is what Easy Anti-Cheat is for, and it needs the owner's Epic account. What one owns still lies on the player's own computer until the game talks to the online locker.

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

### What one can see of somebody else

The courier is made of parts on one skeleton (`Garb.cpp`). Seven tests (`dress_*`): every part follows the coat's bones and has the same skin and the same box; every size of the pack and each of the four plates shows exactly its own parts; plate, mattress and stretcher carry the colour of the crew; whoever looks out of the hood does not see themselves; the mirror shows what one owns now. Three of the seven fail on the code before the big packs, all pass on it now.

| Pack | What it carries | At fifty metres, 1920 x 1080 |
|---|---|---|
| 1 | The sack with side bags and wireless | 35 pixels tall, 6 wide at the neck |
| 2 | The same, a rolled blanket | The same: from afar the two small packs cannot be told apart |
| 3 | A mattress from the wards across it | 12 pixels wide at the neck, twice as much, from the front and from behind; 9 instead of 5 from the side |
| 4 | Mattress and a folded stretcher | The same, and a pale pole that ends 4 pixels above the head, from every side |

Measured in the browser preview: the nave of the warehouse, one place, one light, somebody who stands still, only pixels that hang together with the body. Before the mattress and the stretcher existed all four sizes had the same outline from behind. Of the four plates only the ward sign is readable at fifty metres, a white spot on the chest; the ivory shoulder of the heavy plate, the apron and the bell are signs for twenty metres and less. Not done: people judging it, movement, darkness, Unreal.

### The light on people, and the eye

| Test | Result |
|---|---|
| What the eye sets itself to (`light_nobody_turns_white`) | From the same spot in the ambulance bay -0.6 stops when one looks into the hall, -2.2 when one looks out into the yard. Before, both were the light at one's own place: all fifteen measuring rays ended in the own body at 0 cm. In Unreal the hall would have been nearly black from the bright bay |
| The own crew in the open door | 9.3 times the light of the picture falls on them, 3.1 times is shown. Looking out: 0.85 of what falls. In a corridor: 0.96. Most change in one frame while turning round: 6 % |

### Raids and rules

| Test | Result |
|---|---|
| Six crews in the line-up at every gate and corner | Every crew complete in the picture, both mates ready |
| First minute of a raid, for somebody who stays where the crew set off | Nobody loses health at any of the six gates, the first shot nearby falls after 18 seconds at the earliest |
| Lifts | Open until the end; the screen says what is true at every minute |
| Armoury, 2,000 random clicks | Nothing lost, nothing doubled |
| Story | All twelve letters can be played from the first to the last |
| Is the building tight? From every place near an outer wall a body sets out in eight directions, 9,600 tries | On 26 December this found **two goods doors that had never got a door**, one beside the paternoster and one in the mortuary: one could walk out of the world there. Both are barred now, and nobody gets out |
| Everything can be reached | All 181 places to search, all six ways out, from all six gates |
| Both guns empty, somebody 11 m in front of them, 12 tries | **Found on 26 December:** a computer courier without a round stood in plain sight for 8.7 of 9 seconds and swapped its two empty guns 30 times a second. Now it takes cover, stays away from crates near the enemy, swaps nothing, and a leader without rounds takes the crew home. Standing in plain sight: 0.0 of 9 seconds, running through it: 1.9 |
| Six steps of the operating theatre that no route begins at | **Found on 26 December:** whoever fell from the gallery onto the top step stayed there. No route, no clock for "stuck": one courier stood there for nineteen minutes. Now they climb back up or go down step by step: six of six are away after 0.8 s at most, unhurt. Before: none of four in 30 s |
| Squeezed between two things while a crew mate stands in the way, 16 tries | **Found on 26 December:** they squeezed into the other one, and one ended up on their head for 13 seconds. Now they keep two body widths apart (76 cm, before 0) and nobody ends up on anybody |
| Whole raids of up to 26 minutes, everybody looked at ten times a second | Eight raids with eight different dice, everything measured on the final code: 13 to 16 of 17 couriers get out, nobody is stuck for longer than 10 s, and all couriers of a raid together stand 14 s at most where the map knows no floor. Before the repairs of this evening: 525 s and 1,145 s in the worst raids |
| Boxes near an entrance | Three computer couriers find 9 to 12 things each in 200 seconds. Before 26 December one of the three often found nothing: it gave a box up although it could have reached it |

### The locker and the lost property office

The locker is a book. What one takes along is written down before the raid under a number, and that number is paid once.

| Test | Result |
|---|---|
| 2,244 random deeds in 12 lockers: 511 raids (142 home, 184 not, the rest broken off), 404 bought, 28 fetched, 151 slips filled, 108 visits at the bench, 180 times the plug pulled | Nothing lost, nothing doubled. 536 wishes were refused, each with its reason |
| The light goes out while the locker is being saved, at 384 different places | 128 times the locker from before is there, 256 times the one from after, never a third thing |
| The plug is pulled at 236 moments around a raid | Nobody was richer afterwards, no gun was missing. The guns lie at the counter for the usual fee, the loot of that raid is gone |
| One way out reported three times | Paid once: 670 scrip, then nothing, nothing |
| Five clicks on GO IN | One raid |
| Leaving the line-up three times | Nothing missing, and one can go in again at once |
| 120 guns lost in raids | 68 came back to the counter (three in five is the rule) |
| 36 kinds of slips over 400 raids | All 36 came up |

**In the game** the locker still lies on the player's own PC. Whoever can edit a file can edit it.

### Posts and badges

A Post is a community with a badge of its own. These are bench results: the rules run in the real game code, the people are computer couriers.

| Test | Result |
|---|---|
| Four hundred throws of the dice in the office | 400 different badges, 293 different names |
| Ten thousand runs with a badge on the coat | 6,694 times home. The own badge was lost 1,617 times and came back 1,256 times. Never was one badge in two places |
| Letters for a friend | At most 87 signs. A wrong sign, a missing one or two swapped ones are refused |
| Own people of the Post | 6 of 6 who were told to come along stood in the line-up under their own name. After five runs they aim at .80 instead of .50 |
| A badge somebody took | Hangs on a guard's pipe, 68 m to walk on average (6 raids), and pays 30 scrip when it goes back to its owner |
| Twenty peace bells to another Post | 20 answered by one that got badges back, 8 by a stranger, 0 by one that was kept three |
| Where it sits on a running, crouching body | Leaves its place on hood, shoulder and pack by 2.2 cm at most in six seconds |
| On the pipe of a guard | Seen in 299 of 300 pictures, swings between -3 and 8 degrees |
| The struck badge | 382 to 3,994 triangles close by, at most 880 from afar, about 20 ms for the slowest one, never more than one new badge in a picture |
| All pages of a Post in eight window sizes, longest names, number 999 | 16,480 words, none cut off or on top of another |

In a headless browser with a simulated mouse, keyboard and clipboard: founded a Post, gave it a name, copied the letters for a friend; a fresh player pasted them and wore number 2. The writing line for touch screens was tried on an emulated phone. **Not tried:** a real phone, two real people, Unreal. The letters are not proof against forgery until the online locker keeps the numbers.

### The online locker (`Backend/`)

The same locker on a server nobody else can write to: Nakama 3.43.1 (Apache-2.0) with PostgreSQL 16, both real, both running here. `NAKAMA=... bash Backend/test/all.sh`.

| Test | Result |
|---|---|
| 4,080 random deeds through the game's own code and through the server's rules, whole book compared after each | 0 different |
| 24 players at once, 2,640 deeds, 1,852 wishes sent again as a bad line does it | Every book as it should be |
| 60 hands reach for the same thing in the same moment | One gets it, the purse pays once |
| 60 reports of the end of the same raid | Paid once, 59 are told so |
| Five clicks on GO IN, three raid servers want the same seat | One raid, one seat |
| 61 tricks: writing one's own book, deleting it, playing raid server, numbers that do not exist, somebody else's gun | None got through |
| Nobody ever reports how a raid ended | Broken off after 45 minutes, guns at the counter |
| Server killed four times, database killed four times in the middle of 3,405 deeds | 12 of 12 books as if nothing had happened |

The first run against the real server found a fault that no test of our own could have shown: guns that went into a raid were missing from the book, because Nakama hands out lists that forget what is added to them.

**Not done:** the game does not talk to it yet, and nobody has rented a server.

### The two new machines

| | KETTLE, the roller | DIAPASON, the sniper |
|---|---|---|
| Speed, reach | Rolls 61 to 72 m a minute on its round, 7.6 m/s when it charges | Stands. Sees 75 m |
| Warning | Drums for 1.15 s, first blow 2.45 s after the drumming began | Breathes in, the note comes 2.15 s later at where one is going to be |
| Harm | Run over 32. The ring when it lands: 38 at 1.2 m, 24 at 3.5 m, nothing at 6 m | 58 |
| How to get away | Step aside. If it hits a wall it lies open for 3.6 s | Turn, roll, duck or stop when the light turns white: 0 points each time. Running straight on: hit |
| What it hears and sees | People and noise | A lamp, a movement, a shot. Found after 0.5 s at 9 m, 1.5 s at 72 m |
| Weak spot | The hide, fire twice as much | Glass out after 2 of 9 rounds, bellows after 3 of 12. Blind, it answers 6 of 6 noises and hits 1 |
| Computer couriers hit | clumsy 1 of 6, skilled 0 of 6 | clumsy 3 of 6, skilled 1 of 6 |
| When | Two at 5:00, two more at 18:00 | Two from the start |

In the eight raids below neither of them brought anybody down. They may be too easy.

### Sound

833 takes in 274 groups, 0 faults (clicks, silence, overload). 258 of 269 groups were heard to begin in the game while the tests played (before COMPLINE). Own shots lie between -11.5 and -14 LUFS, COMPLINE at -18.5, somebody else's steps at -26 to -33. **Nobody has listened to them.** A recogniser (YAMNet) calls the guns gunfire.

### Greybox: whole raids with computer couriers

Eighteen couriers of the computer play for eighteen people, six crews of three, on the bare building, with no protection for anybody. Eight raids with fixed seeds for every step. **They are not people**: they show where the map is broken, not whether it is fun. How to repeat it: `CLAUDE.md`, "Commands".

| | The first map | Eight raids, afternoon of 26 December | **Eight raids on the final code, evening** | Goal |
|---|---|---|---|---|
| Get out alive | 21 % | 60 % (87 of 144) | **63 % (91 of 144)** | 45 to 60 % |
| Dead within 90 seconds at their own gate | 0 | 0 | **0** | under 2 % |
| Typical death | 7:22 | 10:40 | **8:49** | 8:00 or later |
| Typical way out | 3:13 | 8:43 | **9:49** | |
| First shots between two crews | 3:02 | 3:17 | **2:56** | 2:30 to 5:00 |
| Killed by couriers / by machines | 24 / 33 | 40 / 16 (28 % machines) | **33 / 20 (38 % machines)** | machines 30 to 45 % |
| Fights a raid, how long, how far | 5, 60 s, 11 m | 9, 21 s, 11 m | **10, 13 s, 12 m** | |
| A third crew joins a fight | 35 % | 48 % | **33 %** | |
| Waiting beside a way out | 3 % of the time | 0.8 % of the time | **1.1 % of the time** | under 5 % |
| Inside at minute 5, 7, 10, 14 | 12.8, 8.0, 3.5, 0.8 | 16.9, 14.9, 8.4, 2.9 | **16.9, 15.5, 7.2, 3.4** | 9 or more at minute 10 |
| Worth of what one brings home | 246 scrip | 858 scrip | **1,018 scrip** | |

(The first map: four raids, counted again on 26 December with the same tool as the others. Before, 7:15 and 2:58 stood here, from an older version of the tool. The rows of steps 1 to 9 below were counted at their time and can be a few seconds off for the same reason.) Between the last two columns no number of the rules was changed, only faults of the computer couriers were repaired (empty guns, steps, squeezing). The difference is what eight throws of the dice can make: crews live and die together, and eight raids are only 48 crews. **All sixteen together:** 62 % get out (178 of 288), machines 33 % of all deaths, 7.8 inside at minute 10.

**Not reached:** nine people inside at minute 10 (7.2, in sixteen raids 7.8). A few more get out than wanted (63 %, at most 60). In the last eight raids nobody took the stacks hatch, so only five of the six ways out were used; in the eight before it were six couriers. The ropeway carries half of all exits (52 %, in sixteen raids 49 %).

**By gate, of 48 each in sixteen raids:** Bay 42, Chapel 30, Ramp 30, Ward 3 27, Coal yard 26, Dock 23. Ward 3 looked bad in the afternoon (7 of 24) and good in the evening (20 of 24): that was the dice. The Bay was the best or among the best both times (22 and 20 of 24): that is the map.

By way out, sixteen raids: ropeway 87, coal hoist 41, lodge hatch 23, paternoster 16, stacks hatch 6, goods lift 5.

Machines, sixteen raids: stoker 16, carillon 10, host 7, Vielle 2, the Queen 1. The KETTLE and the DIAPASON have now caught nobody in twenty-four raids: probably too easy, or too far from where people walk.

Never entered by anybody in sixteen raids: Cells 4, 7, 8, 10 and 12, five of 60 rooms.

A mistake of the recorder on the way: the first run of step 10 said that 1 of 144 got out. The ride home was new, and the recorder took everybody who rode away for dead. It now looks at who sat in the machine.

By nature of the crew, in the afternoon: the two careful ones 38 of 48, the two in the middle 31, the two bold ones 18.

What each step changed, eight raids each (the first two: four and six):

| Step | What was changed | Get out | Typical death |
|---|---|---|---|
| 0 | Two lifts, one of them asleep until minute 11 | 21 % | 7:22 |
| 1 | Four loud ways out that wake in pairs, slower reinforcements, bigger packs | 29 % | 5:50 |
| 2 | Crews that are losing run away | 54 % | 7:27 |
| 3 | 26 minutes instead of 20, bells warn before the end | 50 % | 6:39 |
| 4 | Crews share what they find, stay in their own corner for five minutes, search slowly and loudly | 51 % | 7:55 |
| 5 | Crews stay for more than the first full pack | 33 % | 8:20 |
| 6 | The two most careful crews of six may go home when they are full | 39 % | 8:02 |
| 7 | KETTLE and DIAPASON | 41 % | 8:07 |
| 8 | A case in every open cell, two cells that could not be reached opened up | 39 % | 8:41 |
| 9 | The sixth entrance moved from the cells to the south side of the warehouse | 47 % | 8:21 |
| 10 | Coal hoist built, more to search near four gates, boxes no longer given up, the ride out, twenty repairs in the multiplayer code | 60 % | 10:40 |
| 11 | Only repairs: couriers with empty guns, on steps, squeezed in | 63 % | 8:49 |

The entrance in Cell 7 was unfair: over 32 raids 18 % of its crews came out, against 34 to 52 % from the other five. From the ramp that replaced it 10 of 24 came out.

### The first compile on the PC

A fresh reader compared our stand-in with the engine's own headers (5.8.4, one hotfix after ours) and read the code for one thing only: what would Microsoft's compiler refuse? **Six places would have stopped the build. The PC package of 25 December (commit `3cf674e`) contains four of these and at least one of the three named below, so it would not have built: throw it away.** All six are repaired:

| Where | What |
|---|---|
| `Loose.cpp`, `Comeback.cpp`, `Showcase.cpp` | `auto*` for a pointer the engine hands out in a wrapper |
| `Lineup.cpp` | a vector of four numbers made from plain braces |
| `Field.cpp` | used a class whose header nobody had included |
| `Smith.cpp` | a local name that hides a constant of the file |

Afterwards the stand-in was made as strict as the engine in these points, and it then complained about exactly these places. A sharper look at names inside small inner functions found three more (`Pilot.cpp`, `Earshot.cpp` twice), repaired as well, and `Bench/hides.py` now looks for the last kind in every check. State of `bash Bench/bench.sh check` and `bash Bench/windows.sh`: 67 files, as game and as editor, 0 errors, 0 warnings. **Still not Microsoft's compiler.** Two further comparisons with the engine's headers (includes and header-tool rules of 5.8.4, and changeable references) were not made.

### Hospital for Unreal, rehearsed

`Bench/editor/run.sh` runs the import scripts against a stand-in of the editor and compiles every shader with both Microsoft compilers: 60 rooms, 3,935 pieces, 392 textures, 323 meshes, nothing missing. **Not Unreal.**

## Browser preview

A small renderer of our own draws the same game code in a browser. Checked with a headless browser **without a graphics card**: starts, walks, turns, pauses, no error, sound without gaps. Speed on a real card is not measured by us.

## Unreal, 27 December 2026: this branch, compiled and packaged for the first time

Same PC as below: Ryzen 5 5500, 16 GB, RX 6500 XT 4 GB, Windows 11, Direct3D 11. Unreal 5.8.3, Development build, hospital and street.

| Check | Result |
|---|---|
| Editor and game target | compile, after repairs in the code |
| Hospital by script | 60 rooms, 3,958 pieces, none missing |
| Forged models | all sets, 4096 pictures: fourteen guns, arms, courier, plates, guard, stoker, Vielle, kettle, diapason, medicine |
| Package | builds, no material failed |
| `route`, `rescue`, `proof`, `net` (host and guest), street, without graphics | all pass, no faults |
| Whole raid in the hospital with nobody at the keyboard (`-DustwakeRaid`), package before the last one | menu, line-up, loot, fights, down, bled out, results page. No crash |
| Last package, first 48 seconds of a raid in the hospital | starts, six crews and 22 machines, loot and fights, a save of 22 December loads |
| 21 rooms, 1920 x 1080 | 10.0 to 16.8 ms |
| In a raid, 1920 x 1080 | 47 to 69 frames a second while a model was being built beside it. **60 is not held everywhere** |

Repaired on the way: furniture and lifts were black, boots folded at the ball of the foot, a crash without a screen, flames and sight glass had no material.

**Not tested:** riding out of the hospital by a lift in Unreal, how it sounds to a person, `line` and `boss` on this build, two real PCs, a controller. `records` and `boiler` are almost black without the lamp.

## Unreal, 22 December 2026

PC for all rows: Ryzen 5 5500, 16 GB, RX 6500 XT 4 GB, Windows 11, Direct3D 11. Development builds of the older street map.

| Build | Check | Result |
|---|---|---|
| M2 | route, rescue, proof, net (host and guest on one PC), without graphics | all pass, no faults, route 56.9 s |
| M2 | normal start to the menu, 28 s | opens, 1.1 GB memory, no errors |
| M3 | ten pictures of guns in hand and through the sights, 1920 x 1080 | pass |
| M3 | `line`, `boss` | **not run** with the new enemies |
| hospital, first version | level assembled by script: 60 rooms, 2,969 pieces, 365 lights | pass |
| hospital, first version | quick light bake in Unreal, half density, preview quality | finishes in 2 min 44 s with 20.5 MB of light maps and no failed materials. The lit rooms were not looked at. The present version needs no such bake: the light is calculated by our own tool and lies in the materials |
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
