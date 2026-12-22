# Dustwake • Switchyard

This is a development build of the Unreal game on production/switchyard.
The earlier Works branch stays at 2116c6b. The packaged builds have
separate save folders. Use the launcher and controls in PLAY.txt.

## Play and tune

From spawn, step onto the strapped pallet on the right or go straight
to the first loop on the left. Follow the three transmitters in either
direction. The fiction is a trapped maintenance crew calling for the
last train. Each recovered fragment tells part of their story. Tuning
broadcasts your position to machines. Cash out early or risk taking all
three calls for 420 SC and three coils. Calls are per courier.

On the title screen select RUSH-9 with 6 or OXIDE with 7 and press U.
Both have ranks 1, 2, 3 and A. Each level adds two rounds, shortens
the firing interval and reduces recoil. RUSH-9 is a short petrol-blue
automatic with a race sight. OXIDE uses an oxblood shroud, a long
return and a ring optic. TIMMY II retains its own progression and
Flux Spine. The initial draw remains TIMMY II. Draw your gun in the raid.

## Editable source

- Airwave.h holds the signal sites and the timing and capacity curves.
  Pilot.cpp handles controls and the bench. Runner.cpp handles rewards,
  ammunition, recoil, camera, shot direction and replicated state.
- Reel.inl resolves the destination on the server. The clearance check
  uses a standing capsule and a sampled route. Each update sweeps the
  actual capsule and can abort when a new obstacle enters the path.
  C String is a powered pull. It does not simulate swinging or rope
  wrapping. Twelve world-space spans and a ferrule follow each pull.
- District.cpp places service equipment and rooftop stations. Display.cpp
  draws the upgrade controls, range markers and local job progress.
- Kinetics.cpp, TimmyPose.h and Transit.cpp adjust the existing animation
  rig and constrain both wrists. This is the existing body and animation
  library with new equipment and pose work. The receivers share a reload.
- Art/Switchyard/Switchyard.blend contains the editable weapon and cable
  pack meshes. The runtime source of truth is forge.py. Run it with
  Blender 4.3 Python, NumPy and Art/Works present. It writes three
  Wardrobe files and regenerates the Blender scene, so save hand edits
  separately. Materials use the Works atlas and live emissive inserts.
- Run timbre.py with Python, FFmpeg and NumPy. The licensed recordings
  under Art/Works/Sound produce FieldTakes/Switchyard.dwpcm. The main
  attacks are distinct edits from existing recordings. WrenTrack.cpp
  rotates eight attacks per gun. ChoirMix.cpp aligns mechanical and
  reflection layers with the shot and applies distance, panning and
  obstruction to remote reports. See CREDITS.txt for the sources.
- Keep Wardrobe and FieldTakes beside the staged game content. They are
  read as loose files. Avoid distributing the private project or source
  assets as a standalone asset pack.

## Repeatable checks

Use the development executable with -DustwakeTest to avoid player saves.
-DistrictLine -CrownTest -CrownMove -MeasureRaid runs the standard field
test. Add -WireReview for the traversal and weapon sequence or -CheckHands
for third-person tracking. -WireProof uses isolated test currency and
forced round endings to check the upgrade and save logic. -DustwakeRoute
separately walks to a live lift. -LabLink checks two local processes.
The packaged Review folder contains native stereo WAVs and uninterrupted
camera captures. Compare.html switches between the old and new clips.

## Remaining production work

Character geometry, motion capture, custom reloads and lighting still
need an art pass. Cable poses use the existing jump animation. Hook
targets require blocking collision. The bench is keyboard-operated.
Real controllers, high latency, larger groups and console hardware
are untested. The server checks targets and movement but trusts the
player's local unlocks. Public competitive play needs authenticated
inventory, server-side persistence, abuse testing and network tuning.
