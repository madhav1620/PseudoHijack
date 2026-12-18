# 005 · Versioned checkpoints and chapter forks
Status — Accepted at Gate 1.8

## Context
[One story record](001-story-record.md) governs [the seven endings](../story/FLOWCHART.md). Opening a chapter deliberately can change history. Getting caught during a crossing cannot.

## Decision
Use a versioned binary Unreal SaveGame payload per run. Offer three manual slots initially, chapter-entry snapshots and rotating autosaves per run. Keep accessibility, controls and unlocked recap discoveries in a separate profile. Discoveries must never grant knowledge to Arjun on a fresh run.

| Field group | Stored value |
| --- | --- |
| Header | SchemaVersion = 1, ContentRevision, RunId, optional ParentRunId, monotonic revision and timestamp |
| Resume | ChapterId, SceneId, safe anchor, committed step, stable NPC and prop state IDs |
| History | Ordered decision ID, option ID, timeout indicator, revision, evidence provenance, selected route and delivered line IDs |
| Integrity | Payload size and checksum for accidental corruption. Reject malformed IDs or impossible ordering |

Store names as stable identifiers, never enum ordinals, localized text, live actors, widget pointers or an opaque Ink execution stack. Recompute support, survival and outcome from committed facts. A missing decision is distinct from a committed zero. Resolve changed IDs through explicit content migration tables.

**Checkpoint policy.** Save chapter entries and committed decisions, especially B before crossing, D after the phone choice and F before G. Capture safe resume anchors rather than timers or mid-animation physics. Resume an uncommitted prompt at its start. Restore a completed prompt at its next anchor. Retry movement from current committed memory. Fork from the chosen chapter entry into a new run, keep the parent untouched and drop later choices, evidence and delivered-line history on the child. If no slot is free, request a destination before overwriting.

**Writes.** Freeze an immutable snapshot. Use [Epic’s asynchronous slot saving](https://dev.epicgames.com/documentation/en-us/unreal-engine/saving-and-loading-your-game-in-unreal-engine). Serialize writes per run and queue the latest pending revision. Retain required chapter entries separately. Alternate two generations and show saved only after success and validation. On storage failure keep the previous good copy, show an unsaved warning and offer retry. Never silently replace the active run with an older copy.

**Loads.** Validate both generations and select the newest valid revision. Report fallback. Migrate older schemas one step at a time into a copy. Preserve the original until the migrated copy passes all checks. Refuse newer unsupported schemas without rewriting. With no valid copy, offer another slot. Suspend progression callbacks during restoration.

## Alternatives and consequences
A single overwritten file costs less space but risks losing the last good checkpoint. Saving the entire world ties saves tightly to level edits. Stable anchors need authoring and a migration test for every renamed ID.

## Acceptance
Exercise all 192 decision histories, restore before and after every commitment, then compare the final page and outcome. Check early and late playback, duplicate callbacks, a destroyed phone, full storage, a truncated latest generation, old and future schema versions and independent chapter forks. Confirm the original run survives a child overwrite. These are future engine tests. A design-only prefix check cannot establish disk safety.
