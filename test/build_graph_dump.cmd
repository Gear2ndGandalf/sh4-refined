@echo off
rem GRAPH 378: builds the text dump of src\graph_sim.h's geometry for the real default tables (test\graph_dump.c);
rem tools\render_graph.py draws it. Usage: build_graph_dump.cmd [out.txt [textScale]]  (default: test\out\graph_dump.txt, scale 1)
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 graph_dump.c /Fo"out\\" /Fe"out\graph_dump.exe" || exit /b 1
if "%~1"=="" (out\graph_dump.exe 1 > out\graph_dump.txt) else (out\graph_dump.exe %2 > "%~1")
if errorlevel 1 exit /b 1
echo graph_dump built, dump written
