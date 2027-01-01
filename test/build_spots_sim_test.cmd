@echo off
rem v4.1.0 SPOTS: builds and runs the native test of src\spots_sim.h (paint on one single spot) over the Studio's spot files and the game's own rooms
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 spots_sim_test.c /Fo"out\\" /Fe"out\spots_sim_test.exe" || exit /b 1
out\spots_sim_test.exe %*
