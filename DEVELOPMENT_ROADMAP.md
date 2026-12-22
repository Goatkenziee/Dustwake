# Roadmap

One map, one complete experience, before anything grows. A step is finished when its line under "Done when" is true and written into [TEST_RESULTS.md](TEST_RESULTS.md).

| # | Step | Done when | State |
|---|---|---|---|
| 1 | Hospital and warehouse map | Six entrances, two ways out, every room reachable, baked light, 60 frames per second at 1080p on an RX 6500 XT | **in work** |
| 2 | Signature guns | Seven guns with 4K painted surfaces, clear sights, green blast on OXIDE and on TIMMY II with flux | **in work** |
| 3 | Chain hook | Real chain with red voltage, three claws, own sound; pulls you, shocks machines, drags a downed friend | planned |
| 4 | The Vielle | Fast hunter with its own body, brain and horror sound | **in work** |
| 5 | New sound bank | Real gun recordings near and far, steps per floor, room echoes for corridors and halls | **in work** |
| 6 | Movement and shooting feel | Vault, turn in place, blending without foot sliding, recoil and hit feedback tuned by playing | planned |
| 7 | Six crews | Three or four per crew, computer couriers fill the gaps, 15 to 20 minute runs | planned |
| 8 | Communities and badges | A founder issues badges, badges show on shoulder and name, fallen badges can be returned | planned |
| 9 | Open microphone | Opus, spatial, muffled by walls, crew radio | planned |
| 10 | Online | Dedicated servers, accounts, invitations, reconnection | needs decisions by the owner: publisher account, server costs |

## Known defects

Line numbers are from an audit of commit `8816032` and may have moved.

1. MULTIPLAYER / CONTROLS opens the Audio Studio, so the host and crew page and teammate revive are unreachable (`Pilot.cpp:185`, `Display.cpp:63`, `Recovery.cpp:7`).
2. An unreadable save becomes a blank profile that overwrites the file (`Pilot.cpp:27, 44, 341`). A bad `.studio` checksum drops the paid TIMMY tier (`Studio.inl:19`).
3. The server trusts the client's loadout and payout (`Runner.cpp:562, 631`).
4. Leaving in the middle of a raid loses the haul.
5. Raids restock only when nobody is active; rivals spawn 4.4 m apart.
6. Downed rivals cannot be hurt and give nothing.
7. Players who join get laggy firing.
8. Inside a lift circle **E** never picks up loot (`Runner.cpp:709`).
9. Fixed: spread and falloff for all guns.
10. Fixed: quiet rescues no longer count as kills.
11. The hook may climb over the outer wall (`Reel.inl:30`).

**Looks:** round sights are black in first person until `lens.py` has run; Host masks glow too much when idle; trousers show through the robes; Stoker shoulders look like hats; shotgun impacts show only the middle pellet; reload sounds do not match the new reload times.

**Missing:** navigation mesh for enemies, reconnection, settings page, dedicated servers.

**Frame time ideas, untested:** `r.Shadow.RadiusThreshold` around .02 to .03, `r.ForceLODShadow`, lighter characters at distance.
