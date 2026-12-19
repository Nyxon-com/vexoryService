@echo off
setlocal
pushd "%~dp0" || exit /b 1

set "VCVARS="
for %%P in (
    "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat"
    "C:\Program Files\Microsoft Visual Studio\2022\Professional\VC\Auxiliary\Build\vcvars64.bat"
    "C:\Program Files\Microsoft Visual Studio\2022\Enterprise\VC\Auxiliary\Build\vcvars64.bat"
    "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
    "C:\Program Files\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
    "C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
) do if not defined VCVARS if exist "%%~P" set "VCVARS=%%~P"

if not defined VCVARS (
    echo [ERROR] Could not find vcvars64.bat
    popd
    exit /b 1
)

call "%VCVARS%" >nul
if errorlevel 1 (
    echo [ERROR] Failed to initialize MSVC x64 environment.
    popd
    exit /b 1
)

set "RR_GEN=Visual Studio 17 2022"
echo "%VCVARS%" | findstr /I /C:"Visual Studio\18" >nul && set "RR_GEN=Visual Studio 18 2026"

rem Reuse existing caches without deleting directories on configure failures.
if exist "build\CMakeCache.txt" (
    cmake -S . -B build
    if errorlevel 1 (
        echo [WARN] Build cache is stale; regenerating CMake metadata.
        del /q "build\CMakeCache.txt" >nul 2>&1
        if exist "build\CMakeFiles" rd /s /q "build\CMakeFiles" >nul 2>&1
        cmake -S . -B build -G "%RR_GEN%" -A x64
    )
) else (
    where ninja >nul 2>&1
    if errorlevel 1 (
        cmake -S . -B build -G "%RR_GEN%" -A x64
    ) else (
        cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
    )
)
if errorlevel 1 goto failed
cmake --build build --config Release
if errorlevel 1 goto failed
if not exist bin mkdir bin
if errorlevel 1 goto failed
set "RR_OUTPUT=build"
if exist "build\Release\RobRunInternal.dll" set "RR_OUTPUT=build\Release"
copy /y "%RR_OUTPUT%\RobRunInternal.dll" "bin\RobRunInternal.dll" >nul
if errorlevel 1 goto failed
copy /y "%RR_OUTPUT%\RobRunLoader.exe" "bin\RobRunLoader.exe" >nul
if errorlevel 1 goto failed
echo [OK] Updated bin\RobRunInternal.dll and bin\RobRunLoader.exe
rem Refresh the staged tools folder (injector + payload + mapper) so it never
rem drifts behind the last build. rr_mapper.dll ships only some builds.
if not exist tools mkdir tools
copy /y "%RR_OUTPUT%\RobRunInternal.dll" "tools\RobRunInternal.dll" >nul
if errorlevel 1 goto failed
copy /y "%RR_OUTPUT%\RobRunLoader.exe" "tools\RobRunLoader.exe" >nul
if errorlevel 1 goto failed
if exist "%RR_OUTPUT%\rr_mapper.dll" copy /y "%RR_OUTPUT%\rr_mapper.dll" "tools\rr_mapper.dll" >nul
if not exist "%RR_OUTPUT%\rr_mapper.dll" if exist "KernelDelivery\mapper\rr_mapper.dll" copy /y "KernelDelivery\mapper\rr_mapper.dll" "tools\rr_mapper.dll" >nul
if exist "build-protected\Release" (
    if exist "KernelDelivery\mapper\rr_mapper.dll" copy /y "KernelDelivery\mapper\rr_mapper.dll" "build-protected\Release\rr_mapper.dll" >nul
)
if exist "friend\tools" (
    copy /y "%RR_OUTPUT%\RobRunInternal.dll" "friend\tools\RobRunInternal.dll" >nul
    copy /y "%RR_OUTPUT%\RobRunLoader.exe" "friend\tools\RobRunLoader.exe" >nul
    if exist "KernelDelivery\mapper\rr_mapper.dll" copy /y "KernelDelivery\mapper\rr_mapper.dll" "friend\tools\rr_mapper.dll" >nul
    if exist "KernelDelivery\WmPort\kernel-mode.sys" copy /y "KernelDelivery\WmPort\kernel-mode.sys" "friend\KernelDelivery\WmPort\kernel-mode.sys" >nul
)
echo [OK] Updated tools\ and friend\ bundle
popd
exit /b 0

:failed
echo [ERROR] Build failed; see the diagnostics above.
popd
exit /b 1
