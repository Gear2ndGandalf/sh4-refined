@echo off
rem v3.63 WP363: builds and runs the native Stretch Panes test (test\wp363_test.c over src\winpanes_sim.h and src\ws_sim.h: the WindowViewPan words, the window frame's five batches checked and rewritten at every size, yaw and pitch, the guards' refusals), x86 /O2 as build.cmd.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 wp363_test.c /Fo"out\\" /Fe"out\wp363_test.exe" || exit /b 1
out\wp363_test.exe
