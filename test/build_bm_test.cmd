@echo off
rem v3.62 HB362: builds and runs the native test of src\bodymask_sim.h (the enemy bars behind the bodies: the box, the
rem mask rule, the stencil bits, the draw segments) and test\bodymask_sim_test.c, x86 /O2 as build.cmd.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 bodymask_sim_test.c /Fo"out\\" /Fe"out\bodymask_sim_test.exe" || exit /b 1
out\bodymask_sim_test.exe
