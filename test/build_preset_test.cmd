@echo off
rem v3.73.0 U4: builds and runs the native test of the presets' pure rules (test\preset_sim_test.c over src\preset_sim.h): once over a fixture key table, once over the generated src\preset_keys.h (-DPS_GEN). x86 /O2 /W3 as build.cmd. The last line is the generated-table run's.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 preset_sim_test.c /Fo"out\\preset_fix_" /Fe"out\preset_sim_fix.exe" || exit /b 1
out\preset_sim_fix.exe || exit /b 1
cl /nologo /O2 /MT /W3 /DPS_GEN preset_sim_test.c /Fo"out\\preset_gen_" /Fe"out\preset_sim_test.exe" || exit /b 1
out\preset_sim_test.exe || exit /b 1
