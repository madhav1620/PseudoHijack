@echo off
setlocal
set "root=%~dp0.."
set "game=%root%\Saved\Legacy73\Windows\PseudoHijack\Binaries\Win64\PseudoHijack.exe"
if not exist "%game%" goto missing
set "session=Session-%RANDOM%-%RANDOM%"
for %%D in ("%root%\Saved\Playtests75\%session%") do set "folder=%%~fD"
if exist "%folder%" goto failed
mkdir "%folder%\Saved\Config\Windows" || goto failed
(
 echo [ScalabilityGroups]
 echo sg.ResolutionQuality=100
 for %%G in (ViewDistance AntiAliasing Shadow GlobalIllumination Reflection PostProcess Texture Effects Foliage Shading Landscape) do echo sg.%%GQuality=1
) > "%folder%\Saved\Config\Windows\GameUserSettings.ini"
if errorlevel 1 goto failed
echo Record this anonymous session ID on your sheet: %session%
echo Session files: %folder%
if /I "%~1"=="--check" exit /b 0
set "testflags="
if /I "%~1"=="--smoke" set "testflags=-PHOpeningTest -unattended"
start "Archived AAJ-406 playtest" /wait "%game%" "-UserDir=%folder%" "-abslog=%folder%\game.log" -windowed -ForceRes -ResX=1920 -ResY=1080 -NoLiveCoding %testflags%
if defined testflags exit /b %errorlevel%
echo Game closed. Keep this ID with your notes: %session%
pause
exit /b 0
:missing
echo Missing packaged build. Check Saved\Legacy73\Windows.
goto stop
:failed
echo Could not create fresh playtest files. The game was not launched.
:stop
pause
exit /b 1
