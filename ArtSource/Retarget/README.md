# Cabin cast motion

[Character sources](../Cast/README.md) and [animation sources](../Motion/README.md)
describe the CC0 inputs and project-authored work. The generated poses below
use exported animation transforms on the colored Blender characters.

![Walk, crouch walk, left turn, jog, idle and sprint](poses.png)

## Unreal assets

Under /Game/Characters/Cabin, SK_Arjun_Skeleton serves Arjun, Faiz and
Joseph. SK_Meera_Skeleton serves Meera, Leela and Tara. Each skeleton has
eight A_<lead>_<clip> sequences at 30 Hz. Native forward is +X, left is -Y,
up is +Z. Keep mesh yaw at zero relative to a +X actor. Use capsule-bottom
height for the animated origin. Root motion stays off. Turn clips expect
one second of actor yaw following smoothstep, left -90 and right +90 degrees.

The bake preserves target bone lengths and maps source rotations relative
to the source reference mesh. It scales pelvis travel by rest hip height,
then offsets the pelvis using the lowest skinned shoe points. Horizontal
correction cancels estimated support motion with a periodic boundary.
Jog and sprint have flight intervals. Sprint contact timing depends on
this particular 21-sample take.

| Lead | Walk | Crouch walk | Jog | Sprint |
| --- | ---: | ---: | ---: | ---: |
| Arjun, cm/s | 100.34 | 61.22 | 614.03 | 933.47 |
| Meera, cm/s | 95.04 | 56.33 | 593.85 | 906.47 |

For moving clips start with playback rate = horizontal speed / clip speed.
For Arjun at the existing 158, 86 and 360 cm/s caps, that gives about
1.57x walk, 1.40x crouch walk and 0.59x jog. Assess cadence before choosing
blends. Sprint is much faster than the current run cap.

## Verification and limits

[Measurements](report.json) use centimeters. Slip is the weighted mean
horizontal displacement of shoe vertices near the ground over one 30 Hz
contact interval, measured with simulated forward travel or turn yaw.
The worst interval was 2.058 cm in Arjun's crouch walk. This metric can
hide movement of the less loaded foot. Floor and seam checks use the
exported FBX. Joint error compares nine world-space landmarks per sample
against Unreal with the Y sign converted. It does not measure rendered
skin deformation, animation blending, capsule movement or uneven floors.

Unreal regenerated bind poses and supplied missing UVs for detail meshes.
The flat colors require no textures. The preview shows tunic clipping
around Meera's hip in the jog. Check garment fit and hand clearance in
close shots. No live pawn assignment or runtime performance test is included.

## Rebuild in a disposable checkout

Use the motion rebuild script first to populate Saved/Motion. Run the
following from the repository root with the editor closed. The importer
creates missing assets and validates existing ones. For a fresh bake use
a checkout without generated Cabin packages. Compare Saved/Retarget/report.json
with the tracked report before accepting any changes.

~~~powershell
$blender = 'C:/Program Files/Blender Foundation/Blender 5.3/blender.exe'
$editor = 'C:/Program Files/Epic Games/UE_5.8/Engine/Binaries/Win64/UnrealEditor-Cmd.exe'
foreach ($stage in 'bake','check','preview') {
    & $blender --background --factory-startup --disable-autoexec --python-exit-code 1 --python "ArtSource/Retarget/$stage.py"
    if ($LASTEXITCODE) { throw $stage }
}
& $editor "$PWD/PseudoHijack.uproject" -EnablePlugins=PythonScriptPlugin -run=pythonscript "-script=$PWD/ArtSource/Retarget/import_ue.py" -unattended -nop4 -nosplash -NullRHI -NoLiveCoding '-ini:Engine:[ConsoleVariables]:Interchange.FeatureFlags.Import.FBX=0'
~~~
