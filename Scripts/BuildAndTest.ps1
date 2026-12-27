param([string]$Engine = 'C:\Program Files\Epic Games\UE_5.8\Engine')
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot
$project = "$root\PseudoHijack.uproject"
$editor = "$Engine\Binaries\Win64\UnrealEditor-Cmd.exe"
$archive = "$root\Saved\Development"
$logs = "$root\Saved\Logs\Pipeline-$(Get-Date -Format yyyyMMdd-HHmmss)"
New-Item -ItemType Directory -Path $logs | Out-Null
Write-Host "Logs: $logs"

function Invoke-BuildStep([string]$Name, [string]$Tool, [string[]]$Options) {
    Write-Host "Starting $Name"
    & $Tool @Options > "$logs\$Name-output.txt" 2>&1
    if ($LASTEXITCODE -ne 0) { throw "$Name exited with $LASTEXITCODE. See $logs\$Name-output.txt" }
}

function Test-Session([string]$Name, [string]$Tool, [string[]]$Options, [string]$Expected) {
    $log = "$logs\$Name.log"
    $arguments = $Options + @('-unattended','-nop4','-NoLiveCoding','-RenderOffscreen',"-abslog=$log")
    if ($Tool -eq "$archive\Windows\PseudoHijack.exe") {
        # Wait for the packaged launcher and its game process before reading the log.
        Write-Host "Starting $Name"
        $quoted = $arguments | ForEach-Object { '"{0}"' -f $_ }
        $process = Start-Process -FilePath $Tool -ArgumentList $quoted -WindowStyle Hidden -Wait -PassThru
        if ($process.ExitCode -ne 0) { throw "$Name exited with $($process.ExitCode). See $log" }
    } else {
        Invoke-BuildStep $Name $Tool $arguments
    }
    if (!(Select-String -LiteralPath $log -SimpleMatch -Pattern $Expected -Quiet) -or
        (Select-String -LiteralPath $log -Pattern ': Error:|Fatal error|Result=\{Fail|GPU Crashed' -Quiet)) {
        throw "$Name failed verification. See $log"
    }
}

if (!(Test-Path "$root/Plugins/Inkpot/Source/Inkpot/Inkpot.Build.cs")) {
    & "$PSScriptRoot/PrepareInk.ps1"
}
Invoke-BuildStep Editor "$Engine\Build\BatchFiles\Build.bat" @(
    'PseudoHijackEditor','Win64','Development',"-Project=$project",'-WaitMutex')
Test-Session Validation $editor @($project,'-run=DataValidation') 'Success - '
Invoke-BuildStep GatherTara $editor @($project,'-run=GatherText','-config=Config/GatherTara.ini','-SkipNestedMacroPrepass','-unattended','-nop4','-NullRHI')
foreach ($line in Import-Csv "$root/Dialogue/C01/Lines.csv") {
    if (!(Select-String "$root/Saved/Ink/Gather/Tara.manifest" -SimpleMatch -Pattern $line.SubtitleKey -Quiet)) {
        throw "Missing subtitle $($line.SubtitleKey)"
    }
}
Test-Session Story $editor @($project,'-ExecCmds=Automation RunTests PseudoHijack.Story;Quit',
    '-TestExit=Automation Test Queue Empty') 'Result={Success} Name={FirstQuestion} Path={PseudoHijack.Story.FirstQuestion}'
Invoke-BuildStep Package "$Engine\Build\BatchFiles\RunUAT.bat" @(
    'BuildCookRun',"-project=$project",'-noP4','-platform=Win64','-clientconfig=Development',
    '-build','-cook','-map=/Engine/Maps/Entry','-stage','-pak','-iostore','-archive',
    "-archivedirectory=$archive",'-unattended','-utf8output')
$paks = "$archive\Windows\PseudoHijack\Content\Paks"
foreach ($ext in 'pak','utoc','ucas') {
    if (!(Get-ChildItem $paks -Filter "*.$ext" -File | Where-Object Length -gt 0)) {
        throw "Missing $ext in $paks"
    }
}
$game = "$archive\Windows\PseudoHijack.exe"
$manifests = Get-ChildItem "$archive/Windows/Manifest_*UFSFiles_Win64.txt"
if (!$manifests -or (Select-String -Path $manifests.FullName -Pattern 'inklecate|ink_compiler|InkpotEditor' -Quiet)) {
    throw 'Cannot verify runtime-only Ink packaging'
}
foreach ($file in 'Tara.csv','Tara.json','InkNotices.txt') {
    if (!(Select-String -Path $manifests.FullName -SimpleMatch -Pattern "Content/Dialogue/$file" -Quiet)) {
        throw "Missing packaged dialogue file $file"
    }
}
Test-Session RowReview $game @('-PHRowReview','-windowed','-ForceRes','-ResX=1920','-ResY=1080') 'PHRowReview: PASS'
if (!(Select-String -Path "$logs\RowReview.log" -SimpleMatch -Pattern 'PHCabin seats=190 arms=248 bays=48' -Quiet)) {
    throw 'Full cabin missing or incorrectly assembled'
}
$saveTest = @('-PHSaveTest',"-PHSaveID=$([guid]::NewGuid().ToString('N'))",'-windowed','-ResX=1280','-ResY=720')
Test-Session SaveWrite $game $saveTest 'PHSaveTest: PASS'
Test-Session SaveRead $game ($saveTest + '-PHSaveRead') 'PHSaveTest: PASS'
$statements = @('-PHStatementTest',"-PHSaveID=$([guid]::NewGuid().ToString('N'))",'-windowed','-ResX=1280','-ResY=720')
Test-Session RuntimeValidator $game ($statements + '-PHPreparePages') 'PHRuntime: PASS 192 histories'
Test-Session StatementChoices $game $statements 'PHStatements: PASS choices'
Test-Session StatementReload $game ($statements + '-PHVerifyPages') 'PHStatements: PASS reload'
Test-Session Ink $game @('-PHInkTest','-windowed','-ResX=1280','-ResY=720') 'PHInkTest: PASS'
$opening = @('-PHOpeningTest','-UseFixedTimeStep','-FPS=30','-windowed','-ForceRes','-ResX=1280','-ResY=720')
Test-Session Opening $game $opening 'PHOpeningTest: PASS'
Test-Session SkipOpening $game ($opening + '-PHSkipOpening') 'PHOpeningTest: PASS'
Test-Session Boot $game @('-PHTestReload','-windowed','-ResX=1280','-ResY=720') 'PHTestReload: PASS'
if (@(Select-String -Path "$logs\Boot.log" -SimpleMatch -Pattern 'Bringing World /Engine/Maps/Entry.Entry up for play').Count -lt 2) {
    throw 'Expected Entry to load twice'
}
$movement = @('-PHMovementTest','-UseFixedTimeStep','-FPS=30','-windowed','-ResX=1280','-ResY=720')
Test-Session Keyboard $game $movement 'PHMovementTest: PASS'
Test-Session Controller $game ($movement + '-PHPad') 'PHMovementTest: PASS'
Test-Session Camera $game @('-PHCameraTest','-UseFixedTimeStep','-FPS=30','-windowed','-ResX=1280','-ResY=720') 'PHCameraTest: PASS'
Test-Session Interaction $game @('-PHInteractionTest','-UseFixedTimeStep','-FPS=30','-windowed','-ResX=1280','-ResY=720') 'PHInteractionTest: PASS'
Test-Session Inventory $game @('-PHInventoryTest','-UseFixedTimeStep','-FPS=30','-windowed','-ResX=1280','-ResY=720') 'PHInventoryTest: PASS'
Test-Session Disguise $game @('-PHDisguiseTest','-UseFixedTimeStep','-FPS=30','-windowed','-ResX=1280','-ResY=720') 'PHDisguiseTest: PASS'
Test-Session Intervention $game @('-PHInterventionTest','-UseFixedTimeStep','-FPS=30','-windowed','-ResX=1280','-ResY=720') 'PHInterventionTest: PASS'
Test-Session ReleaseCues $game @('-PHRehearsal','-PHCueTest','-UseFixedTimeStep','-FPS=30','-windowed','-ResX=1920','-ResY=1080') 'PHCueTest: PASS'
$row = @('-PHRowTest','-UseFixedTimeStep','-FPS=30','-windowed','-ResX=1280','-ResY=720')
foreach ($route in 'Low','Blend','Rear') {
    $options = $row
    if ($route -eq 'Low') { $options += '-PHTimedChoices' }
    if ($route -ne 'Low') { $options += "-PH$route" }
    Test-Session "Row${route}Open" $game $options 'PHRowTest: PASS'
    Test-Session "Row${route}Lead" $game ($options + '-PHLead') 'PHRowTest: PASS'
}
Test-Session RowSilent $game ($row + '-PHSilent' + '-PHTimedChoices') 'PHRowTest: PASS'
$chapter = @("-PHSaveID=$([guid]::NewGuid().ToString('N'))",'-windowed','-ResX=1920','-ResY=1080')
Test-Session Walkthrough $game ($chapter + @('-PHWalkthrough','-UseFixedTimeStep','-FPS=30')) 'PHWalkthrough: PASS'
Test-Session BoardingRead $game ($chapter + '-PHBoardingRead') 'PHBoardingRead: PASS'
& "$PSScriptRoot/TestSeat14C.ps1"
Write-Host "PASS: $game"
