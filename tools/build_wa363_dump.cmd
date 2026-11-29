@echo off
rem v3.63 WA363: builds tools\out_wa363\wa363_dump.exe (tools\wa363_dump.c over src\wideart_sim.h) for tools\wa363_mockup.py.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out_wa363 mkdir out_wa363
cl /nologo /O2 /MT /W3 wa363_dump.c /Fo"out_wa363\\" /Fe"out_wa363\wa363_dump.exe" || exit /b 1
