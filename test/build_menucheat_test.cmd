@echo off
rem v3.87 M4: builds and runs the native test of src\menucheat_sim.h and src\menucheat_sites.h (the floating menu's new rows),
rem x86 /O2 as build.cmd. Argument: the clean exe for the patch table (default: sh4.exe in this folder, a copy of your stock GOG v7 exe, read only).
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
set EXE=%~1
if "%EXE%"=="" set EXE=sh4.exe
cl /nologo /O2 /MT /W3 menucheat_test.c /Fo"out\\" /Fe"out\menucheat_test.exe" || exit /b 1
out\menucheat_test.exe "%EXE%"
