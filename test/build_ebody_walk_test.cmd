@echo off
rem v3.94.0 WALK: builds and runs the test of Eileen's walk in Room 302 (test\ebody_walk_test.c over src\ebody_walk_sim.h and
rem src\ebody_walk.inc), x86 /O2 as build.cmd. The fixed base keeps the game's addresses inside the test's own memory.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 ebody_walk_test.c /Fo"out\\" /Fe"out\ebody_walk_test.exe" /link /NOLOGO /BASE:0x400000 /FIXED /DYNAMICBASE:NO || exit /b 1
out\ebody_walk_test.exe %*
