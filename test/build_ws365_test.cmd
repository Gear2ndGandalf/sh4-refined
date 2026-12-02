@echo off
rem v3.66 CS366: builds and runs the native cut-scene round test (test\ws365_test.c over src\ws_sim.h: Cut-scene View Full Width, the peep lead-ins d_050 / d_055, the memory flashes at the picture's scale, the window story looks without bars), x86 /O2 as build.cmd.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 ws365_test.c /Fo"out\\" /Fe"out\ws365_test.exe" || exit /b 1
out\ws365_test.exe
