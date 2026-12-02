@echo off
rem v3.68 B CU368: builds and runs the native test of src\custom.inc on a scratch folder in %%TEMP%% (test\custom_scan_test.c: the scan, packs, load_order.txt, the fallbacks, the fonts' places, the re-read, [Custom] Enabled / Folder / MaxMB, the Route C table; nothing written in custom\), x86 /O2 as build.cmd.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 custom_scan_test.c /Fo"out\\" /Fe"out\custom_scan_test.exe" || exit /b 1
out\custom_scan_test.exe
