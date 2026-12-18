# 004 · Ink authoring with an isolated Unreal adapter
Status — Accepted at Gate 1.8

## Context
Writers need reviewable Hinglish lines, English subtitles, timed choices and alternate delivery. The [Inkpot repository](https://github.com/The-Chinese-Room/Inkpot) lists an MIT licence and a UE 5.8 build update. No local compatibility test has run.

## Decision
Choose Ink with Inkpot as the first integration candidate. Store UTF-8 .ink source by chapter and shared scene. Compile to Ink JSON with a pinned compatible compiler. Record the plugin commit, compiler version, licence and notices when acquired. Do not depend on an editor compiler in a packaged game.

Ink requests a line, presents permitted options and returns a stable choice ID. The session checks eligibility and commits the result. Re-enter at a named scene anchor with a fresh read-only projection of story facts. No persistent story mutation inside Ink. UI owns countdown display. Session resolves the first valid response or timeout once. A defaults to Open and E to Listen. F and G have no timer.

| Source | Format and fields |
| --- | --- |
| Lines | UTF-8 CSV keyed by immutable LineId, with SpeakerId, HinglishTake, SubtitleKey, VoiceId, delivery note and optional CaptionKey |
| Localization | Unreal String Table keyed by SubtitleKey or CaptionKey. English launch subtitles, independent of recording language |
| Scene catalogue | Data Assets mapping SceneId and anchor to dialogue asset, sequence and soft voice references |
| Choice contract | Versioned JSON manifest of decision ID, option IDs, timeout default if present, evidence IDs and allowed anchors. C++ alone evaluates consequences |
| Witness record | SourceId, scene, original speaker, observer, evidence ID, Saw / Heard / Inferred, sequence. A repeated claim keeps its source |

Example line PH.C01.TARA.010 has spoken text “Maine suna tha” and subtitle “I heard it.” The source is hearing. Never infer sight from matching text. Use one audio master for the public and full recordings, a shared scrape marker and independent caption keys. The first-pass label remains Voice 2 until the speaker is identified.

## Alternatives and consequences
Yarn Spinner remains a candidate if the Ink integration fails. A table alone is sufficient for a temporary question but unwieldy for authored scene flow. Protect the external adapter boundary. In 6.2, package one question, two responses and a timeout on Win64. Verify subtitle gathering, no editor dependency and correct re-entry after load. If it fails, retain the same line IDs and prototype with a small native table while the integration decision is reopened. No plugin installation at this gate.
