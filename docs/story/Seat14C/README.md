# Seat 14C · Story adaptation for PSEUDO HIJACK

[Author’s first draft](FirstDraft.txt) · [Isolated C++ rules](../../../Source/PseudoHijack/Private/Story/PHSeat14C.h) · [Route checks](../../../Tests/Seat14C/Rules.cpp)

This branch preserves the supplied story in reading order. The draft is the reference for this adaptation. The live AAJ-406 campaign, existing ending IDs, saves and production roadmap remain unchanged pending scope approval.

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

## Proposed first playable test after approval

Use the prologue and the first two chapters. Their 35 authored minutes plus prologue are estimates. Fit a short third-person gate environment beside the existing cabin workflow. Reuse movement, interaction, camera cuts, caption settings and the Monsoon Blue cabin. Row 14 already has the left and centre seating banks for 14C and 14D. Verify sightlines across the aisle. Replace Joseph’s old row 14 staging in this campaign only. Never import the old passenger Meera as Arjun’s wife by matching names.

Keep the first run blind. At boarding ask what, if anything, seemed unusual about the assignment. After the hairclip scene ask what Arjun experienced and what the player thinks Sara knows. On replay vary the gate and coffee choices. Record whether players discover the date, recognise the repeated hairclip and understand a consequence without displaying hidden scores. The Tara questionnaire only measures the legacy chapter.

## Decisions still open

- The screenplay mentions last night’s tip in E1 but Sen’s call gives no date. Give players an observable timestamp before asking them to notice the discrepancy. The author should approve its presentation.
- Silence is available after seven seconds but its consequences, especially at the finale, are unspecified. Keep it distinct from the deliberate smile, staying down and accepting Sen’s deal. The rules currently leave it pending.
- The draft caps Grip at five without specifying a floor. The prototype permits values below zero and treats a failed breathing attempt as no gain. Low-Grip control changes, their accessibility alternative and full survivor epilogues still need design.
- Prototype assumptions include optional E1–E4, automatic E5, conditional E6 and no automatic E4 from reaching for the drive during landing. Confirm which pickups are compulsory before balancing the endings.
- Preserve the supplied lines until the author approves final Hinglish performances and English subtitles. No new recordings are required for the rules test.

The standalone checks exercise decision order, evidence eligibility, trust and Grip thresholds, deaths and all three endings. No new scenes, puzzles, actors, live timers or save migration are wired into Unreal yet. Build the test from a Visual Studio x64 developer prompt with the command below.

~~~bat
cl /std:c++20 /W4 /WX /EHsc /FoSaved\Seat14CTest.obj /FeSaved\Seat14CTest.exe Tests\Seat14C\Rules.cpp && Saved\Seat14CTest.exe
~~~
