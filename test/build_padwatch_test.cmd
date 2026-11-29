@echo off
rem v3.61 CT361: builds and runs the native test of src\padwatch_sim.h (controller hot-plug: [Input] PadHotPlug, the Raw
rem Input pad signature, the pad decision, the tries after a change, the user's sessions) and test\padwatch_sim_test.c,
rem x86 /O2 as build.cmd.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 padwatch_sim_test.c /Fo"out\\" /Fe"out\padwatch_sim_test.exe" || exit /b 1
out\padwatch_sim_test.exe
