@echo off
rem v3.86 U2: builds and runs the native test of src\hudstyle.inc over a fake Direct3D 8 device (test\hudstyle_dev_test.c), x86 /O2
rem as build.cmd. The device-state code is the shipped one (hudstyle_extract.py). Set HSTSIM to a folder
rem to test against a hudstyle_sim.h elsewhere.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
python -I hudstyle_extract.py ..\src out\hudstyle_fxstate.h || exit /b 1
if "%HSTSIM%"=="" set HSTSIM=..\src
cl /nologo /O2 /MT /W3 /Iout /I"%HSTSIM%" /I..\src hudstyle_dev_test.c /Fo"out\\" /Fe"out\hudstyle_dev_test.exe" /link winmm.lib || exit /b 1
out\hudstyle_dev_test.exe ..\fonts\EBGaramond.sh4font
