# Repeatable tests for the packaged Windows Development build.
param([switch]$Full)
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot
$game="$root/Saved/Development/Windows/PseudoHijack.exe"
$shots="$root/Saved/Development/Windows/PseudoHijack/Saved"
if (!(Test-Path -LiteralPath $game)) { throw "Missing packaged game at $game" }
$out="$root/Saved/Gate5/$(Get-Date -Format yyyyMMdd-HHmmss-fff)"
New-Item -ItemType Directory -Path $out -Force | Out-Null
Write-Host "Results in $out"
$results=@()
function Invoke-CabinCase([string]$Name,[string]$Flags,[string]$Test,[int]$Rate=30) {
    $log="$out/$Name.log"
    $options=@($Flags.Split(' ')) + @('-UseFixedTimeStep',"-FPS=$Rate",'-windowed','-ForceRes',
        '-ResX=1920','-ResY=1080','-unattended','-nop4','-NoLiveCoding','-RenderOffscreen',"-abslog=$log")
    $quoted=$options | ForEach-Object { '"{0}"' -f $_ }
    $started=Get-Date
    $proc=Start-Process -FilePath $game -ArgumentList $quoted -WindowStyle Hidden -Wait -PassThru
    $ok=$proc.ExitCode -eq 0 -and (Test-Path -LiteralPath $log)
    if ($ok) {
        $ok=(Select-String -LiteralPath $log -SimpleMatch -CaseSensitive -Pattern "${Test}: PASS" -Quiet) -and
            !(Select-String -LiteralPath $log -CaseSensitive -Pattern ' FAIL|: Error:|Fatal error|Ensure condition failed|GPU Crashed' -Quiet)
    }
    if ($Name -like 'Probe*' -and $ok) {
        foreach ($key in 'solid backs=190/190','OverlayOn OK','OverlayOff OK','Recovery OK','PHSense overlay ON','PHSense overlay OFF') {
            $ok=$ok -and (Select-String -LiteralPath $log -SimpleMatch -Pattern $key -Quiet)
        }
        $ok=$ok -and (@(Select-String -LiteralPath $log -SimpleMatch -Pattern 'GuardRecovery OK').Count -eq 12)
        foreach ($frame in 'Perception','Warning','Search') {
            $image="$shots/${frame}LowOpen37.png"
            if ((Test-Path -LiteralPath $image) -and (Get-Item -LiteralPath $image).LastWriteTime -ge $started) {
                Copy-Item -LiteralPath $image -Destination "$out/$Name-$frame.png"
            } else { $ok=$false }
        }
    }
    $status=if ($ok) {'PASS'} else {'FAIL'}
    Write-Host "$Name $status"
    [pscustomobject]@{Case=$Name;Result=$status;FixedFPS=$Rate;Options=$Flags;ExitCode=$proc.ExitCode;Log="$Name.log"}
}
foreach ($fps in 30,60) {
    $results+=Invoke-CabinCase "Probe$fps" '-PHRowTest -PHGuard -PHProbe' PHGuardTest $fps
}
$results+=Invoke-CabinCase Crowd '-PHRowTest -PHCrowd' PHCrowdTest
$results+=Invoke-CabinCase Guard '-PHRowTest -PHGuard' PHGuardTest
foreach ($route in 'Low','Catch','Spill','Rear','Blend','Lead','Silent') {
    $flags=if ($route -eq 'Low') {'-PHRowTest'} else {"-PHRowTest -PH$route"}
    $results+=Invoke-CabinCase $route $flags PHRowTest
}
foreach ($test in 'PHDisguiseTest','PHInterventionTest','PHWalkthrough') {
    $results+=Invoke-CabinCase $test "-$test" $test
}
if ($Full) {
    foreach ($test in 'PHMovementTest','PHCameraTest','PHInteractionTest','PHInventoryTest') {
        $results+=Invoke-CabinCase $test "-$test" $test
    }
    $results+=Invoke-CabinCase Controller '-PHMovementTest -PHPad' PHMovementTest
}
$results | Export-Csv "$out/results.csv"
$failed=@($results | Where-Object Result -eq 'FAIL')
if ($failed.Count) { throw "Failed cases: $($failed.Case -join ', '). See $out" }
Write-Host "PASS $($results.Count) cases"
