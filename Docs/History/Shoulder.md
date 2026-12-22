# Dustwake at Intake 03

This Windows development build runs in Unreal Engine 5.8.3. Open Dustwake.exe to play.
Use Watch camera.cmd for a repeatable input sequence. View.mp4 is the capture of that sequence.
The archived 0.9 build and the previous Handling folder remain separate.

## Camera

Runner.cpp computes a curved push around the shoulder, eases lens angle and lateral offset,
and follows the receiver from its third-person transform into the near view. It keeps look
input direct. The collision sweep retracts quickly and lets the camera back out gradually.
The first-person hands and the courier are still separate rigs. In the open lane, the camera
moves past the hood before switching rigs. Tight walls can still force an earlier handoff.
The crown clearance adjustment applies during B. V and B are accepted during dodges.
View saves coalesce for 0.92 seconds. Test runs disable writes to the normal save.

## Movement and art

The in-place forward jog and sprint use two 120 Hz Carnegie Mellon runs. They are fitted to
the courier, phase aligned to left and right contacts, and resampled into 48 intervals each.
Speed and direction control their influence. This is a blend of distance-driven cycles and
the original directional rifle animations. Slide, crouch, roll and jump retain the earlier
implementation. The rifle grip and ground adjustments use the existing arm and leg solvers.
The timing of the footstep events follows travelled distance. The existing weapon, voice,
movement and machine audio remain in use. See CREDITS.txt for the underlying recordings.

The street-facing walls of Cinder and Signal use modular brickwork, machine shutters,
trim and windows. A suspended crane, overhead traction feed, transformer poles and utility
boxes occupy the existing district. A game-only archive supplies ten material groups with
mip chains. Light direction, skylight, fill, contact shadows and distance haze were adjusted.
The exterior garage shutters are closed, and both halls retain the original end entrances.
The model batches use dynamic meshes loaded during street dressing. The archive adds
about 102 MiB on disk. They still need production streaming and distance LODs.

## Rebuild

Use the Unreal project in work/Dustwake on branch production/shoulder. Python 3.11,
NumPy and Pillow are needed for asset conversion. Run Art/Shoulder/cycle.py and
Art/Shoulder/loftpack.py from that project. They write Source/Dustwake/IntakeGait.inl
and Content/Wardrobe/Loft.dws respectively. The original .asf, .amc, .gltf, .bin and
maps are included. Source/Dustwake/DistrictLine.inl contains the development-only
input test. Art/Shoulder/shoulder.ps1 is the launch harness when used from the
workspace root, where it writes logs into work/Production.

## Remaining limits

The original courier is still skinned on the CPU. The outfit can shimmer in motion,
the sleeve edges can intersect and the backpack remains relatively rigid. The perimeter
and some secondary structures are simplified. This build uses Direct3D 11, temporal AA,
screen-space reflections and screen-space indirect light. It does not have a MetaHuman
outfit, Epic's Game Animation Sample, a motion-matching database or a Lumen lighting pass.
The launcher library showed no products during inspection. No paid items were acquired.
The next animation reference to test is Epic's Game Animation Sample for UE 5.8.
https://www.fab.com/listings/880e319a-a59e-4ed2-b268-b32dac7fa016
