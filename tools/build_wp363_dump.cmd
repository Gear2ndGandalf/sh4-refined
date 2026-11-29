@echo off
rem v3.63 WP363: builds tools\out\wp363_dump.exe (prints src\winpanes_sim.h's window frame batches as JSON for tools\wp363_mockup.py)
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 wp363_dump.c /Fo"out\\" /Fe"out\wp363_dump.exe" || exit /b 1
