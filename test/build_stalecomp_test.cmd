@echo off
rem v3.100.1 SPIRIT: builds and runs the native test of a companion pointer that outlived its task (the shipped code:
rem stalecomp_extract.py takes it out of src), x86 /O2 as build.cmd, linked at 0x400000. Argument: another src folder.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
set SRC=%~1
if "%SRC%"=="" set SRC=..\src
py -3 -I stalecomp_extract.py "%SRC%" out\stalecomp_code.h || exit /b 1
cl /nologo /O2 /MT /W3 stalecomp_test.c /Fo"out\\" /Fe"out\stalecomp_test.exe" /link /BASE:0x400000 /FIXED /DYNAMICBASE:NO || exit /b 1
out\stalecomp_test.exe
