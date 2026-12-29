@echo off
rem v3.106.0 SFX: builds and runs test\sndrand_test.c. Arguments: the clean exe (default: the decompilation's orig\sh4.exe, read only),
rem the cheat table's own groups (default: test\sndrand_table.txt, made by test\sndrand_table.py).
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
set EXE=%~1
if "%EXE%"=="" set EXE=sh4.exe
set TAB=%~2
if "%TAB%"=="" set TAB=sndrand_table.txt
cl /nologo /O2 /MT /W3 sndrand_test.c /Fo"out\\" /Fe"out\sndrand_test.exe" || exit /b 1
out\sndrand_test.exe "%EXE%" "%TAB%"
