@echo off
rem v3.88 P: builds and runs the test of the menu samples (test\menupv_test.c over the whole mod source), x86 /O2 as build.cmd.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 menupv_test.c ..\src\interp.c /Fo"out\\" /Fe"out\menupv_test.exe" /link /NOLOGO /BASE:0x30000000 /FIXED /DYNAMICBASE:NO /NODEFAULTLIB:winmm.lib user32.lib gdi32.lib || exit /b 1
out\menupv_test.exe %1
