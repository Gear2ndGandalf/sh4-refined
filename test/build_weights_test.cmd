@echo off
rem v3.65 PHASE0 (owner W-R): builds and runs the native test of src\weights_sim.h (the Randomizer's weight model: shares, effective / shown, edit, reroll, Roll Weights, legacy predicates, ini parse / format, the hold repeat) and test\weights_sim_test.c, x86 /O2 as build.cmd. v3.68 A368: + test\weights_v367_ref.c (v3.67.0's ini reader, test\weights_v367_ref.h).
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 weights_sim_test.c weights_v367_ref.c /Fo"out\\" /Fe"out\weights_sim_test.exe" || exit /b 1
out\weights_sim_test.exe
