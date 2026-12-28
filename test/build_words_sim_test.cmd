@echo off
rem v3.95.0 KEYS: the frozen keys' gate (tools\gen_words_keys.py --check: a lost, doubled or renamed key, or stale
rem outputs, stops here), then the native test of src\words_sim.h with a made "fake language", x86 /O2 as build.cmd.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
py -3 -I ..\tools\gen_words_keys.py --check || exit /b 1
py -3 -I make_fake_words.py out\words_fake.txt || exit /b 1
cl /nologo /O2 /MT /W3 words_sim_test.c /Fo"out\\" /Fe"out\words_sim_test.exe" || exit /b 1
out\words_sim_test.exe out\words_fake.txt
