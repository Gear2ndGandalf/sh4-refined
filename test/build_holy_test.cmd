@echo off
rem v3.62 HL362: builds and runs the native test of the Saint Medallion's ward and the Holy Candle's flame
rem (test\holy_test.c over src\holy_sim.h), x86 /O2 as build.cmd.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 holy_test.c /Fo"out\\" /Fe"out\holy_test.exe" || exit /b 1
out\holy_test.exe
