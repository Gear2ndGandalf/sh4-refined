@echo off
rem v3.100.0 HENRY: builds and runs the native test of Henry's reaching hand (src\earm.inc, src\earm_sim.h on src\hbody.inc's real body record) against
rem the stand-in game and Playable Eileen of test\ebody_host_test.c (test\henryhand_test.c: linked at 0x200000), x86 /O2 as build.cmd.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 /wd4748 /wd4505 henryhand_test.c /Fo"out\\" /Fe"out\henryhand_test.exe" /link /BASE:0x200000 /FIXED /DYNAMICBASE:NO /NXCOMPAT:NO || exit /b 1
out\henryhand_test.exe
