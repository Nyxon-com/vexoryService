@echo off
rem robrun_eac_emu/tools/launch_unwrapped.bat
rem
rem Real EAC user-mode handshake, then EAC service + bootstrapper stopped.
rem Wrapper around launch_usermode.ps1 (kept under the old name so existing
rem shortcuts keep working).
setlocal
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0launch_usermode.ps1" %*
set "RC=%ERRORLEVEL%"
if not "%RC%"=="0" (
    echo [robrun] launcher failed with exit code %RC%.
    if /i not "%ROBRUN_NONINTERACTIVE%"=="1" pause
)
exit /b %RC%
