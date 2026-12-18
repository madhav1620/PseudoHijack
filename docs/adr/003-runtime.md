# 003 · C++ owns decisions, Blueprints stage the cabin
Status — Proposed at Gate 1.8

## Context
The same story decision can arrive from dialogue, a timeout or a physical interaction. A montage replay must never cause a second death or revive a prop.

## Decision
Begin with one runtime module, PseudoHijack. Separate responsibilities by folders. Add PseudoHijackEditor only for editor-only import checks when needed. It may depend on runtime. Runtime must package without editor libraries. Put automation tests alongside the domain they exercise, behind the appropriate build guards.

| Area | Owns | Reads or calls |
| --- | --- | --- |
| Story | Plain C++ rules, ordered choices, evidence sources, route predicates and outcome | Stable IDs and value types only |
| Session | GameInstance subsystem owns current playthrough and sequenced change notifications | Story, save adapter |
| World | GameMode starts chapter, controller maps input, character handles movement and camera, interaction component checks reach | Session commands and snapshots |
| AI | Perception, disguise recognition, transient suspicion and NPC routines | World events and read-only story facts |
| Narrative | Dialogue adapter, subtitle lookup and scene requests | Session, line catalogue |
| Presentation | Blueprint props, UMG/Common UI screens, Sequencer, animation and audio | Read-only snapshots and notifications |
| Persistence | Snapshot encoding, migrations, slot rotation and load validation | Story value types, never live actors |

Use scoped delegates for decision committed, evidence recorded and scene restored. Include run ID, committed revision and stable scene ID. Commit on the game thread, then publish one snapshot. Unsubscribe on teardown. Reject stale callbacks from the previous scene. On load, rebuild actors from the snapshot before enabling input. Restoration must not replay choice events.

**Example.** After D Help, the session records the choice, derives that Meera can assist and marks the phone crushed. Blueprint plays the cart movement. Skipping the shot still leaves the phone crushed. A duplicated callback returns the current result without another notification. Conflicting writes are rejected and logged.

## Alternatives and consequences
Level Blueprint variables are convenient for isolated scenes but allow contradictory outcomes. Separate plugins for every feature add build overhead for a small team. Keep a testable C++ core and use Blueprint child classes for tunable values, interactions and staging. Test this boundary first with Tara's question and two different witness reactions.
