param([string]$Build='Development')
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot
$exe="$root\Saved\$Build\Windows\PseudoHijack\Binaries\Win64\PseudoHijack.exe"
$folder="$root\Saved\Seat14Tests\$(Get-Date -Format yyyyMMdd-HHmmss)"
Write-Host "Campaign logs in $folder"
foreach ($route in 0..3) {
    $dir="$folder\$route"
    New-Item -ItemType Directory -Force -Path $dir | Out-Null
    $options=@("-PH14Test=$route", "-UserDir=$dir", "-abslog=$dir\game.log",'-unattended',
        '-NoLiveCoding','-nop4','-windowed','-ForceRes','-ResX=1280','-ResY=720')
    if (!$route) { $options[0]="-PH14Input" }
    $args14=$options | ForEach-Object { '"{0}"' -f $_ }
    $process=Start-Process -FilePath $exe -ArgumentList $args14 -PassThru -WindowStyle Hidden
    if (!$process.WaitForExit(180000)) { $process.Kill(); throw "Route $route timed out" }
    $log=Get-Content "$dir\game.log" -Raw
    if (!$route) {
        if ($process.ExitCode -ne 0 -or $log -notmatch "PH14 input PASS" -or $log -match ": Error:|Fatal error") { throw "Input test failed. See $dir" }
        Write-Host "PASS keyboard, controller, checkpoint, options and evidence"
        continue
    }
    if ($process.ExitCode -ne 0 -or $log -match 'Fatal error|: Error:|PH14 FAIL' -or
        $log -notmatch "PH14 PASS end=$route ") { throw "Failed route $route. See $dir" }
    $chapters=[regex]::Matches($log,'PH14 chapter=(\d+)') | ForEach-Object {$_.Groups[1].Value}
    if (($chapters -join '') -ne '012345678') { throw "Missing chapter on route $route" }
    Write-Host "PASS ending $route"
}
