@echo off
rem v3.63.3 RD3633: builds and runs the native test of src\streamclock_sim.h (the stream clock that Room 302's radio is timed by: the stock count at 30, 30 Hz ticks of real time at 60 / 120 / 180, the radio's eight broadcasts' ends), test\rd3633_test.c, x86 /O2 as build.cmd.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 rd3633_test.c /Fo"out\\" /Fe"out\rd3633_test.exe" || exit /b 1
out\rd3633_test.exe
