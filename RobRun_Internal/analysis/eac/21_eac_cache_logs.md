# 21 - EAC cache logs & `easyanticheat_x64.eac` container audit

**Date:** 2026-12-16
**Scope:** `%APPDATA%\EasyAntiCheat\7bac88ee604f45689f68596156b03a67\ad3b9ef1c6fb44d1b5339d9dbb2033e9\` (10 files: 8 launcher logs, `easyanticheat_x64.eac`, `easyanticheat_x64.eac.metadata`), plus read-only correlation with the System event log, `KernelDelivery\WmPort\kd2.log`, the EAC registry key, and the game's Unity logs under `%USERPROFILE%\AppData\LocalLow\Kefir\ROB RUN\`.
**Method:** Read-only inspection of live files; Python 3.12 (`pefile`, `capstone`, `cryptography`, `numpy`, `kraken-decompressor`); PowerShell `Get-AuthenticodeSignature`, `Get-WinEvent`. EAC files were not modified; decoded/extracted copies were written only under `%LOCALAPPDATA%\Temp\opencode\eac21\`.

---

## 1. Bottom line

1. **The 8 EAC logs are 8 clean bootstrapper runs, nothing else.** All eight cover `17:30:53 -> 18:35:55` local time (`16:30:53 -> 17:35:55Z`), every line is `[Info]`, every run ends `Launcher finished with: 301, 'Easy Anti-Cheat caricato in gioco'` and `Terminating with: 0` (the game's own exit code). No `[Warning]`, no `[Error]`, no violation/detection/scan message, **no process ID, no session ID, no player identifier**.
2. **The incident launch is run 6: `17:11:06.882Z -> 17:12:06.980Z` = `18:11:06 -> 18:12:06` local.** It lines up to the second with `kd2.log` (`18:11:05`, WmPort mapped) and the System log (EAC driver installed `18:11:14.314`, loaded `18:11:14.828`, unloaded `18:12:07.067`). It is the **only run after run 1 that re-downloaded the module** (HTTP `200`, `37092280 bytes in 6675 ms`), i.e. the cached `.eac` was re-fetched at the incident launch.
3. **Two more launches followed the incident (runs 7 and 8), with no kd2 entries after `18:11:05` - so they were plain Steam launches, not the WmPort loader.** Run 7 ran `18:12:30 -> 18:35:29` local (23 min); run 8 ran `18:35:31 -> 18:35:55` local (24 s). Unity logs survive for exactly these two: in run 7 the game logged `[Network] AntiCheatClientToServerMessage has "disconnect" response.` / `[EOS] AntiCheat MessageToServer failed reason="disconnect"` at **`18:16:01.118`**, then battle disconnect `Reason = 400`; later `Reason = 403` at `18:35:20.317` and `Game.Quit` at `18:35:25.041`. Run 8 logged EOS AntiCheat connected (`BuildId = 14523`), system config `Success`, reached `SendingConnectRegionMessage` at `18:35:51.586`, then `Game.Quit` at `18:35:53.406`.
4. **`.eac` is not encrypted; it is a keyless byte-chain codec over a real PE.** Raw `37,092,280` B (SHA-256 `0f819b41...`, entropy ~8.0, no magic) decodes to SHA-256 `731e462978f757996702ebbdff0687501651674b437713ecf51e8e432045ed4b`, a PE32+ x64 DLL named **`a.dll`** (exports `a.b.c.d.e`), Authenticode **Valid**, signed `Epic Games Inc.`, PE timestamp `2026-12-09T16:21:11Z`, VMProtect-3.x-protected (entry/export jumps into unnamed RX section; `.data` 33.5 MiB).
5. **`a.dll`'s `.data` is a self-length-marked Oodle blob store holding 3 complete modules, and all three were extracted and decompressed:**
   - blob 1 -> **`EasyAntiCheat_EOS.sys`**, 48,115,352 B, SHA-256 `5f74245c66de71f63c62048b0d9eb619a83ab2de1bad59b37886deb4845f5d9f` - **byte-identical to the installed/loaded kernel driver** (doc 07).
   - blob 2 -> **`EasyAntiCheat_EOS.exe`**, 1,043,896 B, SHA-256 `8f4a4434f796c183b11cdfa281db4d1bc44e09f0ad9cd22db917cfdc485458bf` - **byte-identical to the installed service EXE** v1.6.0 (doc 16/18).
   - blob 3 -> **`b.dll`**, 23,795,712 B, SHA-256 `66565d82a236372595dc47a8406b4322c200ab79a6721aedd998e27c10263bd1` - the in-game module (PE32+ x64, export name `b.dll`, 5 **unnamed ordinal** exports, **zero imports**, no TLS, no Authenticode dir, 20.6 MB unnamed RX VM section with 5,905 VMP-frame VM entries, in-house/VM-protected scanner).
6. **What the container does *not* hold:** no `eac_usermode_*.dll` stub, no `rules.bin`/rules file, no `base.bin`-style hash catalogue, no product/deployment IDs inside `b.dll`. `a.dll`'s plaintext `.rdata` holds only the launcher's pre-game messages, its forbidden-tool/blacklist name list, named objects, registry keys and CA/CRL data. `b.dll`'s readable `.rdata` holds the 16 `game_error.*` keys/messages, the EAC integrity-CA intermediate cert + CRL, TLS/crypto and TPM config strings; its actual scanner logic is in the 20.6 MB VM section with no plaintext rule tables.
7. **`.metadata` (88 B):** `sha1=4a71f4403b18dbd72242089e353f4152c1878508` (raw file SHA-1) and `etag="f05ad9f6d8e606eb0837f4948dcb9497"` (**equals the raw file's MD5**).

---

## 2. Cache directory inventory

Path: `C:\Users\space\AppData\Roaming\EasyAntiCheat\7bac88ee604f45689f68596156b03a67\ad3b9ef1c6fb44d1b5339d9dbb2033e9\` (10 files, no subdirectories, nothing else under `%APPDATA%\EasyAntiCheat`).

| File | Size | Local mtime | Run # (UTC window) | SHA-256 |
|---|---:|---|---|---|
| `anticheatlauncher-backup-2026.12.16-16.31.15.log` | 3,073 | 17:31:15 | 1 (`16:30:53-16:31:15Z`) | `986DB0ABC11064B2C5633C86CE66E2E44FB552509405192F1A6C10793C453937` |
| `anticheatlauncher-backup-2026.12.16-16.33.13.log` | 3,131 | 17:33:13 | 2 (`16:31:33-16:33:13Z`) | `160D98E69E6A86A3BFFB0410A0B6BD592D0C4BDA3E0A7309D3E5128E36235AC8` |
| `anticheatlauncher-backup-2026.12.16-16.37.18.log` | 3,131 | 17:37:18 | 3 (`16:33:16-16:37:18Z`) | `683D03EB820D1935FD09541A2B7205E567EBFBADB14C74BEB510097812EEA396` |
| `anticheatlauncher-backup-2026.12.16-16.42.53.log` | 3,131 | 17:42:53 | 4 (`16:37:24-16:42:53Z`) | `00CC30D68D8E951B76F7870CD606B2F09CFB2B452609050C427E4B984F87E0C2` |
| `anticheatlauncher-backup-2026.12.16-16.46.02.log` | 3,132 | 17:46:02 | 5 (`16:43:00-16:46:02Z`) | `78A3086F18DA064E146A85194E95E587301783A45FB2BFAAA1ABFF65250C2427` |
| `anticheatlauncher-backup-2026.12.16-17.12.06.log` | 3,073 | 18:12:06 | **6 (`17:11:06-17:12:06Z`) incident session** | `CBB7A0061F94BC2E032BE6C62560867CE3FB8289E02309DAA5A3E5175B15BBF7` |
| `anticheatlauncher-backup-2026.12.16-17.35.29.log` | 3,132 | 18:35:29 | 7 (`17:12:30-17:35:29Z`) | `FFBF3023B2988EDEF69DDFFD9F1F967A7F897BE853473B9714AEF7A954742569` |
| `anticheatlauncher.log` | 3,132 | 18:35:55 | 8 (`17:35:31-17:35:55Z`) | `8E420E5362F194B28F1BE9B1F94C5B58D97DA9544A98154B288A820D75307E76` |
| `easyanticheat_x64.eac` | 37,092,280 | 18:35:55 | cached module (current) | `0F819B41D981CFCFF064110163C27C3D5F3ED9F4116D54C87819EA72BEAF086` |
| `easyanticheat_x64.eac.metadata` | 88 | 18:35:55 | cache metadata | (88 B ASCII) |

Notes on naming/time:
- The backup filename timestamp is **UTC** (e.g. `backup-...-16.31.15.log` holds the run that ended `16:31:15Z`) while the file's local mtime is UTC+1 (`17:31:15`, Europe/Rome). Log line timestamps are UTC.
- All 7 backups are prior renames of `anticheatlauncher.log`: the bootstrapper rotates the current log to `anticheatlauncher-backup-<UTC end>.log` on the next launch. Byte sizes differ only in the dynamic fields (HTTP code, IP, transfer line, timings).
- The 7 backups' SHA-256 differ from each other only because of timestamps/addresses; line structure is identical.

`easyanticheat_x64.eac.metadata` (88 bytes, CRLF; hex shown in prior run):

```
sha1=4a71f4403b18dbd72242089e353f4152c1878508
etag="f05ad9f6d8e606eb0837f4948dcb9497"
```
- `sha1` = SHA-1 of the raw cached file (`4a71f4403b18dbd72242089e353f4152c1878508`).
- `etag` = **MD5 of the raw cached file** (`f05ad9f6d8e606eb0837f4948dcb9497`). This is the value sent as `If-None-Match`, producing HTTP 304 on unchanged runs.

---

## 3. The 8 launcher logs

### 3.1 Common settings block (identical in every run)

```
Loaded the following settings .json file: 'c:\program files (x86)\steam\steamapps\common\Rob Run\EasyAntiCheat\Settings.json'
 - ProcessTitle: ROB RUN.
 - ExecutablePath: ROB RUN.exe.
 - ProductId: 7bac88ee604f45689f68596156b03a67.
 - SandboxId: 6e439349f57d46d583e3ef43827245de.
 - DeploymentId: ad3b9ef1c6fb44d1b5339d9dbb2033e9.
 - RequestedSplashScreen: EasyAntiCheat/SplashScreen.png.
 - WaitForGameProcessExit: true.
 - HideGUI: false.
 - HideBootstrapper: false.
User locale: 'it_IT'.
Localization file loaded, using 'it_it'.
Loader initializing with bootstrapper version 1.9.4, architecture: x86-64.
Connecting to URL: https://modules-cdn.eac-prod.on.epicgames.com/modules/7bac88ee604f45689f68596156b03a67/ad3b9ef1c6fb44d1b5339d9dbb2033e9/win64
```

### 3.2 Per-run table

All times UTC as written by the bootstrapper; local = UTC+1. Exit code means the bootstrapper's `Terminating with:` value, which it states is the game process's exit code (`WaitForGameProcessExit: true`).

| # | Log | Open | CDN result | Launcher `301` | Game window visible | Exit (code 0) | Total | Notes |
|---:|---|---|---|---|---|---|---:|---|
| 1 | `backup-16.31.15` | 16:30:53.343 | 16:31:02.830 **200** `108.157.188.109` | 16:31:04.735 | 16:31:07.373 | 16:31:15.153 | 21.8 s | Downloaded `37092280 bytes in 9386 ms (3859.25 KB/s)`; window wait 2638 ms |
| 2 | `backup-16.33.13` | 16:31:33.655 | 16:31:33.989 **304** `108.157.188.12` | 16:31:35.751 | 16:31:37.636 | 16:33:13.096 | 99.4 s | `No update needed.`; `Downloaded 1 bytes in 269 ms`; window wait 1884 ms |
| 3 | `backup-16.37.18` | 16:33:16.492 | 16:33:16.877 **304** `108.157.188.12` | 16:33:18.658 | 16:33:20.823 | 16:37:18.752 | 242.3 s | 1 byte, 339 ms; window wait 2164 ms |
| 4 | `backup-16.42.53` | 16:37:24.169 | 16:37:24.517 **304** `108.157.188.12` | 16:37:26.294 | 16:37:28.336 | 16:42:53.044 | 328.9 s | 1 byte, 308 ms; window wait 2041 ms |
| 5 | `backup-16.46.02` | 16:43:00.161 | 16:43:00.538 **304** `108.157.188.109` | 16:43:02.458 | 16:43:04.697 | 16:46:02.385 | 182.2 s | 1 byte, 331 ms; window wait 2239 ms |
| **6** | `backup-17.12.06` | **17:11:06.882** | 17:11:13.574 **200** `108.157.188.109` | 17:11:15.495 | 17:11:18.162 | **17:12:06.980** | **60.1 s** | **Re-downloaded `37092280 bytes in 6675 ms (5426.66 KB/s)`**; window wait 2667 ms; **incident launch** |
| 7 | `backup-17.35.29` | 17:12:30.532 | 17:12:30.940 **304** `108.157.188.114` | 17:12:32.915 | 17:12:34.639 | 17:35:29.585 | 1379.1 s (23 m) | 1 byte, 371 ms; window wait 1724 ms; plain launch (no kd2 entry) |
| 8 | `anticheatlauncher.log` | 17:35:31.572 | 17:35:31.926 **304** `108.157.188.109` | 17:35:33.632 | 17:35:35.539 | 17:35:55.556 | 24.0 s | 1 byte, 318 ms; window wait 1906 ms; plain launch (no kd2 entry) |

Local-time equivalents: run 1 `17:30:53-17:31:15`; run 2 `17:31:33-17:33:13`; run 3 `17:33:16-17:37:18`; run 4 `17:37:24-17:42:53`; run 5 `17:43:00-17:46:02`; **run 6 `18:11:06-18:12:06`**; **run 7 `18:12:30-18:35:29`**; **run 8 `18:35:31-18:35:55`**.

Observations:
- **No error, warning, violation, detection, scan, ban or kick text exists in any log.** The only log levels present are `[Info]`. There are no PID fields, no account/player/Steam IDs, no HWID or session tokens.
- **CDN destination IPs** are Akamai edge addresses (`108.157.188.109`, `.12`, `.114`) for `modules-cdn.eac-prod.on.epicgames.com`; only the bootstrapper's own HTTPS fetch is recorded.
- **Run 1** downloaded the 37,092,280-byte module (`200`, ~9.4 s). Runs 2-5 received `304` ("No update needed.", 1-byte body) - cache unchanged.
- **Run 6** (incident launch) received `200` again and re-downloaded the exact same size `37092280` bytes in 6675 ms. The current cached `.eac` has the same 37,092,280 size and its `etag` matches raw MD5. The log does not say why the conditional request missed (cache file gone/metadata changed/new etag); all later runs 7-8 are `304` again.
- **Run 6 duration is 60.1 s** (game window visible at `17:11:18.162Z` -> bootstrapper exit `17:12:06.980Z`, i.e. game ran ~48.8 s after the window appeared, ~52 s after loader init).
- **Run 8 lasts 24.0 s** (window visible `17:35:35.539Z` -> exit `17:35:55.556Z`, ~20 s of game).
- No process ID is logged. The only per-run identifier in the log text is the static ProductId/SandboxId/DeploymentId and the localized success string.

### 3.3 Representative excerpts

Run 1 (first launch - module download):

```
[16:30:53:343] [Windows] [EAC Bootstrapper] [Info] Log file open, 2026-12-16 16:30:53Z.
[16:31:02:830] [Windows] [EAC Bootstrapper] [Info] Connect result: No error (0) Response Code: 200 Destination IP: 108.157.188.109
[16:31:04:735] [Windows] [EAC Bootstrapper] [Info] Launcher finished with: 301, 'Easy Anti-Cheat caricato in gioco'.
[16:31:07:382] [Windows] [EAC Bootstrapper] [Info] Downloaded 37092280 bytes in 9386 ms (3859.25 KB/s).
[16:31:15:153] [Windows] [EAC Bootstrapper] [Info] Terminating with: 0.
```

Run 6 (incident launch - module re-downloaded):

```
[17:11:06:882] [Windows] [EAC Bootstrapper] [Info] Log file open, 2026-12-16 17:11:06Z.
[17:11:13:574] [Windows] [EAC Bootstrapper] [Info] Connect result: No error (0) Response Code: 200 Destination IP: 108.157.188.109
[17:11:15:495] [Windows] [EAC Bootstrapper] [Info] Launcher finished with: 301, 'Easy Anti-Cheat caricato in gioco'.
[17:11:18:162] [Windows] [EAC Bootstrapper] [Info] The game window has become visible, the bootstrapper will leave the visible state.
[17:11:18:167] [Windows] [EAC Bootstrapper] [Info] Downloaded 37092280 bytes in 6675 ms (5426.66 KB/s).
[17:12:06:980] [Windows] [EAC Bootstrapper] [Info] Terminating with: 0.
```

Run 8 (final 24-second launch):

```
[17:35:31:572] [Windows] [EAC Bootstrapper] [Info] Log file open, 2026-12-16 17:35:31Z.
[17:35:31:926] [Windows] [EAC Bootstrapper] [Info] Connect result: No error (0) Response Code: 304 Destination IP: 108.157.188.109
[17:35:31:926] [Windows] [EAC Bootstrapper] [Info] No update needed.
[17:35:33:632] [Windows] [EAC Bootstrapper] [Info] Launcher finished with: 301, 'Easy Anti-Cheat caricato in gioco'.
[17:35:35:539] [Windows] [EAC Bootstrapper] [Info] The game window has become visible, the bootstrapper will leave the visible state.
[17:35:55:556] [Windows] [EAC Bootstrapper] [Info] Terminating with: 0.
```

---

## 4. Around the incident and ban window (correlation, local time)

### 4.1 Combined timeline

| Local time | Source | Event |
|---|---|---|
| 17:30:53 - 17:46:02 | EAC logs 1-5 | Five bootstrapper runs, 21.8 s / 99.4 s / 242.3 s / 328.9 s / 182.2 s. All exit 0. |
| 17:47:48 | System log (`Eventlog` 104) | Many Windows operational/event logs cleared; the System log's oldest surviving event is now `17:47:48`. **Driver-service events for runs 1-5 are no longer in the log.** |
| 17:55:23 | System log (SCM 7045) | `Epic Online Services` user-mode service installed by Epic Games Launcher activity (unrelated to the Rob Run cache; the game's EOS product ID used at runtime is `0002a879...`). |
| 18:11:05 | `KernelDelivery\WmPort\kd2.log` | `Vulnerable driver loaded` -> `Mapping kernel driver` -> `DriverEntry STATUS_SUCCESS` -> `Cleaning driver traces` -> `Vulnerable driver unloaded` (kdmapper/WmPort bootstrap; last entry in `kd2.log`). |
| 18:11:06.882 | **EAC log 6** | Bootstrapper starts; **HTTP 200**, re-downloads `37092280` bytes (`17:11:13.574Z` - `17:11:18.167Z`). |
| 18:11:14.314 / 18:11:14.828 | System log (SCM 7045 / FilterManager 6) | `EasyAntiCheat_EOSSys` service installed (`...\EasyAntiCheat_EOS.sys`, demand start); filter `EasyAntiCheat_EOSSys` loaded (version timestamp `2026-12-09T10:48:21Z`). |
| 18:11:18.162 | EAC log 6 | Game window visible; bootstrapper leaves visible state. |
| 18:12:06.980 / 18:12:07.067 | EAC log 6 / System log (FilterManager 1) | Bootstrapper exits with game exit code `0`; EAC filter unloaded 87 ms later. **Session lasted ~53 s from loader init / ~49 s from window visible -> matches the reported live `E-0503 SecurityViolationError` + kick.** |
| 18:12:30.532 | **EAC log 7** | Relaunch; HTTP 304; driver installed `18:12:31.704`, loaded `18:12:32.230`; window visible `18:12:34.639`. **No kd2.log entry at this time** (plain launch). |
| 18:12:34.851 - 18:12:50 | `Player-prev.log` | Game starts; `[EOS] Steam ticket received`; `[EOS] Successfully authorized. ProductId = 0002a879...`; `[EOS] AntiCheat interface successfully connected. BuildId = 14523`; `[EOS] AntiCheat system config = Iommu, StableOSVersion, DmaRemapping, result = Success`; network connect to `prod-game-center-14.rob-run.kefir.games:36007` (`34.34.177.122`, `5.188.212.14`). |
| **18:16:01.118** | `Player-prev.log` | **`[Network] AntiCheatClientToServerMessage has "disconnect" response.`** and **`[EOS] AntiCheat MessageToServer failed reason="disconnect"`** (`Game.Battle.AntiCheat.<SendMessageToServer>d__9`); `18:16:01.119` `[Network] RoomConnection.DisconnectedNetworkPeerPacket battle / Reason = 400 / disconnectDeferred != null = False`; state -> `InRealmNotInBattle`. |
| 18:35:20.317 | `Player-prev.log` | `[Network] RoomConnection.DisconnectedNetworkPeerPacket battle / Reason = 403 / disconnectDeferred != null = False`. |
| 18:35:25.041 / 18:35:25.651 | `Player-prev.log` | `[Info] Game.Quit`; `[EOS] battle-e2333de2 - NotifyDisconnected ShutdownInvoked.` |
| 18:35:29.585 / 18:35:29.684 | EAC log 7 / System log | Bootstrapper exits `0`; EAC filter unloaded. |
| 18:35:31.572 | **EAC log 8** | Relaunch; HTTP 304; driver installed `18:35:32.631`, loaded `18:35:33.122`; window visible `18:35:35.539`. **No kd2.log entry** (plain launch). |
| 18:35:35.750 - 18:35:53.406 | `Player.log` (current) | Game starts; `18:35:44.377` EOS AntiCheat interface connected `BuildId = 14523`, config `Success`; Steam ticket + `ProductId = 0002a879...`; `18:35:46.092` `Resolved auth_token = XARQrQxy...`; `HasAntiCheat` path reaches `ConnectToRegion` / `SendingConnectRegionMessage` at `18:35:51.586`; **`18:35:53.406` `[Info] Game.Quit`** (shortly before connect region completed; analytics flush cancelled at quit). |
| 18:35:55.556 / 18:35:55.663 | EAC log 8 / System log | Bootstrapper exits `0` (≈2.2 s after `Game.Quit`); EAC filter unloaded. |
| 17:35:32.752Z (= 18:35:32.752 local) | `HKLM\SOFTWARE\WOW6432Node\EasyAntiCheat_EOS` | `ErrRpt_LastInitTime` = FILETIME for `2026-12-16T17:35:32.752662Z`; `ErrRpt_LastInitBuildId = 14523`; `ErrRpt_LastInitProductId/SandboxId/DeploymentId` = Rob Run IDs; `ErrRpt_LastUnloadDuration = 1371`. Registry last-init corresponds to run 8 (the most recent driver init), not the incident run. |

### 4.2 Identifiers found in the game's Unity logs (not in EAC logs)

- **EOS Product ID (partial):** `0002a879...` (from `Player.log` / `Player-prev.log` `[EOS] Successfully authorized. ProductId = 0002a879...`).
- **EOS AntiCheat BuildId:** `14523` (matches `ErrRpt_LastInitBuildId`).
- **Steam app / account identifiers (from save-file names):** `player_prefs_steam_4262460_76561198590284539.dat` (mtime 18:23:22), `settings_steam_4262460_76561198590284539.dat` (mtime 18:35:50) under `%USERPROFILE%\AppData\LocalLow\Kefir\ROB RUN\` -> Steam AppID `4262460`, SteamID64 `76561198590284539`.
- **Session/network tokens (as logged, already truncated by the game):** `auth_token = XARQrQxy...`; game-center request `Host = prod-game-center-14.rob-run.kefir.games., Port = 36007, Uid = 0b0498f0..., AccessToken = D63C9E1F...`; region DNS addresses `34.34.177.122, 5.188.212.14`; EOS voice room names `battle-e72dabc0`, `battle-e2333de2`.
- **Sentry artifacts** were created in the last session (`.sentry-native\d1778a06-6bde-496f-dadb-7e6c7b25b6a3.run\__sentry-event`, `Sentry\54163D745E19594171D7B0658ABC18213654BF48\.session` at 18:35:51-53 local) - crash/error reporting metadata for the final session; not EAC.

### 4.3 What the EAC logs do and do not say about the ban

- The EAC launcher logs record **only bootstrapper lifecycle**: open, settings, CDN fetch/304, 301 finish, splash/window handoff, wait-for-game-exit, exit code. They never log EOS AntiCheat callbacks, scan results, violations, kicks, account status or PIDs.
- **Around the incident (run 6):** the logs prove a normal protected launch (`loader bootstrapper 1.9.4`, CDN HTTP 200 -> module re-fetch, 301, game window visible, game exits with code 0 after ~49 s). Nothing in the EAC text marks a violation. The ban/kick evidence is outside these logs: `kd2.log` 18:11:05, the System log's driver install/load/unload, and the post-kick Unity logs (`disconnect` response at 18:16:01 in run 7 and quit after the last battle 403 at 18:35:25/18:35:53 in run 8).
- **Post-incident runs 7-8 were plain launches** (no `[Kd Mapper]` entry in `kd2.log` after 18:11:05), yet run 7 still got an anti-cheat `"disconnect"` response from the server 3.5 minutes after EOS AntiCheat connected.
- The System log event clear at 17:47:48 local removed the System-log driver history for runs 1-5; no earlier EAC driver events survive to verify runs 1-5. Unity keeps only `Player.log` (run 8) and `Player-prev.log` (run 7), so the 18:11 run's game-side log is overwritten; the 15_ban_cause_audit's E-0503 observation for 18:11 remains the user-reported record for that session.

---

## 5. `easyanticheat_x64.eac` - container analysis

### 5.1 Raw file, on-disk codec, metadata

- Path: `%APPDATA%\EasyAntiCheat\7bac88ee604f45689f68596156b03a67\ad3b9ef1c6fb44d1b5339d9dbb2033e9\easyanticheat_x64.eac`
- Size: `37,092,280` bytes (`0x235FBB8`).
- SHA-1 `4a71f4403b18dbd72242089e353f4152c1878508` (matches `.metadata` `sha1=`).
- MD5 `f05ad9f6d8e606eb0837f4948dcb9497` (matches `.metadata` `etag="..."`).
- SHA-256 `0f819b41d981cfcff064110163c27c3d5f3ed9f4116d54c87819ea72beafc086`.
- Raw entropy ~8.000 bits/byte; no file magic; first 16 bytes: `a7 d5 7e 0a 0d 0f 12 19 1c 1b 1e 21 24 27 2a 2d` - a repeating `+3` progression (`... 0a 0d 0f 12 19 1c 1b 1e 21 24 27 2a 2d ...`) characteristic of the codec applied to a mostly-zero PE header.
- **On-disk format: EAC's keyless tail-to-head byte-chain codec**, identical transform as the `runtime.conf` codec in doc 16:

```python
def deobfuscate(c: bytes) -> bytes:
    b = bytearray(c); n = len(b)
    v = (b[n - 1] - 3 * (n - 1)) & 0xFF; b[n - 1] = v
    for i in range(n - 2, 0, -1):
        v = (b[i] - v - 3 * i) & 0xFF; b[i] = v
    b[0] = (b[0] - b[1]) & 0xFF
    return bytes(b)
```

- No encryption/decryption key is involved; applying the codec to all 37,092,280 bytes yields a valid PE (decoded SHA-256 `731e462978f757996702ebbdff0687501651674b437713ecf51e8e432045ed4b`, SHA-1 `e1f0974fae06205f30b4f25c0199687920dd22ec`, MD5 `a421c8136707b1bce0b508f847867062`, entropy 7.984).
- **Decoded file = PE32+ x64 `a.dll`**, Authenticode-valid, `Epic Games Inc.`, timestamp `2026-12-09T16:21:11Z`; VMProtect-3.x protected; `.data` = Oodle blob store containing the driver, service EXE and `b.dll`.
- Relation to public reporting: not-matthias/UC "Rob Run EAC Breakdown" describes the same design for an earlier Rob Run `.eac` (32.3 MB, `a.dll` exports a/b/c/d/e, `.data` blob2 `EasyAntiCheat_EOS_Setup.exe`, blob3 `b.dll`). This cache is the **2026-12-09** build (37,092,280 B).

### 5.2 Decoded outer PE: `a.dll`

| Field | Value |
|---|---|
| Format | PE32+ (`0x20b`), x64 (`0x8664`), DLL (`Characteristics 0x2022`), 7 sections |
| TimeDateStamp | `0x6B197617` = **2026-12-09 16:21:11 UTC** |
| ImageBase / Entry RVA | `0x180000000` / `0xBF165` (`jmp 0x1822B6721` -> unnamed RX section) |
| SizeOfImage / SizeOfHeaders | `0x23A3000` / `0x400`; SectionAlignment `0x1000`, FileAlignment `0x200` |
| DllCharacteristics / Subsystem / Checksum | `0x160` / `2` (GUI) / `0x2360512` |
| DOS header / stub | `MZx\0`, `e_lfanew = 0x78`, standard 0x38-byte "This program cannot be run in DOS mode" stub; **no Rich header** |
| Overlay | `10,680` bytes at raw `0x235D200` = `WIN_CERTIFICATE` (`len 0x29B8`, rev `0x200`, type `2`) = PKCS#7 Authenticode signature |
| Exports | DLL name **`a.dll`**: ord 1 `a` RVA `0xCF47A` (jmp `0x1822B25B8`), ord 2 `b` `0xCF4EA` (jmp `0x1822B8E3D`), ord 3 `c` `0xCF519` (jmp `0x1822B5A58`), ord 4 `d` `0x9624` (plain small code `ret; int3; ...`), ord 5 `e` `0xCF54A` (jmp `0x1822BC5BB`). Exports a/b/c/e are VM entries into the unnamed RX section. |
| Imports | `KERNEL32.dll` (24): `CloseHandle, CreateEventW, CreateThread, DeleteFileW, GetExitCodeProcess, GetLastError, GetLocaleInfoW, GetModuleHandleW, GetProcessHeap, GetSystemTimeAsFileTime, GetTempPathW, HeapAlloc, HeapFree, LoadLibraryW, MapViewOfFile, OpenEventW, OpenFileMappingW, OpenProcess, OutputDebugStringA, SetEnvironmentVariableW, SetEvent, UnmapViewOfFile, WaitForSingleObject, WaitForSingleObjectEx`; `ADVAPI32.dll` (7): `CloseServiceHandle, ControlService, OpenSCManagerW, OpenServiceW, QueryServiceConfigW, QueryServiceStatus, StartServiceW`. |
| Data directories | Export `0x1091C8/0x6A`; Import `0x109234/0x3C`; Exception `0x22AC000/0x2004`; Security `0x235D200/0x29B8`; BaseReloc `0x22B0000/0x1628`; Debug `0x109118/0x1C`; IAT `0x109378/0x108`. No TLS, no resources, no load config. |
| Debug | CodeView type 2, 112 B: `RSDS` + zeroed GUID/PDB path + age `1` (scrubbed). |

Sections (`a.dll`):

| # | Name | VA | Virtual size | Raw ptr | Raw size | Entropy | Characteristics |
|---:|---|---:|---:|---:|---:|---:|---|
| 0 | `.text` | `0x00001000` | `0x000EF64A` | `0x00000400` | `0x000EF800` | 6.759 | `0x60000020` RX code |
| 1 | `.rdata` | `0x000F1000` | `0x00019EF0` | `0x000EFC00` | `0x0001A000` | 6.549 | `0x40000040` R data |
| 2 | `.data` | `0x0010B000` | `0x021A03C0` | `0x00109C00` | `0x0215F200` | **7.9974** | `0xC0000040` RW data (33.5 MiB; blob store, see 5.3) |
| 3 | `.pdata` | `0x022AC000` | `0x00002490` | `0x02268E00` | `0x00002600` | 5.211 | `0x40000040` |
| 4 | `_RDATA` | `0x022AF000` | `0x000001F4` | `0x0226B400` | `0x00000200` | 4.400 | `0x40000040` |
| 5 | `.reloc` | `0x022B0000` | `0x00001628` | `0x0226B600` | `0x00001800` | 5.325 | `0x42000040` |
| 6 | *(unnamed)* | `0x022B2000` | `0x000F1000` | `0x0226CE00` | `0x000F0400` | 6.680 | `0x68000000` RX VM section (VMP entry/VM code) |

VMProtect-3.x indicators in `a.dll`: entry `0xBF165` starts `e9 b7 75 1f 02` (`jmp 0x1822B6721`) and the target in the unnamed RX section begins `0f 11 4c 24 10 ...` (context save, `movabs` seeds, `imul`/`shr` mixers, indirect jumps), same VMP 3.x call-gate architecture documented for the driver in doc 07. Pattern counts in the unnamed RX section: `lea rsp,[rsp-0x1c0]` x666, `mov rsp,r12` x669, `mov [r12],rax` x639, `movabs r64,imm64` x5,748, `imul r64,r64` x20,441. Authenticode status **Valid** (signer `CN=Epic Games Inc., O=Epic Games Inc., L=Cary, S=North Carolina, C=US, SERIALNUMBER=D03752763, OID.2.5.4.15=Private Organization, ...`, issuer `DigiCert Trusted G4 Code Signing RSA4096 SHA384 2021 CA1`, serial `098C9339B51A60B6D52F36B70B5FAAA7`, thumbprint `3CD980E3BACD8FB6FB3F532AFF62753FB7DE47A8`, valid 2026-02-02T00:00:00Z -> 2029-02-01T23:59:59Z; timestamp cert `DigiCert SHA256 RSA4096 Timestamp Responder 2026 1`, issuer `DigiCert Trusted G4 TimeStamping RSA4096 SHA256 2025 CA1`). The leaf/intermediate thumbprint matches the ephemeral `Epic Games Inc.` signer used for the local `EasyAntiCheat_EOS.sys`/`.exe` (docs 07/16).

Plaintext strings in `a.dll` `.rdata` (UTF-16 + ASCII), all launcher-side:

- **All launcher messages**: `Easy Anti-Cheat successfully loaded in-game`; `Failed to start the game`; `Debugger has been detected. Please unload it and try again`; `Please use the 64-bit version of the game`; `Failed to execute the game process.`; `Insufficient memory to start the game`; `Patched Windows boot loader detected`; `Forbidden Windows kernel modification detected`; `The process terminated abruptly`; `DotLocal DLL redirection detected.`; `Maximum simultaneous game instances reached!`; `Unexpected error.`; `Unconfigured game. Cannot continue.`; `Cannot run the game through a network share. (UNC path)`; `Unrecognized game client. Cannot continue.`; `Forbidden tool`; `Game Security Violation {0}`; `Game client encountered an application error. Error code: {0}`; `ARM64 CPU is not supported.`; `Validation of the anti-cheat configuration failed.`; `Unexpected error. (Failed to open driver handle)`; `An incompatible Easy Anti-Cheat driver version is already running...`; `Unexpected error. (Another launcher is already running)`; `Easy Anti-Cheat cannot run under Windows Safe Mode`; `Easy Anti-Cheat cannot run if Driver Signature Enforcement has been disabled`; `Please close {0} before starting the game`; `Please unload {0} before starting the game`; `Patched Windows boot loader detected. (Kernel Patch Protection disabled)`; `Easy Anti-Cheat cannot run if Dynamic Tracing (DTrace) is enabled`; `Easy Anti-Cheat cannot run if Kernel Debugging is enabled`; `Unexpected error. (Game already running)`; `Cannot run under Virtual Machine.`; `{0} is required to play.`; `Easy Anti-Cheat cannot run with Driver Verifier enabled.`; `The driver {0} is loaded but its file is missing...`; `The driver {0} is loaded without valid signature...`; `Cannot create service {0}`; `An incompatible Easy Anti-Cheat service is already running...`; `Easy Anti-Cheat is not installed.`; `An application using Easy Anti-Cheat is already running! {0}`; `Easy Anti-Cheat installation folder has been encrypted`; `Insufficient privileges`; `Easy Anti-Cheat service update timed out.`; `Insufficient disk space.`; `Bad EXE file.`; `Error validating Easy Anti-Cheat code signing certificate`; `Windows 10 version 22H2 or newer is required...`; `Failed to get the process' path`; `The game is installed under a case-sensitive directory in path.`; `Failed to set environment variables for game process.`; plus `Launch Error`, `Error Code:`, `Send error report`, bugreport UI strings and `https://www.easy.ac/r/gameissues` / `%s/?error_id=%i&source=client`.
- **Localization keys/errors**: `launcher_error.error_debugger`, `error_kernel_debug`, `error_kernel_dse`, `error_kernel_modified`, `error_forbidden_driver`, `error_unrecognized_blacklisted_driver`, `error_deleted_driver`, `error_unsigned_driver`, `error_incompatible_driver_version`, `error_driver_handle`, `error_driver_verifier_enabled`, `error_dtrace_enabled`, `error_safe_mode`, `error_patched_boot_loader`, `error_virtual` (via `game_error.error_virtual`), `error_dotlocal`, `error_uncpath_forbidden`, `error_case_sensitive_game_path`, `error_certificate_validation`, `error_configuration_validation`, `error_game_security_violation`, `error_forbidden_tool`, `error_tool_forbidden`, `error_failed_to_execute`, `error_process_crash`, `error_memory`, etc.; `game_error.error_*` keys (same 16 violation keys as b.dll).
- **Forbidden tool/driver names baked in `a.dll` `.rdata`** (these are pre-game process/blacklist names surfaced by the launcher; no rules data): `HideToolz`, `RWDrv`, `WinDivert`, `VirtualBox Exploit`, `Xenos Injector`, `Windows Kernel Explorer`, `Process Hacker`, `WinPmem`, `Global Hack`, `WinDbg`, `BattlEye`, `Moonlight Engine`, `Cheat Engine`, `CPU-Z`, `WIN64AST`, `WinIO`, `ACE-BASE`, `LiveKD`, `TermDD`, `EchoAC`, `PCHunter64`, `PowerTool X64`, `WinD64`, `MyhProt2`, `SMEP Bypass (C)`, `SMEP Bypass (B)`, `VirtualHardwares`, plus platform terms `IOMMU`, `Secure Boot`, `Windows Kernel Explorer`.
- **AV/EDR process names** (`McSvHost.exe`, `MsMpeng.exe`, `CSFalconService.exe`; `CrowdStrike`, `McAfee`, `Windows Defender`) and utility names (`sc.exe`, `runas`, `ntdll.dll`, `kernelbase.dll`, `user32.dll`, `shell32.dll`, `gdi32.dll`, `ws2_32.dll`, `dnsapi.dll`, `riched20.dll`).
- **EAC object/registry/state strings** (UTF-16): `Global\EasyAntiCheat_EOSEventDriver`, `Global\EasyAntiCheat_EOSEventGame`, `Global\EasyAntiCheat_EOSEventModule`, `Global\EasyAntiCheat_EOSBin`, `EasyAntiCheat_EOS\EasyAntiCheat_EOS.sys`, `EasyAntiCheat_EOS_Setup.exe`, `Software\Wow6432Node\EasyAntiCheat_EOS`, `config "EasyAntiCheat_EOS" start= demand`, `EasyAntiCheat\Certificates\`, `EasyAntiCheat\Localization\`, `base.cer`, `runtime.conf`, `eac_bugreport`, `ErrRpt_*` value names, `U82W_ERROR`, `W2U8_ERROR`, `EAC_CLICKABLESTATIC`, `runas`, `%s/?error_id=%i&source=client`.
- **Crypto/compression library strings**: `Anti-Cheat Integrity Intermediate CA1`, `Anti-Cheat Integrity CA1`, `Anti-Cheat Integrity Intermediate CA10` (certificate/CRL text in binary), Oodle markers `Kraken`, `Leviathan`, `Mermaid`, `Selkie`, `Hydra`, `LZHLW`, `LZBLW`, `LZNIB`, `LZB16`, `BitKnit`, `VeryFast`, `SuperFast`, `Optimal1-5`, `HyperFast1-4`, `subandf`, `suband3`, `multiarray`, `newlz chunk type %d = %s [%d->%d]`, plus TLS/mbedTLS/crypto-pool strings (`TLS-RSA-WITH-AES-...`, `SHA512`, `secp256r1`, `eckey.Q`, `rsa.N`, `rsa.E`, `AEAD`, `with 577`, `with 193`, zlib-ish `File failed with 112`, etc.).
- **Absent from `a.dll` strings**: `b.dll`, `usermode`, `eac_usermode`, `rules`, product/deployment/sandbox IDs, `easyanticheat_x64`. The embedded modules are only visible after decompressing `.data`.

### 5.3 `.data` layout: Oodle blob store

`a.dll` `.data` (RVA `0x10B000`, file raw `0x109C00`, raw size `0x215F200`, VirtualSize `0x21A03C0`) is not a single opaque encrypted blob. It is three self-length-marked blobs separated by alignment markers (`u32 blob_len` twice + zeros, then padded to `0x10`), followed by an Oodle runtime table trailer. Marker scan: self-referencing `u32` (`value == offset-from-blob-start`) at `.data+0x160C734`; next blob start = `((start + len + 0x13) & ~0xF) + 0x10`.

| Region | `.data` offset | Encoded size | Transform | Declared output size (u32 LE at start of Oodle payload) | Decompressed output | Output SHA-256 | Module identity |
|---|---:|---:|---|---:|---:|---|---|
| blob 1 | `0x00000000` | `0x160C734` (23,119,668 B) | chain codec -> Oodle/Kraken | `0x02DE2E98` (48,115,352) | 48,115,352 B | `5f74245c66de71f63c62048b0d9eb619a83ab2de1bad59b37886deb4845f5d9f` | **`EasyAntiCheat_EOS.sys`** (kernel driver) |
| marker | `0x160C734` | 28 B (`34 c7 60 01` x2 + zeros) | - | - | - | - | padding/self-length marker |
| blob 2 | `0x160C750` | `0x69215` (430,613 B) | chain codec -> Oodle/Kraken | `0x000FEDB8` (1,043,896) | 1,043,896 B | `8f4a4434f796c183b11cdfa281db4d1bc44e09f0ad9cd22db917cfdc485458bf` | **`EasyAntiCheat_EOS.exe`** (service/launcher EXE) |
| marker | `0x1675965` | 27 B (`15 92 06 00` x2 + zeros/pad) | - | - | - | - | padding |
| blob 3 | `0x1675980` | `0xAE9249` (11,440,713 B) | Oodle/Kraken directly (no chain codec) | `0x016B1800` (23,795,712) | 23,795,712 B | `66565d82a236372595dc47a8406b4322c200ab79a6721aedd998e27c10263bd1` | **`b.dll`** (in-game module) |
| marker | `0x215EBC9` | 23 B (`49 92 ae 00` x2 + zeros/pad) | - | - | - | - | padding |
| trailer | `0x215EBE0` | `0x620` (1,568 B) | plaintext tables | - | - | `39da198004d55cdbb6a9b8676b041e7f8b463c8ad52d2e9d8d3ed4d523aaa1e4` | Oodle runtime data |

Decompression specifics (reproduces with `%LOCALAPPDATA%\Temp\opencode\eac21\` outputs `blob1_mod.bin`, `blob2_mod.bin`, `blob3_mod.bin`):
- Blobs 1 and 2 are wrapped with the same keyless chain codec (decoded start of blob 1: `98 2e de 02 8c 06 02 23 ad 89 01 c2 4d 5a 78 00 ...`; `0x02DE2E98` is the output size, and `4D 5A 78 00` = `MZx\0` is the first literal of the compressed PE). Blob 3 needs **no** chain-codec step: its first 4 bytes are already `0x016B1800` followed by the Oodle stream `00 18 6b 01 8c 06 02 3d 10 89 1f 88 4d 5a 78 00 ...` (the `4D 5A 78 00` literal is visible inside the compressed stream head).
- Each blob is `u32le output_size` + an Oodle stream decoded by `kraken_decompressor.decompress(blob[4:], size)`; outputs matched declared sizes exactly and start with `MZx\0`.
- Trailer `0x215EBE0..0x215F200` (1,568 B): starts with 64 high-entropy bytes (`74 bd 7b 0b 13 32 32 84 ...`), then small counters (`0x40`, `0x40`, `-1`, `1`, `2`, `0x80000`, `0x2000000`) and qword pointer arrays into `a.dll` `.rdata` (`0x180108EB8`-`0x180109078` -> Oodle level/codec name strings `Fast`, `Kraken`, `Normal`, `Selkie`, `Hydra`, `LZHLW`, `LZBLW`, `LZNIB`, `LZB16`, `BitKnit`, `Leviathan`, `Mermaid`, `VeryFast`, `SuperFast`, `Optimal1..5`, `HyperFast1..4`, `subandf`, `suband3`) and `.text` (`0x1800D1D00`-`0x1800D1E60`, CRT/Oodle helper functions), then an ASCII `000102...99` hex table. This is Oodle decompressor runtime data, **not** a separate rules/signature blob. (The 64 leading bytes were not matched against SHA-512/BLAKE2b of the outer file; no signature verification was attempted.)

### 5.4 Extracted modules

#### Blob 1 -> `EasyAntiCheat_EOS.sys` (48,115,352 B)
- SHA-256 `5f74245c66de71f63c62048b0d9eb619a83ab2de1bad59b37886deb4845f5d9f`, MD5 `fbe48776fad4596e9d1daa0df261142d` - **byte-identical to `C:\Program Files (x86)\EasyAntiCheat_EOS\EasyAntiCheat_EOS.sys`** (hash in docs 07/16).
- PE32+ x64 native driver; TimeDateStamp `0x6B1923E5` = `2026-12-09 09:48:21Z`; ImageBase `0x140000000`, entry `0x2AC5F8`; 8 sections; VMProtect 3.x VM section (42.3 MB unnamed RX at `0x3B8000`); one import `FLTMGR.SYS!FltRegisterFilter`; valid Authenticode `Epic Games Inc.`; no embedded PE. Full static analysis: doc 07.
- System log filter load shows version `2026-12-09T10:48:21Z` (1 h local offset artefact of the driver's build timestamp representation).

#### Blob 2 -> `EasyAntiCheat_EOS.exe` (1,043,896 B)
- SHA-256 `8f4a4434f796c183b11cdfa281db4d1bc44e09f0ad9cd22db917cfdc485458bf` - **byte-identical to `C:\Program Files (x86)\EasyAntiCheat_EOS\EasyAntiCheat_EOS.exe`** (v1.6.0; docs 16/18).
- PE32 i386, 7 sections, TimeDateStamp `0x6B03D856` = `2026-11-23 06:08:22Z`, ImageBase `0x400000`, entry `0x83770`; service/setup host (`EasyAntiCheat_EOS_Setup` style strings, `AntiCheat.Info.DriverInitResult`, `EasyAntiCheat_EOS\Attestation`, `'%s' (pid: %i) is preventing EAC from starting`, Epic `datarouter` telemetry URLs, etc.); signed by `Epic Games Inc.` (per doc 16). Not a game-memory scanner (doc 18).

#### Blob 3 -> `b.dll` (23,795,712 B)

PE / headers:

| Field | Value |
|---|---|
| SHA-256 / SHA-1 / MD5 | `66565d82a236372595dc47a8406b4322c200ab79a6721aedd998e27c10263bd1` / `5eadae83012cb696746ea01ef7d4ed7a78a436bc` / `e4fc1c59e42f4764e39651f328ed7a0c` |
| Size / format | 23,795,712 B (`0x16B1800`); PE32+ (`0x20B`), x64 (`0x8664`), DLL (`Characteristics 0x2022`) |
| TimeDateStamp | `0x6B197F97` = **2026-12-09 16:19:35 UTC** (1m36s before a.dll's `16:21:11Z`) |
| Linker / ImageBase / EP | 14.0 / `0x180000000` / `0x1C80` (`xor eax,eax; ret` - a stub, DllMain-like or null entry) |
| SizeOfImage / headers | `0x1718000` / `0x400`; checksum `0x2FDD3E`; DllCharacteristics `0x160`; subsystem `2` (GUI) |
| Sections | 8 (below) |
| Data dirs | Export `0x2EDCB8` size `0x42`; Exception `0x170F000` size `0x891C` -> **2,925** `RUNTIME_FUNCTION` entries; BaseReloc `0x35E000` size `0x4434`; Debug `0x2EDB20` size `0x1C` (`RSDS` + zeroed GUID, age 1). **No import directory, no TLS directory, no resource directory, no security directory, no overlay.** |
| Exports | DLL name **`b.dll`**; **5 unnamed ordinal exports**: ord 1 RVA `0x136F32` (`e9 68 06 23 00` = `jmp 0x18036759F`, into VM section); ord 2 RVA `0x226790` (register-save `sub rsp,0xB8; mov [rsp+...], reg...` VM call gate); ord 3 RVA `0x2F3090` (data in `.data` BSS region; file bytes at that slot `0x180226700, 0x180226710`); ord 4 RVA `0x136D87` (`e9 ae 50 25 00` = `jmp 0x18038BE3A`, VM section); ord 5 RVA `0x2D3548` (`.rdata` data, next to the string `Corrupted packet flow` at `0x2D3550`). No named exports. |
| Authenticode | **No security directory / no embedded signature** (not individually signed on disk; verified by its loader/container path). |
| Overlay | none (file ends at `.pdata` raw end). |

Sections (`b.dll`):

| # | Name | VA | Virtual size | Raw ptr | Raw size | Entropy | Characteristics |
|---:|---|---:|---:|---:|---:|---:|---|
| 0 | `.text` | `0x00001000` | `0x002794DA` | `0x00000400` | `0x00279600` | 6.830 | `0x60000020` RX code (2.6 MB native/stub code) |
| 1 | `.rdata` | `0x0027B000` | `0x00077108` | `0x00279A00` | `0x00077200` | **5.497** | `0x40000040` R data (strings/certs/tables; high-entropy pockets at `0x2D5A00`-`0x2DFA00` ~7.0-7.98) |
| 2 | `.data` | `0x002F3000` | `0x00061BD0` | `0x002F0C00` | `0x00000200` | 2.998 | `0xC0000040` RW (raw 512 B, rest zero-fill/BSS) |
| 3 | *(unnamed)* | `0x00355000` | `0x0000771C` | `0x002F0E00` | `0x00007800` | 0.000 | `0x40000040` all-zero |
| 4 | `_RDATA` | `0x0035D000` | `0x000001F8` | `0x002F8600` | `0x00000200` | 4.248 | `0x40000040` |
| 5 | `.reloc` | `0x0035E000` | `0x00004434` | `0x002F8800` | `0x00004600` | 5.424 | `0x42000040` |
| 6 | *(unnamed)* | `0x00363000` | `0x013AC000` | `0x002FCE00` | `0x013AC000` | **6.642** | `0x68000000` RX **VM section (20.6 MB, 80.7% of image)** |
| 7 | `.pdata` | `0x0170F000` | `0x00009000` | `0x016A8E00` | `0x00008A00` | 6.383 | `0x48000000` |

VM / scanner characterization:
- Unnamed RX section at RVA `0x363000` (20.6 MB) is VMProtect-3.x-style generated VM code: byte-pattern counts `lea rsp,[rsp-0x1c0]` **5,905**, `mov rsp,r12` **5,770**, `mov [r12],rax` **5,209**, `imul r64,r64` 403,110; the export stubs jump directly into it. `.text` is 2.6 MB of native wrapper/stub code.
- Zero static imports (no import directory at all), no TLS, no named exports: matches the public corpus description of EAC's `b.dll` scanner module (`EasyAntiCheat_EOS.dll` / in-game module, ~24-25 MB, 0 imports, no TLS, direct syscalls). Raw byte occurrences of `0F 05` (`syscall` opcode): **79 in `.text` + 84 in the unnamed RX section** (~163 total occurrences, may include non-instruction immediates; public corpus cites ~106 direct syscall sites in a comparable b.dll). `int 2e` byte pairs: 2 in `.text`, 63 in VM section (noise/obfuscation).
- Embedded PE scan: only its own `MZ` at offset 0. No other valid PE. No `rules.bin`, no `base.bin` catalogue, no `a.dll` name, no `eac_usermode`, no `usermode`, no `RobRun`, no `ROB RUN`, no `GameAssembly`, no `\\.\`/`\Device\`/`Global\`/`pipe\` ASCII strings, no product/deployment/sandbox IDs (`7bac88ee...`, `ad3b9ef1...`, `6e439349...`).

Readable strings inside `b.dll` (sparse - the rest is VM bytecode):
- **All 16 `game_error.*` localization keys** (`002EB19D`-`002EB562`): `error_corrupted_memory`, `error_system_configuration`, `error_violation`, `error_system_version`, `error_file_version`, `error_tool_forbidden`, `error_module_forbidden`, `error_file_forbidden`, `error_virtual`, `error_corrupted_network`, `error_service_unavailable`, `error_catalogue_not_found`, `error_file_not_found`, `error_catalogue_corrupted`, `error_certificate_revoked`, `executable_not_hashed`.
- **Violation messages** (`002DA820`-`002DAA30`): `Easy Anti-Cheat Hash Catalogue not found`, `Corrupt Easy Anti-Cheat Hash Catalogue`, `EAC index certificate revoked`, `Unknown file version`, `Missing required file`, `Unknown game file`, `Untrusted system file`, `Forbidden module`, `Corrupted memory`, `Forbidden tool`, `Internal anti-cheat error`, `Corrupted packet flow`, `Cannot run under Virtual Machine.`, `Forbidden system configuration`, `Could not locate game executable entry in the catalogue.`, `Easy Anti-Cheat service is unavailable`.
- **Config / localization / module names** (UTF-16 and ASCII): `Config file data empty`, `Config parsing error`, `Expected an expression at position %i`, `Expected '{' at position %i`, `Expected '=' at position %i`, `No localization directory specified`, `EasyAntiCheat\Localization\`, `EasyAntiCheat/Certificates/`, `EAC_LAUNCHERDIR`, `SteamPath`, `base`, `*.cfg` list (`en_us.cfg`, `zh_tw.cfg`, ...), `*.xml`, `.cer`, `game.bin`, `\\?\GLOBALROOT\Device\`, `\\?\`, `SysWOW64`, `System32`, `U82W_ERROR`, `%04d-%02d-%02d`, date format string.
- **Module/process names**: `ntdll.dll`, `apphelp.dll`, `mswsock.dll`, `imm32.dll`, `scrobj.dll`, `bassmididrv.dll`, `physxupdateloader.dll`, `bassmidi.dll`, `user32.dll`, `ws2_32.dll`, `dnsapi.dll`; `McSvHost.exe`, `MsMpeng.exe`, `CSFalconService.exe`, `CrowdStrike`, `McAfee`, `Windows Defender`. (Likely system-DLL name/security-product lists; they are in `.rdata`, no context given.)
- **Crypto/TLS/TPM**: extensive mbedTLS-style strings (`TLS-RSA-WITH-AES-...` suites, `extended master secret`, `key expansion`, `client finished`, `server finished`, `NoConnectionResetV2A-E`, `MessageTooSmallA-D`, `MessageTooLarge`, `MMCorruptedData`, `SHA512`, `SHA1`, `secp256r1`, `secp384r1`, `secp521r1`, `eckey.Q`, `rsa.N`, `rsa.E`, `EC_DH`, `ARM64`, `x86-64`, `x86-32`, `%u.%u %s (Build %u.%u)`); a TLS-DF (RFC 5705) label-like buffer; `Spec ID Event03` (TPM 2.0 event-log format string); `01DB42` (build date tag); other C-runtime/HTTP strings (`POST `, `GET `, `CONNECT %s:%d HTTP/1.1`, `Host: %s`, `N: %s`, `P: %s`, `C: %i`, `Key not found '`, `Section not found '`, `Identifier syntax error: expected "<section>.<key>"`).
- **Embedded X.509 certificate (DER, 1,511 B) at `.rdata` `0x2D25E0`** (`30 82 05 E3 30 82 03 CB ...`, SHA-256 `7b542639508020b157d65aae399699ee4242a1e03f95c5fed89133666bf6c7ed`):
  - Subject `CN=Anti-Cheat Integrity Intermediate CA1, OU=Online Services, O=Epic Games, L=Cary, ST=North Carolina, C=US`; Issuer `CN=Anti-Cheat Integrity CA1, OU=Online Services, O=Epic Games, L=Cary, ST=North Carolina, C=US`; notBefore `2020-07-02T12:17:17Z`, notAfter `2100-07-02T12:17:17Z`; RSA 4096; serial `-0xa8e9f5ae6f1a6f8` (non-positive encoded serial); same 1,511-byte DER is embedded in `a.dll` `.rdata` at `0xFD3C0`.
- **Embedded CRL (DER, 756 B) at `.rdata` `0x2D22E0`** (`30 82 02 F0 ...`): issuer `CN=Anti-Cheat Integrity Intermediate CA1, OU=Online Services, O=Epic Games, L=Cary, ST=North Carolina, C=US`; thisUpdate `2020-07-15T00:00:00Z`, nextUpdate `2050-07-14T23:59:59Z`; `cryptography` parses it as an X.509 CRL. Used for integrity catalogue/certificate validation.
- **No plaintext rule/signature text** (no tool names, no module blacklist, no memory-scan patterns, no product config) in `b.dll` readable strings. Its detection logic and any embedded constants live inside the VM section / encrypted data, not in readable form.

### 5.5 Where the "detection targets / rules / product config" actually are

- **Pre-game launcher checks (plaintext in `a.dll` `.rdata`, listed in 5.2):** debugger present, kernel debugger, DSE disabled, Driver Verifier, DTrace, Safe Mode, patch boot loader (incl. KPP disabled), kernel modification, DotLocal DLL redirection, virtual machine, forbidden driver/tool/process names (list above), driver signature/missing/unrecognized, certificate/config validation, game path constraints (UNC, case-sensitive, 64-bit), memory/disk/privileges, instance limit.
- **In-game EOS/EAC agent (`b.dll`):** carries the EOS integrity-catalogue error enum, service/certificate/CRL handling, and a 20.6 MB VM-protected scanner body. No rule table, no product ID, no signature list in plaintext.
- **Per-title catalogue/config:** not inside the `.eac`; the title-specific pieces are the local bootstrapper/cert files (`base.bin` integrity hash catalogue, `base.cer` product catalogue signing cert subject `CN=7bac88ee...`, `runtime.conf`, `Settings.json`) documented in doc 16. `b.dll` itself is title-agnostic (Rob Run's product/deployment IDs appear only in the bootstrapper logs, `Settings.json`, registry, and cache path, not in the extracted modules' readable strings).
- **No `eac_usermode_*.dll` stub and no `rules*.bin`** were found in the cache folder, in `a.dll`'s `.data` (3 blobs only), inside `b.dll` (no embedded PE), or in local AppData/ProgramData searches for those names. If a separate usermode stub or rule file is used by this build, it is not stored in the inspected cache.

---

## 6. Answers to the specific questions

| Question | Answer |
|---|---|
| Format: PE? custom container? encrypted? | Raw `.eac` is **not** a PE and is **not** encrypted - it is EAC's keyless tail-to-head byte-chain codec over a PE. Decoded it is a PE32+ x64 **`a.dll`** (VMProtect-3.x-protected launcher, Authenticode valid Epic Games Inc.). Its `.data` is an **Oodle/Kraken blob store** (3 modules, self-length-marked, chain-codec only on blobs 1-2) plus Oodle runtime tables. |
| Magic / header | Raw: no magic (`a7 d5 7e 0a ...`, codec pattern). Decoded `a.dll`: `MZx\0` (`4D 5A 78 00`), `e_lfanew 0x78`, `PE\0\0`, PE32+ x64, 7 sections, entry `0xBF165`. Blob payloads: `u32le output_size` + Oodle stream (no ASCII magic). Blob markers: `u32 blob_len` twice + zeros. |
| Strings | `a.dll` `.rdata`: launcher success/error messages, all `launcher_error`/`bugreport` keys, forbidden tool/driver name list, AV names, EAC object/registry names, CA text, Oodle level names, TLS library strings. `b.dll` `.rdata`: 16 `game_error.*` keys + violation messages, config/localization parser strings, DLL names, TLS/TPM strings, CA cert + CRL. No title IDs/rules in either. |
| Entropy | Raw `.eac` ~8.000; decoded `a.dll` 7.984 (`.text` 6.759, `.rdata` 6.549, `.data` **7.9974**, unnamed RX 6.680); extracted `b.dll` 6.698 (`.text` 6.830, `.rdata` 5.497, VM RX 6.642); driver 6.685; EXE 6.576. |
| Embedded PE / `b.dll` / `eac_usermode_*.dll` / rules? | Embedded PEs: **yes - 3**: `EasyAntiCheat_EOS.sys` (48.1 MB, identical to installed), `EasyAntiCheat_EOS.exe` (1.04 MB, identical to installed), **`b.dll`** (23.8 MB, in-game module). `eac_usermode_*.dll`: **not present**. `rules`/catalogue file: **not present** in the container. |
| Anything useful extracted | (a) all three modules decompressed and hashed; (b) full plaintext launcher check/blacklist strings from `a.dll`; (c) `b.dll` export table (5 unnamed ordinals), section map, zero-import/no-TLS/signed-less profile, VM metrics; (d) embedded `Anti-Cheat Integrity Intermediate CA1` cert (SHA-256 `7b542639...`) and CRL bytes; (e) exact container layout + reproducible codec/Oodle extraction scripts. |

---

## 7. Cross-references and limitations

Cross-references:
- `analysis/eac/07_eac_unpack.md` - `EasyAntiCheat_EOS.sys` static audit (identical SHA-256 `5f74245c...`; VMProtect 3.x, 1 import, valid Epic Authenticode).
- `analysis/eac/13_public_research.md` - public `b.dll`/EAC-EOS reversal corpus, VM hash-scan chains, module CDN format.
- `analysis/eac/15_ban_cause_audit.md` - incident timeline (`E-0503` at 18:11 session, kd2.log 18:11:05, ban within the hour).
- `analysis/eac/16_eac_config_certs.md` - `Settings.json`, `base.bin`/`base.cer`/`runtime.conf`, registry `ErrRpt_*`, auth codec, prior first-pass `.eac` hash.
- `analysis/eac/18_eac_memory_scans.md` - `EasyAntiCheat_EOS.sys`/`EasyAntiCheat_EOS.exe` roles and memory-scan surface.

Limitations:
- No module was executed or emulated; `a.dll`/`b.dll` VMs were not devirtualized. Extraction is static: chain codec + `u32le size` + `kraken_decompressor` Oodle/Kraken decode; the three outputs verified as PE (`MZx\0`), exact declared sizes, and two match installed files by SHA-256.
- The 64 leading bytes of the `.data` trailer were not identified (not matched against SHA-512/BLAKE2b of the file); they look like Oodle/runtime state.
- `b.dll`'s 20.6 MB VM section was only profiled by byte patterns (no devirtualization, no runtime dump), so embedded detection logic/rule constants inside it are not recovered here; no readable rule tables exist in its plaintext sections.
- CDN contents were not re-fetched; the on-disk cached `.eac` (and its decoded blob1/2 hashes matching the installed driver/exe) is the analyzed artifact.
- EAC launcher logs contain no PIDs, player IDs, scan/violation messages; the only per-run correlation comes from timestamps plus System event log, `kd2.log`, and the game's Unity logs.
- The System log was cleared at `17:47:48` local (oldest surviving event), so EAC driver load/unload events for runs 1-5 are not available; `Player.log`/`Player-prev.log` retain only runs 8 and 7 respectively (the run-6 game log was overwritten). E-0503 for the 18:11 session remains user-reported.
- Auth token/access token values are shown only as the truncated prefixes the game itself logged (`XARQrQxy...`, `D63C9E1F...`).

Artifacts produced this pass:
- Scripts (in `analysis/eac/`): `_eac21_analyze.py` (codec + PE + cert table + embedded-PE scan), `_eac21_strings.py` (strings/keywords), `_eac21_data.py` (`.data` profile, `.rdata` dump), `_eac21_entmap.py` (entropy map), `_eac21_blobs.py` (self-length marker scan), `_eac21_unpack.py` (blob extraction + chain codec + Oodle/Kraken decompress), `_eac21_layout.py` (markers/trailer), `_eac21_trailer.py`, `_eac21_certs.py`/`_eac21_certs2.py` (embedded cert/CRL), `_eac21_bdll.py`/`_eac21_bdll2.py`/`_eac21_bdll3.py`/`_eac21_bstr.py`/`_eac21_bstr2.py` (b.dll PE/exports/strings), `_eac21_metrics.py` (VMP/syscall counts, cache listing), `_eac21_region.py`, `_eac21_code.py`.
- Generated outputs (under `%LOCALAPPDATA%\Temp\opencode\eac21\`): `decoded.bin` (a.dll), `blob1_mod.bin` (driver), `blob2_mod.bin` (EXE), `blob3_mod.bin` (b.dll), `trailer.bin`, `bdll_cert.der`, strings dumps, and text outputs per script. Nothing under `%APPDATA%\EasyAntiCheat` was modified.
