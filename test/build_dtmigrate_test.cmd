@echo off
rem v3.83 DS: builds and runs the native test of the drop scale x 25/12 and the [DropTable] read rule (test\dtmigrate_test.c), x86 /O2 as build.cmd.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 dtmigrate_test.c /Fo"out\\dtmigrate_" /Fe"out\dtmigrate_test.exe" || exit /b 1
out\dtmigrate_test.exe
