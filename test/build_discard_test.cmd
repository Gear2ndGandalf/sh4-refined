@echo off
rem v3.65 CH365E (W-E): builds and runs the native test of src\discard_sim.h and Discard Broken's sites 0x5304BA / 0x53046B (the stock exe) (test\discard_test.c), x86 /O2 as build.cmd. Reads sh4.exe in this folder (a copy of your stock GOG v7 exe, read only); another path as the first argument.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 discard_test.c /Fo"out\\" /Fe"out\discard_test.exe" || exit /b 1
out\discard_test.exe %1
