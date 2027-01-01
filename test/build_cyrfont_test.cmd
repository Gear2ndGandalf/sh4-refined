@echo off
rem v4.2.0 CYR: builds and runs the native test of src\cyrfont_sim.h (test\cyrfont_test.c), x86 /O2 as build.cmd.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 cyrfont_test.c /Fo"out\\" /Fe"out\cyrfont_test.exe" || exit /b 1
out\cyrfont_test.exe
