@echo off
rem v4.7.0 HDBAR: the game's health bar in HD (src\stockbar_sim.h). "dump" = only the picture maker (stockbar_dump.c)
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
if "%1"=="dump" goto dump
cl /nologo /O2 /MT /W3 /I..\src stockbar_test.c /Fo"out\\stockbar_test.obj" /Fe"out\stockbar_test.exe" || exit /b 1
:dump
cl /nologo /O2 /MT /W3 /I..\src stockbar_dump.c /Fo"out\\stockbar_dump.obj" /Fe"out\stockbar_dump.exe" || exit /b 1
if "%1"=="dump" exit /b 0
out\stockbar_test.exe
