# 007 | Local editor automation

Use the experimental ModelContextProtocol and EditorToolset plugins shipped with the installed UE 5.8.4 editor. Enable them for one [launcher session](../EDITOR.md) on loopback port 19858. This keeps the server opt-in, avoids installing third-party binaries and keeps editor automation out of the game target. Keep Codex registration local to the trusted workspace.

The server can change assets and run editor operations. Only use it with trusted local clients. Closing the editor stops the listener. Use ordinary editor startup for sessions that do not need automation. Retest discovery and play after an engine upgrade.
