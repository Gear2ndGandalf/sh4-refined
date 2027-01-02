@echo off
rem v4.8.0 HDPIC: builds and runs the test of src\hdpics_sim.h. build_hdpics_sim_test.cmd [a folder of tools\hdpics_pack.py]
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 hdpics_sim_test.c /Fo"out\\" /Fe"out\hdpics_sim_test.exe" || exit /b 1
out\hdpics_sim_test.exe %*
