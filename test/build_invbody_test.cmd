@echo off
rem v3.90 BODY: builds and runs the native test of Invisible Body (the shipped code: invbody_extract.py takes it out of
rem src\menucheat.inc, src\screenfx.inc and src\echo.inc), x86 /O2 as build.cmd. Argument: another src folder.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
set SRC=%~1
if "%SRC%"=="" set SRC=..\src
py -3 -I invbody_extract.py "%SRC%" out\invbody_code.h || exit /b 1
cl /nologo /O2 /MT /W3 invbody_test.c /Fo"out\\" /Fe"out\invbody_test.exe" || exit /b 1
out\invbody_test.exe
