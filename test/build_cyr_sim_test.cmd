@echo off
rem v4.2.0 CYR: native test of src\cyr_sim.h and the Cyrillic side of src\words_sim.h, x86 /O2 as build.cmd. words_sim_410.h = the header of 4.1.0: a file
rem without Cyrillic letters must give byte for byte its table. Argument 1 (may be left out): a real Russian refined.txt, read only, for a report.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
py -3 -I make_fake_words.py out\words_fake_c.txt || exit /b 1
cl /nologo /O2 /MT /W3 /I ..\src cyr_sim_test.c cyr_sim_old.c /Fo"out\\" /Fe"out\cyr_sim_test.exe" || exit /b 1
if "%~1"=="" (out\cyr_sim_test.exe out\words_fake_c.txt) else (out\cyr_sim_test.exe out\words_fake_c.txt "%~1")
