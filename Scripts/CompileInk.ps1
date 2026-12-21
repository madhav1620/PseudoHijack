$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot
$compiler = "$root/Saved/Ink/pinned/ThirdParty/InkCommandLine/windows/inklecate.dll"
if (!(Test-Path $compiler)) { throw 'Run Scripts/PrepareInk.ps1 first' }
dotnet --roll-forward Major $compiler -o "$root/Saved/Ink/Tara.json" "$root/Dialogue/C01/Tara.ink"
if ($LASTEXITCODE) { throw 'Ink compilation failed' }
$json = Get-Content -Raw "$root/Saved/Ink/Tara.json"
if (($json | ConvertFrom-Json).inkVersion -ne 21) { throw 'Expected Ink story format 21' }
[IO.File]::WriteAllText("$root/Content/Dialogue/Tara.json", $json.Trim())
