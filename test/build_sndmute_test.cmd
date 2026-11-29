@echo off
rem v3.61 SD361: builds and runs the native test of src\sndmute_sim.h (test\sndmute_test.c: Background Mute follows the sound device: the watch thread's passes, the front / retry rules, the user's 2026-11-28 sequences in a model of Windows' session mute), x86 /O2 as build.cmd.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 sndmute_test.c /Fo"out\\" /Fe"out\sndmute_test.exe" || exit /b 1
out\sndmute_test.exe
