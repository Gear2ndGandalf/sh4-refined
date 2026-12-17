@echo off
rem GRAPH 378: builds and runs the native test of src\graph_sim.h (test\graph_sim_test.c), x86 /O2 as build.cmd.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 graph_sim_test.c /Fo"out\\" /Fe"out\graph_sim_test.exe" || exit /b 1
out\graph_sim_test.exe
