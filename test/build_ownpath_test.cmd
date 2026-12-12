@echo off
rem v3.76 L1: builds and runs the native test of src\ownpath_sim.h (the path table of layout 2), x86 /O2 /W3 as build.cmd.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 ownpath_test.c /Fo"out\\" /Fe"out\ownpath_test.exe" || exit /b 1
out\ownpath_test.exe
