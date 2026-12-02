@echo off
rem v3.68 B CU368: builds and runs the native test of the user content layer (test\custom_sim_test.c over src\custom_sim.h and src\wideart_sim.h: the packs' order, load_order.txt, file names, the lookup order of one key's files, the re-read's signature, the Wide Art geometry and modes, 2x, the RGBA swap, the limits, the dump template), x86 /O2 as build.cmd.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 custom_sim_test.c /Fo"out\\" /Fe"out\custom_sim_test.exe" || exit /b 1
out\custom_sim_test.exe
