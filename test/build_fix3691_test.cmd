@echo off
rem v3.69.1 CR3691: builds and runs the native test of the crash fix's pure rules (test\fix3691_test.c over src\texreset_sim.h, src\enemies_sim.h's whole-file keys and src\pvship_sim.h), x86 /O2 as build.cmd.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 fix3691_test.c /Fo"out\\" /Fe"out\fix3691_test.exe" || exit /b 1
out\fix3691_test.exe
