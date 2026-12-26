@echo off
rem v3.91 DARK: builds and runs the native test of src\dark.inc: the game's own room draw loop (the stock exe at its own addresses) with our hook, on a Direct3D 8
rem stand-in that runs the vertex shaders (test\dark_host_test.c: linked at 0x10000 with a 20 MB block, as walls_host_test).
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 dark_host_test.c /Fo"out\\" /Fe"out\dark_host_test.exe" /link /MAP:out\dark_host_test.map /BASE:0x10000 /FIXED /DYNAMICBASE:NO /NXCOMPAT:NO || exit /b 1
out\dark_host_test.exe %*
