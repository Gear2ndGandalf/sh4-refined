@echo off
rem v3.63 FT363: builds and runs the native cut-scene lens-shift test (test\ws363_test.c over src\wsshift_sim.h: the game's skinned, rigid and shadow matrices as the decompilation builds them; v3.62's offset reproduced, v3.63's copy of the shift makes them agree; CutsceneShift=Off; the guards), x86 /O2 as build.cmd.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 ws363_test.c /Fo"out\\" /Fe"out\ws363_test.exe" || exit /b 1
out\ws363_test.exe
