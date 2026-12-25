@echo off
rem v3.86 PV: src\pvfog.inc itself on a stand-in Direct3D 8 device (test\pvfog_test.c): no GPU, no window, no game.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
py -3 -I pvfog_slice.py out\pvfog_slice.h || exit /b 1
cl /nologo /O2 /MT /W3 pvfog_test.c /Fo"out\\" /Fe"out\pvfog_test.exe" || exit /b 1
set PVSET=..\package\staging\github_release\sh4-refined\Install\SH4Refined_preview_stock
if not exist %PVSET%.depth set PVSET=..\staging\github_release\sh4-refined\Install\SH4Refined_preview_stock
if not exist %PVSET%.depth set PVSET=..\staging\v386\stock_preview\SH4Refined_preview_stock
if not exist %PVSET%.depth (echo pvfog_test: the shipped picture set with its .depth was not found & exit /b 1)
out\pvfog_test.exe %PVSET% out || exit /b 1
