@echo off
rem v3.85 SH: builds and runs the native test of the per-item drop model (test\share385_test.c), x86 /O2 as build.cmd.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 share385_test.c /Fo"out\\share385_" /Fe"out\share385_test.exe" || exit /b 1
out\share385_test.exe
