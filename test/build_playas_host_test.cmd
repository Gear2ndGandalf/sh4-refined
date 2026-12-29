@echo off
rem v3.92 PASA: Play As in the whole mod source against a stand-in playas.dat and a stand-in dsound.dll (new and old Playable Eileen), all made here.
rem Reads sh4.exe (read only). The game is never started or touched.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
set D=out\pahost
if not exist out mkdir out
for %%d in (%D% %D%\new %D%\old) do if not exist %%d mkdir %%d
set EXE=sh4.exe
py -3 -I playas_me_scan.py || exit /b 1
cl /nologo /c /O1 /GS- /Zl /W3 playas_standin.c /Fo"%D%\standin.obj" || exit /b 1
link /nologo /DLL /NOENTRY /NODEFAULTLIB /BASE:0x20000000 /OUT:%D%\standin.dll %D%\standin.obj || exit /b 1
py -3 -I make_playas_standin.py %D%\standin.dll "%EXE%" %D% || exit /b 1
cl /nologo /LD /O2 /MT /W3 playas_fakepe.c /Fo"%D%\new\\" /Fe"%D%\new\dsound.dll" /link /NOLOGO || exit /b 1
cl /nologo /LD /O2 /MT /W3 /DOLD playas_fakepe.c /Fo"%D%\old\\" /Fe"%D%\old\dsound.dll" /link /NOLOGO || exit /b 1
cl /nologo /O2 /MT /W3 playas_host_test.c ..\src\interp.c /Fo"%D%\\" /Fe"%D%\playas_host_test.exe" /link /NOLOGO /BASE:0x30000000 /FIXED /DYNAMICBASE:NO /NODEFAULTLIB:winmm.lib user32.lib gdi32.lib || exit /b 1
%D%\playas_host_test.exe %D% "%EXE%"
