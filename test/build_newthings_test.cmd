@echo off
rem v3.113.0 NEW THINGS: builds and runs the test of src\newthings_sim.h, x86 /O2 as build.cmd, at /W4.
rem Needs test\newthings_stock.h and src\newrooms_table.inc (tools\gen_newrooms.py).
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W4 newthings_test.c /Fo"out\\" /Fe"out\newthings_test.exe" || exit /b 1
out\newthings_test.exe
