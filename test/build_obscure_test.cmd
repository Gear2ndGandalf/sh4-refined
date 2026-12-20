@echo off
rem v3.83 OV: builds and runs the native test of src\obscure_sim.h (Obscure Victims: the hide decision, the ini words) and test\obscure_sim_test.c, x86 /O2 as build.cmd.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 obscure_sim_test.c /Fo"out\\" /Fe"out\obscure_sim_test.exe" || exit /b 1
out\obscure_sim_test.exe
