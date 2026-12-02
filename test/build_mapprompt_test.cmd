@echo off
rem v3.66 IN366: builds and runs the native test of src\mapprompt_sim.h (the Map prompts, the Scrap Book shortcut) and the five sites of mapprompt.inc in the stock exe (test\mapprompt_sim_test.c), x86 /O2 as build.cmd. Reads sh4.exe in this folder (a copy of your stock GOG v7 exe, read only); another path as the first argument.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 mapprompt_sim_test.c /Fo"out\\" /Fe"out\mapprompt_sim_test.exe" || exit /b 1
out\mapprompt_sim_test.exe %1
