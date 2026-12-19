@echo off
setlocal
where cl >nul 2>&1 || call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" >nul
cd /d "%~dp0"
cl /nologo /LD /MT /EHsc /O2 /GS- /GR- /W4 /Brepro /DWIN32_LEAN_AND_MEAN /D_CRT_SECURE_NO_WARNINGS rr_mapper.c /Fe:rr_mapper.dll /link /DEBUG:NONE /Brepro /INCREMENTAL:NO /OPT:REF /OPT:ICF /MANIFEST:NO
if errorlevel 1 exit /b 1
python "..\..\scripts\strip_pe_debug.py" rr_mapper.dll
if errorlevel 1 exit /b 1
echo Built rr_mapper.dll
