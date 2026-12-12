@echo off
rem v3.75 E2-01: builds and runs the native test of SvVeinsDraw's mid-layer flush (test\svvflush_test.c over the draw
rem part of src\svveins.inc, extracted into out\svv_draw_extract.inc: SvvDrawIUP_t .. #undef SVV_R), x86 /O2 as build.cmd.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
py -3 -I -c "t=open(r'..\src\svveins.inc',encoding='latin-1').read();a=t.index('typedef HRESULT(STDMETHODCALLTYPE *SvvDrawIUP_t)');b=t.index('#undef SVV_R',a);open(r'out\svv_draw_extract.inc','w',encoding='latin-1',newline='').write(t[a:b])" || exit /b 1
cl /nologo /O2 /MT /W3 svvflush_test.c /Fo"out\\" /Fe"out\svvflush_test.exe" || exit /b 1
out\svvflush_test.exe
