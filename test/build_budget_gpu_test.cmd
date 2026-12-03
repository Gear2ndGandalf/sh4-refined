@echo off
rem v3.69 DF369: builds and runs the native GPU ladder test (test\budget_gpu_test.c over src\budget_gpu_sim.h), x86 /O2 as build.cmd.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 budget_gpu_test.c /Fo"out\\" /Fe"out\budget_gpu_test.exe" || exit /b 1
out\budget_gpu_test.exe
