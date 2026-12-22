# Monsoon Blue sample row

The project owns the original seat, armrest, sidewall, twill swatch and three-feather motif generated here with AI assistance. No external cabin artwork was imported. Existing passengers retain their [separate provenance](../Passengers/README.md).

Row 9 uses three instanced mesh components. Ten seats share thirteen arms across the three banks. The sidewall unit is centred on the window and rotates 180 degrees for the opposite wall. The visible geometry has no collision. Invisible query shapes preserve the cabin's original cover, camera and movement boundaries. The two local reading lights use the same settings during review and play.

The authoring frame is centimetres with +X toward the passenger's knees. Seat spacing is 63 cm and row pitch is 130 cm. The vertex RGB channels store the finish and alpha drives roughness. Values below 0.25 also drive light emission on lenses and sky. The sky is a fixed dusk insert. The 09 identifier belongs to this sample.

## Rebuild

From the project root run Blender 5.3 with `--background --factory-startup --python-exit-code 1 --python ArtSource/Row09/bake.py`. Intermediate files go in `Saved/Row09`. Run UnrealEditor-Cmd on the project with `-EnablePlugins=PythonScriptPlugin -run=pythonscript -script=<absolute path to import_ue.py> -unattended -NullRHI -ini:Engine:[ConsoleVariables]:Interchange.FeatureFlags.Import.FBX=0`. The importer updates the texture and meshes in `Content/Environments/Row09`. It builds the shared material on first import and preserves that graph on subsequent imports. Keep edits in the source scripts.

Run a Windows Development build with `-PHRowReview -unattended -RenderOffscreen -windowed -ForceRes -ResX=1920 -ResY=1080` to capture six views in the game's Saved directory and exit. The full cabin now logs `PHCabin seats=190 arms=248 bays=48`. The two aisles retain their original crossing gaps. Each bay has a runtime number plate over the sample identifier. Service bays have a brass bar. The reading lights fade with distance. Check the normal opening, bell close-up, crouched approach and camera sweep as well.
