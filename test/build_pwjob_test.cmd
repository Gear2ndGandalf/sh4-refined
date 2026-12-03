@echo off
rem v3.70 P5: builds and runs the pad watch job-slot test (padwatch_sim.h PwJob: the list read on a worker thread), x86 /O2 as build.cmd.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 padwatch_job_test.c /Fo"out\\" /Fe"out\padwatch_job_test.exe" || exit /b 1
out\padwatch_job_test.exe
