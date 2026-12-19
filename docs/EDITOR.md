# Phase 2.6 | Local editor automation

Start from the project root in PowerShell 7 with no other copy of this project open.

```powershell
pwsh -NoProfile -File .\Scripts\StartEditorMcp.ps1
```

Wait for the level viewport. The launcher enables Epic's Unreal MCP and EditorToolset for this process. No plugin downloads or project descriptor changes are required. Close the editor to stop the bridge. Keep the unauthenticated endpoint on loopback.

## Codex

The trusted checkout already has this block in its ignored `.codex/config.toml`. On a fresh checkout add it once.

```toml
[mcp_servers.unreal]
url = "http://127.0.0.1:19858/mcp"
startup_timeout_sec = 10
tool_timeout_sec = 120
```

Check registration with `codex mcp get unreal`. If tools are absent, reopen the workspace in Codex while Unreal is running. Use `list_toolsets`, then `describe_toolset`. For `call_tool`, pass the full toolset name and the short method name. The full method path returned “Unknown tool” on this version.

## Repeat the check

Use the existing [local Python environment](TOOLS.md) with the MCP SDK. The first command only reads play status. Run the second only when this project's empty Entry map is active. It runs the current level and refuses to interrupt existing play.

```powershell
$python = "$HOME\.codex\pseudo-hijack-tools\python\Scripts\python.exe"
& $python Scripts/TestEditorMcp.py
& $python Scripts/TestEditorMcp.py --play
```

For a manual check, open PseudoHijack.uproject, select Play → Selected Viewport and press Esc to stop. Entry starts empty and spawns the test aisle on play as of 3.1. Check Saved/Logs/PseudoHijack.log for PHGameMode, UEDPIE_0_Entry and PIE shutdown.

## Evidence · 19 December 2026

Verified the editor owned 127.0.0.1:19858. A local MCP client discovered actor and Blueprint tools and ran two play cycles. Each returned idle, playing, idle. No assets were edited. The Python SDK emitted “Session termination failed: 202” on disconnect. UE 5.8.4 removes the session before returning 202 Accepted, which this SDK reports as a warning. Reconnection succeeded. Codex CLI registration was verified separately from the Python test.
