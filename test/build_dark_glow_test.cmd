@echo off
rem v3.91 GLOW: glow, haze, fog colour and Bloom under the Darkness (test\dark_glow_test.c)
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
py -3 -I dark_glow_slice.py out\dark_glow_slice.h || exit /b 1
cl /nologo /O2 /MT /W3 dark_glow_test.c /Fo"out\\" /Fe"out\dark_glow_test.exe" || exit /b 1
out\dark_glow_test.exe
