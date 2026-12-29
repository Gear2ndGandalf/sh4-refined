@echo off
rem v3.103.0 CH: builds and runs test\ownpreset_test.c (the real presets.inc, ownpreset.inc and dtstore.inc on a real ini and real files under test\out\ownpreset). x86 /O2 /W3 as build.cmd.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 ownpreset_test.c /Fo"out\\" /Fe"out\ownpreset_test.exe" user32.lib || exit /b 1
if exist out\ownpreset rmdir /s /q out\ownpreset
out\ownpreset_test.exe "%~dp0out\ownpreset"
