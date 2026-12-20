# Phase 2.5 | Windows Development build

Use PowerShell 7 from the repository root with the [installed toolchain](SETUP.md). Close any running copies of the game before rebuilding. Run

```powershell
pwsh -NoProfile -File .\Scripts\BuildAndTest.ps1
```

For a custom engine location, append `-Engine 'D:\UE_5.8\Engine'`. The script stops on failure. Inspect the first failed step in the printed folder under `Saved/Logs/Pipeline-*`. Do not use a previously archived executable as proof of a successful rebuild.

1. Compile PseudoHijackEditor for Win64 Development and run Unreal data validation.
2. Run the story suite in the editor. Require an explicit FirstQuestion success so an empty test selection fails.
3. Compile the game, cook Entry and stage and archive the Windows package. Check for nonempty pak and IoStore files.
4. Launch the archived executable offscreen without passing a project file. Require two Entry loads, the [reload test](RUNTIME.md) PASS marker and a zero exit code.
5. Run the [movement route](features/movement.md) in two fresh packaged sessions. Require an explicit PHMovementTest pass for both simulated keyboard and gamepad input. A previous failed test exited with code zero, so the log marker matters.
6. Run the [camera route](features/camera.md) with `-PHCameraTest`. Check Camera.log for `PHCameraTest: PASS`. Screenshots land in `Saved/Development/Windows/PseudoHijack/Saved`.
7. Run the [interaction test](features/interaction.md) with `-PHInteractionTest`. Require `PHInteractionTest: PASS` in Interaction.log. The test positions the pawn at fixtures, sends simulated E and controller X presses, then checks the three unique observations, obstruction, cutaway lock, panel toggle and disabled action.
8. Run the [inventory route](features/inventory.md) with `-PHInventoryTest`. Require `PHInventoryTest: PASS` in Inventory.log. Check the pickup, inventory and secured screenshots alongside the simulated keyboard and controller checks.
9. Run the [disguise route](features/disguises.md) with `-PHDisguiseTest`. Require `PHDisguiseTest: PASS` in Disguise.log. Review Shirt35, Tee35, Shoulder35, Seen35, Denied35 and Escort35 screenshots.
10. Run the [rescue drill](features/melee.md) with `-PHInterventionTest`. Require `PHInterventionTest: PASS` in Intervention.log. Inspect Warning36, Clear36, Release36, Handoff36 and Safe36.
11. Run [row eight](features/row-eight.md) in seven standalone sessions. Require `PHRowTest: PASS` for Low, Blend and Rear paired with Open and Lead, plus RowSilent. Each route includes a detection retry. The test moves the capsule between waypoints and injects actions.

For a manual launch open `Saved/Development/Windows/PseudoHijack.exe`. Keep the entire Windows folder together. Row eight launches by default. Press F2 during the opening or on the report for the previous drills. Entry populates the test aisle at runtime as of Phase 3.1. Alt+F4 closes the window.

## Gate 2.5 evidence · 19 December 2026

The first run checked Boot.log before the launcher created it. The game itself passed. After adding a wait for the launcher and child process, the entire pipeline ran again and exited with code 0. Local logs are in `Saved/Logs/Pipeline-20261219-215931`.

- Editor build succeeded. Data validation returned zero errors and one warning about missing optional MetaHuman Creator content.
- FirstQuestion passed. AutomationTool reported BUILD SUCCESSFUL. The Windows archive contained pak, utoc and ucas files.
- The packaged game loaded Entry twice, reported PHTestReload: PASS and exited cleanly. Tested on the development PC only.
- Archive size was 1,577,807,264 bytes. The project including generated output was approximately 9.36 GB, excluding the external engine and shared caches.
