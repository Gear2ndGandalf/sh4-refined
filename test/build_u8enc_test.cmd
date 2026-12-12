@echo off
rem v3.75 unit E: builds and runs the native test of src\u8enc_sim.h (test\u8enc_test.c: a UTF-16 LE / BE / UTF-8-BOM ini read, a non-ASCII Textures folder through the W helpers, the mixed ACP / UTF-8 report text), x86 /O2 /W3 as build.cmd.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 u8enc_test.c /Fo"out\\" /Fe"out\u8enc_test.exe" || exit /b 1
out\u8enc_test.exe
