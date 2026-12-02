@echo off
setlocal
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0Install-SH4Refined.ps1" %*
set "SH4R_EXIT=%ERRORLEVEL%"
pause
exit /b %SH4R_EXIT%
