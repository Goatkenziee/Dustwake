# Which services Dustwake needs

What works today without any service, what is missing for a real online game, and what each part costs. Prices were looked up in December 2026. Check them again before you sign anything.

## Works today, costs nothing

| What | How |
|---|---|
| Playing alone with a crew and five rival crews steered by the computer | Start the game, GO IN |
| Playing with friends in the same network | One person opens the door on the CREW page, the others start `Join.cmd` and type the address. That person's computer is the server |
| Saving | On each computer, with a safety copy (`Vault.h`) |

This is enough to test the game with friends. It is not enough to sell it: whoever hosts could cheat, nobody finds a game with strangers, and a stash that lies on your own disk can be edited.

## Needed for the online game

| Job | Choice | Cost | Needs from you |
|---|---|---|---|
| Finding friends and strangers, invitations, connecting through home routers | **Epic Online Services** (sessions, lobbies, relay) | free | an Epic developer account and a "product" in the portal |
| Voice for the crew | Epic Online Services voice | free | the same account |
| Voice of people standing near you | already in the game's own network code | nothing | nothing |
| Protection against cheats | **Easy Anti-Cheat** through Epic Online Services | free for PC games | the same account, and signed builds |
| Accounts, stash, trading, badges and communities, missions of the season | **Nakama**, open source (Apache-2.0), runs on any rented Linux machine | the software is free; the machine is yours to rent. The makers also sell a hosted version (see their price page) | a server, a domain, somebody who looks after it |
| The raids themselves | **dedicated servers**: the game without a screen, on rented machines near the players | rent per hour and machine | Unreal built from its source code. The version from the Epic launcher cannot build servers |
| Selling it | **Steam** | 100 US dollars per game, credited back after 1,000 dollars of sales | a Steamworks account, tax and bank details |
| Unreal itself | stays | 5 % of what the game earns above one million US dollars (from your own plan, not checked again) | nothing for now |

## In which order

1. **Now:** friends in one network. Find out whether a raid is fun.
2. **Epic Online Services** for invitations and voice, still with one player's computer as the server. This is the smallest step that lets people play over the internet, and it is free.
3. **Dedicated servers** and **Nakama** together. From here on the server decides what you own. Until then loadout and payout still trust the player's computer (see `HANDOFF.md`).
4. **Easy Anti-Cheat** and **Steam Playtest**, then the first strangers.

Do not turn this round. An anti-cheat in front of a stash on your own disk protects nothing.

## What the code already expects

- Hits, loot in the building, doors, lifts and healing are decided by the server (`Rounds.cpp`, `Haul.cpp`, `Physic.cpp`, `Raid.cpp`). A dedicated server needs no new rules, only a server target and a host.
- `ARunner::Enter` asks `ARelayMode::Seat` for a place in a crew and sends people home once the doors are shut, so a matchmaker can fill a raid until then.
- `URelayProfile` is the only place that reads and writes what somebody owns.
- `Backend/` holds the same locker for Nakama, tested against a real server: nothing lost, nothing doubled, also when server and database are killed in the middle (`TEST_RESULTS.md`). What is missing is the piece of the game that asks it, and a rented machine.

## Sources

- [Epic: free voice and Easy Anti-Cheat](https://www.epicgames.com/site/news/epic-online-services-launches-free-in-game-voice-and-easy-anti-cheat)
- [Epic forum: server targets need the source build](https://forums.unrealengine.com/t/is-it-required-to-build-engine-from-source-code-when-building-dedicated-server-in-ue5/785841), [Amazon says the same](https://aws.amazon.com/tw/blogs/gametech/unreal-engine-5-dedicated-server-development-with-amazon-gamelift-anywhere/)
- [Steam: the fee per game](https://partner.steamgames.com/doc/gettingstarted/appfee)
- [Nakama's licence and features](https://www.gamedeveloper.com/game-platforms/embracing-the-future-of-open-source-game-servers-with-nakama), [price of the hosted version](https://heroiclabs.com/pricing)
- [Unreal Engine 5.8](https://www.unrealengine.com/news/unreal-engine-5-8-is-now-available)
