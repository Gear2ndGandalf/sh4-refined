@echo off
rem v3.91.3 SKY: builds and runs the native test of src\dark_sky.inc: the empty background dimmed before the room, in the game's own draw loop
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 %SKYDEF% dark_sky_host_test.c /Fo"out\\" /Fe"out\dark_sky_host_test.exe" /link /MAP:out\dark_sky_host_test.map /BASE:0x10000 /FIXED /DYNAMICBASE:NO /NXCOMPAT:NO || exit /b 1
out\dark_sky_host_test.exe %*
