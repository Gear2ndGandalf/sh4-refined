@echo off
rem v3.96.0 GATES: builds and runs the native test of the stick gates (src\stepgates.inc, through src\true60_final.inc): the stock exe is laid out at its own addresses (linked at 0x10000 with a 20 MB block, as gumguard_test), x86 /O2 as build.cmd. Reads sh4.exe in this folder (a copy of your stock GOG v7 exe, read only).
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 /wd4505 stepgates_test.c /Fo"out\\" /Fe"out\stepgates_test.exe" /link /BASE:0x10000 /FIXED /DYNAMICBASE:NO /NXCOMPAT:NO || exit /b 1
out\stepgates_test.exe %*
