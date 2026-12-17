@echo off
setlocal
set "game=%~dp0Builds\Windows\Steppe.exe"
if not exist "%game%" (
    echo Package the Windows Development game first with Package.cmd.
    pause
    exit /b 1
)
start "" /d "%~dp0Builds\Windows" "%game%" -windowed -ResX=1440 -ResY=900 -nosplash -UnlimitedSpeedups
