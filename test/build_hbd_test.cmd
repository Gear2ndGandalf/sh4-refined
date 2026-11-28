@echo off
rem v3.60 HB360: builds and runs the native test of the enemy bars' v3.60 look (test\hbdraw_sim_test.c over src\hbdraw_sim.h),
rem and builds test\out\hbdraw_dump.exe (the triangles for tools\hudbars_mockup.py --v360), x86 /O2 as build.cmd.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 hbdraw_dump.c /Fo"out\\" /Fe"out\hbdraw_dump.exe" || exit /b 1
cl /nologo /O2 /MT /W3 hbdraw_sim_test.c /Fo"out\\" /Fe"out\hbdraw_sim_test.exe" || exit /b 1
out\hbdraw_sim_test.exe
