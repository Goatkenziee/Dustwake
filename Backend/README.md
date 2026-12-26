# The online locker

The game keeps its locker in a file on the player's own PC. That is fine for a network game among friends and useless for strangers: whoever can edit a file can edit that one. This folder holds the same locker for a server that nobody else can write to.

It runs inside **Nakama** (Heroic Labs, Apache-2.0), a free game server that brings accounts, a database and a door for our own rules. Tested with 3.43.1 and PostgreSQL 16.

| File | What it is |
|---|---|
| `rules.js` | Prices, things, guns, pieces, slips and letters. Written by the bench out of the game's own tables, never by hand |
| `book.js` | The sums: going in, coming home, the counter, the bench. The same as `URelayProfile` in the game |
| `server.js` | The two doors. `locker` for players, `raid` for the servers of the raids |
| `build.sh` | Puts the three together into `modules/bank.js`, which is what Nakama loads |
| `up.sh` | Starts database and server on this machine for a test, and stops them again |
| `test/` | The proof |

## How nothing gets lost and nothing gets doubled

- A thing is always in exactly one place: locker, gun, raid, or gone. Going in moves it out of the locker **in the same step** in which the raid gets its number.
- A step is one transaction in the database. All of it happens or none of it.
- Every wish carries an id of its own. A game that never got an answer asks again with the same id and gets the same answer. Nothing happens a second time.
- Two wishes at the same moment: the second one sees that the book has changed and starts again with the new one.
- A raid is paid by its number, once. Only the server of the raid can say how it ended, with a key that players do not have.
- A raid nobody ever reported counts as broken off after 45 minutes. The guns lie at the counter for the usual fee.

## Try it

```bash
bash Backend/build.sh
NAKAMA=/path/to/nakama bash Backend/test/all.sh
```

## Before strangers may use it

Change the three keys in `up.sh` (they are the public default ones), let people sign in with Steam instead of a device number, put it behind https, keep `NAKAMA_TELEMETRY=0` (otherwise it reports its use to its makers), and make a copy of the database every night. What that costs is in `Docs/SERVICES.md`.
