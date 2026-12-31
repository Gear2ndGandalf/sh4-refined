@echo off
rem v3.119.0 SND3119: builds and runs test\sndnow_test.c: the game's own Play2D / Play3D / SetVolumePan / SetVolume3D / PlayMusic (stock exe) with Refined's hooks: a change of Night Mode, Voice Volume, Stereo Width, Room Reverb while sounds play; Off = the game's own volume. A silent stand-in sound device: nothing is heard.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
py -3 -B sndnow_cut.py || exit /b 1
cl /nologo /O2 /MT /W3 sndnow_test.c /Fo"out\\" /Fe"out\sndnow_test.exe" /link /NOLOGO /BASE:0x30000000 /FIXED /DYNAMICBASE:NO user32.lib || exit /b 1
out\sndnow_test.exe %*
