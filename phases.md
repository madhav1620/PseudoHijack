> **Current campaign** — The owner approved [Seat 14C](docs/story/Seat14C/README.md) under the title PSEUDO HIJACK. Its prologue, eight chapters and three endings supersede the AAJ-406 story, schedule and Tara test below. Human playtesting is pending. Retain technical budgets and phase approval requirements.

# Pseudo Hijack | Development workflow and AI handoff

**Start here if you have the repository but no chat history.** Read [STATE.md](docs/STATE.md) for the live gate. This file explains how to work, where the code lives and what counts as progress. You do not need the original conversation or its attachments.

| Handoff snapshot | 20 December 2026 |
| --- | --- |
| Approved local baseline | `b3e9007` on `codex/phase-3-6-intervention` including 3.6. Check remote history before assuming publication. |
| Approved | Intake, design, technical foundation and gameplay through **3.6** |
| Current gate | **3.7** · [Someone in Yellow](docs/features/row-eight.md) |
| Next after explicit approval | **3.8** · Playtest, pacing and Gate 3 review |
| Project | [PseudoHijack.uproject](PseudoHijack.uproject) · Windows x64 · Unreal Engine 5.8.4 · C++ |
| Current playable scope | A [twin-aisle test cabin](docs/features/movement.md), placeholder character and isolated mechanics. The complete mission and branching campaign are still ahead. |

**A push, a green test or a request to update documentation does not approve a gate.** If the snapshot is old, check the latest state and commits before selecting work.

[Start a session](#start-a-session) · [Build and play](#build-and-play) · [Code map](#code-map) · [Current gate](docs/features/row-eight.md) · [Roadmap](#production-roadmap) · [Verification](#verification-and-troubleshooting) · [Close a session](#close-a-session)

## Start a session

### Prompt to give another AI

> You are continuing Pseudo Hijack as the creator's game director and technical collaborator. Read phases.md and docs/STATE.md, inspect Git status, then read the relevant plan, mission, feature, decision and source files. Summarize the approved work, the current review gate and the next permitted action in three lines. Preserve local changes. Work on only the authorized sub-phase. Use the installed toolchain and existing build pipeline when available. Verify each claim with code, logs or a playtest. Report gaps honestly. Update state and documentation, commit the scoped change and present the gate with evidence. Wait for explicit approval before advancing. If the current gate needs review, help the creator review it instead of starting the next one.

### First five minutes

1. Read the creator's latest directions. A new AI should continue from the existing intake. Reopen an intake decision only when a requirement changes.
2. Run the read-only checks below from the checkout. Check uncommitted files, branch, local commits and remotes. A local checkout may contain newer work than GitHub.
3. Read [state](docs/STATE.md), [production plan](docs/PLAN.md), [scope decisions](docs/CUTLIST.md) and the [decision index](docs/adr/README.md). Check the relevant [feature notes](docs/features), actual source and tests. The approved scope decisions refine the original broad phase titles.
4. At the start of a sub-phase, load the skills listed for it below. On the original PC these are local skills. Use the host's skill catalogue and read each applicable SKILL.md. Use `router` if unsure. Look up current Unreal and plugin APIs through Context7 before writing API code. On another host, identify missing integrations and use local UE headers, official documentation and ordinary build commands where appropriate. Never claim a tool was used if unavailable.
5. Define one observable acceptance test before editing. Ask the creator only for a real unresolved choice, required access or approval. Record small technical decisions in an ADR. Do not silently change story canon or expand the budget.

```powershell
Get-Location
git status --short --branch
git log -8 --oneline --decorate
git remote -v
git lfs status
Get-Content docs/STATE.md
Get-PSDrive -PSProvider FileSystem
```

### Which document answers which question?

| Question | Read |
| --- | --- |
| What was actually built and approved? | [STATE](docs/STATE.md), Git history, source and test evidence. A proposed ADR or a design-only test is not runtime proof. |
| What did the creator ask for? | [Intake](docs/INTAKE.md), [GDD](docs/GDD.md), [plan](docs/PLAN.md) and [cut list](docs/CUTLIST.md). Prefer the approved revised scope when older estimates differ. |
| What really happened and who knows it? | [Story bible](docs/story/BIBLE.md), [characters](docs/story/CHARACTERS.md), [decision graph](docs/story/FLOWCHART.md). These contain spoilers. |
| How should the level play? | [AAJ 406](docs/missions/AAJ-406.md), [row-eight paper playtest](docs/playtests/ROW-08.md), [prototypes](prototypes). |
| What are the visual, recording and asset rules? | [Art direction](docs/ART.md), [audio direction](docs/AUDIO.md), [asset register](docs/ASSETS.md), [content conventions](docs/CONTENT.md). |
| How do I reproduce the setup? | [Toolchain](docs/SETUP.md), [tools](docs/TOOLS.md), [editor bridge](docs/EDITOR.md), [pipeline](docs/PIPELINE.md), [version control](docs/VERSION_CONTROL.md). |
| Why does the project work this way? | [Runtime](docs/RUNTIME.md) and [architecture decisions](docs/adr/README.md). Historical setup reports describe the gate at which they were written. |

## Creative and production constraints

- Single-player third-person 3D psychological crime thriller set on fictional Aster Air flight AAJ 406 from Kochi to Delhi in 2026. Play as Arjun, the police flight marshal. His confidence and his influence on witness accounts are central to the mystery. Protect passengers and keep the reveal intact.
- Aim for 40% stealth and 60% story. Use original characters, dialogue and scenes. Write Hinglish voice scripts for the creator's dubbing artists with English subtitles. Keep speaker attribution and uncertainty in both languages.
- Four chapters share one aircraft. Six binary decisions and one three-way final statement give **192 histories and seven ending families**. Three routes in the greybox and six safe resolution approaches later serve different purposes. Neither number sets the ending count.
- Preserve the difference between seeing, hearing and repeating. In question A, an open question preserves independent accounts. Leading with the yellow coat can spread the phrasing. A timeout follows the open route and retains its own history. Examining the bag alone does not establish hearing its bell.
- One creator plus AI assistance, about 15 creator hours per week, zero-rupee prototype budget. No paid asset, cloud dependency or publication commitment without authorization. Record provenance, licence, voice consent and AI involvement before using assets. The local walking clip's release rights remain unverified.
- Windows PC target, 13th-gen i7, RTX 5050 with 8 GB VRAM and 16 GB RAM. Keep the project inside 25 GB decimal. Review duplicated content and generated files at 20 GB and pause imports at 22 GB. Measure engine and shared cache separately. The 3.4 checkout was about 9.43 GB including generated output. Recheck on the current machine.
- Production target is 1080p medium with p95 frame time at most 33.33 ms, loads under 15 seconds and 60 fps as a stretch. See [rendering budgets](docs/adr/002-rendering.md). An offscreen 1280 × 720 test at a fixed simulation rate cannot establish performance.

## Build and play

### Fresh Windows checkout

Use an account with access to the private repository. Install Git LFS, PowerShell 7, the matching UE release and Visual Studio 2022 C++ build tools. The verified setup used MSVC 14.44.35230, Windows SDK 10.0.26100.0 and the .NET Framework 4.8 SDK. See [setup notes](docs/SETUP.md) if the build reports a missing NetFxSDK. Do not install a second engine blindly.

```powershell
# Fresh checkout only. Choose an empty destination.
git lfs install
git clone https://github.com/madhav1620/PseudoHijack.git
Set-Location PseudoHijack
git lfs pull
git lfs fsck
```

On the original machine use the existing `D:\GAYME` checkout. Do not clone over it. Git includes the project, source, configuration, scripts and design documents. Executables, caches, local MCP configuration and test logs are generated locally. Do not open missing LFS assets as though they were valid packages.

### Rebuild the Windows package

Close running copies of this project and its test game normally before rebuilding. Preserve unsaved work. Run from the repository root.

```powershell
pwsh -NoProfile -File .\Scripts\BuildAndTest.ps1
if ($LASTEXITCODE -ne 0) { throw "Pipeline failed. Inspect the printed log directory." }
```

The [script](Scripts/BuildAndTest.ps1) defaults to `C:\Program Files\Epic Games\UE_5.8\Engine`. For a different installation append `-Engine 'D:\UE_5.8\Engine'` with the actual path. Expect a cold build to take longer than a warm one. Launch the package only after confirming the relevant build passed.

```powershell
$game = (Resolve-Path .\Saved\Development\Windows\PseudoHijack.exe).Path
Start-Process -FilePath $game -ArgumentList '-windowed','-ResX=1280','-ResY=720'
```

Keep the entire Windows directory together. Alt+F4 closes a standalone game. For quick editor iteration, follow [SETUP](docs/SETUP.md) and use Play → Selected Viewport. Esc stops PIE. The optional [editor launcher](Scripts/StartEditorMcp.ps1) starts Epic's experimental local bridge. Follow [EDITOR](docs/EDITOR.md) for the loopback endpoint, registration and [read-only probe](Scripts/TestEditorMcp.py). Keep the unauthenticated listener local. The command-line pipeline works independently of the bridge.

### Mission and training

The default [row-eight mission](docs/features/row-eight.md) runs in [PHRowEight](Source/PseudoHijack/Private/World/PHRowEight.cpp) with a [separate HUD](Source/PseudoHijack/Private/World/PHRowHUD.cpp). Compare both answers and silence. Press R on the report to replay. F2 during the opening or on the report switches to the training cabin below. Press F2 there to return to the mission.

### Two-minute training playtest

| Action | Keyboard and mouse | Xbox-style controller |
| --- | --- | --- |
| Move and orbit | WASD and mouse | Left and right sticks |
| Run, crouch | Hold Shift, C | Hold LB, B |
| Cart cover, vault | Q, Space | LT, A |
| Inspect, collect or use | E | X |
| Swap shoulder, toggle Tara | V, T | RB, Y |
| Show kit | Tab | D-pad up |
| Save or restore current checkpoint | F5 or F9 | D-pad left or right |

1. Walk toward the orange kit on the left at 1C. Look toward its gold prompt. Pick it up, then inspect the yellow coat at 2C and collect the teal keycard at 3D.
2. Save while standing outside cover. Approach the cart, try cover and vault. Collect the sealed case at 6D. Restore. Expect two held items, the marshal back before the cart and the case visible again.
3. Cross again. Read the 7C card, inspect the row-eight bag and collect the sealed sample at 9C. Use the locker left of the crew panel once per action. Check the repaired latch, unlocked locker and both secured containers. The panel can be called and reset independently.
4. Turn beside a seat while standing and crouching. Swap shoulders, cut to Tara, try moving and return. Expect the original view and position. Inspecting through a seat, in cover, during a vault or in Tara's view should fail.

The test kit and seated inspection props are placeholders. The weapon and poison stay sealed. The locker exercise does not commit story outcomes. F5 replaces one **in-memory** checkpoint for the current pawn. Closing the game or replacing that pawn loses it. A restore may roll back inspections, kit and panel state while preserving committed narrative facts.

## Code map

All paths below are relative to this checkout. Start with the smallest applicable area before changing unrelated systems.

| Responsibility | Files and invariants |
| --- | --- |
| Boot and play | [Engine config](Config/DefaultEngine.ini), [game mode](Source/PseudoHijack/Private/World/PHGameMode.cpp), [module dependencies](Source/PseudoHijack/PseudoHijack.Build.cs). Entry is an engine map. StartPlay constructs the twin-aisle cabin, links the inventory and dispatches explicit development tests. |
| Runtime geometry and HUD | [PHAisle](Source/PseudoHijack/Private/World/PHAisle.cpp) builds instanced shapes and draws the HUD. The editor's empty pre-play viewport is expected. The playable package should show a cabin. |
| Character and controls | [PHCharacter](Source/PseudoHijack/Private/World/PHCharacter.cpp), [PHBody](Source/PseudoHijack/Private/World/PHBody.cpp), [input config](Config/DefaultInput.ini). Enhanced Input actions are created in C++. The temporary body uses sampled gait offsets and procedural poses. |
| Camera | [PHCameraArm](Source/PseudoHijack/Private/World/PHCameraArm.cpp) handles swept retraction and recovery. The character owns shoulder switching and the Blueprint-callable Tara cut. Maintain input locks and return orientation. |
| Interactions | [PHInteractable](Source/PseudoHijack/Private/World/PHInteractable.cpp) filters by distance, projection, facing and two visibility traces. The pawn resolves focus again on press. Reuse the component and its event before adding another input path. |
| Inventory | [PHInventory](Source/PseudoHijack/Private/World/PHInventory.cpp) owns catalogue IDs, item validation, locker progression and the retry snapshot. [PHItemProps](Source/PseudoHijack/Private/World/PHItemProps.cpp) builds visible pickups. Preserve held/used exclusivity and validated ordering. |
| Story | [PHStory](Source/PseudoHijack/Private/Story/PHStory.cpp) owns committed facts. [PHNarrativeSubsystem](Source/PseudoHijack/Private/Session/PHNarrativeSubsystem.cpp) spans level reloads. [PHPlayerController](Source/PseudoHijack/Private/World/PHPlayerController.cpp) subscribes to changes. Preserve duplicate, stale callback and conflict handling. |
| Tests | [Development tests](Source/PseudoHijack/Private/Tests) and [orchestration](Scripts/BuildAndTest.ps1). A new standalone test needs a guarded dispatch, a unique flag, positive log evidence and a pipeline invocation. |

When replacing Entry, update the startup map, cook list, spawn and reload assumptions, test coordinates and log expectations together. Remove prototype geometry deliberately. Avoid spawning the test aisle on top of an authored level.

## Phase 3.5 work order

**Use after approval of 3.4.** Read [disguises](docs/features/disguises.md), [mission rules](docs/missions/AAJ-406.md), [characters](docs/story/CHARACTERS.md), [checkpoint policy](docs/adr/005-checkpoints.md) and [scope exclusions](docs/CUTLIST.md). The short Phase 3 test takes precedence over implementing the entire AI system here.

**Suggested implementation sequence.** These are engineering suggestions. The player-facing rules below come from the approved mission.

1. Write a small prototype brief and establish a repeatable baseline. The current test aisle has no full passenger AI. Use labelled test witnesses and one temporary crossing if needed. Keep the test removable for 3.7.
2. Represent outfit, witness knowledge, whether the change was seen and the active escort task separately. Never erase recognition globally on a clothing change. Start with a deterministic rule that can be tested without art.
3. Reuse reachable interactions and a visible change on the temporary rig. The charcoal overshirt and plain tee should be distinguishable from both shoulders. Avoid converting the row-eight evidence bag into a personal changing station.
4. Let Leela grant a temporary water-carrying role. Define where the group can pass and exactly when the escort ends. Keep it separate from decision B. Avoid adding a fifth inventory item implicitly.
5. Decide which temporary outfit and escort values belong in a retry. Restore a consistent state or explicitly expire transient permissions. Preserve committed facts and update the checkpoint version if the serialized contract changes.
6. Add automated rule checks and a standalone packaged route alongside the existing tests. Show the outfit, a recognition exception, a denied crossing and the escorted crossing. Include keyboard and controller evidence and disclose any simulated witnesses.

| Test | Required observation |
| --- | --- |
| Plain clothes | A baseline route remains possible. Clothing alone grants no crew access. |
| Change out of sight | A traveller who only heard the dark-shirt description loses that clothing cue. |
| Prior face recognition | Tara, Leela and witnesses who saw Arjun's face still recognise him. |
| Change in view | The observer notices the change. The player receives understandable feedback. |
| Escorted water task | The assigned group can pass the authorized middle crossing while the task is active. |
| Leave the task | Escort privileges end. Return the apron before Joseph's private approach. |
| Story isolation | Taking an apron cannot commit medical assistance or overwrite a prior decision. |
| Retry and regression | No stale escort, duplicate item, lost fact or bypass of the existing interaction checks. |

The larger cabin and [3.6 rehearsal](docs/features/melee.md) are approved. See [the current 3.7 mission](docs/features/row-eight.md).

## Production roadmap

Read each numbered entry as a separate approval step. Phase dependencies allow animation, AI and narrative to share a milestone after Gate 3. The working plan schedules them sequentially at current capacity. After the slice, signed-off chapters can receive audio, UI and polish while later chapters are in production. A scheduling overlap never authorizes a second unapproved sub-phase.

The [production plan](docs/PLAN.md) is the schedule of record. At 15 hours per week the baseline estimates are 240 cumulative hours for the greybox, 600 for core systems, 900 for the first polished chapter, 1,710 for four playable chapters and 2,040 for a release-readiness review. These are planning assumptions. Update forecasts with actual hours, delays and playtest findings.

### Phase 0 | Intake — approved

Skills · `intent-driven-development`, `game-docs`

The [recorded answers](docs/INTAKE.md) and [planning defaults](docs/adr/000-intake.md) establish scope, hardware, languages and capacity. Retain the revised timeline and the zero-cost prototype constraint.

### Phase 1 | Pre-production — approved

Skills · `game-docs`, `blueprint`, `architecture-decision-records`, `product-lens`. The original workflow also listed the sequential-thinking MCP when available.

| Step | Deliverable |
| --- | --- |
| 1.1 | [Story bible](docs/story/BIBLE.md) with setting, chronology and reveal |
| 1.2 | [Character profiles](docs/story/CHARACTERS.md) and appearance references |
| 1.3 | [Branch graph](docs/story/FLOWCHART.md) with histories, convergence and ending rules |
| 1.4 | [Mission design](docs/missions/AAJ-406.md) with opportunities and safe resolutions |
| 1.5 | [Core loop and feature index](docs/GDD.md) |
| 1.6 | [Monsoon Blue art direction](docs/ART.md) and chapter lighting progression |
| 1.7 | [Audio direction](docs/AUDIO.md), casting and accessible cues |
| 1.8 | [Architecture decisions](docs/adr/README.md) for rendering, code, narrative, dialogue and saves |
| 1.9 | [Production plan](docs/PLAN.md), slice criteria, constraints and cuts |

Gate 1 approved the design and slice definition. No claim of runtime completeness follows from a design approval.

### Phase 2 | Technical foundation — approved

Skills · `unreal-cpp-gameplay`, `cpp-coding-standards`, `git-workflow`, `deployment-patterns`, `unreal-packaging`, `cpp-testing`

| Step | Baseline commit | What was established |
| --- | --- | --- |
| 2.1 | `c35f831` | UE 5.8.4, C++ toolchain, DX12 editor launch |
| 2.2 | `3dc8efa` | Private remote, ignores, Git LFS tracking and working agreement |
| 2.3 | `92d6c6b` | Content folders, naming rules and prefixes |
| 2.4 | `fee394d` | Game framework, narrative subsystem, story tests and reload |
| 2.5 | `7c95492` | Repeatable Windows Development build and packaged boot |
| 2.6 | `b647621` | Opt-in local editor MCP and Play In Editor verification |

Gate 2 established a working empty build and a pushed repository. Old references to a black test screen describe this milestone only.

### Phase 3 | Playable prototype — in progress

Skills · `prototype-fast`, `unreal-enhanced-input`, `input-systems`, `camera-systems`, `unreal-blueprints`, `physics-tuning`, `level-design`. Include `save-systems` when changing checkpoints.

| Step | Status at handoff | Deliverable or acceptance test |
| --- | --- | --- |
| 3.1 | Approved · `c11b9cf` | [Movement](docs/features/movement.md), visible aisle, cover, crouching, vault and panel |
| 3.2 | Approved · `fa5d934` | [Camera](docs/features/camera.md), seat collision, shoulder swap and reversible cut |
| 3.3 | Approved · `be00909` | [Interaction](docs/features/interaction.md), reachable prompts, observation counter and occlusion |
| 3.4 | Approved · `db6ec48` | [Inventory](docs/features/inventory.md), four pickups, use order, duplicate prevention and retry |
| 3.5 | Approved | [Disguise work order](#phase-35-work-order) |
| 3.6 | Approved | [Isolated non-lethal intervention and safe handoff](docs/features/melee.md). Keep free gunplay, lethal accidents and a kill/drag/hide sandbox deferred. No extra reflex check changes F. |
| 3.7 | Current gate | Two aisles, three crossings, rows 2/4/6/8/10/14. Add temporary sight checks, captioned bell, question A and two visible witness reactions. |
| 3.8 | Planned | Playtest, tune, retest failures, record effort and decide what to keep. |

**Gate 3** requires a 5–10 minute mission reaching Tara by three routes. Test a low left-aisle approach, blending with returning passengers and a rear crossing to the right aisle followed by a distracted middle crossing back. Provide access from row 10 to the rear. Verify detection recovery, both question wordings and the timeout. The test cabin now includes scripted passenger cover and detection. Measure first-play pacing in 3.8.

### Phase 4 | Character and animation pipeline

Skills · `blender-motion-state-inspection`, `create-game-assets`, `unreal-cpp-gameplay`, `game-feel`. Use Blender when available.

- **4.1** Source licensed characters against approved briefs and verify storage and consent.
- **4.2** Import authorized animation clips with documented scale, frame rate and root-motion policy.
- **4.3** Retarget to the chosen Unreal skeleton. Check orientation, contact and sliding.
- **4.4** Build locomotion, turns, crouch and cover blends. Choose the animation approach after measuring cost.
- **4.5** Synchronize permitted interactions, clothing changes and scripted intervention.
- **4.6** Test facial performance and lip sync on one seated Hinglish conversation.
- **4.7** Add modular passengers and role variation without exceeding memory budgets.

**Gate 4** requires reliable locomotion, no conspicuous foot sliding, popping or T-poses and an approved seated dialogue performance.

### Phase 5 | AI systems

Skills · `game-ai`, `ai-behavior-trees-utility-ai`, `unreal-behavior-trees`

- **5.1** Sight, hearing, clothing cues, recognition memory and understandable suspicion transitions.
- **5.2** Patrol, investigate, search, communicate and return to routine.
- **5.3** Passenger routines, panic and reporting with clear routes through narrow spaces.
- **5.4** Faiz's authored schedule and opportunities.
- **5.5** Scripted confrontation, surrender and cover within the approved casualty rules.
- **5.6** Debug perception and record repeatable test cases.

**Gate 5** requires believable detection, search and recovery with no sensing through solid seats or stuck agents.

### Phase 6 | Narrative engine

Skills · `dialogue-systems`, `save-systems`, `rpg`, `camera-systems`, `input-systems`, `i18n-sync`

- **6.1** Extend the [single story record](docs/adr/001-story-record.md) with evidence sources, relationships, status and ordered decisions.
- **6.2** Trial Ink and Inkpot in a packaged build under [ADR 004](docs/adr/004-dialogue.md). Pin the tested versions and isolate the adapter. The candidate has not been validated here.
- **6.3** Build timed choice UI with readable defaults, assist and distinct timeout history.
- **6.4** Exercise failure-forward prompts in a test scene. Preserve the authored outcome rules.
- **6.5** Sequence cinematics and prove input, camera and control restoration.
- **6.6** Connect clues, reconstruction and deduction to committed evidence.
- **6.7** Show the current chapter route, alternate branches and spoiler-safe recap.
- **6.8** Implement persistent slots, safe anchors, autosaves, migration and chapter forks per [ADR 005](docs/adr/005-checkpoints.md). Preserve the parent and test interrupted writes.
- **6.9** Validate all 192 histories against the runtime. Check missing flags, dead ends, every statement and all seven ending families.

**Gate 6** requires a three-way test scene that survives save and load plus a passing runtime validator. Prior design enumeration alone is insufficient.

### Phase 7 | First polished chapter

Skills · `level-design`, `verification-loop`, `performance-optimization`, `game-feel`

- **7.1** Approve one finished row before extending the cabin kit, lighting, passengers and sound.
- **7.2** Assemble *Someone in Yellow* from boarding through the three accounts and recap.
- **7.3** Polish controls, readable cues, subtitles, voice, lip sync, accessibility and retries.
- **7.4** Measure three packaged 120-second runs, one cold start and three restores against the rendering budgets.
- **7.5** Test with 3–5 fresh players. Rank, fix and retest the top ten issues.

**Gate 7** uses the complete [slice checklist](docs/PLAN.md). Everyone reaches the recap. At least 75% rounded up can explain the source of Tara's account without help after replay. Resolve blockers and critical issues before expanding production. Re-scope if the 30–40 minute slice misses the bar.

### Phase 8 | Chapter production

Skills · `level-design`, `create-game-assets`, `blender-motion-state-inspection`, `shader-programming`, `dialogue-systems`

Verify **8.1** as the integrated Chapter 1 slice, then produce **8.2** *A Clear Aisle*, **8.3** *Seventeen Seconds* and **8.4** *Whose Voice?*. Reuse the same aircraft. For each chapter number N, use the following sequence.

| Step | Evidence |
| --- | --- |
| 8.N.1 | Approved script, dialogue IDs, variants and subtitles |
| 8.N.2 | Walkable blockout and route playtest |
| 8.N.3 | Environment art, lighting, registered assets and performance review |
| 8.N.4 | NPC routines, witness information and opportunities |
| 8.N.5 | Cinematics, voice and facial performances |
| 8.N.6 | State integration, branch validation and retry checks |
| 8.N.7 | Every branch playable, defects retested and chapter signed off |

**Gate 8.N** requires chapter sign-off and an updated asset register. Test both phone outcomes and recording orders in Chapter 3. Test all six resolution approaches and statement variants in Chapter 4.

### Phases 9–14 | Finish and release

| Phase | Work in order | Evidence to present |
| --- | --- | --- |
| **9 Audio** | 9.1 approved cast recordings by line ID · 9.2 adaptive music · 9.3 varied effects · 9.4 buses, dialogue ducking and volume controls | Consent and rights, intelligible mix and complete captions for important sounds |
| **10 UI and accessibility** | 10.1 HUD and objectives · 10.2 menus and saves · 10.3 assists, captions, remapping and contrast · 10.4 keyboard/controller parity · 10.5 translation export and overflow review | Entire game playable with accessible settings and English subtitles. Keep Windows the target unless expanded explicitly. |
| **11 Polish** | 11.1 reactions and camera feel · 11.2 approved effects · 11.3 lighting and post-processing · 11.4 titles and transitions | Continuity, readability and frame cost across all chapters |
| **12 Optimization and QA** | 12.1 profile worst scenes · 12.2 scalability and upscaling · 12.3 branch and save stress tests · 12.4 triage · 12.5 Shipping soak and clean-machine test | Zero blockers or critical bugs, seven reachable endings and measured performance on target hardware |
| **13 Release readiness** | 13.1 store art, rights, ratings and AI disclosure · 13.2 optional demo · 13.3 depots, beta and platform services · 13.4 launch checklist, rollback and patch plan | Review costs, distribution authority and rights with the creator. Do not publish or spend money merely because a build passes. |
| **14 Post-launch** | Crash reports, patches, optional chapter and retrospective after launch | Reproduction, fix verification, release notes and a future `docs/RETRO.md` |

Skills by phase

- 9 · `audio-design`, optional `fal-ai-media` with approval for external services.
- 10 · `game-ui-ux`, `accessibility`, `i18n-sync`. Figma or Stitch if available.
- 11 · `game-feel`, `unreal-niagara`, `shader-programming`, `camera-systems`.
- 12 · `performance-optimization`, `verification-loop`, `cpp-testing`, `unreal-packaging`.
- 13 · `steam-publish`, `marketing-campaign`, `content-engine`, `video-editing`, `seo`.
- 14 · `growth-log`, `verification-loop`.

## Verification and troubleshooting

Use the [pipeline](docs/PIPELINE.md) for runtime changes. Inspect the latest run's actual logs in `Saved/Logs/Pipeline-*`. The historical successful 3.4 run was `Pipeline-20261219-232111` on the original PC. Local logs and screenshots will be absent on fresh clones.

| Step | Positive evidence |
| --- | --- |
| Editor and validation | Build succeeded, commandlet success, no errors. Read warnings separately. |
| Story | `Story.log` reports success for `PseudoHijack.Story.FirstQuestion`. |
| Packaging | `Package-output.txt` reports `BUILD SUCCESSFUL`. Check the executable and nonempty pak, utoc and ucas files. |
| Reload | `Boot.log` reports two Entry loads and `PHTestReload: PASS`. |
| Movement | Both `Keyboard.log` and `Controller.log` contain `PHMovementTest: PASS`. |
| Camera | `Camera.log` contains `PHCameraTest: PASS`. The baseline has 12 checks. |
| Interactions | `Interaction.log` contains `PHInteractionTest: PASS`. The baseline has 17 checks. |
| Inventory | `Inventory.log` contains `PHInventoryTest: PASS`. The baseline has 28 checks. |
| Disguises | `Disguise.log` contains `PHDisguiseTest: PASS`. See [the packaged route](Source/PseudoHijack/Private/Tests/PHDisguiseTest.cpp) and [recognition rules](Source/PseudoHijack/Private/World/PHDisguise.h). |
| Intervention | `Intervention.log` contains `PHInterventionTest: PASS`. See the [drill implementation](Source/PseudoHijack/Private/World/PHIntervention.cpp) and [retry behaviour](docs/adr/013-intervention.md). |
| Row eight | Check all seven `Row*.log` files for `PHRowTest: PASS`. See [test code](Source/PseudoHijack/Private/Tests/PHRowTest.cpp). |

```powershell
$latest = Get-ChildItem .\Saved\Logs -Directory -Filter 'Pipeline-*' |
    Sort-Object LastWriteTime -Descending | Select-Object -First 1
if ($latest) {
    Get-ChildItem $latest.FullName -File |
        Select-String -Pattern 'PASS|FAIL|Fatal error|: Error:|Result=|BUILD SUCCESSFUL'
}
```

- **Black standalone screen.** Check the executable location, build timestamp, active GameMode, Entry load, runtime geometry, pawn and camera. Do not dismiss it as expected after 3.1. Inspect `Saved/Development/Windows/PseudoHijack/Saved` for the packaged test frames.
- **Build or link failure.** Read the first compiler diagnostic. Check for an open editor, Live Coding, locked binaries, missing SDK or a new source file absent from the build graph. Regenerate the build graph if necessary. Preserve user files.
- **Exit code zero but no pass marker.** Treat the test as unverified. A prior vault failure returned zero and the Windows launcher once returned before its child wrote the log. Keep the wait and log checks in the script.
- **Optional content or local tool warning.** Missing optional MetaHuman content limits editing. The local Python MCP client has warned on HTTP 202 disconnect even after successful PIE tests. Verify a real operation before diagnosing a bridge failure.
- **Testing limits.** The automated routes inject inputs and sometimes position the pawn at fixtures. They do not measure physical controller comfort, unrestricted navigation, human comprehension, production performance or the complete story. Inspect current screenshots and perform the relevant manual checks.
- **Documentation-only work.** Check relative paths, heading links, gate status, examples and Git diff. Report these checks separately from historical gameplay tests.

## Close a session

1. Update [STATE](docs/STATE.md) with the current gate, what changed, evidence, unresolved issues and the next three tasks. Refresh this file's snapshot when the gate or workflow changes. Keep the detailed rules in their linked documents.
2. Update the GDD feature index, affected feature notes, story canon, ADRs, asset register and cut list where relevant. Mirror key decisions into the project's memory MCP if available. A future AI must still be able to continue using only tracked files.
3. Follow [version control](docs/VERSION_CONTROL.md). Start implementation from the latest verified baseline on a short branch such as `codex/phase-3-5-disguises`. Avoid switching away from newer unmerged work. Coordinate edits to binary assets. Close the editor before switching branches.
4. Stage only the intended files. Review `git diff --cached --stat`, `git diff --cached` and `git diff --cached --check`. Commit one coherent change. Keep secrets, personal paths in tool configuration, local caches, generated builds and unlicensed source packs out of Git.
5. When an upload is authorized, confirm the private remote, push the intended branch and verify its remote hash. Do not force-push. Distinguish the local commit, the GitHub branch and any separately distributed playable build.
6. Present the gate and wait. Record approval when the creator actually grants it. A failing test needs the exact diagnostic, attempted fix and remaining impact. If a machine dependency blocks verification, give a reproducible command and identify what is still untested.

### End-of-session report template

```text
Phase and sub-phase
Approval received for
Implemented and visible in game
Files changed and decisions recorded
Checks run, results and log locations
Failures, limitations and untested cases
Build path and controls for the creator
Git branch, commit and remote verification if pushed
Next three tasks
Gate awaiting approval
```
