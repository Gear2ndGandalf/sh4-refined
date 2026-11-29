@echo off
rem v3.62 HY362: builds and runs the native test of src\hbody_sim.h (Henry's first-person body in Room 302: the contract's
rem layouts, the host, the rows, the eye values, the pivot against Playable Eileen's FpPivot, the strides, show / hide, the near
rem plane, the end and tick plans, the head fold) and test\hbody_sim_test.c, x86 /O2 as build.cmd.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 hbody_sim_test.c /Fo"out\\" /Fe"out\hbody_sim_test.exe" || exit /b 1
out\hbody_sim_test.exe
