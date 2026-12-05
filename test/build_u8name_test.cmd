@echo off
rem v3.72 UN372: builds and runs the native test of src8name_sim.h (test8name_test.c: UTF-8 names for the user content layer: Cyrillic pack, 63 / 64 / 65 bytes, load_order.txt CRLF / LF / BOM, cp1251 mojibake, invalid UTF-8, temp names, font stems), x86 /O2 as build.cmd.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 u8name_test.c /Fo"out\\" /Fe"out\u8name_test.exe" || exit /b 1
out\u8name_test.exe
