# Row eight Ink trial

On a fresh Windows checkout run `./Scripts/PrepareInk.ps1` before opening Unreal.
The script extracts two runtime modules from [Inkpot 1.42.21](https://github.com/The-Chinese-Room/Inkpot/tree/34a2e9e940fceb83f733d81b6217b973d6a33be3).
The project descriptor omits the upstream editor module, example assets and editor scripting dependency.
The original MIT notices are staged in Content/Dialogue/InkNotices.txt.

The Windows compiler comes from that same revision. Its inklecate and ink_compiler assemblies report 1.0.0 and its ink-engine-runtime reports 1.1.1, all built from 6a512190365002f54bd501b0863ded40123cb8e5. The JSON format is 21.
Run `./Scripts/CompileInk.ps1` with .NET 8 after changing C01/Tara.ink. Commit the resulting Content/Dialogue/Tara.json with the source. Compiler files stay in Saved/Ink.

## Scope

C01/Lines.csv lists temporary takes. Content/Dialogue/Tara.csv stores the English subtitles.
The knot row_eight offers Open and Lead. Order is immaterial. The existing question UI and C++ session handle input and timeout. Only a committed A selects a line. The adapter starts a fresh Ink story at that knot and replays the stable option on load. It never submits choices or writes to the session. The existing native caption remains a fallback if the dialogue is unavailable.

Run `./Scripts/BuildAndTest.ps1` for the editor, English subtitle gather and packaged tests. The Development executable accepts `-PHInkTest` for the isolated three-case check. It checks late input, serialized snapshot restoration in memory, fresh scene identity and the actual subtitle in each case. This is a single-scene trial. It does not implement persistent save slots, a general scene catalogue, recorded voices or the final script.
