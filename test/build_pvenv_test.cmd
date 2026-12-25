@echo off
rem v3.86 PV: builds and runs the Environment pages' filter table test (test\pvenv_sim_test.c over src\pvenv_sim.h), x86 /O2 as build.cmd.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 pvenv_sim_test.c /Fo"out\\" /Fe"out\pvenv_sim_test.exe" || exit /b 1
out\pvenv_sim_test.exe
