@echo off
rem queued S1: builds and runs the test of the soft change of a shadow's light (test\shadows_fade_test.c over the whole mod source and the stock exe's shadow code), x86 /O2 as build.cmd.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out\shf mkdir out\shf
cl /nologo /O2 /MT /W3 shadows_fade_test.c ..\src\interp.c /Fo"out\shf\\" /Fe"out\shadows_fade_test.exe" /link /NOLOGO /BASE:0x30000000 /FIXED /DYNAMICBASE:NO /NODEFAULTLIB:winmm.lib user32.lib gdi32.lib || exit /b 1
out\shadows_fade_test.exe %*
