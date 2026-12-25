@echo off
rem v3.86 U1: builds and runs the native test of src\hudstyle_sim.h (test\hudstyle_test.c), x86 /O2 as build.cmd, and builds
rem test\out\hudstyle_dump.exe (the pictures: tools\hudstyle_render.py).
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 hudstyle_dump.c /Fo"out\\" /Fe"out\hudstyle_dump.exe" || exit /b 1
if "%1"=="dump" exit /b 0
cl /nologo /O2 /MT /W3 hudstyle_test.c /Fo"out\\" /Fe"out\hudstyle_test.exe" || exit /b 1
out\hudstyle_test.exe
