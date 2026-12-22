# Historical notes for the Lab build

See [FieldTest.md](FieldTest.md) for the current Windows playtest. The following results belong to the earlier Lab branch.

# Dustwake · Choir District field test

This is the private Windows development branch **production/choir**. The separate **stable-0.9** branch and both original output folders remain available. The package uses its own Saved directory. It does not import saved games or spend money.

## Play

Launch **Dustwake.exe** at the top of the Dustwake Lab folder. Keep the Engine and Dustwake folders beside it. **Enter** deploys on the regular route. **H** drops into the Bellmother hunt on the same map. Use **V** to change view. Aim with the right mouse button, fire with the left and reload with **R**. **J** toggles the turquoise Flux Spine on TIMMY II. Move with WASD, sprint with Shift, press C during a sprint to slide and use Alt to roll. Use E at salvage and extraction points.

Open **Courier / Stash** to improve the starting tier. Eight hits on a live machine advance one field tier up to A. This field gain resets when a new run begins. The locker upgrade persists. The figures below are target rates, rounded to the nearest round per minute. Frame pacing and network conditions affect actual timing.

| Receiver | Upgrade cost | Base RPM | With Flux |
|---|---:|---:|---:|
| 1 | Included | 938 | 1,267 |
| 2 | 75 SC | 1,017 | 1,374 |
| 3 | 150 SC | 1,132 | 1,530 |
| A · Animal | 225 SC | 1,250 | 1,689 |

Flux shortens the shot interval by 26%, increasing rate by 35.1%. It increases recoil and spread. The 30-round magazine depletes quickly. Animal is the fourth and final tier. The red strip displays the active tier. The turquoise element pulses when the attachment is engaged.

## Audio Studio

Press **L** at the main relay. Choose a source and a take. **Pin as A** keeps one as a reference while another is selected as B. Use A and B to replay, arrows to change B, Space to stop and F to favorite. Click one of the five rating buttons to score a take. **Apply to game** or **Enter** saves B. A star rating or favorite alone does not change the equipped sound. The turquoise line marks the live choice. The Studio file sits beside the profile under Saved/SaveGames. Each category stores one choice. A CRC protects the file against partial writes.

The default TIMMY II voice is Deep bore. Try Iron jaw for a harder metal strike or Undertow for a darker body. The test button cycles through the yard, Animal plus Flux, a kiln and a distant perspective. Footstep tests offer pavement, gravel, steel and tile. The nine categories contain six authored variations apiece. The recordings share source libraries and some layers. They are not 54 separate commercial sound packs. The six gun voices belong to TIMMY II. The older music and mix controls remain available.

The game schedules the layers on the Unreal audio thread. Local reflections depend on room probes. Field cues include distance delay, stereo positioning, obstruction testing and low-pass filtering. Footfall layers depend on surface and movement. The flare launch and overhead burst have separate sound selections. The district ambience and equipment also follow Studio choices.

## Character and world

The locker has a live fitting view with rotation, zoom, three jacket colorways, a carrier toggle and save or cancel. The same fitted courier remains in use. The IK pass places both arms against TIMMY during ordinary movement and leaves reloads, slides and rolls to their own poses. The existing movement set includes directional walking, running, crouching, sliding, rolling, airborne poses and foot placement. Hands still need a finger and grip polish pass. There is no new face library, helmet or armor wardrobe, motion matching database or climbing system.

The route stays in Choir District. New dressing clusters surround the pump intake and incinerator lane. Existing licensed meshes and materials are instanced in 33 groups with 5,185 placements across the district. Destruction uses pooled Niagara fragments, lights, smoke cards and streamed materials. Red distress and green machine flares have distinct launch and airborne events. The current renderer uses DirectX 11, temporal antialiasing, screen-space lighting and reflections, conventional shadows, texture streaming and ambient occlusion. It lacks a validated Nanite and Lumen path. No new factory interior or photoreal character was imported.

## Assets and compatibility

The installed engine's Build.version reports **Unreal 5.8.3**. Fab, Pose Search and MetaHuman tooling exist locally. Searches covered Epic launcher download and project state, the Fab directory, VaultCache locations, accessible project folders, archives and package names. The download queue and launcher Fab folder were empty. The only local workspace Unreal projects found were Dustwake and Bake. The launcher window stayed minimized. Account ownership and exact installed asset revisions remain unverified.

* [Epic's animation sample](https://www.fab.com/o/news/ten-essential-fab-products-for-animators) has a UE 5.8 revision. Epic's [installation instructions](https://dev.epicgames.com/documentation/unreal-engine/game-animation-sample-project-in-unreal-engine) require a separate sample project. Its project files and animation data were unavailable here.
* The [Techwear listing](https://www.fab.com/listings/1eac3ceb-da4f-45a0-b726-ae91e1eacdcc) describes a .MHPKG outfit for MetaHumans 5.6 and later. The package and matching MetaHuman were unavailable. No import or fit was tested.
* Several factory listings have similar names. The acquired SKU, version and local folder could not be established. No marketplace assets were bought or claimed.

## Review and tests

Open **Review/Compare.html** in a desktop browser. It plays before and after films together, with just one soundtrack audible. Switch the mix to compare them. **Review/TIMMY II.wav** is the unprocessed output of the engine's Studio run. The first six examples are base, then the same six play with Animal and Flux. Each example is 2.5 seconds long in menu order. The game is where ratings and choices persist.

The films use scripted player inputs in the packaged game. Unreal records its stereo output and serial frames together at a 30 Hz fixed simulation step. Music is off. Video encoding uses H.264 and AAC. The adjacent WAV files retain the original master. No replacement soundtrack, level boost or cut within a run was applied. The sound recorder ends about two frames before the final picture. The movement comparison covers the sprint, slide and roll. Combat covers TIMMY fire, reload, machine destruction and the green signal. These are engine captures rather than footage of a person playing.

* A separate real-time 1280 × 720 D3D11 offscreen battle on an AMD Radeon RX 6500 XT averaged **69.85 FPS** over 906 samples. The 95th percentile took **17.45 ms**. Worst case was **383.11 ms**. A serious hitch remains. This short test is insufficient for a sustained performance claim.
* Animal plus Flux fired 30 rounds at each 30 and 60 FPS cap. Measured first-to-last rate was about **1,684 RPM** in both. All 30 reports reached the audio renderer in each run. The base 60 FPS test also played 30 of 30. The final test logs showed four queued buffers and no audio buffer underruns. Windows denied the sandbox access to its audio service watcher and MachineId registry write. Service restart recovery and hot-plug handling remain unverified. Unreal also logged an Enhanced Input subsystem initialization warning. Input here runs through the game's direct controller path.
* The Studio test triggered 54 unique combinations. Saved choice, five-star rating and favorite survived reloading from disk. The test advanced the locker through all three purchases, deployed at Animal and toggled Flux. QA uses a separate profile.
* A packaged scripted route with test assistance extracted three items and cleared one contract in 50.86 simulation seconds. A listen server and client connected on loopback. Both observed two active players with distinct tiers and Flux enabled. The server received both dodge commands. These local checks do not cover Internet conditions, anti-cheat, dedicated hosting or authoritative progression. The server currently trusts profile upgrades within bounded ranges.
* No physical XInput device was detected in any of four slots. The movement film includes a simulated gamepad button event. Hardware, PlayStation builds and certification remain untested.

## Source

Open Dustwake.uproject with the installed UE 5.8.3 editor. A Windows editor module was compiled. The full interactive editor session was not tested. For a fresh clone, install Git LFS, pull the large files and copy Config/DefaultGame.ini.in to Config/DefaultGame.ini before building. Build Editor.cmd and Build Windows.cmd are provided for normal Windows use. The lab executable was compiled and linked against the existing UE build response files, then staged with the compatible 0.9 cooked map and updated loose sound data. No full recook was needed for these code and loose audio changes.

The editable gun and wardrobe are in Art/Shift. Art/Production/session.py rebuilds the 160-cue Studio.dwpcm from 119 saved WAV cuts using Python with NumPy. Its output was independently reproduced byte for byte. CREDITS.txt contains licenses, modifications and attribution. Keep raw library recordings and Epic project sources private. The 0.9 UE archive retains the previous editable field sessions and environment sources.

