@echo off
rem v3.113.0 NEW THINGS: builds and runs the native test of the maker of new things (src\newthings.inc, and its real places in enemies.inc and rzmon.inc:
rem newthings_slice.py), x86 /O2 as build.cmd. The game's calls and memory are stand-ins; no game file is read.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
py -3 -B newthings_slice.py || exit /b 1
cl /nologo /O2 /MT /W3 newthings_host_test.c /Fo"out\\" /Fe"out\newthings_host_test.exe" || exit /b 1
out\newthings_host_test.exe
