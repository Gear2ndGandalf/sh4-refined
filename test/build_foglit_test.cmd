@echo off
rem v3.84 GRID: builds and runs the light grid / lamp-lit fog test (test\foglit_sim_test.c over src\foglit_sim.h), x86 /O2 as build.cmd.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 foglit_sim_test.c /Fo"out\\" /Fe"out\foglit_sim_test.exe" || exit /b 1
out\foglit_sim_test.exe
