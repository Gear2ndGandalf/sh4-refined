@echo off
rem v3.99.0 VOICE: builds and runs test\scenevoice_test.c: which streams Voice Volume lowers (every cutscene since v3.102.0) (src\voice_streams.h), by the tables of the stock exe, x86 /O2 as build.cmd.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 scenevoice_test.c /Fo"out\\" /Fe"out\scenevoice_test.exe" || exit /b 1
out\scenevoice_test.exe
