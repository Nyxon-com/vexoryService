@echo off
setlocal
cd /d "%~dp0"

if not exist "kd2.exe" (
    echo [ERROR] kd2.exe missing in "%CD%"
    exit /b 1
)
if not exist "kernel-mode.sys" (
    echo [ERROR] kernel-mode.sys missing in "%CD%"
    exit /b 1
)

rem Execution history in Prefetch is one of the artifacts EAC's kernel
rem driver reads before the game starts. Clear our mapper and loader entries
rem while we still have the elevated context.
del /q "%SystemRoot%\Prefetch\KD2*.pf" >nul 2>&1
del /q "%SystemRoot%\Prefetch\ROBRUNLOADER*.pf" >nul 2>&1

echo Loading kernel helper...
kd2.exe "kernel-mode.sys"
taskkill /F /IM kd2.exe >nul 2>&1
del /q "%SystemRoot%\Prefetch\KD2*.pf" >nul 2>&1
del /q "%SystemRoot%\Prefetch\ROBRUNLOADER*.pf" >nul 2>&1
del /q kd2.log "%TEMP%\kd2*.log" "%TEMP%\rr_*.log" >nul 2>&1
exit /b 0
