@echo off
rem v3.98.0 HUD: builds and runs test\hudhers_test.c: the selection colours of a played Eileen, hers against ours, on the exe's own code.
rem The fixed base keeps the game's addresses inside the test's own memory. "build_hudhers_test.cmd build" only builds.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 /D_CRT_SECURE_NO_WARNINGS hudhers_test.c /Fo"out\\" /Fe"out\hudhers_test.exe" /link /BASE:0x400000 /FIXED /DYNAMICBASE:NO || exit /b 1
if "%1"=="build" exit /b 0
out\hudhers_test.exe
