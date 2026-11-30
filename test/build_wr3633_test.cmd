@echo off
rem v3.63.3 WP3633: builds and runs the native street-reach test (test\wr3633_test.c over src\winreach_sim.h: the WindowViewReach words, the look-out camera replica, k at every size so the street behind Room 302's window shows no farther than 4:3 shows, the story looks), x86 /O2 as build.cmd.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 wr3633_test.c /Fo"out\\" /Fe"out\wr3633_test.exe" || exit /b 1
out\wr3633_test.exe
