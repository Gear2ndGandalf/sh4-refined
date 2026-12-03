@echo off
rem v3.69 P5: builds and runs the native test of the data cheats' pure rules (test\cheats_sim_test.c over src\cheats_sim.h: the cheats.ini parser, the validator, overlaps, the pointer-chain resolver), x86 /O2 as build.cmd.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 cheats_sim_test.c /Fo"out\\" /Fe"out\cheats_sim_test.exe" || exit /b 1
out\cheats_sim_test.exe
