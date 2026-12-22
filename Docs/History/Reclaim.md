# Dustwake developer handoff

Start in the Dustwake folder. This is the existing Unreal 5.8.3 game for Windows.
The Reclaim branch descends directly from production/switchyard at 2f88513.
The first playable Reclaim checkpoint is 073d987. Keep stable-0.9 as the backup.
The packaged game lives separately in outputs/Dustwake Reclaim.
Do not put Saved, DerivedDataCache or Intermediate under version control.

## Build

Use a short folder path. Extract the project with all Content and Art files.
The handoff archive includes actual LFS content. A Git clone needs Git LFS.
If Config/DefaultGame.ini is missing, copy Config/DefaultGame.ini.in to that name.
Use Visual Studio 2022 C++ build tools and a Windows SDK with UE 5.8.
Check the UE path in both build scripts. Run Build Editor.cmd, then open
Dustwake.uproject and play /Game/Choir. Build Windows.cmd cooks the game.
Keep Content/FieldTakes and Content/Wardrobe as loose staged folders.
Only share the source privately with developers authorized to use the assets.
CREDITS.txt has the asset provenance. No external services are required for solo.

## Continue here

* Source/Dustwake/Sentries.cpp owns server AI, flare alert and drops.
  Host.inl drives stride, sockets and disconnect. HostArt.inl binds the
  three assemblies to SK_Transit. District.cpp assigns replicated mind IDs.
  Common hosts share IDs. Bellmother alone carries ID 8.
* Reclaim.h has the names and memories. Runner.cpp controls the jam, pickup,
  extraction rewards and first contract. Relay.h has the Carried and Freed
  bit masks. The latter persists on the local profile. Keep property names.
  Display.cpp shows the last train roster on M.
* Art/Reclaim/Borrowed.blend and borrowed.py contain editable geometry.
  echo.py uses Python, NumPy, ffmpeg and Art/Works/Sound to write the bank.
  FieldSound.cpp and Cinders.cpp coordinate flare cues. WrenTrack.cpp runs
  the audio mixer. ChoirMix.cpp binds weapon shots to it. Motion.cpp,
  Kinetics.cpp and TimmyPose.h tune movement, aim and response.
* The release target remains one district. Prioritize finish on the first
  encounter. Host movement uses the existing animation clips with distance
  sampling and direct transitions. Check feet and head placement, retarget
  the death and weapon poses, test blocked paths and fast camera turns.
  The enemy steering uses street sweeps, not a full navigation mesh.
  Tune the mix with headphones. Test a second player picking up the core,
  joining mid-raid, extraction rewards and failed extractions. Do a fresh
  cook and a physical controller pass. Nine-rescue campaign balance and
  console performance remain open. Do not claim console or launch readiness.

## Reproduce

In the packaged folder run Watch the Borrowed.cmd. The script uses a
temporary profile. For a new build launch Dustwake.exe with these flags

    -DustwakeTest -CrownTest -CrownMove -DistrictLine -MeasureRaid -MindReview -windowed -ResX=1280 -ResY=720 -d3d11 -AudioMixer

Add -RescueTest -UseFixedTimeStep -FPS=60 to test the quiet branch, forced
successful debrief and an in-memory profile save/load. For a separate real
lift route use only -DustwakeTest -DustwakeRoute -nullrhi -nosound. See
DistrictLine.inl for inputs and compare RECLAIM and LINE in Saved/Logs.
Do not pass any test switches when playing normally. The earlier reports
describe their own builds. Current results are in the packaged Review folder.
