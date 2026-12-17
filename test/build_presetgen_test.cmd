@echo off
rem v3.78 PG378: builds and runs test\presetgen_test.c (the four randomizer presets: generated here from the real headers, checked byte for byte against staging\v378\presets\ and parsed back through the real preset parser). x86 /O2 /W3 as build.cmd.
rem Other uses (not part of the suite): out\presetgen_test.exe <dir> writes the four files; out\presetgen_test.exe <dir> <vectors.json> also writes cm\drop_vectors.json.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 presetgen_test.c /Fo"out\\presetgen_" /Fe"out\presetgen_test.exe" || exit /b 1
out\presetgen_test.exe
