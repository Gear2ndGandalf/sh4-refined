@echo off
rem v3.111.0 EDITOR E5: builds and runs the native test of the editor's "Play it" (src\edplay_sim.h, src\edplay.inc, and the places in enemies.inc / enmfollow.inc that call it), x86 /O2 as build.cmd.
rem It stands on places_test.c (the stock exe's bytes at their own addresses, the packs); a small game of the test's own makes the rooms.
rem Reads sh4.exe (read only); another path as the first argument. Its packs: test\out\places_scratch (made and wiped).
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
py -3 -B places_slice.py || exit /b 1
py -3 -B edplay_slice.py || exit /b 1
cl /nologo /O2 /MT /W3 edplay_test.c /Fo"out\\" /Fe"out\edplay_test.exe" /link /BASE:0x400000 /FIXED /DYNAMICBASE:NO || exit /b 1
out\edplay_test.exe %1
