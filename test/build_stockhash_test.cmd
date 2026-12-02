@echo off
rem v3.64 HS364: builds and runs the native test of src\stockhash_sim.h (the length + MD5 stock-code check: MD5, refusals, every hashed Site in src\) and test\stockhash_sim_test.c, x86 /O2 as build.cmd.
rem Reads sh4.exe in this folder (a copy of your stock GOG v7 exe, read only); another path as the first argument.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 stockhash_sim_test.c /Fo"out\\" /Fe"out\stockhash_sim_test.exe" || exit /b 1
out\stockhash_sim_test.exe %1
