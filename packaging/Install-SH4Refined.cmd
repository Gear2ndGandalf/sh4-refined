@echo off
setlocal
rem v3.76: new package layout = this .cmd in the root, the installer and the package in files\ ; flat layout = beside the .ps1
set "SH4R_DIR=%~dp0files\"
if not exist "%SH4R_DIR%Install-SH4Refined.ps1" set "SH4R_DIR=%~dp0"
if not exist "%SH4R_DIR%Install-SH4Refined.ps1" goto :nopkg
if exist "%SH4R_DIR%payload.manifest.csv" goto :run
echo "%~dp0"| findstr /i /r /c:"\\temp\\.*\.zip\\" >nul
if not errorlevel 1 goto :nopkg
:run
set "SH4R_FROM_CMD=1"
powershell -NoProfile -ExecutionPolicy Bypass -File "%SH4R_DIR%Install-SH4Refined.ps1" %*
set "SH4R_EXIT=%ERRORLEVEL%"
pause
exit /b %SH4R_EXIT%
:nopkg
echo.
echo Right-click the zip, choose Extract All, then run Install-SH4Refined.cmd from the extracted folder.
pause
exit /b 3
