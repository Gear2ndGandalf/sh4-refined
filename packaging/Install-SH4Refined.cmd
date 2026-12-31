@echo off
setlocal
rem v3.76: new package layout = this .cmd in the root, the installer and the package in files\ ; flat layout = beside the .ps1
rem v3.123: started without anything behind its name it opens the setup window (SH4Refined-Setup.ps1). With any option or folder
rem behind it (-Text = no option, only text), or when no window can be shown (exit code 77), it works in this text window.
set "SH4R_DIR=%~dp0files\"
if not exist "%SH4R_DIR%Install-SH4Refined.ps1" set "SH4R_DIR=%~dp0"
if not exist "%SH4R_DIR%Install-SH4Refined.ps1" goto :nopkg
if exist "%SH4R_DIR%payload.manifest.csv" goto :run
echo "%~dp0"| findstr /i /r /c:"\\temp\\.*\.zip\\" >nul
if not errorlevel 1 goto :nopkg
:run
set "SH4R_FROM_CMD=1"
set "SH4R_STYLE="
if not "%~1"=="" goto :text
if not exist "%SH4R_DIR%SH4Refined-Setup.ps1" goto :text
powershell -NoProfile -WindowStyle Minimized -ExecutionPolicy Bypass -File "%SH4R_DIR%SH4Refined-Setup.ps1"
set "SH4R_EXIT=%ERRORLEVEL%"
if "%SH4R_EXIT%"=="0" exit /b 0
set "SH4R_STYLE=-WindowStyle Normal"
if "%SH4R_EXIT%"=="77" goto :text
powershell -NoProfile %SH4R_STYLE% -Command "exit"
echo The setup window stopped (code %SH4R_EXIT%). To install in a text window instead, start this file with -Text behind its name.
pause
exit /b %SH4R_EXIT%
:text
powershell -NoProfile %SH4R_STYLE% -ExecutionPolicy Bypass -File "%SH4R_DIR%Install-SH4Refined.ps1" %*
set "SH4R_EXIT=%ERRORLEVEL%"
pause
exit /b %SH4R_EXIT%
:nopkg
echo.
echo Right-click the zip, choose Extract All, then run Install-SH4Refined.cmd from the extracted folder.
pause
exit /b 3
