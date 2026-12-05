@echo off
rem v3.72 WB372: builds and runs the native test of src\wallboss_sim.h (the Wall Boss guard's hold / repair rule), test\wallboss_test.c, x86 /O2 as build.cmd.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 wallboss_test.c /Fo"out\\" /Fe"out\wallboss_test.exe" || exit /b 1
out\wallboss_test.exe
