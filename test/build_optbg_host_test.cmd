@echo off
rem v3.103.0 OPTBG: builds and runs the native test of src\optbg.inc: the game's own background code (the stock exe at its own addresses) with our
rem flush in front, on a Direct3D 8 stand-in (test\optbg_host_test.c: linked at 0x10000 with a 20 MB block, as dark_host_test).
rem build_optbg_host_test.cmd [options_door.dds]
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 %OBG_CL% optbg_host_test.c /Fo"out\\" /Fe"out\optbg_host_test.exe" /link /MAP:out\optbg_host_test.map /BASE:0x10000 /FIXED /DYNAMICBASE:NO /NXCOMPAT:NO || exit /b 1
out\optbg_host_test.exe %*
