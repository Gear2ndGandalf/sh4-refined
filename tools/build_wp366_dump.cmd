@echo off
rem v3.66 WP366: builds tools\out\wp366_dump.exe (prints src\views_sim.h's Water Prison peep rects as JSON for tools\wp366_mockup.py)
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 wp366_dump.c /Fo"out\\" /Fe"out\wp366_dump.exe" || exit /b 1
