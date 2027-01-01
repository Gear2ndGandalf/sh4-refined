@echo off
rem v4.1.0 SPOTS: builds and runs the native test of src\spots.inc on the game's own draw loop (as build_dark_host_test.cmd: linked at 0x10000)
rem v4.1.0 SPOTS: builds and runs the native test of src\spots.inc on the game's own draw loop (as build_dark_host_test.cmd: linked at 0x10000)
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 spots_host_test.c /Fo"out\\" /Fe"out\spots_host_test.exe" /link /MAP:out\spots_host_test.map /BASE:0x10000 /FIXED /DYNAMICBASE:NO /NXCOMPAT:NO || exit /b 1
out\spots_host_test.exe %*
