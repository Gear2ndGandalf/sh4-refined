@echo off
rem v3.80 E5: builds and runs the native test of the Otherworld Lens' pure code (test\lens_sim_test.c over src\post_sim.h),
rem x86 /O2 /W3 as build.cmd. The same exe renders tools\lens_stills.py's stills (`lens_sim_test render ...`).
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 lens_sim_test.c /Fo"out\\" /Fe"out\lens_sim_test.exe" || exit /b 1
out\lens_sim_test.exe
