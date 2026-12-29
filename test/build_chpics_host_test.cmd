@echo off
rem v3.106.0 CHP: builds and runs the native test of src\chpics.inc; arguments: chpics_host_test.c (the real files)
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 chpics_host_test.c /Fo"out\\" /Fe"out\chpics_host_test.exe" || exit /b 1
out\chpics_host_test.exe %*
