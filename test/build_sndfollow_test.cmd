@echo off
rem v3.60 SD360: builds and runs the native test of src\sndfollow_sim.h (test\sndfollow_test.c: the Audio Device row's names and list, the follow state machine, the slot refill against the game's fill, the stream quarters), x86 /O2 as build.cmd.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 sndfollow_test.c /Fo"out\\" /Fe"out\sndfollow_test.exe" || exit /b 1
out\sndfollow_test.exe
