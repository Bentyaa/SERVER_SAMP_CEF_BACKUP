@echo off
pwsh -NoProfile -File "%~dp0tools\open-local-launcher.ps1"
if errorlevel 1 pause
