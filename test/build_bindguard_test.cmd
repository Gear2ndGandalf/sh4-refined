@echo off
rem v3.66 IN366: builds and runs the native test of src\bindguard_sim.h (live bindings, the menu guard) and the stock exe facts bindguard.inc relies on (test\bindguard_sim_test.c), x86 /O2 as build.cmd. Reads sh4.exe in this folder (a copy of your stock GOG v7 exe, read only); another path as the first argument.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 bindguard_sim_test.c /Fo"out\\" /Fe"out\bindguard_sim_test.exe" || exit /b 1
out\bindguard_sim_test.exe %1
