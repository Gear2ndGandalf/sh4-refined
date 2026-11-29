@echo off
rem v3.63.1 PX363: builds and runs the native picture-edge test (test\pxedge_sim_test.c over src\pxedge_sim.h and src\views_sim.h: the light bottom row of the title / Options backdrop and the Load Game picture, and the audit of the 2D canvas / black sides / Borderless and Windowed rectangles), x86 /O2 as build.cmd.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 pxedge_sim_test.c /Fo"out\\" /Fe"out\pxedge_sim_test.exe" || exit /b 1
out\pxedge_sim_test.exe %*
