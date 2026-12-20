@echo off
rem v3.83 HB: builds and runs the native test of Health Bars > Opacity / Placement HUD (test\hbhud_sim_test.c
rem over src\hbhud_sim.h), x86 /O2 as build.cmd.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 hbhud_sim_test.c /Fo"out\\" /Fe"out\hbhud_sim_test.exe" || exit /b 1
out\hbhud_sim_test.exe
