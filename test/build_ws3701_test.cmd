@echo off
rem v3.70.1 P3: builds and runs the Wide Screen rows test (test\ws3701_test.c over src\ws_sim.h, movie_sim.h, menuwide_sim.h: Cutscenes Original / Zoom / Full Width, the defaults, the ini words, Menus Full Width, the 4:3 grey), x86 /O2 as build.cmd.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 ws3701_test.c /Fo"out\\" /Fe"out\ws3701_test.exe" || exit /b 1
out\ws3701_test.exe
