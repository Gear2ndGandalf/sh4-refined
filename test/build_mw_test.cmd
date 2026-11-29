@echo off
rem v3.62 MN362: builds and runs the native wide-menus test (test\menuwide_sim_test.c over src\menuwide_sim.h: the MenuSides / MenuBackdrop ini words, the ambient strips beside a 4:3 picture at every size of the Aspect Ratio row, their texture band, refusals and colours), x86 /O2 as build.cmd.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 menuwide_sim_test.c /Fo"out\\" /Fe"out\menuwide_sim_test.exe" || exit /b 1
out\menuwide_sim_test.exe
