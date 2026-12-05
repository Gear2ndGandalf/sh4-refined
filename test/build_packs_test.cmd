@echo off
rem v3.73 P3 (U1): builds and runs the native test of the pack rows (test\packs_sim_test.c over src\packs_sim.h: pack.ini, the pack state, the load_order.txt line flip, the [CustomPacks] key rules, the counts, the label and the help line, the word limits), x86 /O2 as build.cmd.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 packs_sim_test.c /Fo"out\\" /Fe"out\packs_sim_test.exe" || exit /b 1
out\packs_sim_test.exe
