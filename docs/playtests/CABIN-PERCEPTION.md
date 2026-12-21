# Cabin perception playtests

Use the Windows **Development** build. The tools are gated by WITH_DEV_AUTOMATION_TESTS. No story decisions, dialogue or passenger placements need editing. The runner opens fresh game processes and uses the existing test-only routes. Close any manual playtest first so its screenshots cannot overwrite the automated captures.

## Live inspection

Press F3 during the row-eight approach to inspect Faiz. In drills F3 inspects the traveller in 4D. Press F3 again to hide the overlay. It stays hidden during dialogue, field notes, the standoff and the Tara camera. Sight and footstep results use the gameplay samples. The display does not cast extra rays or change suspicion.

- The top of the diagram points toward the nose. Mint marks the observer, white marks Arjun, and gold marks the last cue during investigation, signalling or search. The nominal sight cone has a 6.5 m radius. Points beyond the diagram are pinned to the edge. Read the numeric horizontal range for distance.
- The red line means the observer saw Arjun. A white line only shows direction. The cone does not account for walls. Read **Blocked** for a failed visibility trace. **Route rule**, **Group cover**, **Low profile** and **Diversion** describe suppressed sight checks. A cue outside the view cone can still be heard.
- The most recent sprint step stays on the display for 0.85 s. It contributes suspicion once. Memory shows remaining recognition time. The counter lists delivered passenger reports. Last retry distinguishes detection from a missing approach, the forward boundary or a missed rear crossing.
- With F3 enabled, search for PHSense in the game log to review guard transitions and retries. Positions are in centimetres. The source is the most recent accepted cue, not continuous tracking.

## Repeatable Windows runs

From the project root in PowerShell, run the following against a freshly packaged build.

```powershell
./Scripts/TestGate5.ps1
./Scripts/TestGate5.ps1 -Full
```

The first command launches 14 cases. The second runs those plus five control and inventory checks. Each invocation creates a separate Saved/Gate5 folder containing results.csv, one log per case and three screenshots per probe. The runner checks process exits, exact completion markers, errors, seat counts, guard returns and fresh screenshots. A missing marker or capture fails the run. Use the Options and FixedFPS columns to replay a single case with -UseFixedTimeStep and -FPS set to the recorded rate. Use -windowed -ForceRes -ResX=1920 -ResY=1080. Fixed simulation rates do not benchmark rendering performance.

| Case | Reproduction | Expected result |
| --- | --- | --- |
| Probe30, Probe60 | -PHRowTest -PHGuard -PHProbe. Start exposed and then break contact at the row-ten anchor. | F3 toggles, suspicion rises, a single warning reaches witnesses, the guard searches the previous location, returns and patrols. No retry or story change. |
| Geometry inside each probe | Test one chest ray and one footstep ray through each seat back, then sample both open aisles. | 190 pairs blocked. Open controls pass. Turning away breaks sight. The previous step stays readable without a second impulse. Distance gates apply. |
| Recovery inside each probe | Submit four corner cues at 30, 60 and 120 simulation steps per second. Sweep a capsule over each moving segment. | 12 clear paths, each with a single signal, search and return to post within 16 simulated seconds. |
| Detection inside each probe | Hold direct sight in a charcoal shirt at the same three rates. | 18, 35 and 70 frames respectively. Recognition accelerates suspicion after 48%. |
| Guard, Crowd | Repeat without the overlay. Sprint in front of a witness, stop, then repeat without slowing. | Local panic settles. First report cancels. Second reaches Faiz once. |
| Low, Blend, Rear, Catch, Spill | Follow the five supported approaches, including both bottle choices. | Each reaches Tara and records the correct route. An alert interrupts the timed opening. |
| Lead, Silent, PHWalkthrough | Exercise the alternative question, timeout and scripted walkthrough. | A single answer commits. The camera returns and the report remains consistent. |
| PHDisguiseTest, PHInterventionTest | Change clothing crouched and standing, then run the separate rehearsal. | Recognition and support rules hold. No rehearsal choice changes the campaign. |
| Full suite additions | PHMovementTest, Controller, PHCameraTest, PHInteractionTest, PHInventoryTest. | Both input methods, camera, interactions and inventory pass. |

## Human review

From the starting row, expose yourself briefly, retreat and watch the search from the crossing. Repeat while crouching and blending. Check whether you can explain the warning, whether the guard turns naturally and whether the return leaves the aisle usable. Record the route, row, input, visible state and first unexpected behaviour. The automated checks sample known cabin geometry and scripted paths. They cannot establish that every viewing angle or animation looks believable.
