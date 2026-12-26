@echo off
rem v3.89 W: builds and runs the native test of src\walls.inc (See Through Walls, the device and hook side) against a stand-in for the game's map drawer at the
rem game's own addresses and a small software Direct3D 8 device (test\walls_host_test.c: linked at 0x10000 with a 20 MB block), x86 /O2 as build.cmd.
rem walls_host_test.exe still <folder> writes the pictures the stills are made from.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 /wd4748 walls_host_test.c /Fo"out\\" /Fe"out\walls_host_test.exe" /link /MAP:out\walls_host_test.map /BASE:0x10000 /FIXED /DYNAMICBASE:NO /NXCOMPAT:NO || exit /b 1
out\walls_host_test.exe %*
