@echo off
rem v3.85.0 RST: builds and runs the native test of the one-time Chances reset (src\chreset_sim.h, src\chreset.inc) on scratch files in test\out\. Optional argument: a COPY of a real SH4Refined.ini (only its copy in test\out\ is touched).
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 chreset_test.c /Fo"out\\" /Fe"out\chreset_test.exe" || exit /b 1
out\chreset_test.exe %1
