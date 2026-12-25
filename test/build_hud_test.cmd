@echo off
rem v3.86 U4: builds and runs the test of the HUD host (test\hud_test.c over src\hud_sim.h and src\hud.inc), x86 /O2 as build.cmd.
rem The fixed base keeps the game's addresses inside the test's own memory. "build_hud_test.cmd build" only builds.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 /Fmout\hud_test.map hud_test.c /Fo"out\\" /Fe"out\hud_test.exe" /link /BASE:0x400000 /FIXED /DYNAMICBASE:NO || exit /b 1
if "%1"=="build" exit /b 0
out\hud_test.exe
