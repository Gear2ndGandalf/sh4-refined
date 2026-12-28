@echo off
rem v3.98.0 MOVE: builds and runs the native test of src\emove_sim.h and src\emove.inc (Eileen's movement in Room 302, bit 32: whose it is,
rem the site 0x52DF2C, the stick, the eased step, Henry, a fall, an event, a fault), x86 /O2 as build.cmd. An argument: her move.csv.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 emove_test.c /Fo"out\\" /Fe"out\emove_test.exe" /link /NOLOGO /BASE:0x200000 /FIXED /DYNAMICBASE:NO /NXCOMPAT:NO || exit /b 1
out\emove_test.exe %1
