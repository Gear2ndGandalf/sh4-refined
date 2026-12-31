@echo off
rem v3.116.0: builds and runs the native test of src\ebody_cam_sim.h over the real motion of Eileen's head (no jump, never inside her):
rem test\ebody_view_test.c, x86 /O2 as build.cmd.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 ebody_view_test.c /Fo"out\\" /Fe"out\ebody_view_test.exe" || exit /b 1
out\ebody_view_test.exe
