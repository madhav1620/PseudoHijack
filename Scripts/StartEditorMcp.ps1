param([string]$Engine = 'C:\Program Files\Epic Games\UE_5.8\Engine')
$ErrorActionPreference = 'Stop'
$project = (Resolve-Path "$PSScriptRoot\..\PseudoHijack.uproject").Path
$port = 19858
if (Get-NetTCPConnection -LocalPort $port -State Listen -ErrorAction SilentlyContinue) {
    throw "Port $port is already in use. Check for an existing editor session."
}
$editor = Start-Process -FilePath "$Engine\Binaries\Win64\UnrealEditor.exe" -ArgumentList @(
    ('"{0}"' -f $project), '-EnablePlugins=ModelContextProtocol,EditorToolset',
    '-ModelContextProtocolStartServer', "-ModelContextProtocolPort=$port",
    '-NoLiveCoding', '-nop4'
) -PassThru
Write-Host "Starting Pseudo Hijack editor (PID $($editor.Id)). Wait for the editor to finish loading."
