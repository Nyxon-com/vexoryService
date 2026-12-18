@echo off
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 exit /b 1
cd /d "%~dp0"
python gen_wrap_defs.py "%~dp0..\eac-emulator\EOSSDK-Win64-Shipping.dll" || exit /b 1
lib /nologo /machine:x64 /def:EOSSDK_HJ.def /out:EOSSDK_HJ.lib || exit /b 1
cl /nologo /c /O2 /W4 /EHsc /DUNICODE /D_UNICODE wrap.cpp || exit /b 1
link /nologo /DLL /MACHINE:X64 /DEF:wrapper.def /OUT:EOSSDK-Win64-Shipping.dll wrap.obj EOSSDK_HJ.lib || exit /b 1
echo BUILD_OK
