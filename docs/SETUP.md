# Phase 2.1 | Windows editor setup

The standalone x64 C++20 test compiled, linked against the Windows SDK and executed. VS Build Tools 2022 reported 17.14.45, MSVC 194435230, toolset directory 14.44.35207 and SDK headers 10.0.26100.0. This is preliminary evidence. UnrealBuildTool must still select and accept the compiler.

The [project descriptor](../PseudoHijack.uproject) targets UE 5.8 on Windows. Static checks matched the primary runtime module, Game and Editor targets, Common UI viewport, Enhanced Input settings and rendering baseline. Gameplay Tags is a module dependency. Enabled plugin declarations cover Enhanced Input, Common UI, StateTree, Gameplay StateTree, Niagara and editor-only MetaHuman Creator. Motion Matching is deferred. The built-in Entry map is temporary. No custom map, character or gameplay is expected at this gate.

## Resume

1. Sign in to the installed Epic Games Launcher directly. Open Unreal Engine → Library → Engine Versions → + and select the latest available 5.8 hotfix. Verify the version before downloading.
2. Review Options and record the actual footprint. Prefer C for engine and shared cache, with the project in D:\GAYME. Check MetaHuman Creator Core Data, Windows needs and optional components. Omit optional symbols and unrelated platform support. Preserve the 25 GB project allowance.
3. After installation, verify the actual engine root. The following PowerShell example assumes the standard location. Run from the project root.

```powershell
$engine = 'C:\Program Files\Epic Games\UE_5.8\Engine'
$project = (Resolve-Path .\PseudoHijack.uproject).Path
& "$engine\Build\BatchFiles\Build.bat" PseudoHijackEditor Win64 Development "-Project=$project" -WaitMutex
if ($LASTEXITCODE -ne 0) { throw "Editor build failed with exit code $LASTEXITCODE" }
& "$engine\Binaries\Win64\UnrealEditor.exe" $project -log
```

4. Inspect Saved/Logs/PseudoHijack.log and the editor plugin panel. Record the actual engine version, compiler, SDK, RHI and plugin load results. Check the empty level opens without missing modules. Validate that project settings survived reopen before requesting Gate 2.1 approval.
