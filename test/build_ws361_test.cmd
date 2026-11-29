@echo off
rem v3.61 WS361: builds and runs the native widescreen test (test\ws361_test.c over src\ws_sim.h: the Cut-scene View ini words, the cut-scene camera's crop at every shape, Room 302's window look-out pan limit and the black beyond the frame), x86 /O2 as build.cmd.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 ws361_test.c /Fo"out\\" /Fe"out\ws361_test.exe" || exit /b 1
out\ws361_test.exe
