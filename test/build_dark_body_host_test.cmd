@echo off
rem v3.91 BODY: builds and runs the native test of src\dark_body.inc: the game's own figure draw with our calls (test\dark_body_host_test.c)
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 dark_body_host_test.c /Fo"out\\" /Fe"out\dark_body_host_test.exe" /link /MAP:out\dark_body_host_test.map /BASE:0x10000 /FIXED /DYNAMICBASE:NO /NXCOMPAT:NO || exit /b 1
out\dark_body_host_test.exe %*
