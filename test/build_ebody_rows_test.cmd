@echo off
rem v3.94.0 MENU: builds and runs the native test of src\ebody_rows_sim.h and src\ebody_rows.inc (Eileen's Body: the lists, the
rem exact value kept, stepping, the one-time copy from Playable Eileen's ini, broken numbers), x86 /O2 as build.cmd.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 ebody_rows_test.c /Fo"out\\" /Fe"out\ebody_rows_test.exe" || exit /b 1
out\ebody_rows_test.exe
