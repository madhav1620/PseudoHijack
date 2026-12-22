# Row eight voice rehearsal

Temporary synthetic Hinglish takes for mechanics testing only. No performer recordings,
voice clones or changes to story decisions. The existing English testimony and field
notes remain in PHRowEight.cpp. The question screen supplies the two spoken options.
The silent branch goes directly to TaraOpen.

| Take | Reading guide |
| --- | --- |
| AskOpen | Aapne kya suna? |
| AskLead | Yellow raincoat waala? |
| TaraOpen | Kisi ko bolte suna tha. Main apna bag utha rahi thi. |
| TaraLead | Yellow? Haan, kisi ko kehte suna tha. Main apna bag utha rahi thi. |
| LeelaOpen | Maine coat waapas two C pe rakha tha. Cuff meri ring mein atak gaya tha. |
| LeelaLead | Woh yellow raincoat? Haan, maine waapas two C pe rakha tha. |
| JosephOpen | Yeh sawaal yaad hai. Hall mein bhi poochha tha. |
| JosephLead | Yellow raincoat. Hall mein bhi yahi words the. |

## Boarding and crash rehearsal

Run `python ArtSource/Dialogue/voices.py --boarding` before the existing import command to generate the five temporary synthetic cues separately. The original witness timing table and dialogue CSV stay unchanged. The importer only creates missing speech assets.

| Asset suffix | Speaker | Temporary reading |
| --- | --- | --- |
| PhoneTurn | Arjun | Main hata, toh phone bhi mud gaya. |
| PenRequest | Joseph | Ek pen milega? |
| PenThanks | Joseph | Thanks. Landing se pehle lauta doonga. |
| CabinClaim | Faiz | Plane koi aur uda raha hai. |
| CoatPrompt | Meera | Yellow raincoat waale ko dekha aapne? |

## Replace the temporary performance

Keep each take separate. Match the final English subtitles to the approved script.
Reimport recordings over the corresponding VO_Temp assets and realign Tara's
phoneme timings to the new audio. The two key tables in PHVoiceKeys.inl use
milliseconds from the start of each reply. Include pauses and a final closed-mouth
sample. Shortening an English subtitle does not change the spoken timing.

The close-up uses a dedicated seated copy of the [cast proxy](../Cast/README.md).
It uses the same Quaternius CC0 basis, modified with AI-assisted procedural posing,
new facial shapes and flat colors. Only Tara has facial animation in this test.
The upper body is posed for this shot. Five morph targets control jaw opening,
rounding, blink, brow and head pitch. Round and Speak are keyed to synthetic phones.
Expression and blink timing are procedural. No facial capture is involved.

## Reproduce

Run from the project root with the editor closed. Use a disposable checkout for a
fresh import. The scripts leave existing Unreal packages alone. Temporary WAVs,
the FBX, previews and the offline synthesizer stay in Saved/Dialogue.
The engine loads the generated Unreal assets. It does not require Python or
the eSpeak NG library to play them.

~~~powershell
uv pip install --target Saved/Dialogue/tts --only-binary :all: --no-deps espeakng-loader==0.2.4
python ArtSource/Dialogue/voices.py
& 'C:/Program Files/Blender Foundation/Blender 5.3/blender.exe' --background --factory-startup --disable-autoexec --python-exit-code 1 --python ArtSource/Dialogue/seat.py
& 'C:/Program Files/Epic Games/UE_5.8/Engine/Binaries/Win64/UnrealEditor-Cmd.exe' "$PWD/PseudoHijack.uproject" -EnablePlugins=PythonScriptPlugin -run=pythonscript "-script=$PWD/ArtSource/Dialogue/import_ue.py" -unattended -nop4 -nosplash -NullRHI -NoLiveCoding '-ini:Engine:[ConsoleVariables]:Interchange.FeatureFlags.Import.FBX=0'
~~~

Use the packaged PHRowTest with no extra switch, PHLead or PHSilent for the three
question variants. Verify the mouth closes in gaps, E or gamepad X skips cleanly,
the view returns to Arjun and field notes preserve the original choice.
