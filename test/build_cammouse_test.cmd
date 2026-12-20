@echo off
rem v3.84 MC: builds and runs the native test of the Mouse Camera (test\cammouse_sim_test.c over src\cammouse_sim.h), x86 /O2 as build.cmd.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 cammouse_sim_test.c /Fo"out\\" /Fe"out\cammouse_sim_test.exe" || exit /b 1
out\cammouse_sim_test.exe