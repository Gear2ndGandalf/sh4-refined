@echo off
rem v3.95.0 FIT: builds and runs the native test of src\wordfit_sim.h / wordfit.inc (longer translated words fit the Options and the pause menu), x86 /O2 as build.cmd.
rem With the game's data\fontdata_kr.bin (read only) the widths are the game's own; without it a flat font.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 words_fit_test.c /Fo"out\\" /Fe"out\words_fit_test.exe" || exit /b 1
py -3 -I ..\tools\words_render.py --spec out\fit_pages.txt || exit /b 1
py -3 -I make_fake_words.py out\fit_fake.txt || exit /b 1
set KR=%~1
if "%KR%"=="" set KR=fontdata_kr.bin
out\words_fit_test.exe out\fit_pages.txt out\fit_fake.txt "%KR%"
