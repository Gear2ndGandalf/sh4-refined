@echo off
rem v3.87 MERGE2A: menu_host_test.c with the real menulive.inc under the real menu.inc
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 /wd4748 /DMENU_HOST_REAL_LIVE menu_host_test.c /Fo"out\menu_live_host_test.obj" /Fe"out\menu_live_host_test.exe" /link /BASE:0x400000 /FIXED /DYNAMICBASE:NO /NXCOMPAT:NO || exit /b 1
out\menu_live_host_test.exe
