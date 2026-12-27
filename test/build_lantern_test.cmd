@echo off
rem v3.91 LANT: builds and runs the test of the lantern (test\lantern_test.c over the whole mod source and the stock exe's shadow code), x86 /O2 as build.cmd.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
if exist lantern_scenes.py if not exist out\scenes.bin py -3 -I lantern_scenes.py "%~dp0out\scenes.bin" >nul
cl /nologo /O2 /MT /W3 lantern_test.c ..\src\interp.c /Fo"out\\" /Fe"out\lantern_test.exe" /link /NOLOGO /BASE:0x30000000 /FIXED /DYNAMICBASE:NO /NODEFAULTLIB:winmm.lib user32.lib gdi32.lib || exit /b 1
out\lantern_test.exe
