> **Current campaign** — The owner approved [Seat 14C](story/Seat14C/README.md) under the title PSEUDO HIJACK. Its prologue, eight chapters and three endings supersede the AAJ-406 story, schedule and Tara test below. Human playtesting is pending. Retain technical budgets and phase approval requirements.

# Pseudo Hijack | Production plan
Gates 1.9 and 1 approved · 19 December 2026 baseline · [GDD](GDD.md) · [Decisions](adr/README.md) · [Scope](CUTLIST.md)

**The first production question** is whether players notice how their own wording changes a witness account. Prove that at row 8 before investing in the rest of the cabin. The full campaign keeps one aircraft, four chapters, seven endings and six safe approaches. The [approved flowchart](story/FLOWCHART.md) supersedes the early five-ending estimate in [intake](INTAKE.md).

## Capacity and commitments

Dates assume Gate 1 closes on 19 December 2026 and use elapsed seven-day weeks. Shift dates by any approval delay or missed weeks. Work one sub-phase at a time. Stop at each gate with the deliverable and test results. A week containing two gates assumes approval between them. The calendar never grants approval.

The creator supplies 15 hours per week for writing, editor work, recording coordination, playtests and approvals. Plan 10 hours making the deliverable, 3 hours testing and documenting it and 2 hours for learning or rework. These are allocations inside the 15 hours. Codex assists during active sessions and has no separate weekly capacity. Artist availability and a zero-cost agreement remain unconfirmed.

| Checkpoint | Target | Cumulative hours | Proof |
| --- | --- | ---: | --- |
| Paper demonstration | 2 Jan 2027 | 30 | [Run both wordings](playtests/ROW-08.md) and collect unprompted answers |
| Setup review | 16 Jan 2027 | 60 | Boot the editor project, review source layout, record blockers |
| Foundation | 30 Jan 2027 | 90 | Packaged empty build, automation results and pushed repository |
| Playable greybox | 10 Apr 2027 | 240 | 5–10 minutes, three approaches, one timed question, two reactions |
| Systems ready | 25 Sep 2027 | 600 | Animation, AI and narrative gates all pass |
| Chapter 1 vertical slice | 12 Feb 2028 | 900 | Packaged 30–40 minute chapter meets the criteria below |
| Four chapters playable | 24 Feb 2029 | 1,710 | Each chapter signed off on every branch |
| Release readiness review | 28 Jul 2029 | 2,040 | Shipping build and release checklist, subject to cost and QA |

The January walking demo was a stretch. It would require all of Phase 2 plus early Phase 3 to pass in 60 hours. Move movement to week 7. Do not promise a public release. The 900-hour slice and 2,040-hour campaign sit inside the original estimates. At 12 hours per week the same workload takes 75 and 170 weeks respectively. Recalculate using actual capacity at weeks 4 and 16 and after the first voiced scene.

## First sixteen weeks

| Week ending | Work and exit evidence |
| --- | --- |
| 1 · 26 Dec 2026 | 2.1 Check engine, compiler, disk and zero-cost components. Verify available versions. Begin blank Windows C++ project only when storage fits. |
| 2 · 2 Jan 2027 | Finish 2.1 with an editor launch and plugin inventory. Run the paper test as a review of the approved design even if installation stalls. |
| 3 · 9 Jan | 2.2 Verify Git LFS tracking with a test asset, ignores, branch policy and private remote setup. Record remote visibility before pushing. |
| 4 · 16 Jan | 2.3 Check naming and folder conventions. Start 2.4 after approval. Log installed size and time spent. |
| 5 · 23 Jan | Finish 2.4 with one story command, duplicate rejection and a level reload. Start 2.5 packaging after approval. |
| 6 · 30 Jan | Complete 2.5 build and automation, then 2.6 editor bridge or manual workflow. Demonstrate clean boot and remote status at Gate 2. |
| 7 · 6 Feb | 3.1 Movement in a test aisle, including crouch, cover, vault and interaction inputs. Test keyboard and controller. |
| 8 · 13 Feb | 3.2 Camera collision at seat height and a reversible switch to Tara's eyeline. |
| 9 · 20 Feb | 3.3 Reusable interaction prompt on the bag, coat and seat. No interaction through seats. |
| 10 · 27 Feb | 3.4 Inventory with stable IDs. Verify pickup, reuse prevention and checkpoint restore. |
| 11 · 6 Mar | 3.5 Test plain clothes, changed shirt, face recognition and volunteer escort. |
| 12 · 13 Mar | 3.6 Isolated non-lethal placeholder and safe handoff. Review [scope exclusions](CUTLIST.md) before broad combat work. |
| 13 · 20 Mar | 3.7 Block both aisles and three crossings. Mark rows 2, 4, 6, 8, 10 and 14. |
| 14 · 27 Mar | Add a temporary sight check, bell caption and question A. Use two scripted reactions until the later AI and narrative gates. |
| 15 · 3 Apr | Finish 3.7. Verify the three approaches below, detection recovery and both question outcomes. |
| 16 · 10 Apr | 3.8 Playtest, fix blocked paths, measure actual effort and decide whether to continue. Present Gate 3. |

The greybox ends at the first witness consequence. Reach Tara by moving low along the left, blending with returning passengers or taking the rear crossing to the right aisle and returning via the middle crossing during a distraction. The third path needs a route from row 10 back to the rear and a visible safe window at the middle. Test all three against both wordings. These traversal options do not add endings or replace the six Chapter 4 resolutions.

## Later work packages

| Weeks | Hours | Scope and exit |
| --- | ---: | --- |
| 17–24 | 120 | 4.1–4.7 Source licensed placeholders, import and retarget, test locomotion, synced interactions, face and lip sync, then variations. Sign off one seated conversation. |
| 25–32 | 120 | 5.1–5.6 Perception, patrol and search, passenger behaviour, Faiz's routine, authored confrontation and debug view. No sensing through solid seats or stuck returns. |
| 33–40 | 120 | 6.1–6.9 State, packaged Ink trial, choice UI, failure handling, cinematics, investigation, recap, save and validation. Prove a three-way test scene and all seven outcomes. |
| 41–44 | 60 | 7.1 Finish the cabin kit and lighting. Review one representative row before propagating it. |
| 45–50 | 90 | 7.2 Assemble Chapter 1 from boarding through the three accounts. Record approved lines and integrate performances. |
| 51–54 | 60 | 7.3 Polish camera, sound, accessibility, recap and checkpoints. |
| 55–56 | 30 | 7.4 Profile a packaged build against the agreed [budgets](adr/002-rendering.md). |
| 57–60 | 60 | 7.5 Run 3–5 external playtests, rank and address the top ten issues, retest and present Gate 7. |
| 61–78 | 270 | 8.1 Verify the slice as campaign Chapter 1. Then 8.2 produce A Clear Aisle through crew confirmation. |
| 79–96 | 270 | 8.3 Produce Seventeen Seconds. Test both recording orders and both phone outcomes. |
| 97–114 | 270 | 8.4 Produce Whose Voice? Test all six safe approaches, both deaths and every statement insert. |
| 115–118 | 60 | Phase 9 final performances, music, effects and mix. |
| 119–122 | 60 | Phase 10 menu, input, localization and accessibility parity. |
| 123–126 | 60 | Phase 11 polish and cross-chapter continuity. |
| 127–134 | 120 | Phase 12 profile, migration, soak and clean-machine tests. Zero blocking or critical bugs. |
| 135–136 | 30 | Phase 13 readiness review. Check distribution budget, rights, disclosure, store materials and rollback. Phase 14 starts only after launch. |

Each new chapter gets 18 weeks. Reserve weeks 1–2 for script, 3–4 for greybox, 5–7 for environment, 8–10 for routines, 11–13 for cinematics, 14–15 for integration and 16–18 for tests and fixes. Charge the Chapter 1 integration check to the first block. If it needs rework, move the dates. Existing Chapter 1 assets carry forward.

## Gate 7 · Someone in Yellow

Deliver one Windows build containing the full first chapter, one reusable [sandbox](missions/AAJ-406.md), one meaningful conversation and its consequences. No release trailer or later chapter is required to judge the slice.

1. **Opening.** Board, lend Joseph the pen and establish the attachment, tracking phone, coat and bell without revealing the twist. Reach normal movement after the cinematic.
2. **Stealth.** After the tray crash reach Tara using each of the three tested approaches. Force detection and recover without losing prior evidence. Dialogue pauses movement detection.
3. **Choice.** Choose open, lead or let A expire. Silence produces the open outcome with separate timeout history. Tara only heard a claim. Leela handled fabric. Joseph recognises the wording. Show source differences at the recap and retain them after a reload. No one sees a cockpit entry.
4. **Presentation.** Deliver Last Light into Monsoon Blue, voiced Hinglish, lip sync, English captions, intact eyelines and a readable bag fall. No T-poses, obvious sliding or visible camera clipping. Complete with sound muted, remapped controls, keyboard and controller. Timer assistance must preserve the chosen answer.
5. **Performance.** On the target PC, capture three packaged 120-second runs and one cold start plus three restores. Use the crossing, close-up and lighting change. Reserve the Chapter 4 standoff benchmark for later. Require 1080p medium p95 frame time ≤33.33 ms, every load under 15 seconds and the agreed memory ceilings. 60 fps is a stretch.
6. **Comprehension.** At least 75% of 3–5 fresh testers, rounded up, should explain the source of Tara's account after replay without a hint. Everyone must reach the recap. Record confusion and defects separately. No blocker or critical issue may remain. Rework and retest before Chapter 2 if any criterion fails.

## Capacity, costs and storage

- ₹0 assumes existing hardware, licensed free or owned content, voluntary recording sessions and unpaid testing. Confirm permission and availability before scheduling final recordings. If unavailable, use scratch reads internally and move the quality gate. No paid voice service, purchase or storefront fee is authorized.
- The latest shell check found about 274 GiB free on C and 49 GiB on D. Keep a **25 GB decimal project envelope**. Allocate 8 GB to source and imported content, 5 GB to Git and LFS copies, 5 GB to local intermediates, 4 GB to one staged build and 3 GB reserve. These are limits to test, not forecasts of actual UE sizes.
- Track toolchain, engine and shared derived-data cache separately on C. Confirm their actual footprint in 2.1 before installation. If the allowance includes those too, stop before exceeding it. At 20 GB review duplicated imports and build output. At 22 GB pause imports. Rebuild disposable outputs only after review. Preserve source, saves and version history. Never assume an extra drive or paid storage.
- Record hours, free space, build size, test evidence and carryover every week. Forecast remaining weeks as remaining estimated hours divided by average weekly hours across the last four weeks, rounded up. Add known calendar delays once.

## Risks and response

| Observable trigger | First response | Decision point |
| --- | --- | --- |
| Engine install estimate exceeds confirmed space | Reduce optional platforms and symbols, remeasure | 2.1 before installing |
| Packaged build misses the week 6 target | Keep the blank build, isolate toolchain and plugin failures | Repeat Gate 2 |
| One NPC cannot complete a seated conversation within Phase 4 | Simplify hair and animation variants. Validate one rig before multiplying characters. | 4.6 |
| Ink fails to cook or load a saved scene | Use the native test table with identical line IDs while reassessing the adapter | 6.2 |
| Dubbing rights or dates missing | Use temporary internal reads, reschedule the recording block | Before 7.2 |
| Memory or frame budget missed | Reduce background animation, shadow cost and reflections first | 7.4 |
| Players miss the difference between hearing and seeing | Revise timing, subtitles and source feedback, then repeat the blind test | 3.8 and 7.5 |
| Two consecutive weeks exceed planned effort | Apply [cuts in order](CUTLIST.md), recalculate the schedule and request review | Weekly |
| Public distribution costs remain unfunded | Retain a tested local build and separate publication from readiness | Phase 13 |

## Gate 1 review

The [game design](GDD.md), [flowchart](story/FLOWCHART.md), dates, exclusions and Chapter 1 acceptance criteria were approved together. Phase 2.1 is authorized.
