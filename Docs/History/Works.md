# Dustwake Works

This Windows development build uses the existing Unreal Engine 5.8.3 map and
combat code. The four primary weapon slots keep their existing damage, ammo,
range and progression. The blue-green Cinder, ochre Knell and ivory Vespers
use newly modelled receivers and sights. TIMMY II keeps its red progression
display and turquoise Flux Spine. It gains an enamel plate and a feed guard.
The earlier Wren is still selectable.

## Source map

- Art/Works/Works.blend holds the three receivers, TIMMY trim and helmet,
  arranged side by side. Coordinates are in centimetres along the bore.
  TIMMY's core model and the attachment stay in their existing art folders.
- Art/Works/enamel.py creates a shared base colour, DirectX normal and
  packed metal, roughness and occlusion atlas from Metal Plate 02. It needs
  a local Windows font. The runtime stores mip chains in Enamel.dws.
- Art/Works/tools.py and fittings.py create the rigid meshes and UVs in
  Blender. Edit the recipes to regenerate the runtime assets. Saving a
  modified Blender scene alone will not rebuild the game.
- Art/Works/tender.py extends Handling/tailoring.py and the Shift source
  garments on the existing rig. It adds weighted equipment around the chest,
  waist and knees. It retains the previous movement and hand animation.
- Art/Works/dock.py extends Shoulder/loftpack.py with a service wall,
  crate and tool groups, cement sacks and a pipe installation. The smaller
  items are dressing. Existing cover and the extraction route are retained.
- Art/Works/reports.py reads the licensed stereo WAVs and writes Works.dwpcm.
  WrenTrack.cpp schedules the local attacks and ChoirMix.cpp adds action,
  ambience and returns. TIMMY's opening report and successive shots use
  separate pools. Eight edits rotate for each of the other three weapons.
  The existing studio selections remain audible beneath the new reports.

## Rebuild

Use Python 3.11 with NumPy, Pillow, bpy 4.3 and FFmpeg on PATH. Run
enamel.py before tools.py. Run studio.py to pack the preview materials
into the Blender scene. Run reports.py, tender.py and dock.py from the
same source tree. Those scripts resolve the earlier licensed source sets
in Art/Shift, Art/Handling and Art/Shoulder. Keep the binary outputs in
Content/Wardrobe and Content/FieldTakes alongside the packaged game.
Regenerate the game and editor binaries from the Dustwake target and
DustwakeEditor target using the installed Unreal toolchain. The files in
Review are evidence from the local Windows session and are optional for play.

## Repeating the tests

Use the launchers in the game folder. The four-weapon test holds inspection,
aims down the sights, fires, releases the trigger and reloads in each slot.
The test drives the same gameplay inputs for both comparisons. Add
-WorksReview to the district test command to repeat it. -WorksPrior changes
the capture filename only. The archived before run used the prior binary
with the comparison input routine added. A launcher cannot turn new art
back into old art.

The player character still uses the earlier body, motion data and reload
performance. This remains a single-district development build. The first
person view and the world model use different arm rigs. The optic uses
camera field of view and a physical aperture. The new props and surfaces
are concentrated around Intake. See CREDITS.txt for author and license
details, including the Creative Commons attribution for the garments.
