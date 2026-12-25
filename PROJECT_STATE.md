# Project state, 25 December 2026

What was done last, and what is open right now. How to work with the project: [HANDOFF.md](HANDOFF.md). Order of work: [DEVELOPMENT_ROADMAP.md](DEVELOPMENT_ROADMAP.md).

## The most important sentence

The branch `claude/hospital-chain-crews` holds four days of work that **no Unreal has compiled yet**. It was written in a cloud session without Unreal. It compiles with two compilers against our own stand-in, passes 364 tests there, and its import scripts were rehearsed. The first real build on a PC is the next step, and something will come up.

## Newest

- The hospital and its warehouse are furnished, lit (by our own calculation, no Lightmass), and playable in code: six gates, two lifts, searchable furniture, guards, the Vielle asleep in the nursery.
- Six crews of three with computer couriers, a calm line-up before the start, the whole raid clock.
- Thirteen guns with flying rounds, honest accuracy, own sounds and own weight. The live chain bites everything, tears furniture loose, and holds its owner under the ceiling.
- Health, plate, breath; medicine with visible hands; going down and getting up.
- Twelve letters tell a story. Armoury, shooting range, sound room, settings.
- 757 sounds, made from real recordings, in a new player with rooms, walls and doors.
- Two downloads for the owner's PC (`Package/`), and a browser preview of the same game code.

## Not finished

| Part | Where it stands |
|---|---|
| First build in Unreal | Not done. `Package/play_new.ps1` does it on the owner's PC and writes `Dustwake report.txt` |
| New look of Hosts and Stokers | In the workshop (`Art/Milestone1/Atelier/crew_host.cpp`), the game still uses the old bodies |
| Way out with a key, radio posts, sewn pocket, courier's bell | Designed; the two pieces of furniture exist (`Art/World/Kit/s_ways.cpp`) |
| Badges and Posts | Designed, no code |
| Open microphone | Only the old push-to-talk. Opus, muffling and crew radio are not built |
| Online play for strangers | Nothing. See `Docs/SERVICES.md` for what it needs and costs |
| Joining players | Their hits count by their own picture. Slides, climbs and chain pulls of a remote player begin only after the round trip; prediction is missing |
| Balance | No long raid has been played since damage, healing and movement were rebuilt |
| Numbers of the owner's plan | Extract rate and the like must be measured again |

## Decisions

- Our own C++ game stays. Lyra, GAS, ALS and Motion Matching were looked at; switching would have meant starting again.
- Movement is our own code on top of `UCharacterMovementComponent`.
- No Lumen, no Nanite: the target PC has 4 GB of graphics memory, and Lumen took about 200 ms a frame there.
- The hospital's light is calculated once by our own tool and read by the materials. Nothing is baked in Unreal.
- First person is the main view, third person stays on **V**.
- The guns that come close to those of ARC Raiders in what they do are our own in name, shape, sound and numbers. Nothing is copied.
- Everything downloaded is CC0 or named in `CREDITS.txt`. Epic's template files are never published.
