@echo off
rem v3.62 DS362: builds and runs the native test of src\monwatch_sim.h (the monitor list while the game runs) and test\monwatch_test.c,
rem x86 /O2 as build.cmd.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 monwatch_test.c /Fo"out\\" /Fe"out\monwatch_test.exe" || exit /b 1
out\monwatch_test.exe
