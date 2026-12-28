@echo off
rem v3.95.1: builds and runs the native test of the reader of walls that are a figure (test\walls_fig_test.c over src\walls_fig.h), x86 /O2 as build.cmd.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 walls_fig_test.c /Fo"out\\" /Fe"out\walls_fig_test.exe" || exit /b 1
out\walls_fig_test.exe
