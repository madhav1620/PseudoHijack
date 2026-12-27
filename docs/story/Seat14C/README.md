# Seat 14C · Story adaptation for PSEUDO HIJACK

[Author’s first draft](FirstDraft.txt) · [C++ rules](../../../Source/PseudoHijack/Private/Story/PHSeat14C.h) · [Route checks](../../../Tests/Seat14C/Rules.cpp)

This branch preserves the supplied story in reading order. The owner has approved this screenplay as the replacement campaign under the title **PSEUDO HIJACK**. The older four chapters, seven endings and Tara questionnaire are archived. The Windows build now defaults to Flight 417.

## What the player learns

Start in Anvi’s kitchen. Keep the window drawing on screen long enough to notice Arjun in it. Carry the kettle sound across the cut to the bathroom. Let Sen’s call introduce Flight 208. Keep the private synopsis and Sen’s responsibility out of all early objectives, captions and loading screens.

| Scene | Playable objective | Consequence to preserve |
|---|---|---|
| Window Seat | Watch Anvi draw, then take Sen’s call | Establish the window, loss and Sen’s familiar concern before presenting suspicion. |
| 1 · Gate 9 | Receive seat 14C. Explore the gate and decide how to respond to the three men. Allow turning the pass over before departure. | E1 records the print date. Reporting costs Grip and draws attention. Observation saves seat information. Confrontation costs the spare. |
| 2 · Seat 14C | Meet the crew. Respond to Sara’s knowledge of Arjun’s order. Return Pihu’s hairclip and react to Anvi. | Track Sara’s trust, the optional napkin and the breathing outcome separately. Preserve Pihu’s clip and Arjun’s own clip as distinct props. |
| 3 · Masks | Decide how to respond when Jaggu approaches Mrs Bedi. | Track casualty, injury or trolley key. E2 connects the circled seat to the pass. |
| 4 · The Turn | Use the escort sequence, trolley and witness statements to decide how to handle Chotu. | Remember seat information, assistance or radio access. E3 recalls Sen’s tin without identifying the voice for the player. |
| 5 · Cargo | Hear Sara’s accusation, examine Kohli’s case and face Meera. | E4 links both flights. Record trust, Grip and the reprieve from visions until chapter 8. |
| 6 · Grass Runway | Choose whom to assist during landing, then respond to the threat to Sara. | Mirza supplies E5. Sara’s survival and trust determine E6. Record injuries separately from deaths. |
| 7 · The Director’s House | Uncover Operation Orchid and decide whether to show Thapa page two. | The page alone does not turn Thapa. E4 is required. Keep the guards and their distinct encounters in this chapter. |
| 8 · Peppermint | Confront Sen over tea. Give the player the final decision after his admission. | Keep all three final actions and all three authored endings. Retain the particular cause of Small Losses for its epilogue. |

## First player test

Follow the [Flight 417 interview](../../playtests/FLIGHT-417.md). Observe the prologue, gate and coffee choices without helping. Ask the first questions on reaching Masks. Continue through the ending. Record actual durations separately from the screenplay estimates. Keep the second run separate and ask the player what changed. The Tara questionnaire only measures the legacy chapter.

## Decisions still open

- The screenplay mentions last night’s tip in E1 but Sen’s call gives no date. The boarding-pass prompt currently supplies the time of the tip as context. Review whether the final scene should instead show an earlier message.
- Silence is available after seven seconds but its consequences, especially at the finale, are unspecified. Keep it distinct from the deliberate smile, staying down and accepting Sen’s deal. Prototype timeouts use the temporary defaults listed below.
- The draft caps Grip at five without specifying a floor. The prototype permits values below zero and treats a failed breathing attempt as no gain. The longer hallucination sequences and full survivor epilogues still need design.
- Prototype assumptions include optional E1–E4, automatic E5, conditional E6 and no automatic E4 from reaching for the drive during landing. Confirm which pickups are compulsory before balancing the endings.
- Preserve the supplied lines until the author approves final Hinglish performances and English subtitles. No new recordings are required for the rules test.

The standalone checks exercise decision order, evidence eligibility, trust and Grip thresholds, deaths and all three endings. The in-engine route checks use scripted choices and real pawn movement. Build the test from a Visual Studio x64 developer prompt with the command below.

~~~bat
cl /std:c++20 /W4 /WX /EHsc /FoSaved\Seat14CTest.obj /FeSaved\Seat14CTest.exe Tests\Seat14C\Rules.cpp && Saved\Seat14CTest.exe
~~~

## Prototype controls and scope

Launch Saved/Development/Windows/PseudoHijack.exe to play normally. [Player controls and interview](../../playtests/FLIGHT-417.md) cover fresh sessions with Scripts/PlayFlight417.cmd. The Seat14C-v1.txt checkpoint stores a sequence of campaign actions apart from AAJ-406 saves. F5 replaces the one manual checkpoint. F9 rebuilds the story and returns to a scene anchor. Timer progress, camera pose and accessibility preferences are session state. The prior packaged campaign is in Saved/Legacy73 on this machine. The Development flag -PHLegacy also selects the original rules for regression tests.

This is a story walkthrough. The five additional spaces use temporary geometry and existing cast stand-ins. Most blocking, including the kitchen transition, landing and epilogues, uses descriptive captions. The napkin, trigger, case, safe and trolley are selection puzzles. A shared timing exercise represents breathing, distraction, landing and the guards. Grip of one or less interrupts traversal with an echo of Anvi until the player refocuses with E or X. Accepting the loss suppresses these interruptions until Peppermint. The airport and cockpit observations do not create fully simulated AI routines. Other outstanding work includes choreographed performances, final models, voice, sound design, expanded stealth, independent puzzle controls and the full survivor epilogues. Never quote 160 minutes as measured gameplay.

### Temporary timeout behaviour for review

A timeout records silence separately. The prototype then follows the indicated branch to keep the scene moving. The player may pause timed decisions in F1. These mappings are implementation assumptions, not final screenplay decisions.

| Situation | Current fallback |
|---|---|
| Gate | Watch quietly |
| Coffee | Smile without replying |
| Hairclip | Breathing prompt |
| Chain | Stay down |
| Chotu | Conversation |
| Sara and the report | Investigate together |
| Meera | Stay |
| Landing | Naina helps Rohan |
| Sara in danger | Shield |
| Thapa | Show the page |
| Sen | Leave all three actions available without a timer |

### Ending priority

1. Shooting Sen or accepting his offer always gives Small Losses.
2. Broadcasting with at least four pieces, Sara alive, trust at least three and Grip at least two gives Window Seat.
3. Broadcasting with zero to two pieces gives Small Losses.
4. All other broadcasts give Last Transmission.

## Verification · 27 December 2026

The packaged Win64 Development build used UE 5.8.4 and existing cooked content. [TestSeat14C.ps1](../../../Scripts/TestSeat14C.ps1) passed under Saved/Seat14Tests/20261227-165341. The input session exercised E, controller X, F5, F9, F1, option 1 and Tab. Three separate routes traversed chapters 0–8 with real pawn movement and automated decisions. Window Seat collected six clues, Small Losses collected two and Last Transmission collected five. The standalone test enumerated 933,120 decision and pickup paths. These counts are not player statistics. The complete editor regression pipeline, physical controller testing, performance rebenchmark and fresh-player sessions remain outstanding.
