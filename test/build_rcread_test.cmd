@echo off
rem v3.84 RC: builds and runs the native test of the rarity calibration and its read rules (test\rcread_test.c), x86 /O2 as build.cmd.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 rcread_test.c /Fo"out\\rcread_" /Fe"out\rcread_test.exe" || exit /b 1
out\rcread_test.exe
