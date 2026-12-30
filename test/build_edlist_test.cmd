@echo off
rem v3.110.0 EDITOR E2: builds and runs the native test of the editor's list of a room's things (src\edlist_sim.h), x86 /O2 as build.cmd.
rem Reads sh4.exe (read only); another path as the first argument.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 edlist_test.c /Fo"out\\" /Fe"out\edlist_test.exe" || exit /b 1
out\edlist_test.exe %*
