@echo off
rem v3.98.0 ARM: builds and runs the native test of src\earm_sim.h and src\earm.inc (her reaching hand in Room 302 and the door that waits for it)
rem against a stand-in for the game at the game's own addresses (test\earm_test.c: linked at 0x200000), x86 /O2 as build.cmd.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 /wd4748 earm_test.c /Fo"out\\" /Fe"out\earm_test.exe" /link /BASE:0x200000 /FIXED /DYNAMICBASE:NO /NXCOMPAT:NO || exit /b 1
out\earm_test.exe %*
