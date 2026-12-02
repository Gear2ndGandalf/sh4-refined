@echo off
rem v3.64 SN364: builds and runs the native test of src\sniffer_sim.h (the Sniffer Dog at the high rates, the dog watch) and test\sniffer_test.c, x86 /O2 as build.cmd.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 sniffer_test.c /Fo"out\\" /Fe"out\sniffer_test.exe" || exit /b 1
out\sniffer_test.exe
