@echo off
rem v3.111.0 EDITOR E4: builds and runs the native test of the change list and the panel (src\edchange_sim.h, src\edpanel_sim.h).
rem Reads sh4.exe (read only); another path as the first argument.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 edchange_test.c /Fo"out\\" /Fe"out\edchange_test.exe" || exit /b 1
out\edchange_test.exe %*
