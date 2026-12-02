@echo off
rem v3.65 RZ365R (W-R): builds and runs the native test of W-R's settings: src\rando_sim.h's settings part and src\wtstore_sim.h (the weight sections, also through the real ini calls on test\out\rzset_scratch.ini), x86 /O2 as build.cmd.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 rzset_test.c /Fo"out\\" /Fe"out\rzset_test.exe" || exit /b 1
out\rzset_test.exe
