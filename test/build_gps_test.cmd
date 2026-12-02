@echo off
rem v3.65 CH365E (W-E): builds and runs the native test of src\gpspecial_sim.h (the Special origin page's size: GP_SPECIAL_ROWS, the source counts, the model fill) (test\gpspecial_test.c), x86 /O2 as build.cmd.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 gpspecial_test.c /Fo"out\\" /Fe"out\gpspecial_test.exe" || exit /b 1
out\gpspecial_test.exe
