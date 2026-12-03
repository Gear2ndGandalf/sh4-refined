@echo off
rem v3.70.1 P1 HAUNT60: builds and runs the native test of src/haunt701_sim.h (the haunt gate kind, the draw callbacks tick step) and of the gate and tail tables, test/haunt701_test.c, x86 /O2 as build.cmd.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 haunt701_test.c /Fo"out\\" /Fe"out\haunt701_test.exe" || exit /b 1
out\haunt701_test.exe
