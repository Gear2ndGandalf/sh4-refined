@echo off
rem v3.72 FIX (R372-001): builds and runs the native test of src\initjournal_sim.h (test\initjournal_test.c: the init journal's record / reverse restore with overlapping ranges, the overflow flag, the patch gate refusing after the fault flag), x86 /O2 as build.cmd.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 initjournal_test.c /Fo"out\\" /Fe"out\initjournal_test.exe" || exit /b 1
out\initjournal_test.exe
