@echo off
rem v3.102.0 VOX: builds and runs test\scenehook_test.c: src\sndscene.inc (the cutscenes' and films' volume) over the stock exe's own code, x86 /O2 as build.cmd.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 scenehook_test.c /Fo"out\\" /Fe"out\scenehook_test.exe" /link /NOLOGO /BASE:0x30000000 /FIXED /DYNAMICBASE:NO || exit /b 1
out\scenehook_test.exe
