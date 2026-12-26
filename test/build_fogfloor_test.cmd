@echo off
rem v3.91 STAIRS: builds and runs the test of the floor the fog lies on (test\fogfloor_sim_test.c over src\fogfloor_sim.h), x86 /O2 as build.cmd.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 fogfloor_sim_test.c /Fo"out\\" /Fe"out\fogfloor_sim_test.exe" || exit /b 1
out\fogfloor_sim_test.exe
