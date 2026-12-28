@echo off
rem v3.97.0 OPTIONS: builds and runs test\peopt_test.c (src\peopt.inc: Playable Eileen's settings on Gameplay ^> Player and its page), x86 /O2 as build.cmd.
rem   (/OPT:NOICF: the dump tells the rows' thunks apart)   set PEO_SRC=DIR   another src folder; GOLD: build_peopt_test.cmd gold DIR FILE   the dump of v3.96.0's source (test\data\peo_pages_v3960.txt)
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
if "%PEO_SRC%"=="" set PEO_SRC=../src
if "%~1"=="gold" set PEO_SRC=%~2
if "%PEO_OUT%"=="" set PEO_OUT=peopt
set PEO_INC=out\%PEO_OUT%_inc.h
if "%~1"=="gold" set PEO_INC=
py -3 peopt_slice.py "%PEO_SRC%" "out\%PEO_OUT%_slice.h" %PEO_INC% || exit /b 1
if "%~1"=="gold" (
    cl /nologo /O2 /MT /W3 /I"%PEO_SRC%" /DPEO_SLICE="\"out/%PEO_OUT%_slice.h\"" peopt_test.c /Fo"out\\%PEO_OUT%.obj" /Fe"out\%PEO_OUT%_gold.exe" /link /OPT:NOICF || exit /b 1
    out\%PEO_OUT%_gold.exe --dump "%~3"
    exit /b
)
cl /nologo /O2 /MT /W3 /I"%PEO_SRC%" /DPEO_SRC_DIR="\"%PEO_SRC%\"" /DPEO_SLICE="\"out/%PEO_OUT%_slice.h\"" peopt_test.c /Fo"out\\%PEO_OUT%.obj" /Fe"out\%PEO_OUT%_test.exe" /link /OPT:NOICF || exit /b 1
out\%PEO_OUT%_test.exe
