@echo off
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 exit /b %errorlevel%
cd /d "C:\Users\space\Documents\lo\RobRunInternal\build\loader-tests"
cl /nologo /std:c++20 /MT /EHsc /W4 /WX /permissive- /DWIN32_LEAN_AND_MEAN /DNOMINMAX /utf-8 /Fe:RRLoaderIntegrationTests-audit.exe /Fo:loader_integration_tests-audit.obj "..\..\tests\loader_integration_tests.cpp"
if errorlevel 1 exit /b %errorlevel%
cl /nologo /std:c++20 /MT /EHsc /W4 /WX /permissive- /DWIN32_LEAN_AND_MEAN /DNOMINMAX /utf-8 /LD /Fe:RRLoaderTestPayload-audit.dll /Fo:loader_test_payload-audit.obj "..\..\tests\loader_test_payload.cpp"
exit /b %errorlevel%
