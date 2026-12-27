@echo off
rem v3.93 LENS (BREATH): builds and runs test\lens_breath_test.c over src\lens_breath_sim.h and src\lens_breath.inc, x86 /O2 as build.cmd.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 lens_breath_test.c /Fo"out\\" /Fe"out\lens_breath_test.exe" || exit /b 1
out\lens_breath_test.exe
