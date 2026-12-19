@echo off
rem v3.81 V2: builds and runs the native test of Item Shine's looks under Infrared Vision and Memo Sketch (test\shtheme_sim_test.c
rem over src\shtheme_sim.h), x86 /O2 as build.cmd.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 shtheme_sim_test.c /Fo"out\\" /Fe"out\shtheme_sim_test.exe" || exit /b 1
out\shtheme_sim_test.exe
