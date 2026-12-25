@echo off
rem v3.86 M1: builds and runs the native test of src\menu.inc, the floating menu's host, against a stand-in for the game at the game's own addresses (test\menu_host_test.c: linked at 0x400000 with a 16 MB block), x86 /O2 as build.cmd.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 /wd4748 menu_host_test.c /Fo"out\\" /Fe"out\menu_host_test.exe" /link /BASE:0x400000 /FIXED /DYNAMICBASE:NO /NXCOMPAT:NO || exit /b 1
out\menu_host_test.exe
