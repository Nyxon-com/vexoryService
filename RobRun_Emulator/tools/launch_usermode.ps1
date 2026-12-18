# robrun_eac_emu/tools/launch_usermode.ps1
#
# Launches ROB RUN through the real EAC bootstrapper so the real EAC user-mode
# client performs the backend handshake (the fake responder in version.dll can
# never satisfy the live server: E-0503). As soon as the anti-cheat session is
# initialised in Player.log, the EAC user-mode service is stopped and the
# bootstrapper is closed. No EasyAntiCheat_EOS process stays resident.
#
# The game keeps its authenticated session (verified: joins a battle and stays
# connected) because the in-game user-mode client already owns the channel.
# The kernel driver (EasyAntiCheat_EOSSys) is left in Stop Pending until the
# game exits; external process injection is still blocked by it.

[CmdletBinding()]
param(
    [string]$GameDir = "",
    [int]$InitTimeoutSec = 60,
    [switch]$KeepBootstrapper
)

$ErrorActionPreference = 'Stop'
$SteamAppId = '4262460'
$PlayerLog = Join-Path $env:USERPROFILE 'AppData\LocalLow\Kefir\ROB RUN\Player.log'

function Resolve-GameDir {
    param([string]$Hint)
    $cands = New-Object System.Collections.Generic.List[string]
    if ($Hint) { $cands.Add($Hint) }
    $steam = $null
    try { $steam = (Get-ItemProperty 'HKCU:\Software\Valve\Steam' -ErrorAction Stop).SteamPath } catch {}
    if (-not $steam) {
        try { $steam = (Get-ItemProperty 'HKLM:\SOFTWARE\WOW6432Node\Valve\Steam' -ErrorAction Stop).InstallPath } catch {}
    }
    $roots = @()
    if ($steam) { $roots += ($steam -replace '/', '\') }
    $roots += 'C:\Program Files (x86)\Steam'
    $roots = @($roots | Select-Object -Unique)
    foreach ($root in $roots) {
        $lf = Join-Path $root 'steamapps\libraryfolders.vdf'
        if (Test-Path $lf) {
            foreach ($line in Get-Content $lf -ErrorAction SilentlyContinue) {
                if ($line -match '"path"\s+"([^"]+)"') {
                    $lib = $Matches[1] -replace '\\\\', '\'
                    if ($lib -and -not ($roots -contains $lib)) { $roots += $lib }
                }
            }
        }
    }
    foreach ($root in $roots) { $cands.Add((Join-Path $root 'steamapps\common\Rob Run')) }
    foreach ($c in $cands) {
        if ($c -and (Test-Path (Join-Path $c 'ROB RUN.exe')) -and (Test-Path (Join-Path $c 'start_protected_game.exe'))) {
            return (Resolve-Path $c).Path
        }
    }
    return $null
}

function Ensure-Steam {
    $steamExe = $null
    try {
        $sp = (Get-ItemProperty 'HKCU:\Software\Valve\Steam' -ErrorAction Stop).SteamPath
        if ($sp) { $steamExe = Join-Path ($sp -replace '/', '\') 'steam.exe' }
    } catch {}
    if (-not $steamExe -or -not (Test-Path $steamExe)) { $steamExe = 'C:\Program Files (x86)\Steam\steam.exe' }
    $ap = 'HKCU:\Software\Valve\Steam\ActiveProcess'
    for ($i = 0; $i -lt 30; $i++) {
        $p = 0; $u = 0
        try {
            $v = Get-ItemProperty $ap -ErrorAction Stop
            if ($null -ne $v.pid) { $p = [int64]$v.pid }
            if ($null -ne $v.ActiveUser) { $u = [int64]$v.ActiveUser }
        } catch {}
        if ($p -ne 0 -and $u -ne 0) { return }
        if ($i -eq 0) {
            $proc = Get-Process -Name steam -ErrorAction SilentlyContinue
            if (-not $proc -and (Test-Path $steamExe)) { Start-Process -FilePath $steamExe -ArgumentList '-silent' | Out-Null }
            Write-Host '[robrun] waiting for Steam client login...'
        }
        Start-Sleep -Seconds 1
    }
    throw 'Steam client is not running or not logged in (ActiveProcess pid/ActiveUser unavailable).'
}

function Stop-EacService {
    & sc.exe stop EasyAntiCheat_EOS *> $null
    for ($i = 0; $i -lt 25; $i++) {
        Start-Sleep -Milliseconds 200
        $q = (& sc.exe query EasyAntiCheat_EOS 2>$null | Out-String)
        if ($q -match 'STOPPED') { return $true }
    }
    return $false
}

try {
    $gd = Resolve-GameDir $GameDir
    if (-not $gd) { throw 'Could not locate "Rob Run" (ROB RUN.exe + start_protected_game.exe). Pass -GameDir "<path>".' }
    Write-Host "[robrun] game dir: $gd"

    if (Get-Process -Name 'ROB RUN' -ErrorAction SilentlyContinue) {
        throw 'ROB RUN.exe is already running. Close it and run this launcher again.'
    }

    Ensure-Steam

    # The fake EAC responder (version.dll / emu_config.ini) must not be loaded
    # together with the real EAC user-mode client: it stubs the very channel
    # the real client needs. Move it out of the way (reversible).
    $ts = Get-Date -Format 'yyyyMMdd-HHmmss'
    foreach ($name in @('version.dll', 'emu_config.ini')) {
        $p = Join-Path $gd $name
        if (Test-Path -LiteralPath $p) {
            $bak = "$p.eac-emu-bak-$ts"
            Move-Item -LiteralPath $p -Destination $bak -Force
            Write-Host "[robrun] moved emulator file out of the way: $name -> $(Split-Path $bak -Leaf)"
        }
    }

    $appidPath = Join-Path $gd 'steam_appid.txt'
    $currentAppId = ''
    if (Test-Path -LiteralPath $appidPath) {
        $currentAppId = (Get-Content -LiteralPath $appidPath -ErrorAction SilentlyContinue | Select-Object -First 1)
        if ($currentAppId) { $currentAppId = $currentAppId.Trim() }
    }
    if ($currentAppId -ne $SteamAppId) {
        Set-Content -LiteralPath $appidPath -Value $SteamAppId -Encoding Ascii
    }

    [void](Stop-EacService)
    Start-Sleep -Milliseconds 300

    $launchTime = Get-Date
    $p = Start-Process -FilePath (Join-Path $gd 'start_protected_game.exe') -WorkingDirectory $gd -PassThru
    Write-Host "[robrun] EAC bootstrapper started (pid $($p.Id)); waiting for the real user-mode anti-cheat session..."

    $deadline = (Get-Date).AddSeconds($InitTimeoutSec)
    $connected = $false
    $fail = $null
    while ((Get-Date) -lt $deadline) {
        Start-Sleep -Milliseconds 250
        if (Test-Path -LiteralPath $PlayerLog) {
            $fi = Get-Item -LiteralPath $PlayerLog
            if ($fi.LastWriteTime -ge $launchTime.AddSeconds(-2)) {
                $hits = Select-String -Path $PlayerLog -Pattern '\[EOS\] AntiCheat system config|\[EOS\] AntiCheat interface successfully connected' -ErrorAction SilentlyContinue
                if ($hits) { $connected = $true; break }
                $err = Select-String -Path $PlayerLog -Pattern 'E-0501|E-0502|E-0503|E-0403|FailStart' -ErrorAction SilentlyContinue
                if ($err) { $fail = ($err | Select-Object -Last 1).Line.Trim(); break }
            }
        }
        if ($p.HasExited -and -not (Get-Process -Name 'ROB RUN' -ErrorAction SilentlyContinue)) {
            $fail = "bootstrapper exited before anti-cheat init (exit code $($p.ExitCode))"
            break
        }
    }

    if (-not $connected) {
        if ($fail) { Write-Host "[robrun] FAILED: $fail" } else { Write-Host '[robrun] FAILED: timed out waiting for the real EAC user-mode session.' }
        Get-Process -Name 'start_protected_game' -ErrorAction SilentlyContinue | ForEach-Object { try { $_ | Stop-Process -Force -ErrorAction SilentlyContinue } catch {} }
        exit 1
    }

    $initLine = (Select-String -Path $PlayerLog -Pattern '\[EOS\] AntiCheat system config' -ErrorAction SilentlyContinue | Select-Object -Last 1)
    if ($initLine) { Write-Host "[robrun] $($initLine.Line.Trim())" }

    # The real user-mode client has completed the handshake. Drop the EAC
    # service and the bootstrapper now; the game keeps the session.
    Write-Host '[robrun] stopping EasyAntiCheat_EOS service...'
    [void](Stop-EacService)

    if (-not $KeepBootstrapper) {
        Get-Process -Name 'start_protected_game' -ErrorAction SilentlyContinue | ForEach-Object {
            try { $_ | Stop-Process -Force -ErrorAction SilentlyContinue } catch {}
        }
    }
    Start-Sleep -Milliseconds 800

    $game = Get-Process -Name 'ROB RUN' -ErrorAction SilentlyContinue | Select-Object -First 1
    if (-not $game) {
        Write-Host '[robrun] WARNING: ROB RUN.exe is not running after stopping the EAC service.'
        exit 1
    }
    $leftover = Get-Process -Name 'EasyAntiCheat_EOS', 'start_protected_game' -ErrorAction SilentlyContinue
    $svcOut = (& sc.exe query EasyAntiCheat_EOS 2>$null | Out-String)
    $svcState = if ($svcOut -match 'STOPPED') { 'STOPPED' } else { 'unknown' }

    Write-Host "[robrun] EAC service : $svcState"
    Write-Host "[robrun] EAC processes: $(if ($leftover) { ($leftover | ForEach-Object { $_.ProcessName }) -join ', ' } else { 'none' })"
    Write-Host "[robrun] ROB RUN.exe  : pid $($game.Id) running with the real user-mode session"
    Write-Host '[robrun] driver note : EasyAntiCheat_EOSSys stays in Stop Pending while the game is open; it blocks external VirtualAllocEx/ReadProcessMemory until the game exits (normal for this mode).'
    exit 0
} catch {
    Write-Host "[robrun] ERROR: $($_.Exception.Message)"
    exit 1
}
