$ErrorActionPreference = "Stop"
$source = "https://raw.githubusercontent.com/olccamy/CanvasPro/e56c521f6e2d27908ec33b7175ea04215fe3a03c/assets/characters/quaternius/universal-base"
$base = Join-Path $PSScriptRoot "Base"
New-Item -ItemType Directory -Path $base -Force | Out-Null
foreach ($entry in Get-Content "$PSScriptRoot/base.sha256") {
    if ($entry -cnotmatch '^([0-9a-f]{64})  ([A-Za-z0-9_]+\.(bin|gltf|png))$') { throw "Invalid source manifest" }
    $expected = $Matches[1]
    $name = $Matches[2]
    $file = Join-Path $base $name
    if (!(Test-Path -LiteralPath $file)) {
        Invoke-WebRequest "$source/$name" -OutFile $file
    }
    if ((Get-FileHash -LiteralPath $file).Hash -ne $expected) { throw "Source mismatch for $name" }
}
Write-Host "Cast base files verified."
