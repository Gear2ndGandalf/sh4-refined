@echo off
rem v3.66 PK366: builds and runs the native test of the log levels and the About line (test\loglevel_test.c over
rem src\loglevel_sim.h and src\about_sim.h), x86 /O2 /W3 as build.cmd.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 loglevel_test.c /Fo"out\\" /Fe"out\loglevel_test.exe" || exit /b 1
out\loglevel_test.exe
