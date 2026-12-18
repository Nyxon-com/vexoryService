@echo off
pushd "%~dp0.." || exit /b 1
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 exit /b 1
cmake -S . -B build -DRR_BUILD_TESTS=ON
if errorlevel 1 exit /b 1
cmake --build build --config Release
set "RR_BUILD_RESULT=%errorlevel%"
popd
exit /b %RR_BUILD_RESULT%
