@echo off
rem v3.91.2 GROUP: builds and runs the native test of src\walls_group.h and src\walls_show.h (See Through Walls: the groups, and which of them go), x86 /O2 as build.cmd.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 walls_group_test.c /Fo"out\\" /Fe"out\walls_group_test.exe" || exit /b 1
out\walls_group_test.exe
