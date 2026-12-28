# Roadmap

One map, one complete experience, before anything grows. A step is finished when its line under "Done when" is true and written into [TEST_RESULTS.md](TEST_RESULTS.md). "Bench" means: works and is tested without Unreal, still to be proven with it.

| # | Step | Done when | State |
|---|---|---|---|
| 1 | Hospital and warehouse map | Six gates, six ways out, every room reachable, 60 frames per second at 1080p on an RX 6500 XT | Bench. **Next: first build and frame times on the PC** |
| 2 | Signature guns | Fourteen guns with 4K painted surfaces, clear sights, green light on the copper ones | Bench |
| 3 | Live chain | Real chain with red voltage, own sound; pulls you, bites everything, shocks machines, drags friends, tears furniture loose | Bench |
| 4 | The Vielle | Fast hunter with her own body, brain and horror sound | Bench. To do: judge her close up, set her loudness |
| 5 | Sound | Real recordings, floors, rooms, walls, doors | Bench. To do: a person has to listen |
| 6 | Movement and shooting feel | Slide, vault, climb, breath, weight, recoil, hit feedback | Bench. To do: turning on the spot, prediction for joining players |
| 7 | Six crews | Three per crew, computer couriers fill the gaps, 26 minutes, calm start | Bench. Balance: `TEST_RESULTS.md`, "Greybox" |
| 8 | Story | Twelve letters, places in the building, an ending that begins again | Bench. To do: voices |
| 9 | Quiet way out | A hatch that needs a key, radio posts, sewn pocket, courier's bell as a sign of peace | Bench |
| 10 | Communities and badges | A founder issues badges, badges show on shoulder and name, fallen badges can be returned | Bench and preview. To do: people who found one; letters that the online locker checks |
| 11 | Open microphone | Opus, spatial, muffled by walls, crew radio | Designed |
| 12 | Two more machines, trader, map events | One that rolls and one that shoots from far; three slips at the counter; a mail drop | Bench: both machines and the lost property office. To do: in 24 raids the two machines killed nobody; the mail drop |
| 13 | Online | Dedicated servers, accounts, invitations, reconnection, anti-cheat | Needs decisions by the owner, see [Docs/SERVICES.md](Docs/SERVICES.md) |

## What to do first with a PC that has Unreal

1. Build: `setup.ps1 -Build`, or let the owner's package do it (`Package/play_new.ps1`). Repair what the Microsoft compiler finds.
2. Import: `Art/Milestone1/make.sh script forge`, then `suits`, then `Art/World/world.py`. Compare with the pictures of the browser preview.
3. Walk through the hospital, read the `PACE` lines in the log, and find the slow rooms.
4. `check.ps1 -Cases route,rescue,proof,net`.
5. Play it with somebody else on a second PC.

## Known defects

From the audit of commit `8816032`:

| # | Defect | State |
|---|---|---|
| 1 | MULTIPLAYER / CONTROLS opened the Audio Studio | fixed, new menus |
| 2 | An unreadable save became a blank profile | fixed, `Vault.h` keeps the one before |
| 3 | The server trusts the client's loadout and payout | **open**, needs accounts on a server |
| 4 | Leaving in the middle of a raid loses the haul | by design now: whoever leaves gives up, the bag stays in the building |
| 5 | Raids restocked only when nobody was active | fixed, crews and raid clock |
| 6 | Downed rivals could not be hurt and gave nothing | fixed |
| 7 | Joining players got laggy firing | fixed: their hits count by their own picture |
| 8 | Inside a lift circle **E** never picked up loot | fixed |
| 9, 10 | Spread and falloff; quiet rescues as kills | fixed earlier |
| 11 | The hook climbed over the outer wall | fixed |

New ones:

- Slides, climbs and chain pulls of a joining player start only after the news has been to the server and back.
- `lens.py` has never run on the PC. Until it has, round sights may be black in first person.
- There are no doors that move.
- Hosts and Stokers have their new bodies, but still carry the old guns.
- A patch of ground near (−8807, 2989) is not connected with the rest. Nobody should be able to get there; not proven.

## Ideas for frame time, untested

`r.Shadow.RadiusThreshold` around .02 to .03, `r.ForceLODShadow`, fewer guards at once (`ARelayMode::Crowd`, today 38), smaller texture sets for guns on other people's backs.
