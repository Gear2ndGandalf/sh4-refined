@echo off
rem v3.106.0 CHP: builds and runs the random walk over the three Chances pages (test\chpwalk_test.c); %1 = seeds (200), %2 = presses each (10000), x86 /O2 as build.cmd.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 /wd4505 chpwalk_test.c /Fo"out\\" /Fe"out\chpwalk_test.exe" || exit /b 1
out\chpwalk_test.exe %1 %2
