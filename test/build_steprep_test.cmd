@echo off
rem v3.81 G2: builds and runs the native test of src\steprep_sim.h (test\steprep_test.c: the number rows repeat while held, clamp at both ends, the weight rows timing), x86 /O2 as build.cmd.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 steprep_test.c /Fo"out\\" /Fe"out\steprep_test.exe" || exit /b 1
out\steprep_test.exe
