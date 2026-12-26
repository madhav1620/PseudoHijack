param([Parameter(Mandatory)][string[]]$Folder)
$ErrorActionPreference='Stop'
function Get-Percentile([double[]]$Values,[double]$Fraction) {
    if (!$Values.Count) { return $null }
    [array]::Sort($Values)
    $Values[[Math]::Ceiling($Values.Count*$Fraction)-1]
}
foreach ($dir in Get-ChildItem -LiteralPath $Folder -Directory) {
    $path=$dir.FullName
    $log=Get-Content "$path/game.log" -Raw
    if ($log -notmatch 'PHControl ticks=(\d+) size=1920x1080') { throw "Missing control marker in $path" }
    $launch=([long]$Matches[1]-[long](Get-Content "$path/start.txt"))/1e7
    if ($log -notmatch 'PHRestore seconds=([0-9.]+)') { throw "Missing restore in $path" }
    $restore=[double]$Matches[1]
    foreach ($group in 'ViewDistance','AntiAliasing','Shadow','GlobalIllumination','Reflection','PostProcess','Texture','Effects','Foliage','Shading','Landscape') {
        $settings=[regex]::Matches($log,"\[${group}Quality@(\d+)\]")
        if (!$settings.Count -or $settings[-1].Groups[1].Value -ne '1') { throw "$group is not Medium in $path" }
    }
    foreach ($marker in 'r.ScreenPercentage = "100"','r.VSync = "0"','t.MaxFPS = "0"','PHWalk ReachedTara OK','PHWalk FieldNotes OK') {
        if (!$log.Contains($marker)) { throw "Missing $marker in $path" }
    }
    if ($log -match 'PHWalk .* FAIL|: Error:|Fatal error|UseFixedTimeStep|RenderOffscreen') { throw "Invalid run in $path" }
    $rows=Import-Csv "$path/Saved/Frames.csv"
    $memory=Import-Csv "$path/memory.csv"
    if (!$memory.Count -or ($memory.ac | Where-Object { $_ -ne 'Online' })) { throw "AC power unverified in $path" }
    [double[]]$ms=$rows.frame
    $time=($ms | Measure-Object -Sum).Sum/1000
    if ($time -lt 119.999 -or $time -gt 121) { throw "Invalid duration $time" }
    $streak=0
    $longest=0
    $worst=0
    $elapsed=0
    foreach ($row in $rows) {
        $value=[double]$row.frame
        $elapsed+=$value/1000
        if ($value -gt 33.33) { $streak++ } else { $streak=0 }
        if ($streak -gt $longest) { $longest=$streak }
        if ($value -gt $worst) { $worst=$value; $when=$elapsed; $step=$row.step }
    }
    [array]::Sort($ms)
    $n=[int][Math]::Ceiling($ms.Count*.01)
    $slow=($ms[(-$n)..-1] | Measure-Object -Average).Average
    $metrics=[ordered]@{
        Run=$dir.Parent.Name + "/" + $dir.Name
        Seconds=$time
        Frames=$ms.Count
        FPS=$ms.Count/$time
        Low1=1000/$slow
        Median=Get-Percentile $ms .5
        P95=Get-Percentile $ms .95
        P99=Get-Percentile $ms .99
        Worst=$worst
        AtSecond=$when
        Step=$step
        Over33=$ms.Where({$_ -gt 33.33}).Count
        Over50=$ms.Where({$_ -gt 50}).Count
        Over100=$ms.Where({$_ -gt 100}).Count
        Consecutive=$longest
        Launch=$launch
        Restore=$restore
        WorkingGiB=($memory | Measure-Object peakWS -Maximum).Maximum/1GB
        DedicatedGiB=($memory | Measure-Object dedicated -Maximum).Maximum/1GB
        PagesInMax=($memory | Measure-Object pagesIn -Maximum).Maximum
        Power=($memory.ac | Sort-Object -Unique) -join '/'
    }
    if (!$metrics.DedicatedGiB) { $metrics.DedicatedGiB=$null }
    foreach ($field in 'game','render','gpu') {
        $valid=([double[]]$rows.$field).Where({$_ -gt 0})
        $metrics[$field+'95']=Get-Percentile $valid .95
        $metrics[$field+'Samples']=$valid.Count
    }
    [pscustomobject]$metrics
}
