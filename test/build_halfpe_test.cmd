@echo off
rem v3.122.0 HALFPE: builds and runs the native test of src\halfpe.inc on a scratch folder in test\out\.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 halfpe_test.c /Fo"out\\" /Fe"out\halfpe_test.exe" || exit /b 1
out\halfpe_test.exe
