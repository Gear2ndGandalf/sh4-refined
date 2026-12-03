@echo off
rem v3.70 P5: builds and runs the native pacing test (pacing_sim.h: the diagnostic and Frame Pacing Even), x86 /O2 as build.cmd.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 pacing_test.c /Fo"out\\" /Fe"out\pacing_test.exe" || exit /b 1
out\pacing_test.exe
