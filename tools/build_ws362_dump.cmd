@echo off
rem v3.62 WS362: builds tools\out\ws362_dump.exe (prints src\ws_sim.h's plans as JSON for tools\ws362_preview.py)
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 ws362_dump.c /Fo"out\\" /Fe"out\ws362_dump.exe" || exit /b 1
