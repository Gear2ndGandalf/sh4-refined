@echo off
rem v3.91 DARK: builds and runs the native test of src\dark_sim.h (the true Darkness: steps, rule, lamps, room statistics, the shader in a vs.1.1 interpreter)
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 dark_sim_test.c /Fo"out\\" /Fe"out\dark_sim_test.exe" || exit /b 1
out\dark_sim_test.exe %*
