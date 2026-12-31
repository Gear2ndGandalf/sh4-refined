@echo off
rem v3.116.0 STICK: builds and runs the native test of src\stickfix.inc (a quick flick of a stick): the stock exe is laid out at its own addresses (test\stickfix_test.c: linked at 0x10000 with a 20 MB block) and its own stick functions run with and without the repair, x86 /O2 as build.cmd. Reads sh4.exe in this folder (a copy of your stock GOG v7 exe, read only).
rem stickfix_test.exe stock: without the repair: it fails, the axis stays frozen.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 /wd4748 stickfix_test.c /Fo"out\\" /Fe"out\stickfix_test.exe" /link /BASE:0x10000 /FIXED /DYNAMICBASE:NO /NXCOMPAT:NO || exit /b 1
out\stickfix_test.exe %*
