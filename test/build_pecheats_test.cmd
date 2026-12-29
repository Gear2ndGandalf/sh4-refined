@echo off
rem v3.102.0 PEC: builds and runs the native test of the cheats beside Playable Eileen (the shipped code: pecheats_extract.py) against the exe laid
rem out at 00400000, x86 /O2 as build.cmd. Argument: the clean exe (default: sh4.exe in this folder, a copy of your stock GOG v7 exe, read only).
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
set EXE=%~1
if "%EXE%"=="" set EXE=sh4.exe
py -3 -I pecheats_extract.py ..\src out\pecheats_code.h || exit /b 1
cl /nologo /O2 /MT /W3 pecheats_test.c /Fo"out\\" /Fe"out\pecheats_test.exe" /link /BASE:0x10000 /FIXED /DYNAMICBASE:NO /NXCOMPAT:NO || exit /b 1
out\pecheats_test.exe "%EXE%"
