@echo off
rem v3.106.0 CHP: builds and runs the native test of src\chpages_sim.h (test\chpages_test.c), x86 /O2 as build.cmd.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
if not exist out\chp mkdir out\chp
cl /nologo /O2 /MT /W3 %CHP_DEF% chpages_test.c /Fo"out\chp\\" /Fe"out\chp\chpages_test.exe" || exit /b 1
out\chp\chpages_test.exe
