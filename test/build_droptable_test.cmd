@echo off
rem v3.78 DT378: builds and runs the native test of src\droptable_sim.h and the drop table draw in src\drops.inc (test\droptable_test.c), x86 /O2 as build.cmd.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 droptable_test.c /Fo"out\\" /Fe"out\droptable_test.exe" || exit /b 1
out\droptable_test.exe
