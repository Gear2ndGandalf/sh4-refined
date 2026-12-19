@echo off
rem v3.81 R2: builds and runs the native test of Gameplay > Combat > Difficulty's pure logic (test\difficulty_test.c over
rem src\difficulty_sim.h), x86 /O2 /W3 as build.cmd.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 difficulty_test.c /Fo"out\\" /Fe"out\difficulty_test.exe" || exit /b 1
out\difficulty_test.exe
