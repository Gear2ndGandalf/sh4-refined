@echo off
rem v3.105.0 PLACES: builds and runs the native test of a pack's place lists (src\places_sim.h, src\places.inc through src\custom.inc, and the slices of rzmon.inc / rzlooks.inc that meet them), x86 /O2 as build.cmd.
rem The program sits at 0x400000 with a 16 MB array over the game's data, so the real code runs on the stock exe's bytes at their own addresses.
rem Reads sh4.exe (read only); another path as the first argument. Its packs: test\out\places_scratch (made and wiped).
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
py -3 -B places_slice.py || exit /b 1
cl /nologo /O2 /MT /W3 places_test.c /Fo"out\\" /Fe"out\places_test.exe" /link /BASE:0x400000 /FIXED /DYNAMICBASE:NO || exit /b 1
out\places_test.exe %1
