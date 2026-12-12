@echo off
rem v3.66 PK366: builds and runs the native test of the mod's own folder SH4Refined\ (test\ownfolder_test.c over
rem src\file_names.inc, src\logrotate_sim.h and src\ownfolder.inc, on scratch folders under test\out\ownfolder_work), x86 /O2 /W3 as build.cmd.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 ownfolder_test.c /Fo"out\\" /Fe"out\ownfolder_test.exe" advapi32.lib || exit /b 1
out\ownfolder_test.exe
