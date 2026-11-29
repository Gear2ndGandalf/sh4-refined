@echo off
rem v3.61 EF361: builds and runs the native test of src\efsafe_sim.h (a followed ghost's files at a load and at its admission, QA 17; its down as the game's placeholder, Issue 10) and test\efsafe_sim_test.c, x86 /O2 as build.cmd.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 efsafe_sim_test.c /Fo"out\\" /Fe"out\efsafe_sim_test.exe" || exit /b 1
out\efsafe_sim_test.exe
