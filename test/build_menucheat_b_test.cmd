@echo off
rem v3.91 CHB: builds and runs test\menucheat_b_test.c over the whole mod source (x86 /O2). Real files only in out\mcb_save,
rem made and cleared here. Argument: the clean exe (default: the decompilation's orig\sh4.exe, read only).
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
set EXE=%~1
if "%EXE%"=="" set EXE=sh4.exe
if exist out\mcb_save rmdir /s /q out\mcb_save
mkdir out\mcb_save\save
cl /nologo /O2 /MT /W3 menucheat_b_test.c ..\src\interp.c /Fo"out\\" /Fe"out\menucheat_b_test.exe" /link /NOLOGO /BASE:0x30000000 /FIXED /DYNAMICBASE:NO /NODEFAULTLIB:winmm.lib user32.lib gdi32.lib || exit /b 1
out\menucheat_b_test.exe "%EXE%" "%~dp0out\mcb_save"
set RC=%ERRORLEVEL%
rmdir /s /q out\mcb_save
exit /b %RC%
