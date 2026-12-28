@echo off
rem v3.95.0 LOAD: builds and runs the native test of src\words.inc (Interface > Menu Words) on test\out\words_load, x86 /O2 as build.cmd.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
if exist out\words_load rd /s /q out\words_load
cl /nologo /O2 /MT /W3 words_load_test.c /Fo"out\\" /Fe"out\words_load_test.exe" || exit /b 1
out\words_load_test.exe
