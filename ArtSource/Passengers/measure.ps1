param([string]$Name='populated',[string]$Mode='PHRowTest')
$ErrorActionPreference='Stop'
$root=(Resolve-Path "$PSScriptRoot/../..").Path
$work="$root/Saved/Passengers"
$exe="$root/Saved/Development/Windows/PseudoHijack/Binaries/Win64/PseudoHijack.exe"
New-Item -ItemType Directory -Path $work -Force | Out-Null
$p=Start-Process -FilePath $exe -WindowStyle Hidden -PassThru -ArgumentList @("-$Mode",'-windowed','-ForceRes','-ResX=1920','-ResY=1080','-unattended','-nop4','-NoLiveCoding','-RenderOffscreen',"-abslog=`"$work/$Name.log`"")
$peak=0
$samples=@()
$gpu=Get-CimClass -ClassName Win32_PerfFormattedData_GPUPerformanceCounters_GPUProcessMemory -ErrorAction SilentlyContinue
while (!$p.HasExited -and $samples.Count -lt 180) {
    $p.Refresh()
    $peak=[Math]::Max([long]$peak,[long]$p.PeakWorkingSet64)
    $dedicated=0
    if ($gpu) {
        $rows=Get-CimInstance -ClassName Win32_PerfFormattedData_GPUPerformanceCounters_GPUProcessMemory -Filter "Name LIKE 'pid_$($p.Id)_%'" -ErrorAction SilentlyContinue
        foreach ($row in $rows) {if ($row.Name.StartsWith("pid_$($p.Id)_")) {$dedicated+=[long]$row.DedicatedUsage}}
    }
    $samples+=[pscustomobject]@{Timestamp=Get-Date -Format o;WorkingSet=$p.WorkingSet64;Dedicated=$dedicated}
    Start-Sleep -Milliseconds 400
}
$samples | Export-Csv "$work/$Name.csv"
"peak WS $peak GPU $(($samples | Measure-Object Dedicated -Maximum).Maximum) count $($samples.Count)"
Select-String "$work/$Name.log" -Pattern ': PASS|: FAIL|: Error:|PHCrowd' -CaseSensitive | Select-Object -Last 5 | ForEach-Object Line
