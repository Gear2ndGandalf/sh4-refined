@echo off
rem v3.80 G1: builds and runs the native test of the five-rarity model (test\rarity_test.c) against the frozen v3.79 reference (test\drops_v379_ref.h), x86 /O2 as build.cmd.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 rarity_test.c /Fo"out\\" /Fe"out\rarity_test.exe" || exit /b 1
out\rarity_test.exe
