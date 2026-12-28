@echo off
rem v3.100.1 PARK: builds and runs the native test of src\keptfile.inc (the kept-file guard): the stock exe is laid out at its own addresses (test\keptfile_test.c: linked at 0x10000 with a 20 MB block) and its own file moves run with and without the hook, x86 /O2 as build.cmd. Reads sh4.exe in this folder (a copy of your stock GOG v7 exe, read only).
rem keptfile_test.exe stock: the same scenes without the hook (v3.100.0): it fails, with the damage.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 /wd4748 keptfile_test.c /Fo"out\\" /Fe"out\keptfile_test.exe" /link /BASE:0x10000 /FIXED /DYNAMICBASE:NO /NXCOMPAT:NO || exit /b 1
out\keptfile_test.exe %*
