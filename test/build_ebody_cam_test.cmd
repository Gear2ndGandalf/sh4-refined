@echo off
rem v3.94.0 CAM: builds and runs the native test of src\ebody_cam_sim.h and src\ebody_cam.inc (the eyes of Eileen's first-person
rem body in Room 302), test\ebody_cam_test.c, x86 /O2 as build.cmd. The link flags put the test below the game's addresses.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
set GAME_LINK=/link /NOLOGO /BASE:0x340000 /FIXED /DYNAMICBASE:NO
cl /nologo /O2 /MT /W3 ebody_cam_test.c /Fo"out\\" /Fe"out\ebody_cam_test.exe" %GAME_LINK% || exit /b 1
out\ebody_cam_test.exe
