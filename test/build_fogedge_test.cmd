@echo off
rem v3.91.2 EDGE: the end of the drawn world against the sky, through the shipped FogDraw (test\fogedge_test.c): no GPU, no game.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
py -3 -I fogdraw_slice.py out\fogedge_slice.h || exit /b 1
cl /nologo /O2 /MT /W3 fogedge_test.c /Fo"out\\" /Fe"out\fogedge_test.exe" || exit /b 1
out\fogedge_test.exe
