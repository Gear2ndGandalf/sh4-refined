@echo off
rem v3.61 DF361: builds and runs the native test of the Effects preview's picture depth (test\dofpic_sim_test.c over src\dofpic_sim.h), x86 /O2 as build.cmd.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 dofpic_sim_test.c /Fo"out\\" /Fe"out\dofpic_sim_test.exe" || exit /b 1
out\dofpic_sim_test.exe
