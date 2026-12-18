@echo off
setlocal
set WDKBIN=C:\Program Files (x86)\Windows Kits\10\bin\10.0.26100.0\x64
set PATH=%WDKBIN%;%PATH%
cd /d "%~dp0driver"

net session >nul 2>&1
if errorlevel 1 (
    echo Run this from an elevated Command Prompt - admin required.
    exit /b 1
)

call build-driver.cmd
if errorlevel 1 exit /b 1

echo.
echo Creating a local test-signing certificate...
powershell -NoProfile -Command ^
  "$c = New-SelfSignedCertificate -Type CodeSigning -Subject 'CN=Bench SmxRing' -KeyExportPolicy Exportable -CertStoreLocation 'Cert:\LocalMachine\My';" ^
  "$p = ConvertTo-SecureString -String 'bench' -Force -AsPlainText;" ^
  "Export-PfxCertificate -Cert $c.PSPath -FilePath '%~dp0driver\SmxRing.pfx' -Password $p | Out-Null;" ^
  "Export-Certificate -Cert $c.PSPath -FilePath '%~dp0driver\SmxRing.cer' | Out-Null"
if errorlevel 1 (
    echo Certificate creation failed.
    exit /b 1
)

echo Signing SmxRing.sys...
signtool sign /f "%~dp0driver\SmxRing.pfx" /p bench /fd sha256 SmxRing.sys
if errorlevel 1 (
    echo Signing failed.
    exit /b 1
)

echo Enabling test signing...
bcdedit /set testsigning on

echo Installing service...
sc delete SmxRing >nul 2>&1
sc create SmxRing type= kernel binPath= "%~dp0driver\SmxRing.sys"
sc start SmxRing
sc query SmxRing

echo.
echo Done. REBOOT NOW so test signing takes effect.
echo After reboot: sc start SmxRing, then run RobRunLoader --protected and pick [1].
exit /b 0
