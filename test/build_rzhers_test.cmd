@echo off
rem v3.105.0 EILEEN WPN: builds and runs the native test of Playable Eileen's five weapons in the item randomizer (src\rzhers_sim.h). Reads
rem sh4.exe (read only); another path as the first argument. test\rzhers_ref.h = v3.104.0's plan digests.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 rzhers_test.c /Fo"out\\" /Fe"out\rzhers_test.exe" || exit /b 1
out\rzhers_test.exe %1
