@echo off
rem v3.93.1 MIST: a roof's mist seen from below, and the end of the water with the motes in the air (test\fogedge_test.c mist): no GPU, no game.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
py -3 -I fogdraw_slice.py out\fogmist_slice.h || exit /b 1
cl /nologo /O2 /MT /W3 /DFD_W=128 /DFD_SLICE="\"out/fogmist_slice.h\"" fogedge_test.c /Fo"out\fogmist.obj" /Fe"out\fogmist_test.exe" || exit /b 1
out\fogmist_test.exe mist
