@echo off
rem v3.91.1 SEE: builds and runs the native test of src\walls_see.h (See Through Walls: what stands on a line), x86 /O2 as build.cmd.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 walls_see_test.c /Fo"out\\" /Fe"out\walls_see_test.exe" || exit /b 1
out\walls_see_test.exe
