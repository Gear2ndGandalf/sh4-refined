@echo off
rem v3.78 V378-001: builds and runs the native test of the drop table store (test\dtstore_test.c) against a real ini file; %1 = the ini path (default out\dtstore_test.ini), x86 /O2 as build.cmd.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 dtstore_test.c /Fo"out\\" /Fe"out\dtstore_test.exe" || exit /b 1
set INI=%~1
if "%INI%"=="" set INI=%~dp0out\dtstore_test.ini
out\dtstore_test.exe "%INI%"
