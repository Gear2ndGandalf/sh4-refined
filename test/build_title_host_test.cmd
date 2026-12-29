@echo off
rem v3.103.0 TITLE: builds and runs the native test of src\title.inc with the game's own title code (the stock exe's sections at their own addresses; the game is
rem not started): test\title_host_test.c. "build_title_host_test.cmd real <folder\dsound.dll>": beside Playable Eileen's own dll (a copy of it).
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
if not exist out\ttl mkdir out\ttl
if "%SH4_EXE%"=="" set SH4_EXE=sh4.exe
cl /nologo /O2 /MT /W3 /wd4101 title_host_test.c ..\src\interp.c /Fo"out\ttl\\" /Fe"out\title_host_test.exe" /link /NOLOGO /BASE:0x30000000 /FIXED /DYNAMICBASE:NO /NODEFAULTLIB:winmm.lib user32.lib gdi32.lib || exit /b 1
if "%1"=="real" (out\title_host_test.exe "%SH4_EXE%" "%~2") else (out\title_host_test.exe "%SH4_EXE%")
