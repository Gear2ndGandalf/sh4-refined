@echo off
rem v3.84 WISP: builds and runs the near wisps' test (test\fogwisp_sim_test.c over src\fogwisp_sim.h), x86 /O2 as build.cmd.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 fogwisp_sim_test.c /Fo"out\\" /Fe"out\fogwisp_sim_test.exe" || exit /b 1
out\fogwisp_sim_test.exe
