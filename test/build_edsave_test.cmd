@echo off
rem v3.110.0 EDITOR E6: builds and runs the test of the editor's writer (src\edsave_sim.h, src\edsave.inc), x86 /O2 as build.cmd.
rem Reads sh4.exe (read only); another path as the first argument.
rem Its files: test\out\edsave_scratch (made and wiped).
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 edsave_test.c /Fo"out\\" /Fe"out\edsave_test.exe" || exit /b 1
out\edsave_test.exe %1
