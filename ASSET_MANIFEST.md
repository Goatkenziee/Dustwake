# Asset manifest

Where everything comes from and what may be done with it. `CREDITS.txt` holds the full credit texts and must ship with every build.

## Must be credited (CC BY 4.0)

| Asset | Author | Used for |
|---|---|---|
| "Decoherence", "Resonance" | Scott Buckley, scottbuckley.com.au | Music. The menu shows `SCORE / SCOTT BUCKLEY CC BY 4.0`; keep it there, and credit it under every video |
| Hoffmann Lime Kiln impulse responses | Jack Smith, Juan García, Hashim Riaz, Pau Rosell, OpenAIR, University of York | Room echo mixed into several sounds |
| Survival Guitar Backpack | Berk Gedik, Sketchfab | Older backpack (`Rucksack`) |
| EMT jacket and trousers, biker boots | elvaerwyn and punkduck, Mindfront, MakeHuman community | Older courier clothing, sources under `Art` |
| "fps animated smg" | DJMaesen, Sketchfab | Older reload motion, sources under `Art` |

## Free without conditions (CC0 or public domain)

| Asset | Author | Used for |
|---|---|---|
| Models, surfaces and skies from Poly Haven | Listed per asset on polyhaven.com | Street props, wall and floor surfaces, 127 scans for the hospital. Exact list with sizes: `Art/World/supply.json`; page of each: `polyhaven.com/a/NAME` |
| The Free Firearm Sound Library | Ben Jaszczak, Brian Nelson, Kevin Heras, Matthew Nanney | All gun recordings. Released as CC0 on opengameart.org; one mirror shows CC BY 4.0, so we credit it anyway. Archive `Supply/firearms`, sha256 `cc1ab5a99a0a365105c7c5dd783f4b0b1fe90938114d3ceec53856bfe005f7d6` |
| Impact Sounds, Particle Pack | Kenney | Impacts, smoke, sparks |
| Universal Animation Library | Quaternius | Roll and crouch poses (`CrownClips.inl`) |
| Flight Helmet | Khronos sample assets | Older helmet |
| Field recordings | Freesound authors, each listed in `CREDITS.txt` | Steps, machines, wind, fire, breath |
| Running motion, subject 09 | Carnegie Mellon University Graphics Lab | Running cycle (`IntakeGait.inl`) |

## Free, with the licence text beside the files (SIL Open Font License 1.1)

| Asset | Author | Used for |
|---|---|---|
| Barlow Condensed, four weights | The Barlow Project Authors | Everything the game writes on the screen. `Content/Type`, licence beside it |
| Courier Prime, two weights | The Courier Prime Project Authors | Typed lines: contracts, telegrams, notes. `Content/Type`, licence beside it |

## Made for this project

| Asset | How | Where |
|---|---|---|
| Courier, Hosts, Stokers, bells, seven guns, arms | Sculpted by our own C++ tools | `Art/Milestone1/Atelier` → `Content/World/Cast` |
| Hospital and warehouse building, doors, windows, racks, lamps | Our own generator | `Art/World` |
| Street buildings and older guns | Blender | `Art/Foundry`, `Art/Works`, `Art/Switchyard`, `Art/Reclaim` |
| Materials and shaders | Our own | `Art/Milestone1/Shaders`, `Art/World/Shaders` |
| Sound edits and synthesised sounds | Our own scripts | `Art/*/*.py`, `Art/Milestone1/Sound`, `Art/score.cjs` |
| `Art/cement.png`, `road.png`, `sky.png`, `courier.png` | Generated with ChatGPT for this project (the files carry OpenAI's origin mark) | `Content/Relay` |

## Third-party code

| Code | Licence | Where |
|---|---|---|
| xatlas, Jonathan Young and contributors | MIT, notice at the top of the files | `Art/Milestone1/Atelier/xatlas.*` |
| MikkTSpace, Morten S. Mikkelsen | zlib licence, notice at the top of the files | `Art/Milestone1/Atelier/mikktspace.*` |

## Epic Games content: not in this repository

The mannequin with its animations and the effect `NS_Damage` come from Unreal Engine 5.8's own templates. Epic's licence does not allow publishing them. `Config/EpicFiles.txt` lists all 129 files with fingerprints, and `setup.ps1` copies them out of the engine on your PC. Our characters use the mannequin's skeleton, so the project needs these files.

Also left out, because they contain mannequin geometry and the game no longer uses them: `Content/Relay/Foundry/SK_Transit`, `SM_Gauntlet`, `SK_Line*`, `SK_Sparrow*`, their sources in `Art/Foundry`, and the old costume files `Content/Wardrobe/*.dwf`.

Unreal Engine is subject to Epic's licence: https://www.unrealengine.com/eula/unreal

## Rules for new assets

1. Write the line here **before** the file is committed: name, author, page, licence.
2. This repository is public. Anything from Fab, the Epic sample projects or a sound pack such as Sonniss may be used in the game, but its files may usually **not** be published here. Keep them in an ignored folder and describe in `HANDOFF.md` how to fetch them.
3. No assets, recordings or files from other games.
