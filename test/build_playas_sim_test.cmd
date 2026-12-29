@echo off
rem v3.92 PASA: the pure half of Play As (src\playas_sim.h) against a stand-in playas.dat made here from test\playas_standin.c, and damaged copies of it.
rem Reads sh4.exe (read only: stock bytes, the exe check). The real playas.dat is private: never here.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
if not exist out\pasim mkdir out\pasim
set EXE=sh4.exe
cl /nologo /c /O1 /GS- /Zl /W3 playas_standin.c /Fo"out\pasim\standin.obj" || exit /b 1
link /nologo /DLL /NOENTRY /NODEFAULTLIB /BASE:0x20000000 /OUT:out\pasim\standin.dll out\pasim\standin.obj || exit /b 1
py -3 -I make_playas_standin.py out\pasim\standin.dll "%EXE%" out\pasim || exit /b 1
cl /nologo /O2 /MT /W3 playas_sim_test.c /Fo"out\pasim\\" /Fe"out\playas_sim_test.exe" || exit /b 1
out\playas_sim_test.exe out\pasim "%EXE%"
