# Phase 2.1 | Windows editor setup

The standalone x64 C++20 test compiled, linked against the Windows SDK and executed. VS Build Tools 2022 reported 17.14.45, MSVC 194435230, toolset directory 14.44.35207 and SDK headers 10.0.26100.0. Installing Microsoft.Net.Component.4.8.SDK resolved the initial SwarmInterface RulesError about the missing NetFxSDK.

The [project descriptor](../PseudoHijack.uproject) targets UE 5.8 on Windows. Static checks matched the primary runtime module, Game and Editor targets, Common UI viewport, Enhanced Input settings and rendering baseline. Gameplay Tags is a module dependency. Enabled plugin declarations cover Enhanced Input, Common UI, StateTree, Gameplay StateTree, Niagara and editor-only MetaHuman Creator. Motion Matching is deferred. The built-in Entry map is temporary. No custom map, character or gameplay is expected at this gate.

## Gate 2.1 results

Epic recorded UE 5.8.4 build 58902052 as complete under C:\Program Files\Epic Games\UE_5.8 (31,682,048,217 bytes in the manifest). Win64 Development editor compilation succeeded with MSVC 14.44.35230 and Windows SDK 10.0.26100.0. The first successful build took 107.89 seconds.

The first NullRHI test with shader compilation disabled failed with “Null assigned to TNotNull”. That configuration remains unverified. The first offscreen DX12 run loaded Entry but ignored Quit and was stopped. Automation Quit exited cleanly on subsequent runs. Disabled the unused AndroidFileServer plugin to avoid a generated token in version control. The final incremental build succeeded in 4.66 seconds.

Saved/Logs/Phase21.log confirms all six enabled plugin mounts, D3D12, the compiled project DLL, a clean Entry map check and exit code 0. Warm editor startup was 10.587 seconds. This is an unattended startup test, not a packaged-game benchmark or a gameplay test.

## Reproduce from the repository root

```powershell
$engine = 'C:\Program Files\Epic Games\UE_5.8\Engine'
$project = (Resolve-Path .\PseudoHijack.uproject).Path
& "$engine\Build\BatchFiles\Build.bat" PseudoHijackEditor Win64 Development "-Project=$project" -WaitMutex
if ($LASTEXITCODE -ne 0) { throw "Editor build failed with exit code $LASTEXITCODE" }
& "$engine\Binaries\Win64\UnrealEditor.exe" $project -log
```
