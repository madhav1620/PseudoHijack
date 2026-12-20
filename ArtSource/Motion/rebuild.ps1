param(
    [string]$Blender = 'C:/Program Files/Blender Foundation/Blender 5.3/blender.exe',
    [string]$Editor = 'C:/Program Files/Epic Games/UE_5.8/Engine/Binaries/Win64/UnrealEditor-Cmd.exe'
)
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path "$PSScriptRoot/../..").Path
$file = "$PSScriptRoot/Base/UAL1.glb"
if (!(Test-Path -LiteralPath $file)) {
    New-Item -ItemType Directory -Force "$PSScriptRoot/Base" | Out-Null
    $folder = 'Universal%20Animation%20Library%5BStandard%5D'
    $repo = 'NafisRayan/Animate-Rigged-Humanoid-No-Blender/5821923af517ac5fdc82505faa92a0d575fc1b1a'
    Invoke-WebRequest "https://raw.githubusercontent.com/$repo/$folder/$folder/Unreal-Godot/UAL1_Standard.glb" -OutFile $file
}
& $Blender --background --factory-startup --disable-autoexec --python-exit-code 1 --python "$PSScriptRoot/prepare.py"
if ($LASTEXITCODE) { throw 'Animation preparation failed' }
& $Editor "$root/PseudoHijack.uproject" -EnablePlugins=PythonScriptPlugin -run=pythonscript "-script=$PSScriptRoot/import_ue.py" -unattended -nop4 -nosplash -NullRHI -NoLiveCoding '-ini:Engine:[ConsoleVariables]:Interchange.FeatureFlags.Import.FBX=0'
if ($LASTEXITCODE) { throw 'Unreal animation import failed' }
