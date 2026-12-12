@echo off
rem v3.75 B2-02: builds and runs the native test of the once-per-key "not in the settings table" decision (test\inikeys_test.c over
rem src\inikeys_sim.h), x86 /O2 /W3 as build.cmd.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 inikeys_test.c /Fo"out\\" /Fe"out\inikeys_test.exe" || exit /b 1
out\inikeys_test.exe
