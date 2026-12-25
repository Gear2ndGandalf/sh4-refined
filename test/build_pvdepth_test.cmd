@echo off
rem v3.86 PV: builds and runs the preview's depth layer test (test\pvdepth_sim_test.c over src\pvdepth_sim.h), x86 /O2 as build.cmd.
rem The shipped set (picture + .depth) is checked when it is found: the package's Install folder, the sandbox's, the stock preview's.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 pvdepth_sim_test.c /Fo"out\\" /Fe"out\pvdepth_sim_test.exe" || exit /b 1
set PVSET=..\package\staging\github_release\sh4-refined\Install\SH4Refined_preview_stock
if not exist %PVSET%.depth set PVSET=..\staging\github_release\sh4-refined\Install\SH4Refined_preview_stock
if not exist %PVSET%.depth set PVSET=..\staging\v386\stock_preview\SH4Refined_preview_stock
if exist %PVSET%.depth (out\pvdepth_sim_test.exe %PVSET%.dds %PVSET%.depth) else (out\pvdepth_sim_test.exe)
