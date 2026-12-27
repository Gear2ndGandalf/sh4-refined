@echo off
rem v3.93 FROST: builds and runs the native test of the Lens Effect Frost (test\lens_frost_test.c over src\lens_frost_sim.h and
rem src\lens_frost.inc on a fake device), x86 /O2 as build.cmd. "dump ..." after the name: only that (see the test's head).
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 lens_frost_test.c /Fo"out\\" /Fe"out\lens_frost_test.exe" || exit /b 1
out\lens_frost_test.exe %*
