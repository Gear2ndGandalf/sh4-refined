@echo off
rem v3.63.3 WP3633: builds tools\out\wr3633_dump.exe (prints src\winreach_sim.h's street camera behind Room 302's window as JSON for tools\wr3633_mockup.py)
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 wr3633_dump.c /Fo"out\\" /Fe"out\wr3633_dump.exe" || exit /b 1
