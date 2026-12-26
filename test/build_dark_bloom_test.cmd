@echo off
rem v3.91 GLOW: Bloom in Pitch Black (test\dark_bloom_test.c)
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 dark_bloom_test.c /Fo"out\\" /Fe"out\dark_bloom_test.exe" || exit /b 1
out\dark_bloom_test.exe
