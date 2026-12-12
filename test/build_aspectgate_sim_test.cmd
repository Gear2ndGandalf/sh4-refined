@echo off
rem v3.75 B3-01: builds and runs the native test of the AspectMenu gate (test\aspectgate_sim_test.c over src\aspectgate_sim.h), x86 /O2 as build.cmd.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 aspectgate_sim_test.c /Fo"out\\" /Fe"out\aspectgate_sim_test.exe" || exit /b 1
out\aspectgate_sim_test.exe
