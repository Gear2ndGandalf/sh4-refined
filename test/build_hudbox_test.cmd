@echo off
rem v3.63 HW363: builds and runs the native test of src\hudbox_sim.h (test\hudbox_sim_test.c: Interface > HUD Width's box math at every shape, both monitor orders, the HUD pieces' return addresses), x86 /O2 as build.cmd.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 hudbox_sim_test.c /Fo"out\\" /Fe"out\hudbox_sim_test.exe" || exit /b 1
out\hudbox_sim_test.exe
