# Cabin cast | Mechanics proxies

These six self-contained GLBs support body movement tests. They share two stock adult bases and a common set of joint names. They are outside Unreal Content and have no effect on the current executable. Dev remains audio-only. No story or dialogue changes are included.

![Top row Arjun, Faiz and Joseph. Bottom row Meera, Leela and Tara.](Lineup.png)

## Source and consent record

- Quaternius publishes [Universal Base Characters](https://quaternius.com/packs/universalbasecharacters.html) under [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/). This set uses the Standard Superhero male and female body, eye and eyebrow meshes with their original skinning and skeletons.
- Retrieval came from the [CanvasPro mirror and source note](https://github.com/olccamy/CanvasPro/tree/e56c521f6e2d27908ec33b7175ea04215fe3a03c/assets/characters/quaternius/universal-base). The pinned input [hashes](base.sha256) verify reproducibility against that copy. They are not publisher signatures. The mirror's application code is excluded.
- Codex authored the Blender scripts, clothing geometry, accessories, procedural hair, material assignments, weighting adjustments and previews with AI assistance. All clothing colours and shapes are approximations of the [existing cast brief](../../docs/story/CHARACTERS.md). No vendor textures are required to load the GLBs. Disclose AI involvement at release review. Upstream AI involvement is unknown.
- No scan, identifiable performer, portrait image, actor voice or motion capture was used in these files. No performer permission is claimed. CC0 does not clear separate privacy or publicity rights. Obtain written consent before incorporating someone's likeness, performance or voice. The older walking FBX and casting portraits remain outside this set.
- Budget was zero rupees. The six exports total 5,626,788 bytes. The ignored Base cache occupies about 31.5 MB. Only the exported models use Git LFS in this folder.

## Visual review

| File | Identifying details | Check during subsequent animation work |
| --- | --- | --- |
| [Arjun](Arjun.glb) | Swept hair, charcoal shirt, [pale left shoulder repair](Arjun-back.png) | Shoulder view, arm reach and crouch |
| [Faiz](Faiz.glb) | Broad olive jacket, ink cuff, short hair and greying beard | Grip and elbow contact |
| [Joseph](Joseph.glb) | Silver curls, glasses, moustache and checked shirt | Frame clearance and seated eye line |
| [Meera](Meera.glb) | Rust tunic, side braid and sling | Braid and strap clearance during phone use |
| [Leela](Leela.glb) | Navy jacket, bun, teal scarf and nameplate | Scarf and shoulder movement |
| [Tara](Tara.glb) | Maroon hood, short curls and gold earrings | Seated gesture and bag reach. The bell belongs to the cabin prop |

## Technical limits

Blender 5.3.1, metres, T-pose, Blender +Z up and facing -Y. GLB stores glTF axes. All six have one armature and four mesh objects. The male and female rigs have different rest lengths. Original root position is preserved. Soles sit approximately 8–10 mm below zero. Check contact offsets on import. Do not apply a shared scale correction across both rigs.

The [round-trip results](review.json) cover hashes, height bounds, triangle counts, maximum influences and a reversible lower-arm pose. All six have 65 joints with matching parents and normalized weights, at most four influences per vertex. Review rotations only affect the rendered previews. The exports contain no animation tracks.

These are provisional bodies. The shared faces, simplified hair and fitted garment edges need further work. Garments may intersect in extreme poses. There are no lip shapes, jaw controls, cloth physics, LODs, collision assets or in-engine performance measurements. Check one seated speaker before expanding to production faces. This check does not establish Unreal retargeting or animation rights.

## Reproduce from the repository root

Use Git LFS to retrieve the GLBs. For validation only, run review.py without downloading the source cache. Rebuilding replaces the derived GLBs, so preserve any manual changes first.

~~~powershell
$blender = 'C:/Program Files/Blender Foundation/Blender 5.3/blender.exe'
$cast = 'ArtSource/Cast'
& "$cast/Fetch-Bases.ps1"
& $blender --background --factory-startup --disable-autoexec --python-exit-code 1 --python "$cast/build.py"
& $blender --background --factory-startup --disable-autoexec --python-exit-code 1 --python "$cast/review.py"
& $blender --background --factory-startup --disable-autoexec --python-exit-code 1 --python "$cast/review.py" -- Arjun
~~~

Inspect Saved/Cast for the new reports and previews. The review script uses an empty scene and never modifies the GLBs.
