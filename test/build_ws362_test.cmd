@echo off
rem v3.62 WS362: builds and runs the native widescreen test (test\ws362_test.c over src\ws_sim.h: the Cut-scene View / Cut-scene Sides / WindowViewPan words, the ambient sides' passes and shade, the window look-out's drawn-on frame at full pan), x86 /O2 as build.cmd.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 ws362_test.c /Fo"out\\" /Fe"out\ws362_test.exe" || exit /b 1
out\ws362_test.exe
