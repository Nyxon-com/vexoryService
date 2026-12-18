@echo off
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" >nul
cd /d "%~dp0"
cl /nologo /O2 /W4 /EHsc /DUNICODE /D_UNICODE eac_stub.cpp /link /SUBSYSTEM:WINDOWS user32.lib /OUT:eac_stub.exe
