@echo off
rem v3.97.0 ROWS: builds and runs the test of src\perows.inc, perows_sim.h and the rows of the tab Eileen (test\perows_test.c over the whole mod source, against
rem the stand-in test\perows_dsound.c for Playable Eileen's dll). SRCDIR=<dir>: another src folder (the mutations).
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
if not exist out\perows mkdir out\perows
if not exist out\perows\old mkdir out\perows\old
if not exist out\perows\new mkdir out\perows\new
if not exist out\perows\v160 mkdir out\perows\v160
if not exist out\perows\v163 mkdir out\perows\v163
if "%SRCDIR%"=="" set SRCDIR=..\src
py -3 -I perows_table.py data\perows_table.txt out\perows_table.h || exit /b 1
py -3 -I perows_table.py data\perows_table_158.txt out\perows_table_158.h 46 || exit /b 1
py -3 -I perows_table.py data\perows_table_158.txt out\perows_table_160.h 46 502,503,504 || exit /b 1
py -3 -I perows_table.py data\perows_table_163.txt out\perows_table_163.h 44 || exit /b 1
cl /nologo /LD /O2 /MT /W3 perows_dsound.c /Fo"out\perows\\" /Fe"out\perows\dsound.dll" /link /NOLOGO || exit /b 1
cl /nologo /LD /O2 /MT /W3 /DOLD perows_dsound.c /Fo"out\perows\old\\" /Fe"out\perows\old\dsound.dll" /link /NOLOGO || exit /b 1
cl /nologo /LD /O2 /MT /W3 /DNEW158 perows_dsound.c /Fo"out\perows\new\\" /Fe"out\perows\new\dsound.dll" /link /NOLOGO || exit /b 1
cl /nologo /LD /O2 /MT /W3 /DNEW160 perows_dsound.c /Fo"out\perows\v160\\" /Fe"out\perows\v160\dsound.dll" /link /NOLOGO || exit /b 1
cl /nologo /LD /O2 /MT /W3 /DNEW163 perows_dsound.c /Fo"out\perows\v163\\" /Fe"out\perows\v163\dsound.dll" /link /NOLOGO || exit /b 1
cl /nologo /O2 /MT /W3 /DSRC=\"%SRCDIR:\=/%/sh4windowmod.c\" perows_test.c %SRCDIR%\interp.c /Fo"out\perows\\" /Fe"out\perows_test.exe" /link /NOLOGO /BASE:0x30000000 /FIXED /DYNAMICBASE:NO /NODEFAULTLIB:winmm.lib user32.lib gdi32.lib || exit /b 1
out\perows_test.exe
