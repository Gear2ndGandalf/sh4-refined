@echo off
rem v3.86 U5: builds and runs the test of the HUD pieces under the visions (test\hudbelt_test.c over src\hudbelt_sim.h and
rem src\hudbelt.inc on a fake device), x86 /O2 as build.cmd. The fixed base keeps the game's addresses inside the test's own memory.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 /D_CRT_SECURE_NO_WARNINGS hudbelt_test.c /Fo"out\\" /Fe"out\hudbelt_test.exe" /link /BASE:0x400000 /FIXED /DYNAMICBASE:NO || exit /b 1
out\hudbelt_test.exe
