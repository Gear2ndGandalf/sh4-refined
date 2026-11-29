@echo off
rem v3.62 FR362: builds and runs the native test of src\cutrate_sim.h (a cut pair's pictures before its frame, actors put elsewhere by their own motion, records over 128 channels) and src\stairsrun_sim.h (the drawn height's follow on stairs while running), test\fr362_test.c, x86 /O2 as build.cmd.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 fr362_test.c /Fo"out\\" /Fe"out\fr362_test.exe" || exit /b 1
out\fr362_test.exe
