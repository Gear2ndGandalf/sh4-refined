@echo off
rem v3.62 SK362: builds and runs the native test of src\spiritkey_sim.h (the Spirit Vision key: its states, Duration,
rem Cooldown, forced ends, frame rates, the flash and the drain, the strafe chord, the ini words) and test\spiritkey_test.c,
rem x86 /O2 as build.cmd. out\spiritkey_test.exe --dump prints the numbers tools\sk362_mockup.py renders.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 spiritkey_test.c /Fo"out\\" /Fe"out\spiritkey_test.exe" || exit /b 1
out\spiritkey_test.exe
