@echo off
rem v3.82 FX: builds and runs the native test of the Effects preview's page list (src\fxpage_sim.h) and the lens preview's
rem pure maths (src\pvlens_sim.h), x86 /O2 /W3 as build.cmd. With the shipped stock set's .cold file found, its victim's box too.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 fx382_test.c /Fo"out\\" /Fe"out\fx382_test.exe" || exit /b 1
set PVCOLD=..\package\staging\github_release\sh4-refined\Install\SH4Refined_preview_stock.cold
if not exist %PVCOLD% set PVCOLD=..\staging\github_release\sh4-refined\Install\SH4Refined_preview_stock.cold
if not exist %PVCOLD% set PVCOLD=..\staging\v3691\stock_preview\new\SH4Refined_preview_stock.cold
if not exist %PVCOLD% set PVCOLD=..\..\..\v3691\stock_preview\new\SH4Refined_preview_stock.cold
if exist %PVCOLD% (out\fx382_test.exe %PVCOLD%) else (out\fx382_test.exe)
