@echo off
rem v3.72 HS372: builds and runs the native test of the REAL src\handshake.inc HsScanDone (test\hsscan_test.c: CuInit on scratch custom\ trees, custom_report.txt), x86 /O2 as build.cmd.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 hsscan_test.c /Fo"out\\" /Fe"out\hsscan_test.exe" || exit /b 1
out\hsscan_test.exe
