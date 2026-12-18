@echo off
rem v3.80 E2: builds and runs the native test of src\fxorder_sim.h (the Filter row's screen order, its ini words) and
rem src\fxlook_sim.h (Red Remains / Infrared Film shaders and constants), x86 /O2 /W3 as build.cmd.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 fxorder_test.c /Fo"out\\" /Fe"out\fxorder_test.exe" || exit /b 1
out\fxorder_test.exe
