@echo off
rem v3.91 DARK: builds and runs the native test of src\dark_decal.inc: the game's own blood pool and batch flush (the stock exe at its own addresses) with our hook, on a Direct3D 8
rem stand-in (test\dark_decal_test.c: linked at 0x10000 with a 20 MB block, as dark_host_test).
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 dark_decal_test.c /Fo"out\\" /Fe"out\dark_decal_test.exe" /link /MAP:out\dark_decal_test.map /BASE:0x10000 /FIXED /DYNAMICBASE:NO /NXCOMPAT:NO || exit /b 1
out\dark_decal_test.exe %*
