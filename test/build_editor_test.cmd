@echo off
rem v3.111.0 EDITOR E3: builds and runs the native test of src\editor_sim.h and src\editor.inc (test\editor_test.c), x86 /O2 as build.cmd, linked so that its block covers the game addresses from 0x41E9C0 on. Usage: build_editor_test.cmd [stock sh4.exe]
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 /wd4748 editor_test.c /Fo"out\\" /Fe"out\editor_test.exe" /link /BASE:0x350000 /FIXED /DYNAMICBASE:NO /NXCOMPAT:NO || exit /b 1
out\editor_test.exe %1
