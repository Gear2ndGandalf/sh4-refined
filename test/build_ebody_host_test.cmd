@echo off
rem v3.94.0 CORE: builds and runs the native test of src\ebody.inc and src\hbody.inc (one first-person body record for Henry and Eileen) against a
rem stand-in for the game at the game's own addresses and a stand-in Playable Eileen (test\ebody_host_test.c: linked at 0x200000), x86 /O2 as build.cmd.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 /wd4748 ebody_host_test.c /Fo"out\\" /Fe"out\ebody_host_test.exe" /link /BASE:0x200000 /FIXED /DYNAMICBASE:NO /NXCOMPAT:NO || exit /b 1
out\ebody_host_test.exe
