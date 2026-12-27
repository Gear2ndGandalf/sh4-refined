@echo off
rem v3.92 L6: builds and runs the test of the lantern's own light pass over a software Direct3D 8 device (test\lantern_pass_host_test.c), x86 /O2 as build.cmd.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out\lph mkdir out\lph
cl /nologo /D_CRT_SECURE_NO_WARNINGS /O2 /MT /W3 lantern_pass_host_test.c ..\src\interp.c /Fo"out\lph\\" /Fe"out\lantern_pass_host_test.exe" /link /NOLOGO /BASE:0x30000000 /FIXED /DYNAMICBASE:NO /NODEFAULTLIB:winmm.lib user32.lib gdi32.lib || exit /b 1
out\lantern_pass_host_test.exe %*
