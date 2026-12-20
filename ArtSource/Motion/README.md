# Source locomotion

The source mannequin, its rig and six loops come from Quaternius,
[Universal Animation Library, Standard](https://quaternius.com/packs/universalanimationlibrary.html)
([CC0](https://creativecommons.org/publicdomain/zero/1.0/)). The two turns
are project-generated variations of the first idle pose. No recorded
performances or paid packs are required.

The pinned mirror and revision are in rebuild.ps1. prepare.py checks the
SHA-256 digest of UAL1_Standard.glb before opening it. The original GLB
and intermediate FBX files stay local. Unreal assets live under
/Game/Animations/MotionSource and use SK_MotionSource's own skeleton.

| A_Source_ suffix | Input | Samples including endpoints | Seconds |
| --- | --- | ---: | ---: |
| Idle | Idle_Loop | 76 | 2.500 |
| Walk | Walk_Loop | 41 | 1.333 |
| Jog | Jog_Fwd_Loop | 29 | 0.933 |
| Sprint | Sprint_Loop | 21 | 0.667 |
| CrouchIdle | Crouch_Idle_Loop | 89 | 2.933 |
| CrouchWalk | Crouch_Fwd_Loop | 61 | 2.000 |
| TurnLeft90 | Idle + procedural steps | 31 | 1.000 |
| TurnRight90 | Idle + procedural steps | 31 | 1.000 |

## Playback contract

Use 30 fps, centimeters, unit import scale and Z up. The source faces
Blender -Y. Rest pelvis height is 91.67 cm. Keep root motion off.
Character movement supplies travel and facing. Play turns once, supplying
90 degrees of actor yaw over one second with smoothstep t²(3 − 2t)
for normalized time t. Left is negative yaw in Unreal. The animation
contains the weight shift and alternating steps in actor space.
Check foot plants and speed matching on the target character before use.

## Reproduce

With the editor closed, run ./ArtSource/Motion/rebuild.ps1 from PowerShell
in a built checkout. Override -Blender or -Editor for other install paths.
Use a disposable checkout without the MotionSource assets for a fresh
import. Existing packages are loaded for checks and left untouched.
Blender writes Saved/Motion/measurements.json with vertical ranges for
pelvis, left foot, right foot and head, plus the largest distance between
first and last positions for these four joints. Unreal checks the saved
sequences against the expected timing and source skeleton.
