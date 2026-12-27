> **Current campaign** — The owner approved [Seat 14C](story/Seat14C/README.md) under the title PSEUDO HIJACK. Its prologue, eight chapters and three endings supersede the AAJ-406 story, schedule and Tara test below. Human playtesting is pending. Retain technical budgets and phase approval requirements.

# Pseudo Hijack | Game design
A single-player third-person thriller aboard a passenger flight in 2026. One marshal must protect passengers while piecing together a crime he may have misunderstood. Aim for 40% stealth and 60% narrative. Target Windows PC, Unreal Engine 5.8, 1080p at 30–60 fps.

Four chapters in one aircraft with seven endings. Hinglish dialogue and English subtitles. See [intake](INTAKE.md), [deferrals](CUTLIST.md), the [story bible](story/BIBLE.md), [cast](story/CHARACTERS.md), [decision map](story/FLOWCHART.md) and [approved mission](missions/AAJ-406.md).

See the [approved lighting progression](ART.md), [approved sound and voice direction](AUDIO.md) and [Gate 1.8 technical decisions](adr/README.md).

See the [production schedule and vertical slice criteria](PLAN.md) and [Unreal content conventions](CONTENT.md).

The [Phase 3.1 test aisle](features/movement.md) exercises locomotion, cover, vaulting and the crew call panel. The [Phase 3.2 camera](features/camera.md) adds shoulder orbit and a preview of Tara's row-eight perspective.
The [Phase 3.3 interaction test](features/interaction.md) adds reachable inspections of the coat, seat card and bag.
The [Phase 3.4 marshal kit](features/inventory.md) adds four pickups, an evidence locker and an in-memory retry.
The [Phase 3.5 disguise test](features/disguises.md) adds clothing, simulated witnesses and a temporary water escort.
The [Phase 3.6 drill](features/melee.md) isolates the supported R4 intervention and handoff in the right aisle.

The [Phase 3.7 mission](features/row-eight.md) starts at row 10. Use F2 during the opening or on the report for the earlier training cabin.

## Core loops · Approved at Gate 1.5

**Moment to moment.** Notice a sound or gesture, choose a path through the passengers, then inspect an object or question a witness. Watch who reacts and compare the answer with its source. At row 8 the bell draws Tara's eyes down. Asking what she heard preserves that distinction. Naming the coat gives her a phrase she can repeat.

**Chapter.** Read the objective, find a safe approach, commit a decision and see a response. A challenge restores the last safe position and transient props. Recorded choices and their consequences persist. Review the path taken and locked alternatives, then return to a changed cabin.

**Campaign.** Establish the accounts, test the cockpit claim, compare recordings and resolve the standoff. Protecting the hostage and giving an honest account are separate goals. The final page reflects the statement even after a death. Replaying a chapter forks its entry save and preserves the original ending.

**First playable test.** Reach Tara, ask one question and hear it echoed by another witness. Repeat with the other wording. Can a player explain why matching accounts might be unreliable without an explanatory pop-up?

## System dependencies

| System | Requires | Player-visible result |
| --- | --- | --- |
| Camera and movement | Cabin collision, controller and keyboard input | Crouch and cross aisles with a clear view |
| Interaction and items | Movement, reach checks and accessible prompts | Inspect a cuff, carry a prop or change clothes |
| Suspicion and crowds | Sightlines, sounds, clothing and recognition | A passenger watches, challenges or accepts Arjun |
| Story record | Stable IDs for choices, sources and chapters | Choices follow Arjun across scenes |
| Evidence and dialogue | Interaction, story record, captions and subtitles | Separate firsthand accounts from hearsay |
| Objectives and scenes | Story record, dialogue, movement and audio | Dev changes the objective and witnesses move |
| Standoff and endings | Committed choices, support cues and shared performances | Six safe approaches, explicit risks and a final statement |
| Checkpoints and recaps | Story record, scene positions, props and outcome | Retry locally, review decisions or fork a chapter |

Only the [story record](adr/001-story-record.md) commits a decision. Dialogue and interactions submit choices. Animation, AI and UI read the result.

## Feature index

| Feature | Status |
| --- | --- |
| [Disguises](features/disguises.md) | implemented |
| [Accidents](features/accidents.md) | designed |
| [Crowds](features/crowds.md) | in progress |
| [Instinct](features/instinct.md) | designed |
| [Firearms](features/firearms.md) | designed |
| [Melee](features/melee.md) | implemented |
| [Timed dialogue](features/timed-dialogue.md) | in progress |
| [Investigation](features/investigation.md) | designed |
| [Non-lethal solutions](features/non-lethal-solutions.md) | designed |
| [Flowcharts](features/flowcharts.md) | designed |
