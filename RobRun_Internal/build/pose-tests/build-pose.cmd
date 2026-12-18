@echo off
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 exit /b 1
cl /nologo /std:c++20 /W4 /WX /EHsc /permissive- /DWIN32_LEAN_AND_MEAN /DNOMINMAX /D_CRT_SECURE_NO_WARNINGS /MT /Isrc tests\entity_pose_tests.cpp src\entity_pose.cpp /Fobuild\pose-tests\ /Febuild\pose-tests\pose-review.exe /link user32.lib
if errorlevel 1 exit /b 1
build\pose-tests\pose-review.exe
