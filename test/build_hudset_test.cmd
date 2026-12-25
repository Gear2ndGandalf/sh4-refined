@echo off
rem v3.86 U6: builds and runs the HUD settings test (test\hudset_test.c over src\hudset_sim.h and src\hudset.inc), x86 /O2 as build.cmd.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 hudset_test.c /Fo"out\\" /Fe"out\hudset_test.exe" || exit /b 1
out\hudset_test.exe
