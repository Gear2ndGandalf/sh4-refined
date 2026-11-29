@echo off
rem v3.62 PV362: builds and runs the native test of the Effects preview's drawn shadows and its depth-of-field rule
rem (test\pvshadow_sim_test.c over src\pvshadow_sim.h), x86 /O2 as build.cmd. Usage: build_pvshadow_test.cmd [--dump pic.dds out.cov]
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 pvshadow_sim_test.c /Fo"out\\" /Fe"out\pvshadow_sim_test.exe" || exit /b 1
out\pvshadow_sim_test.exe %*
