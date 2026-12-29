@echo off
rem v3.101.0 POOL: builds and runs the native test of src\texnet_sim.h and texreset_sim.h rule 4 (test\texnet_test.c), x86 /O2 as build.cmd.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 texnet_test.c /Fo"out\\" /Fe"out\texnet_test.exe" || exit /b 1
out\texnet_test.exe
