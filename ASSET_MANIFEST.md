# Asset manifest

Where everything comes from and what may be done with it. `CREDITS.txt` holds the full credit texts and must ship with every build; `python3 Docs/credits.py` writes it out of the ledgers. One line for every single file, with scale, triangles and textures, stands in `Docs/ASSET_LEDGER.tsv` (`python3 Docs/ledger.py`).

Three ledgers say what was downloaded. The scripts beside them fetch exactly these files and refuse anything whose SHA-256 differs. For sounds and the body the fingerprints stand in our own ledger, for the scans they come from the mirror's list:

| Ledger | Script | Content |
|---|---|---|
| `Art/World/supply.json`, `supply_extra.json` | `Art/World/supply.py mirror [extra]` | 240 photo scans, scanned models and skies |
| `Art/Milestone1/Sound/takes.json` | `Art/Milestone1/Sound/takes.py [pack]` | 129 packs of sound recordings |
| `Art/Milestone1/person.json` | `Art/Milestone1/person.py` | The six files of the human body |

## Must be credited (CC BY 4.0)

| Asset | Author | Used for |
|---|---|---|
| "Decoherence", "Resonance" | Scott Buckley, scottbuckley.com.au | Music. The menu shows `SCORE / SCOTT BUCKLEY CC BY 4.0`; keep it there, and credit it under every video |
| Hoffmann Lime Kiln impulse responses | Jack Smith, Juan García, Hashim Riaz, Pau Rosell, OpenAIR, University of York | Room echo mixed into several older sounds |
| Survival Guitar Backpack | Berk Gedik, Sketchfab | Older backpack (`Rucksack`): only shown for the pack of the fallen if the parts of the new one are missing |
| EMT jacket and trousers, biker boots | elvaerwyn and punkduck, Mindfront, MakeHuman community | Older courier clothing, sources under `Art` |
| "fps animated smg" | DJMaesen, Sketchfab | Older reload motion, sources under `Art` |

## Free without conditions (CC0 or public domain)

| Asset | Author | Used for |
|---|---|---|
| Models, surfaces and skies from Poly Haven | Listed per asset on polyhaven.com (`polyhaven.com/a/NAME`) | Walls, floors, 63 kinds of scanned furniture in the hospital, street props, the winter graveyard outside every window (`snowy_cemetery`), the covered cars (`covered_car`) |
| Surfaces from ambientCG | Lennart Demes, ambientcg.com | Metal, leather, cloth and wear in the paint of guns, couriers and furniture |
| The Free Firearm Sound Library | Ben Jaszczak, Brian Nelson, Kevin Heras, Matthew Nanney | All gun recordings. Released as CC0 on opengameart.org; one mirror shows CC BY 4.0, so we credit it anyway. Archive `Supply/firearms`, sha256 `cc1ab5a99a0a365105c7c5dd783f4b0b1fe90938114d3ceec53856bfe005f7d6` |
| 129 packs of field recordings | OpenGameArt authors, each with page and licence in `takes.json` | 84 of them are in the bank: steps, doors, chains, typewriter, paper, breaking wood and glass, sewing-machine and clock works, steam, zips and bandages. The rest are in stock. Snow steps by Corsica_S and Iwan Gabovitch with permission for CC0 |
| Human body of MakeHuman (data files only) | The MakeHuman team | Base of the courier, the arms and the guards. The data is CC0; **the program's own code is AGPL and is not used** |
| Impact Sounds, Particle Pack | Kenney | Impacts, smoke, sparks |
| Universal Animation Library | Quaternius | Roll and crouch poses (`CrownClips.inl`) |
| Flight Helmet | Khronos sample assets | Older helmet |
| Older field recordings | Freesound authors, each listed in `CREDITS.txt` | Old sound set, still selectable in the settings |
| Running motion, subject 09 | Carnegie Mellon University Graphics Lab | Running cycle (`IntakeGait.inl`) |

The files come from `github.com/zuujis-cc0`, which mirrors Poly Haven, ambientCG and OpenGameArt together with their licences. **Do not trust its label alone.** We opened every pack: `energy-drain` was listed as CC0 but carried CC BY-SA 3.0 in its own file and was removed. `gunshot-sounds` carries CC BY 3.0; it is in the ledger and **not** in the game.

## Free, with the licence text beside the files (SIL Open Font License 1.1)

| Asset | Author | Used for |
|---|---|---|
| Barlow Condensed, four weights | The Barlow Project Authors | Everything the game writes on the screen. `Content/Type`, licence beside it |
| Courier Prime, two weights | The Courier Prime Project Authors | Typed lines: letters, contracts, telegrams, notes. `Content/Type`, licence beside it |

## Made for this project

| Asset | How | Where |
|---|---|---|
| Fourteen guns, medicine, arms, courier, its four plates, the mattress and the stretcher of the big packs, the Vielle, the KETTLE, the DIAPASON | Sculpted, unwrapped, baked and painted at 4096 by our own C++ workshop, the Forge | `Art/Milestone1/Atelier/arms_*.cpp`, `crew_*.cpp`, `meds.cpp`, `vielle*` |
| Hosts, Stokers, walking bells | The same workshop, older method | `Art/Milestone1/Atelier` → `Content/World/Cast` |
| Hospital and warehouse: building, 139 kinds of own furniture, light | Our own generator and light calculation | `Art/World` |
| Every sound that is not a recording, and every mix of recordings | Our own sound foundry, 833 takes in 274 groups | `Art/Milestone1/Sound` |
| Street buildings and older guns | Blender | `Art/Foundry`, `Art/Works`, `Art/Switchyard`, `Art/Reclaim` |
| Materials and shaders | Our own | `Art/Milestone1/Shaders`, `Art/World/Shaders` |
| Badges: twelve shapes, 24 signs, the names and words the dice know | Drawn as outlines in Python, struck by the game itself | `Art/Milestone1/badges.py`, `Source/Dustwake/Enamel.cpp` |
| Letters, notes and names of the story | Written for this game | `Source/Dustwake/Story.cpp` |
| `Art/cement.png`, `road.png`, `sky.png`, `courier.png` | Generated with ChatGPT for this project (the files carry OpenAI's origin mark). `T_Form_*` and `T_Road_*` are made from two of them | `Content/Relay`, `Content/World/Maps` |

## Third-party code

| Code | Licence | Where |
|---|---|---|
| xatlas, Jonathan Young and contributors | MIT, notice at the top of the files | `Art/Milestone1/Atelier/xatlas.*`, tool only |
| MikkTSpace, Morten S. Mikkelsen | zlib licence, notice at the top of the files | `Art/Milestone1/Atelier/mikktspace.*`, tool only |
| FidelityFX Super Resolution 1.0, AMD | MIT, notice in `CREDITS.txt` | Browser preview only, `Bench/web/page/glsl.js` |

Tools we call but do not ship: meshoptimizer (MIT) thins the scans for the browser preview; YAMNet (Google, Apache-2.0) listens to our sounds and says what it hears, `Art/Milestone1/Sound/judge.py`; Emscripten builds the browser preview.

## Epic Games content: not in this repository

The mannequin with its animations and the effect `NS_Damage` come from Unreal Engine 5.8's own templates. Epic's licence does not allow publishing them. `Config/EpicFiles.txt` lists all 129 files with fingerprints, and `setup.ps1` copies them out of the engine on your PC. Our characters use the mannequin's skeleton, so the project needs these files.

Also left out, because they contain mannequin geometry and the game no longer uses them: `Content/Relay/Foundry/SK_Transit`, `SM_Gauntlet`, `SK_Line*`, `SK_Sparrow*`, their sources in `Art/Foundry`, and the old costume files `Content/Wardrobe/*.dwf`.

Unreal Engine is subject to Epic's licence: https://www.unrealengine.com/eula/unreal

## Rules for new assets

1. Write the line here **before** the file is committed: name, author, page, licence. Downloads go into one of the three ledgers.
2. Open the pack and read what lies in it. The label of a download page is not enough.
3. This repository is public. Anything from Fab, the Epic sample projects or a sound pack such as Sonniss may be used in the game, but its files may usually **not** be published here. Keep them in an ignored folder and describe in `HANDOFF.md` how to fetch them.
4. No assets, recordings, names or silhouettes from other games. No licence that forbids selling the game, and none that would spread to our code (NC, GPL, SA).
