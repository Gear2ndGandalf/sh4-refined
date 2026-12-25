@echo off
rem v3.86 U3: builds and runs the native tests of src\hudplus_sim.h (test\hudplus_test.c), x86 /O2 as build.cmd: once over a recorder of the
rem Hst* calls (geometry against Playable Eileen's formulas), once over the real src\hudstyle_sim.h (vertices, clip, NaN, budget, pixels).
rem Then builds test\out\hudplus_dump.exe (the pictures: tools\hudplus_render.py).
rem HPL_INC = another folder to take hudstyle_api.h, hudstyle_sim.h and hudset_fwd.h from while they are not in src.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
set INC=/I..\src
if not "%HPL_INC%"=="" set INC=/I..\src /I"%HPL_INC%"
if not "%1"=="dump" (
cl /nologo /O2 /MT /W3 %INC% /DHPL_REC hudplus_test.c /Fo"out\\hudplus_rec.obj" /Fe"out\hudplus_rec_test.exe" || exit /b 1
cl /nologo /O2 /MT /W3 %INC% hudplus_test.c /Fo"out\\hudplus_test.obj" /Fe"out\hudplus_test.exe" || exit /b 1
)
cl /nologo /O2 /MT /W3 %INC% hudplus_dump.c /Fo"out\\" /Fe"out\hudplus_dump.exe" || exit /b 1
if "%1"=="dump" exit /b 0
out\hudplus_rec_test.exe || exit /b 1
out\hudplus_test.exe
