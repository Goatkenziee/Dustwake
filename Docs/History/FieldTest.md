# Choir District movement and combat test

The Windows development branch is production/feel. Launch Dustwake.exe inside Dustwake Playtest. PLAY.txt describes the controls. The previous Lab and the 0.9 output are separate.

## What to watch

The two main recordings use the same timed control inputs in the same street. The new movement settings change how far the courier gets, so enemy timing, scenery at a given instant and the exact hit locations can differ. Before uses the Lab code with the input and capture harness added. After uses the playtest build. Hands repeats the route with a test camera and keeps the body visible during the burst and reload. Look for foot drift at the stop, any sudden rotation at the roll exit, the support palm beneath the fore-end and the travel of the turquoise clip. The test fires into the ground and metal. It does not establish damage or hit reactions on a live enemy.

| Time in video | Action |
|---|---|
| 0.3â€“2.8 s | Sprint, release and turn |
| 2.8â€“5.6 s | Sprint, slide, roll and recover |
| 5.8â€“8.4 s | Jump, land on the grate, crouch and sidestep |
| 8.7â€“10.2 s | Aim, single shot, short burst and impacts |
| 10.3â€“11.9 s | Clip in Flux Spine and fire again |
| 11.9â€“14.6 s | Reload and settle |

Use the Before, After and Hands event traces for the simulation timeline. The Windows game rendered the uncut frames at a fixed 30 steps per second. Each WAV comes from the Unreal output submix during that same run, with music disabled in game. H.264 and AAC were encoded directly from the frames and corresponding WAV. No post-mix, cuts, interpolated frames or soundtrack replacement. The last audio block and final video frame can end a few hundredths of a second apart. See Review/Results.txt for separate wall-clock measurements and Review/Integrity.txt for the backup and build checks.

The lineshield stress case deliberately triggers the shield-break visual and sound at 10.5, 12.1 and 13 seconds in simulation time. It does not cause damage. This case is separate from the recordings. The normal route leaves damage, animation, enemies and terrain responses active. The local shield break uses the flash, light and game fragments without a second Niagara effect next to the camera. Other players still see its plume.

## Changes and limits

The UE 5.8.3 project uses a custom C++ courier with retargeted clips, pose blending and arm correction. The gait and footfall events now share one cycle driven by ground distance. The average intended distance per step is 206 cm at sprint, 151 cm at jog and 89 cm crouched. Maximum movement speeds are 636, 414 and 163 cm/s respectively. Speed, stopping, steering, recovery and camera height ease through transitions. The glove meshes still have limited finger articulation. There is no new motion capture, full motion matching or newly installed Fab character here.

Both arms target the moving TIMMY II receiver in shoulder view. The existing first-person rig uses its own hand animation. The support hand and receiver move forward to make room for the latch. Shoulder view still has no separate finger-grasp animation. The detachable Flux Spine is a side clip. J seats it with a short mechanical cue. It shortens the shot interval by 26 percent, about 35 percent more shots per second, with extra kick. It does not add ammunition. In tier order 1, 2, 3 and Animal the nominal shot intervals are 64, 59, 53 and 48 ms before the clip. The test starts at tier 1. The maximum-cadence check is separate.

Boot cues use map zones for road, grate, gravel and interior flooring. Local left and right plants have a small stereo offset. Remote cues use the listener position, falloff, delay and a cover trace. Exertion governs breathing. Weapon and impact layers respond to shot events, distance, nearby surfaces and obstruction. Reload events follow elapsed reload time, with release, cloth, seating and catch accents. WrenTrack.cpp mixes samples already in memory. The packaged build requests five 1024-frame blocks at 48 kHz and single-threaded source processing inside the mixer to avoid waiting for task workers under load. End-to-end input and audio latency was not measured.

## Reproduce

Open the workspace root containing work and outputs. Use Art/Feel/Tests/lineqa.ps1 with cases line,lineshield,linerepeat,linehandsfilm,linefilm,weapons,peak60,route and prefix cut against outputs/Dustwake Playtest. Preserve existing Review files first if retaining previous takes. The scripts assume work/Production, the staged Windows game and FFmpeg on PATH. The filmline.py arguments are before, cut or hands. To reproduce Before, use a separate checkout of c6f238c. Copy LabDistrictLine.inl to Source/Dustwake/DistrictLine.inl and include it immediately before the DemoElapsed step check in CrownTest.cpp, after the input and view lambdas. Build against the Lab content and run linebeforefilm with prefix feel. The QA scripts use the working directory and the relative game path passed to lineqa.ps1. Do not overwrite either backup. The crew.ps1 tests use loopback, force a down and bring a rescuer into range. No physical gamepad, remote latency, matchmaking, console build or public service has been tested.

Art/Feel/takes.py regenerates the sound bank from source cuts using NumPy and FFmpeg. Art/Feel/split.py separates Timmy.dwf into the receiver and clip. CREDITS.txt records the licenses and adaptations. Local tests use the existing cooked content and a rebuilt native game module. Use the packaged Playtest for evaluation.
