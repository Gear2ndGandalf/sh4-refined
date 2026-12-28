@echo off
rem v3.95.1 WALL2: builds and runs the native test of src\walls_fig.inc: the game's own draw of the red walls of 2:C with our calls in it (test\walls_fig_host_test.c)
rem walls_fig_host_test.exe still <file.ppm> <case> ... paints pictures. The figures' draw call stub is taken out of src\screenfx.inc as it is.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
powershell -NoProfile -Command "$s = [IO.File]::ReadAllText('..\src\screenfx.inc'); $i = $s.IndexOf('static __declspec(naked) void hkGvDip(void)'); $j = $s.IndexOf('// the game''s render / stage states as captured', $i); [IO.File]::WriteAllText('out\gvdip.inc', $s.Substring($i, $j - $i))" || exit /b 1
cl /nologo /O2 /MT /W3 /wd4748 walls_fig_host_test.c /Fo"out\\" /Fe"out\walls_fig_host_test.exe" /link /MAP:out\walls_fig_host_test.map /BASE:0x10000 /FIXED /DYNAMICBASE:NO /NXCOMPAT:NO || exit /b 1
out\walls_fig_host_test.exe %*
