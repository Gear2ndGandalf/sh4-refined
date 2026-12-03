@echo off
rem v3.69 P5: builds and runs the native test of src\cheats.inc's Windows side on a scratch folder (test\cheats_scan_test.c: layers, gates, value / freeze writes, pointer chains, the re-read), x86 /O2 as build.cmd.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 cheats_scan_test.c /Fo"out\\" /Fe"out\cheats_scan_test.exe" || exit /b 1
out\cheats_scan_test.exe
