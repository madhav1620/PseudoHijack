# Seated cabin extras

The ten interchangeable parts use the six [cast models](../Cast/README.md), derived from Quaternius Universal Base Characters (CC0 1.0). The linked record includes provenance and the original asset hashes. Codex generated the poses, accessories, mesh reduction, colour masks, import and runtime code with AI assistance. No additional scans, likenesses, performances or voice files were used.

## How the cabin is assembled

- PHPassengers.cpp receives actual seat positions from PHAisle.cpp. Both modes use seed 4719 and leave gaps for props, training stations and Tara. The seating layout is cosmetic and carries no evidence, suspicion or save state.
- Four lap poses and six heads use a shared collar pivot 133 cm above the floor. The common material reads three linear RGB values per instance for clothing. Vertex alpha selects fixed colours for skin and accessories. One batch per part keeps the number of components independent of headcount.
- Only heads within 5.6 m move. The motion fades out over the last 2.2 m. Bodies are fixed, with no collision or individual AI. The named standing roles and the two temporary walking extras use the existing animated cast separately. Repeated faces, rigid hands and limited expressions are expected in these prototypes.

## Rebuild and check

1. From the project root run Blender in background with --factory-startup --python ArtSource/Passengers/bake.py. Run preview.py the same way to check six pairings. Intermediate FBXs, triangle counts, bounds and the preview go in Saved/Passengers.
2. Run UnrealEditor-Cmd against the project with -EnablePlugins=PythonScriptPlugin -run=pythonscript -script=<absolute path to import_ue.py> -unattended -NullRHI -ini:Engine:[ConsoleVariables]:Interchange.FeatureFlags.Import.FBX=0. The importer only creates missing assets. It validates existing meshes without reimporting them. Use a clean destination for a fresh bake.
3. Package Windows Development into Saved/Development. Run with -PHMovementTest -UseFixedTimeStep -FPS=30 to check seat pairing, component counts, collision, lanes and reserved seats. The test captures Passengers.png in the packaged Saved directory.
4. Run ./ArtSource/Passengers/measure.ps1 -Name populated in PowerShell 7 for an offscreen real-time 1920 x 1080 PHRowTest. This records the process peak working set and samples Windows dedicated GPU memory by PID at roughly 400 ms plus query time. A zero GPU result means the counter may be unavailable. Use a different name for each run.

## Memory check on the development laptop

Windows 11, Core i7-13645HX, 16 GiB RAM, RTX 5050 Laptop, driver 610.74. One successful row-eight run per build, identical resolution and test options.

| Build | Peak working set | Highest dedicated GPU sample |
| --- | ---: | ---: |
| 4e49157 | 1,196,732,416 B | 490,201,088 B |
| 103 extras in 190 seats | 1,246,552,064 B | 491,241,472 B |

Both measurements fall below the [8 GiB process and 6 GiB graphics budgets](../../docs/adr/002-rendering.md). The difference includes normal run-to-run variation and changes to standing characters. Sampling can miss transient peaks. This test does not certify frame-time targets or other hardware.
