@echo off
rem v3.93 CRACKS: builds and runs the native test of Lens Effect "Cracks" (test\lens_cracks_test.c over src\lens_cracks_sim.h and
rem src\lens_cracks.inc with a recording device), x86 /O2 as build.cmd.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 lens_cracks_test.c /Fo"out\\" /Fe"out\lens_cracks_test.exe" || exit /b 1
out\lens_cracks_test.exe
