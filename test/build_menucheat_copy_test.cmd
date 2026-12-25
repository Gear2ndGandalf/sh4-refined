@echo off
rem v3.87 M4: McSaveCopyOnce (src\menucheat_copy.inc) on real files in test\out\mccopy (made and removed here), six game starts.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /O2 /MT /W3 /D_CRT_SECURE_NO_WARNINGS menucheat_copy_test.c /Fo"out\\" /Fe"out\menucheat_copy_test.exe" || exit /b 1
if exist out\mccopy rmdir /s /q out\mccopy
mkdir out\mccopy\save
set BAD=0
for %%c in (a b c d e f) do out\menucheat_copy_test.exe "%~dp0out\mccopy" %%c || set BAD=1
rmdir /s /q out\mccopy
exit /b %BAD%
