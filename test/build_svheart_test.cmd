@echo off
rem v3.61 GX361: builds and runs the native test of the hauntings' filled heart (test\svheart_test.c over
rem src\svheart_sim.h), x86 /O2 as build.cmd.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 svheart_test.c /Fo"out\\" /Fe"out\svheart_test.exe" || exit /b 1
out\svheart_test.exe
