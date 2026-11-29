@echo off
rem v3.63 HW363: builds tools\out\hw363_dump.exe (prints src\hudbox_sim.h's HUD box as JSON for tools\hw363_mockup.py)
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 hw363_dump.c /Fo"out\\" /Fe"out\hw363_dump.exe" || exit /b 1
