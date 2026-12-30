@echo off
rem v3.114.0 SIX: builds and runs the native test of src\sixreq.inc (more than five events in one tick): the stock exe is laid out at its own addresses (test\sixreq_test.c: linked at 0x10000 with a 20 MB block) and its own request pass runs with and without the guard, x86 /O2 as build.cmd. Reads sh4.exe in this folder (a copy of your stock GOG v7 exe, read only).
rem sixreq_test.exe stock: without the guard (v3.113.0): it fails, with the death.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 /wd4748 sixreq_test.c /Fo"out\\" /Fe"out\sixreq_test.exe" /link /BASE:0x10000 /FIXED /DYNAMICBASE:NO /NXCOMPAT:NO || exit /b 1
out\sixreq_test.exe %*
