@echo off
rem v3.69 fix 2: builds and runs the native game-restart watch test (test\restart_sim_test.c over src\restart_sim.h), x86 /O2 as build.cmd.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 restart_sim_test.c /Fo"out\\" /Fe"out\restart_sim_test.exe" || exit /b 1
out\restart_sim_test.exe
