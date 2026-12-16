@echo off
rem v3.77.0: builds and runs the native test of src\oldfilm_sim.h (Old Film drift), x86 /O2 /W3 as build.cmd.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 oldfilm_test.c /Fo"out\\" /Fe"out\oldfilm_test.exe" || exit /b 1
out\oldfilm_test.exe
