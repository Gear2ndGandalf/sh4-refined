@echo off
rem v3.91.3 SKY: the game's drifting dust on a far house and on the sky, then the shipped FogDraw (test\fogedge_test.c TestDust, small pictures): no GPU, no game.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
py -3 -I fogdraw_slice.py out\fogdust_slice.h || exit /b 1
cl /nologo /O2 /MT /W3 /DFD_W=128 /DFD_SLICE=\"out/fogdust_slice.h\" %SKYDEF% fogedge_test.c /Fo"out\fogdust_test.obj" /Fe"out\fogdust_test.exe" || exit /b 1
out\fogdust_test.exe dust
