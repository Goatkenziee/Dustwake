# Dustwake Crosswind

An Unreal Engine 5.8 Windows development build on the existing Choir District.
The parent is production/feel at c00f5ea. The archived 0.9 branch is stable-0.9.
Use PLAY.txt for the route and CREDITS.txt for sources, edits and license links.

## What to watch

Start in the shoulder view. Watch the torso, hips, shoulders, head and pack through
acceleration, braking and turning. The current courier uses the previous skeleton
and stride timing with procedural posture changes. This pass adds no motion
capture or finger rig. Watch for remaining wrist slip, foot skating and wall
clipping, especially when turning while running against a corner.

Tap V from open ground and beside a wall. A short eased shoulder move replaces
the instant camera jump. The arm retracts quickly for obstructions and recovers
more slowly. Two distance thresholds avoid repeatedly hiding and showing the
courier at one distance. There is still a discrete change of visible bodies
between perspectives. The local shot uses the cached view. Remote authority
retains the existing fallback, so multiplayer aim needs a separate session.

Compare isolated shots with held fire, then fit Flux Spine. The attack, lower
body, action, decay and impacts use separate cues. The existing Studio selection
is still in the mix. The bank uses filtered, pitch-adjusted and layered edits.
Listen to the wind between shots and under overhead cover. Some near vegetation
bends from the base and smoke drifts. Distant vegetation stays instanced.
The test street is still built around the original district and courier.

## Editable sources

Art/Weather/assetswind.py reads the five 1K glTF bundles in that folder and
writes Content/Wardrobe/Station.dws. It retains 512 px runtime material maps,
flips normal Y and packs metal, roughness and AO. Station.inl reads this file
into native runtime geometry and uses a cooked material. These nine decorative
placements have no gameplay collision. There are no new editor-imported meshes
or Nanite assets. Original material sources remain available for a future cook.

Art/Weather/weatherbank.py uses the local MP3s, Sources WAVs and Art/Production/Cuts
to write Content/FieldTakes/Weather.dwpcm. The bank has 40 stereo edits at 48 kHz.
Run the two scripts with Python, NumPy, Pillow and FFmpeg. Copy the two outputs
to the same relative Content paths in the Windows test build before testing.

## Repeatable checks

From the workspace root use work/Dustwake/Art/Weather/qa.ps1 with cases
'line,linerepeat,lineshield,weapons,peak60,lineswitch,linefilm,linehandsfilm'
and a fresh prefix. The second argument is the Windows build directory and the
third is the prefix for logs under work/Production. Run 'route' separately.
The last two film cases overwrite the raw frame sequences and game mixer WAVs.
Back those up before another run. Use filmline.py and side.py in Art/Weather
with the same prefix to encode the two reviews. They overwrite After and Hands.
The comparison baseline is the original Playtest Review/After.mp4 and After.wav.

Review/Results.txt in the Windows folder records the test conditions. Film runs
use a fixed simulation step. Assess latency and responsiveness in manual play.
