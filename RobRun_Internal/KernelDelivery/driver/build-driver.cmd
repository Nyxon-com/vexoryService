@echo off
setlocal
set WDK=C:\Program Files (x86)\Windows Kits\10
set VER=10.0.26100.0
set VCT=C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Tools\MSVC\14.44.35207
set PATH=%VCT%\bin\Hostx64\x64;%PATH%
cd /d "%~dp0"

cl /nologo /c /kernel /W4 /WX /Gy /GF /GR- /GS- /Zp8 /Od ^
   /I"%WDK%\Include\%VER%\km" ^
   /I"%WDK%\Include\%VER%\shared" ^
   /I"%VCT%\include" ^
   /I"%WDK%\Include\%VER%\ucrt" ^
   /D_WIN64 /D_AMD64_ /DAMD64 /DUNICODE /D_UNICODE /DNDEBUG ^
   /FoSmxRing.obj SmxRing.c
if errorlevel 1 goto :fail

link /nologo /driver /subsystem:native /entry:DriverEntry /machine:x64 ^
   /libpath:"%WDK%\Lib\%VER%\km\x64" ^
   /libpath:"%VCT%\lib\x64" ^
   /out:SmxRing.sys SmxRing.obj ntoskrnl.lib hal.lib wdm.lib
if errorlevel 1 goto :fail

echo Built SmxRing.sys
exit /b 0
:fail
echo Driver build failed.
exit /b 1
