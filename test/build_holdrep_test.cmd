@echo off
rem v3.83 RZ: builds and runs the native test of src\holdrep_sim.h (test\holdrep_test.c: the one hold clock), x86 /O2 as build.cmd.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 holdrep_test.c /Fo"out\\" /Fe"out\holdrep_test.exe" || exit /b 1
out\holdrep_test.exe
