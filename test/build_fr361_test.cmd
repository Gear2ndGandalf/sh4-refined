@echo off
rem v3.61 FR361: builds and runs the native test of src\cutrate_sim.h (the lead-in across a cut: CrLeadBlock / CrLeadK), src\t60final_sim.h (the stairs height smoother's gain) and src\subtype_sim.h (the Typewriter's pace), test\fr361_test.c, x86 /O2 as build.cmd.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 fr361_test.c /Fo"out\\" /Fe"out\fr361_test.exe" || exit /b 1
out\fr361_test.exe
