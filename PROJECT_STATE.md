# Project state, 27 December 2026

What was done last, and what is open right now. How to work with the project: [HANDOFF.md](HANDOFF.md). Order of work: [DEVELOPMENT_ROADMAP.md](DEVELOPMENT_ROADMAP.md).

## The most important sentence

The branch `claude/hospital-chain-crews` holds six days of work that **no Unreal has compiled yet**. It was written in a cloud session without Unreal. It compiles with two compilers against our own stand-in, passes 520 tests there, and its import scripts were rehearsed. The first real build on a PC is the next step, and something will come up.

## Newest

- **Posts and badges.** One founds a community, draws its badge, wears number one and hands out the next. The badge sits on hood, shoulder and pack as a small piece of metal and enamel. Whoever falls leaves it in there: beside the pack, then on a crew or on a machine that wears it. Rules in `GAME_BIBLE.md`, tests `post_*` and `badge_*`.
- What the fallen leave is their own pack in the colour of their crew.
- The hospital and its warehouse are furnished, lit (by our own calculation, no Lightmass), and playable in code: six gates, four loud ways out that wake in two pairs, two quiet hatches, 181 places to search, guards, a sniper made of an organ pipe, a roller made of a kettledrum, the Vielle asleep in the nursery.
- Hosts and Stokers wear their new bodies: cracked masks with fire behind them, organ pipes on the back. The ways out move: cage, car, cabin and platform come when somebody calls, and the crew rides out before the results.
- The courier is made of ten parts on one skeleton. What somebody owns can be seen: four sizes of the pack, the third with a rolled ward mattress, the fourth with a folded stretcher as well, and four chest plates made of hospital things, each with a stripe in the colour of the crew.
- Whoever loses the line to the host finds their own courier again for three minutes.
- Fire is made of tongues that fly, tear and climb. A guard who had somebody inside leaves a green flare on the floor.
- Films of the game: a scripted player, the real game code, the real sound, drawn by the preview (`Bench/README.md`, "Films of the game").
- An online locker for a Nakama server is written and proven against the real program (`Backend/`). The game does not talk to it yet.
- Six crews of three with computer couriers that search, share, fight, run away and ring for peace, a calm line-up before the start, a raid of 26 minutes.
- Fourteen guns with flying rounds, honest accuracy, own sounds and own weight. The live chain bites everything, tears furniture loose, and holds its owner under the ceiling.
- Health, plate, breath; medicine with visible hands; going down and getting up.
- Twelve letters tell a story. Armoury, shooting range, lost property office, sound room, settings.
- The locker is a book: every raid has a number, what one takes along is written down before the door opens, and the raid is paid once. A copy is kept while saving.
- 833 sounds, made from real recordings, in a new player with rooms, walls and doors.
- Two downloads for the owner's PC (`Package/`), and a browser preview of the same game code.

## Not finished

| Part | Where it stands |
|---|---|
| First build in Unreal | Not done. `Package/play_new.ps1` does it on the owner's PC and writes `Dustwake report.txt` |
| Guns of Hosts and Stokers | Still the old models. The bodies are new |
| Badges and Posts | Built, bench and preview. A founder cannot take a badge back yet. Letters for a friend can be forged until the online locker checks them. Nobody but the tests has founded one |
| Open microphone | Only the old push-to-talk. Opus, muffling and crew radio are not built |
| Online play for strangers | The online locker exists (`Backend/`), the game does not use it yet. No dedicated server, no matchmaking. See `Docs/SERVICES.md` for what it needs and costs |
| Joining players | Their hits count by their own picture. Slides, climbs and chain pulls of a remote player begin only after the round trip; prediction is missing |
| Balance | Sixteen whole raids of computer couriers: 62 % get out, half of the losses before 9:34. No people have played one yet |
| Numbers of the owner's plan | Extract rate, spawn deaths, waiting near ways out: measured with computer couriers (`TEST_RESULTS.md`, "Greybox"). Second-raid rate, queue time, frames, ping, crashes: need people and a PC |

## Decisions

- Our own C++ game stays. Lyra, GAS, ALS and Motion Matching were looked at; switching would have meant starting again.
- Movement is our own code on top of `UCharacterMovementComponent`.
- No Lumen, no Nanite: the target PC has 4 GB of graphics memory, and Lumen took about 200 ms a frame there.
- The hospital's light is calculated once by our own tool and read by the materials. Nothing is baked in Unreal.
- First person is the main view, third person stays on **V**.
- The guns that come close to those of ARC Raiders in what they do are our own in name, shape, sound and numbers. Nothing is copied.
- Everything downloaded is CC0 or named in `CREDITS.txt`. Epic's template files are never published.
