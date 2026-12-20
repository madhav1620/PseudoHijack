# Decision index

- [000 · Planning defaults](000-intake.md) — accepted
- [001 · One story record per playthrough](001-story-record.md) — accepted
- [002 · A single cabin on Windows](002-rendering.md) — accepted
- [003 · C++ owns decisions, Blueprints stage the cabin](003-runtime.md) — accepted
- [004 · Ink authoring with an isolated Unreal adapter](004-dialogue.md) — accepted
- [005 · Versioned checkpoints and chapter forks](005-checkpoints.md) — accepted
- [006 · Windows Development verification](006-build.md) — accepted
- [007 · Local editor automation](007-editor.md) — accepted
- [008 · Movement test aisle](008-movement.md) — accepted
- [009 · Shoulder orbit and row-eight cutaway](009-camera.md) — accepted
- [010 · Reachable interaction targets](010-interaction.md) — accepted
- [011 · Four-slot kit and aisle retry](011-kit.md) — accepted
- [012 · Recognition and the volunteer crossing](012-disguise.md) — accepted
- [013 · Supported intervention](013-intervention.md) — accepted
- [014 · Mission and training mode](014-row-eight.md) — implemented, awaiting gate review

## Gate 1.8 evidence

A design-only enumeration tested 64 binary histories × three statements. At eight boundaries per history the chosen prefix was serialized as JSON, restored and recombined with the remaining decisions. All 1,536 cases retained the ending. Four chapter boundaries per history produced 768 prefix copies with a changed first choice and unchanged parent. Ending totals in order were 24, 48, 40, 12, 28, 28 and 12. This checks the model only. No Unreal binary, plugin or save file was built.
