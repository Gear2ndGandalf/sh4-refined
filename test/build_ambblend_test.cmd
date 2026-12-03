@echo off
rem v3.69 P3: builds and runs the native test of srcmbblend_sim.h (the ambient-stream blend hold), testmbblend_test.c, x86 /O2 as build.cmd.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 ambblend_test.c /Fo"out\\" /Fe"out\ambblend_test.exe" || exit /b 1
out\ambblend_test.exe
