param([ValidateRange(1,3)][int]$Runs=3)
$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.Windows.Forms
$root=Split-Path $PSScriptRoot
$exe="$root\Saved\Development\Windows\PseudoHijack\Binaries\Win64\PseudoHijack.exe"
$out="$root\Saved\Profile74\$(Get-Date -Format yyyyMMdd-HHmmss)"
Write-Host $out
foreach ($i in 1..$Runs) {
    $dir="$out\$i"
    $config="$dir\Saved\Config\Windows"
    New-Item -ItemType Directory -Path $config -Force | Out-Null
    $groups='ViewDistance','AntiAliasing','Shadow','GlobalIllumination','Reflection','PostProcess','Texture','Effects','Foliage','Shading','Landscape'
    @('[ScalabilityGroups]','sg.ResolutionQuality=100') + @($groups | ForEach-Object {"sg.$($_)Quality=1"}) |
        Set-Content "$config\GameUserSettings.ini" -Encoding ascii
    $options=@('-PHWalkthrough','-PHProfile',"-PHSaveID=$([guid]::NewGuid().ToString('N'))",
        '-unattended','-nop4','-NoLiveCoding','-windowed','-ForceRes','-ResX=1920','-ResY=1080',
        "-UserDir=$dir","-abslog=$dir\game.log",'-NoVSync',
        '-ExecCmds=r.ScreenPercentage 100,t.MaxFPS 0,sg.ShadowQuality,sg.TextureQuality,r.AntiAliasingMethod,r.VSync')
    $quoted=$options | ForEach-Object { '"{0}"' -f $_ }
    if ([System.Windows.Forms.SystemInformation]::PowerStatus.PowerLineStatus -ne 'Online') { throw 'Connect AC power' }
    $start=[DateTime]::UtcNow
    $p=Start-Process -FilePath $exe -ArgumentList $quoted -WindowStyle Hidden -PassThru
    $start.Ticks | Set-Content "$dir\start.txt"
    'elapsed,peakWS,dedicated,pagesIn,ac' | Set-Content "$dir\memory.csv"
    while (!$p.HasExited) {
        if (([DateTime]::UtcNow-$start).TotalSeconds -gt 200) { $p.Kill(); throw 'Benchmark timed out' }
        $samples=(Get-Counter '\Memory\Pages Input/sec','\GPU Process Memory(*)\Dedicated Usage' -ErrorAction SilentlyContinue).CounterSamples
        $gpu=($samples | Where-Object InstanceName -Like "pid_$($p.Id)_*" | Measure-Object CookedValue -Sum).Sum
        $pages=($samples | Where-Object Path -Like '*pages input/sec').CookedValue
        $p.Refresh()
        if ($p.HasExited) { break }
        @(([DateTime]::UtcNow-$start).TotalSeconds,$p.PeakWorkingSet64,$gpu,$pages,
            [System.Windows.Forms.SystemInformation]::PowerStatus.PowerLineStatus) -join ',' | Add-Content "$dir\memory.csv"
        Start-Sleep -Milliseconds 250
    }
    if ($p.ExitCode -ne 0 -or !(Test-Path "$dir\Saved\Frames.csv") -or
        !(Select-String -LiteralPath "$dir\game.log" -Quiet -SimpleMatch -Pattern 'PHRestore seconds=') -or
        !(Select-String -LiteralPath "$dir\game.log" -Quiet -SimpleMatch -Pattern 'size=1920x1080') -or
        (Select-String -LiteralPath "$dir\game.log" -Quiet -Pattern 'PHWalk .* FAIL|: Error:|Fatal error')) {
        throw "Benchmark failed (exit $($p.ExitCode)). See $dir"
    }
    Write-Host "PASS run $i"
}
