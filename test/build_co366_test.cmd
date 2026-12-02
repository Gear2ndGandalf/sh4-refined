@echo off
rem v3.66 CO366: builds and runs the native test of src\collision_sim.h (the player <-> companion collision at 60 / 120 / 180: Eileen's shove threshold and ramps, the 30 Hz push carry) and test\collision_sim_test.c, x86 /O2 as build.cmd.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 collision_sim_test.c /Fo"out\\" /Fe"out\collision_sim_test.exe" || exit /b 1
out\collision_sim_test.exe
