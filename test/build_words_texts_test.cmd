@echo off
rem v3.95.0 TEXTS: builds and runs the native test of the texts that are put together (src\words_sim.h WdMake), x86 /O2 as build.cmd.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
py -3 -I make_fake_words.py out\words_fake_t.txt || exit /b 1
cl /nologo /O2 /MT /W3 words_texts_test.c /Fo"out\\" /Fe"out\words_texts_test.exe" || exit /b 1
out\words_texts_test.exe out\words_fake_t.txt
