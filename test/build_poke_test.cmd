@echo off
rem v3.70 P1 PK370: builds and runs the native test of the Texture Poke receiver's pure rules (test\poke_test.c over src\poke_sim.h and src\texpack_core.h), x86 /O2 as build.cmd.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 poke_test.c /Fo"out\\" /Fe"out\poke_test.exe" || exit /b 1
out\poke_test.exe
