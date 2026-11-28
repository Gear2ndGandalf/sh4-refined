@echo off
rem v3.60 FQ360: builds and runs the native test of src\fq_sim.h (the end-of-session filter gate, the special filters'
rem strength floor and its row arrows, Item Shine's see-through marks) and test\fq_sim_test.c, x86 /O2 as build.cmd.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 fq_sim_test.c /Fo"out\\" /Fe"out\fq_sim_test.exe" || exit /b 1
out\fq_sim_test.exe
