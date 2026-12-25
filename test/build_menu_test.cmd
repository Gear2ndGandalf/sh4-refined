@echo off
rem v3.86 M1: builds and runs the native test of src\menu_sim.h, the floating menu's pure half, and of its sites in the stock exe (test\menu_test.c), x86 /O2 as build.cmd. Reads sh4.exe in this folder (a copy of your stock GOG v7 exe, read only); another path as the first argument.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 menu_test.c /Fo"out\\" /Fe"out\menu_test.exe" || exit /b 1
out\menu_test.exe %1
