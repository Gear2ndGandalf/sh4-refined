@echo off
rem v3.93 LENS: builds and runs the test of the Lens Effect's pure half (test\lens_fx_sim_test.c over src\lens_sim.h), x86 /O2 as build.cmd.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 lens_fx_sim_test.c /Fo"out\\" /Fe"out\lens_fx_sim_test.exe" || exit /b 1
out\lens_fx_sim_test.exe
