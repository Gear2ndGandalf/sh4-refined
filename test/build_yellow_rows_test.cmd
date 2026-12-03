@echo off
rem v3.70.1 P4: builds and runs the native scan test of the changed-row yellow (yellow_rows_test.c).
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 yellow_rows_test.c /Fo"out\\" /Fe"out\yellow_rows_test.exe" || exit /b 1
out\yellow_rows_test.exe
