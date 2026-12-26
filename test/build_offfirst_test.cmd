@echo off
rem v3.91 ORDER: Off / None first in every list row (offfirst_test.c over the whole mod source; offfirst_layout_test.py).
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 offfirst_test.c ..\src\interp.c /Fo"out\\" /Fe"out\offfirst_test.exe" /link /NOLOGO /BASE:0x30000000 /FIXED /DYNAMICBASE:NO /NODEFAULTLIB:winmm.lib user32.lib gdi32.lib || exit /b 1
out\offfirst_test.exe || set OFFBAD=1
py -3 -B offfirst_layout_test.py || set OFFBAD=1
if defined OFFBAD exit /b 1
