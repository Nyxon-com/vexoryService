@echo off
rem launcher for the HitlerjoeV2 EOS emulator + current-game wrapper.
rem Re-applies the wrapper/proxy if Steam restored the original SDK, then
rem starts EACServer and ROB RUN.exe directly (no start_protected_game.exe).
setlocal EnableExtensions
set "PKG=%~dp0"
set "GAME=C:\Program Files (x86)\Steam\steamapps\common\Rob Run"
if not "%~1"=="" set "GAME=%~1"
set "PLUG=%GAME%\ROB RUN_Data\Plugins\x86_64"
set "SRV=%GAME%\EACEmulator"

if not exist "%PLUG%\EOSSDK-Win64-Shipping.dll" (
    echo [HJ] game SDK not found in "%GAME%"
    exit /b 1
)

taskkill /F /IM "EACServer.exe" >nul 2>&1
taskkill /F /IM "ROB RUN.exe" >nul 2>&1

rem original SDK backup and EACEmulator copy of the real SDK
if not exist "%PLUG%\EOSSDK-Win64-Shipping.real.dll" copy /y "%PLUG%\EOSSDK-Win64-Shipping.dll" "%PLUG%\EOSSDK-Win64-Shipping.real.dll" >nul
if not exist "%SRV%\EACServer.exe" (
    mkdir "%SRV%" >nul 2>&1
    copy /y "%PKG%eac-emulator\EACServer.exe" "%SRV%\EACServer.exe" >nul
)
if not exist "%SRV%\EOSSDK-Win64-Shipping.dll" copy /y "%PLUG%\EOSSDK-Win64-Shipping.real.dll" "%SRV%\EOSSDK-Win64-Shipping.dll" >nul

rem wrapper + proxy always re-applied (Steam updates overwrite the plugin DLL)
del /q "%GAME%\EOSSDK_HJ.dll" >nul 2>&1
copy /y "%PKG%wrap\EOSSDK-Win64-Shipping.dll" "%PLUG%\EOSSDK-Win64-Shipping.dll" >nul
copy /y "%PKG%eac-emulator\EOSSDK-Win64-Shipping.dll" "%PLUG%\EOSSDK_HJ.dll" >nul

if not exist "%GAME%\config.json" > "%GAME%\config.json" (
echo {"ip":"127.0.0.1","ports":{"tcp":7777,"http":7778},"logger":true,"local_identity":true}
)
if not exist "%SRV%\config.json" > "%SRV%\config.json" (
echo {"tcp":7777,"http":7778,"logging":true}
)
echo 4262460> "%GAME%\steam_appid.txt"

start "" /min "%SRV%\EACServer.exe"
rem wait for the emulator server to accept on 7777
powershell -NoProfile -Command "$d=(Get-Date).AddSeconds(15); while((Get-Date) -lt $d){ try { $c=New-Object Net.Sockets.TcpClient; $c.Connect('127.0.0.1',7777); $c.Dispose(); exit 0 } catch {}; Start-Sleep -Milliseconds 200 }; exit 1"
if errorlevel 1 (
    echo [HJ] EACServer did not open port 7777
    exit /b 1
)
start "" /D "%GAME%" "%GAME%\ROB RUN.exe"
exit /b 0
