# Dustwake weapon and movement test

This is a separate Windows test build on production/handling, based on
production/crosswind at a2fb817. Keep the older folders and saves intact.
The comparison runs use the Cut test account. Play by hand from Dustwake.exe.
Review the grip during ADS, fitting the clip, sliding, rolling and reloading.
Check corners and fast camera switches with V from both shoulders.

## What changed

The earlier receiver used corrugated iron and rusty panel materials. The
receiver and the separate clip now use a common 2048 px material with UV
islands for each projection and a bake of the occlusion from the actual
geometry. The marks and progress display stay separate. The mask uses
the existing material with packed metal, roughness and ambient occlusion
inputs. The three uncompressed maps consume about 48 MiB before overhead.
Mipmaps and platform-specific GPU texture compression are still needed.

The third-person garment now follows a 64-joint palette with the original
Manny hand skin weights. The existing rifle animation drives the fingers.
A new gathered collar covers the previously exposed join under the helmet.
The weapon frame is constrained to both reachable wrist targets before
two-bone IK. The supporting arm follows the moving magazine and clip.
The roll uses retimed poses, asymmetric knee flexion and a floor correction.
The near-view arms still use their separate animated hand mesh. Wrist reach
is a mathematical check, not a per-finger collision or foot planting test.

Each shot event sends the receiver back, transfers the motion into the
shoulders and moves the action on its own return curve. A short light at the
muzzle and expanding gas lead the smoke. Concrete and metal hits have
different debris and sound. The new sampler layers consecutive slices from
real burst recordings with the selected Studio voice, mechanical action and
room returns. Shots are scheduled only when requested. The last shot retains
its longer decay. CREDITS.txt gives sources, licenses and mixer slot numbers.

## Rebuild editable assets

Run Art/Handling/armours.py, receiver.py and tailoring.py in the project's
Python environment with NumPy, Pillow, Blender bpy 4.3 and FFmpeg available.
They read the checked-in original recordings, maps, earlier split receiver
meshes, hand skin weights and garment OBJ sources. They produce five separate
runtime files in Content/Wardrobe and Content/FieldTakes. readskin.py is only
needed to re-extract the weight table from the matching local Epic export
work/export/SKM_Manny_Simple.fbx. The existing Unreal packaging settings
stage Wardrobe and FieldTakes as loose NonUFS directories.

## Repeat the tests

From the workspace root, use work/Dustwake/Art/Handling/binding.ps1 with
'linefilm,linehandsfilm,linearmorfilm', 'outputs/Dustwake Handling' and a fresh
log prefix as its three arguments. This overwrites raw capture files. Run
checkcuts.py with the same prefix to encode new After, Hands and Armor files.
Keep a copy of the previous reviews before re-running. Logs are under
work/Production. Run gripsummary.py with the prefix followed by linefilm
as a single argument. The normal play path never enables the recording,
wrist telemetry or automated aim. The ArmorCheck switch lives inside the
non-shipping DistrictLine test and only changes camera inputs.

The comparison uses identical timed inputs with the game music disabled.
Enemy motion, impacts and damage can vary independently. The fixed-step video
does not demonstrate real-time performance. See Review/Results.txt for the
live frame-time checks and known limitations. The previous Crosswind.md
and FieldTest.md describe earlier passes.
