@echo off
rem v3.101.0 POOL: builds and runs the test of the HD pictures' path (test\texpool_host_test.c over the whole mod source), x86 /O2 as build.cmd.
rem POOLDEF=-DPOOL_BASE builds it on the sources before v3.101.0.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 %POOLDEF% texpool_host_test.c ..\src\interp.c /Fo"out\\" /Fe"out\texpool_host_test.exe" /link /NOLOGO /BASE:0x30000000 /FIXED /DYNAMICBASE:NO /NODEFAULTLIB:winmm.lib user32.lib gdi32.lib || exit /b 1
out\texpool_host_test.exe %1
