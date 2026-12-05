@echo off
rem v3.72 PVF: builds and runs the native test of the Effects page's picture fade (test\pvfade_sim_test.c over
rem src\pvfade_sim.h), x86 /O2 as build.cmd
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 pvfade_sim_test.c /Fo"out\\" /Fe"out\pvfade_sim_test.exe" || exit /b 1
out\pvfade_sim_test.exe || exit /b 1
