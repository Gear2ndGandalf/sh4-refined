@echo off
rem v4.0.0: builds and runs the test of the Glitch subtitles (test\subglitch_test.c, on the part that subglitch_test.py cuts out of src\subtitles.inc).
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
py -3 -I subglitch_test.py || exit /b 1
cl /nologo /O2 /MT /W3 subglitch_test.c /Fo"out\\" /Fe"out\subglitch_test.exe" || exit /b 1
out\subglitch_test.exe
