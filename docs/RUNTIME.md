# Phase 2.4 | Runtime foundation

The [game mode](../Source/PseudoHijack/Private/World/PHGameMode.cpp) selects the project controller and character. The controller subscribes to decision, evidence and scene events on begin play, reads the current snapshot and unsubscribes on end play. The character is an unmeshed base. The engine Entry map stands in for the row 8 encounter during tests.

## Calling the story subsystem

Get PHNarrativeSubsystem from the game instance. Read GetSnapshot when opening a prompt. Capture its SceneInstance value in the prompt or timer. Pass that original value to AskTara, ExpireQuestion or RecordBell. Looking it up again when the callback fires would remove the stale-scene safeguard.

The [rules](../Source/PseudoHijack/Private/Story/PHStory.cpp) record the first question and bag bell. An open question and a timeout both set Story.QuestionA.Open. Only expiry sets bTimedOut. A leading question sets Story.QuestionA.Lead. Evidence.Row08.BagBell records the cue independently.

The [session](../Source/PseudoHijack/Private/Session/PHNarrativeSubsystem.cpp) publishes a snapshot only after an accepted change. Duplicates, conflicts, invalid input, stale tokens and writes during notification do not advance the revision. A new scene instance retains the run ID, choices and evidence. Closing the game ends this record. Later work adds remaining decisions, source attribution and disk persistence.

## Verification

Run after the [editor build](SETUP.md) from the repository root in PowerShell.

```powershell
$editor = 'C:\Program Files\Epic Games\UE_5.8\Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
$project = (Resolve-Path .\PseudoHijack.uproject).Path
& $editor $project -unattended -RenderOffscreen -nop4 -NoLiveCoding '-ExecCmds=Automation RunTests PseudoHijack.Story;Quit' '-TestExit=Automation Test Queue Empty' "-abslog=$PWD\Saved\Logs\Phase24Unit.log"
& $editor $project -game -unattended -RenderOffscreen -nop4 -NoLiveCoding -PHTestReload "-abslog=$PWD\Saved\Logs\Phase24Travel.log"
```

Check the exit codes and positive log markers. The editor test returned Result={Success} for PseudoHijack.Story.FirstQuestion. The offscreen game session loaded Entry twice and printed PHTestReload: PASS. Both processes exited with code 0. The [test](../Source/PseudoHijack/Private/Tests/PHStoryTests.cpp) verifies possession, one decision notification, revision 2 after two accepted changes, preserved facts, rejection of an old callback and zero replayed decisions on the new controller. The reload test requires development automation support and the explicit test flag.
