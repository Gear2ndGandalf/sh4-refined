@echo off
rem v3.91 MESH: builds and runs the native test of src\dark_mesh_sim.h (the finer copy of a room part) over the game's own rooms
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 dark_mesh_test.c /Fo"out\\" /Fe"out\dark_mesh_test.exe" || exit /b 1
out\dark_mesh_test.exe %*
