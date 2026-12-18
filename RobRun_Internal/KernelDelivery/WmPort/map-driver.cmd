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

echo Loading kernel helper...
kd2.exe "kernel-mode.sys"
taskkill /F /IM kd2.exe >nul 2>&1
del /q kd2.log "%TEMP%\kd2*.log" >nul 2>&1
exit /b 0
