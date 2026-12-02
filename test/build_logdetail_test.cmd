@echo off
rem v3.68 C LD368: builds and runs the native test of Gameplay > Log Detail's live switch (test\logdetail_test.c over
rem src\logcore.inc, the dll's own level gates, and src\loglevel_sim.h; the ini on a %%TEMP%% scratch file), x86 /O2 /W3 as build.cmd.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 logdetail_test.c /Fo"out\\" /Fe"out\logdetail_test.exe" || exit /b 1
out\logdetail_test.exe
