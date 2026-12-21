@echo off
rem v3.84.1 SHINE: builds and runs the sprites-after-the-fog factor test (test\fogsprite_sim_test.c over src\fogsprite_sim.h and src\fog_sim.h), x86 /O2 as build.cmd.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 fogsprite_sim_test.c /Fo"out\\" /Fe"out\fogsprite_sim_test.exe" || exit /b 1
out\fogsprite_sim_test.exe
