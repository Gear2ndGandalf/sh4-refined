@echo off
rem v4.8.0 HDPIC: the round trip of tools\hdpics_pack.py (needs Python 3.10 with numpy and Pillow), read by the C rules of src\hdpics_sim.h too.
setlocal
cd /d "%~dp0"
call "%~dp0build_hdpics_sim_test.cmd" || exit /b 1
py -3.10 -B hdpics_pack_test.py
