@echo off
rem v3.95.1 SOFT: builds and runs the native test of the pure rules of the soft edge of the lantern's shadows (test\lantern_soft_sim_test.c over src\lantern_soft_sim.h), x86 /O2 as build.cmd.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 lantern_soft_sim_test.c /Fo"out\\" /Fe"out\lantern_soft_sim_test.exe" || exit /b 1
out\lantern_soft_sim_test.exe
