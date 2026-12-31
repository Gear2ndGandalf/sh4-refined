@echo off
rem v3.119.0: builds and runs test\pausemenu_test.c (the pause menu's two lists) over the whole mod source, x86 /O2 as build.cmd.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out\pausemenu mkdir out\pausemenu
cl /nologo /O2 /MT /W3 pausemenu_test.c ..\src\interp.c /Fo"out\pausemenu\\" /Fe"out\pausemenu_test.exe" /link /NOLOGO /BASE:0x30000000 /FIXED /DYNAMICBASE:NO /NODEFAULTLIB:winmm.lib user32.lib gdi32.lib || exit /b 1
out\pausemenu_test.exe %1
