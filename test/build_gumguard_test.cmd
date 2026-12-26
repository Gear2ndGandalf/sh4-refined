@echo off
rem v3.90 GUM: builds and runs the native test of src\gumguard.inc (the Gum Head crash guard): the stock exe is laid out at its own addresses (test\gumguard_test.c: linked at 0x10000 with a 20 MB block) and its own Gum Head code runs with and without the hooks, x86 /O2 as build.cmd. Reads sh4.exe in this folder (a copy of your stock GOG v7 exe, read only).
rem gumguard_test.exe stock: the same scenes without the hooks (v3.89): it fails, with the crash addresses.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 /wd4748 gumguard_test.c /Fo"out\\" /Fe"out\gumguard_test.exe" /link /BASE:0x10000 /FIXED /DYNAMICBASE:NO /NXCOMPAT:NO || exit /b 1
out\gumguard_test.exe %*
