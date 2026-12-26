@echo off
rem v3.89 FA: src\fog.inc's FogDraw itself on a stand-in Direct3D 8 device (test\fogdraw_test.c): no GPU, no window, no game.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
py -3 -I fogdraw_slice.py out\fogdraw_slice.h || exit /b 1
cl /nologo /O2 /MT /W3 fogdraw_test.c /Fo"out\\" /Fe"out\fogdraw_test.exe" || exit /b 1
out\fogdraw_test.exe
