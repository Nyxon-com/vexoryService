@echo off
setlocal
rem Steam owns the protected startup sequence and authentication session.
tasklist /FI "IMAGENAME eq ROB RUN.exe" /NH 2>nul | find /I "ROB RUN.exe" >nul
if not errorlevel 1 (
    echo ROB RUN is already running.
    exit /b 0
)
start "" "steam://rungameid/4262460"
if errorlevel 1 (
    echo [ERROR] Windows could not open Steam. Start ROB RUN from the Steam library.
    exit /b 1
)
exit /b 0
