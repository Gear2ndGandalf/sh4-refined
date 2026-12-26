@echo off
rem v3.91 CHA: builds and runs the native test of src\menucheat_a.inc against the exe laid out at 00400000,
rem x86 /O2 as build.cmd. Argument: the clean exe for the patch table (default: the decompilation's orig\sh4.exe, read only).
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
set EXE=%~1
if "%EXE%"=="" set EXE=sh4.exe
cl /nologo /O2 /MT /W3 menucheat_a_host_test.c /Fo"out\\" /Fe"out\menucheat_a_host_test.exe" /link /BASE:0x10000 /FIXED /DYNAMICBASE:NO /NXCOMPAT:NO || exit /b 1
out\menucheat_a_host_test.exe "%EXE%"
