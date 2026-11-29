@echo off
rem v3.63 WA363: builds and runs the native Wide Art test (test\wideart_sim_test.c over src\wideart_sim.h: manifest lines, the pack file check, the batch side quads and the widened sprite at every size of the Aspect Ratio row, the 4:3 clip planes), x86 /O2 as build.cmd.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 wideart_sim_test.c /Fo"out\\" /Fe"out\wideart_sim_test.exe" || exit /b 1
out\wideart_sim_test.exe
