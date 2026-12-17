@echo off
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0Tools\Steppe.ps1" Build
if errorlevel 1 pause
