@echo off
rem v3.95.0 TEXTS: the check of tools\gen_words_keys.py must stop at a new text on the screen (test\words_trace_test.py, on a copy).
cd /d "%~dp0"
if not exist out mkdir out
py -3 -I words_trace_test.py
