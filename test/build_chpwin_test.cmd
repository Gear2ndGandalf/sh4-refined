@echo off
rem v3.106.0 CHP: builds and runs the native test of src\chpwin_sim.h (test\chpwin_test.c), x86 /O2 as build.cmd.
rem Usage: build_chpwin_test.cmd [fontdata_kr.bin]   (default: the test rig's copy of the game, else the game's own; it is only read)
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 /D_CRT_SECURE_NO_WARNINGS chpwin_test.c /Fo"out\\" /Fe"out\chpwin_test.exe" || exit /b 1
set KR=%~1
if "%KR%"=="" set KR=..\..\..\livetest\game\data\fontdata_kr.bin
if not exist "%KR%" set KR=fontdata_kr.bin
out\chpwin_test.exe "%KR%"
