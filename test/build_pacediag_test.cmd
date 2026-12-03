@echo off
rem v3.69 DF369: builds and runs the native pacing diagnostic test, x86 /O2 as build.cmd.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 pacediag_test.c /Fo"out\\" /Fe"out\pacediag_test.exe" || exit /b 1
out\pacediag_test.exe
