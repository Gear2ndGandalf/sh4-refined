@echo off
rem v3.91 LANT: builds and runs the test of the lantern's pure rules (src\lantern_sim.h).
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 lantern_sim_test.c /Fo"out\\" /Fe"out\lantern_sim_test.exe" || exit /b 1
out\lantern_sim_test.exe
