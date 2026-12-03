@echo off
rem SH4 Refined 3.70: Test Live Preview. Proves SH4 Texture Studio's live preview with the running game (a save loaded):
rem one surface turns into a checkerboard for 10 s, then back. Writes only in Texture Studio's poke folder and
rem SH4Refined\logs\live_preview_test.txt. Windows PowerShell 5.1 (part of Windows), nothing else.
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0Test Live Preview.ps1" %*
set RC=%ERRORLEVEL%
if "%~1"=="" pause
exit /b %RC%
