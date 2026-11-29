@echo off
rem v3.62 AI362: builds and runs the native test of src\wander_sim.h (the wander watch, followers facing you, the per-tick rolls) and test\wander_test.c, x86 /O2 as build.cmd.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 wander_test.c /Fo"out\\" /Fe"out\wander_test.exe" || exit /b 1
out\wander_test.exe
