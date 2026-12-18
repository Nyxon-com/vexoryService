# 12 — ROB RUN launch chain: bootstrapper → EAC service/driver → in-game EOS AntiCheat

**Date:** 2026-12-16
**Scope (read-only):**
- `C:\Program Files (x86)\Steam\steamapps\common\Rob Run\start_protected_game.exe`
- `...\Rob Run\ROB RUN.exe`, `...\Rob Run\ROB RUN_Data\`, `...\Rob Run\GameAssembly.dll`, `...\Rob Run\UnityPlayer.dll`
- `...\Rob Run\EasyAntiCheat\Settings.json`, `...\fix_eac.bat`, `...\install_script.vdf`
- `...\Rob Run\ROB RUN_Data\Plugins\x86_64\EOSSDK-Win64-Shipping.dll`
- `C:\Program Files (x86)\EasyAntiCheat_EOS\EasyAntiCheat_EOS.exe`, `.exe.bak`, `EasyAntiCheat_EOS.sys`
- Local EAC cache/logs under `%APPDATA%\EasyAntiCheat\7bac88ee604f45689f68596156b03a67\ad3b9ef1c6fb44d1b5339d9dbb2033e9\`
- `RobRunLoader.exe --protected` launch parameters from `loader\loader_main.cpp` (source only; loader was not run).

**Method:** static PE/capstone/rizin analysis, header/import/export/section parsing, on-disk cache decoding, read-only registry/state inspection, and `Get-AuthenticodeSignature`. Ordinary read-only caches/logs were inspected. No game/EAC file was modified, no service was started, no driver was loaded, and no game process was launched. Decoded module copies exist only under the OpenCode temp folder.

**Evidence labels:**
- **[STATIC]** — proven from the on-disk binary/disassembly in this pass.
- **[DOC]** — vendor documentation / prior report in this series (`07`, `13`, `16`).
- **[COMM-CLAIM]** — public reversal/community claim; not byte-proven in this build.

---

## 1. Verdict up front

| Question | Answer |
|---|---|
| What does `start_protected_game.exe` do? | EAC EOS **Bootstrapper 1.9.4** (EasyAntiCheat Oy signed, valid). Reads `EasyAntiCheat\Settings.json`, takes a single-instance semaphore, downloads/refreshes and verifies the game's EAC **module** (`easyanticheat_x64.eac`, decoded size 37,092,280 B, Epic-signed), maps it in-process, calls its export `a` initialization, then **itself creates `ROB RUN.exe`** with `CreateProcessW`. It does **not** start an SCM service directly. |
| Does it start a service / pass arguments? | No SCM imports in the bootstrapper. Service control is delegated to the decoded module (`a.dll`), which imports `OpenSCManagerW`, `OpenServiceW`, `StartServiceW`, `ControlService`, `QueryServiceStatus/ConfigW`. The service is `EasyAntiCheat_EOS` (`EasyAntiCheat_EOS.exe`, v1.6.0); its `ServiceMain` expects argument vectors (`argc==2` → one argument parsed as decimal PID; `argc==3` → two-argument branch). |
| How does EAC attach to `ROB RUN.exe`? | Bootstrapper launches the game directly (not via the service). The service opens the game process with **`OpenProcess(SYNCHRONIZE, pid)` only**, maps a 96 MiB global section `Global\EasyAntiCheat_EOSBin`, creates events `Global\EasyAntiCheat_EOSEventModule/Driver/Game`, and runs an event/driver-maintenance loop. In-game attachment is performed by the EAC runtime/kernel driver and the EOS `EOS_AntiCheatClient_*` session (`BeginSession` etc.), not by the bootstrapper or service injecting threads. |
| Is the game launched suspended and resumed? | **No.** Bootstrapper `CreateProcessW` flags are `0x04000400` = `CREATE_NO_WINDOW | CREATE_UNICODE_ENVIRONMENT`, handles inherited = FALSE, environment = NULL, no `CREATE_SUSPENDED`. Neither the bootstrapper nor `EasyAntiCheat_EOS.exe` imports `ResumeThread` / `SuspendThread` / `CreateRemoteThread` / `WriteProcessMemory`. Window appeared ~1.9 s after the launch state; no user-mode suspend/resume step exists. |
| Does the bootstrapper hash game files? | **No.** The bootstrapper's only hashing is around its downloaded module cache (SHA-1 metadata, Authenticode certificate validation via temp file, CryptoAPI hash imports). It does not open/read/hash `ROB RUN.exe`, `GameAssembly.dll` or `UnityPlayer.dll` for integrity; it only extracts the game icon. Game-file hashing belongs to the EAC integrity catalogue/`base.bin` and the EAC runtime/driver/EOS side. |
| Are notifications registered? (`PsSetCreateProcessNotifyRoutine*`, thread/image notify, `ObRegisterCallbacks`) | **Not statically provable in this build.** The installed driver (`EasyAntiCheat_EOS.sys` 3.2.0) is VMProtect-virtualized; its only import is `FLTMGR.SYS!FltRegisterFilter` and `DriverEntry` jumps straight into the VM. The public byte-verified corpus for late-2026 EAC EOS lists `PsSetCreateProcessNotifyRoutineEx`, `PsSetCreateThreadNotifyRoutine`, `PsSetLoadImageNotifyRoutine`, `ObRegisterCallbacks`, `CmRegisterCallbackEx`, `FltRegisterFilter`, ETW-TI. Treat that as **[COMM-CLAIM]** for this exact pin until a live dump of the `FLT_REGISTRATION` table and resolved API pointers is taken. |
| Does EAC hash game files before/after launch? | The game ships an **EAC v5 integrity hash catalogue** `EasyAntiCheat\Certificates\base.bin` (151,259 B, RSA-2048/SHA-256 signed under `base.cer`; body encoded; 434 entry-count candidate in header) plus signed `runtime.conf`. The bootstrapper does not read it; the EAC module/driver/EOS runtime consumes catalogues (`game_error` keys: `executable_not_hashed`, `error_file_version`, `error_file_not_found`, `error_file_forbidden`, `error_system_version`, `error_module_forbidden`, `error_corrupted_memory`). Per vendor/public docs this is checked at session start and continuously in-session; local static analysis cannot decode which of the three files are individually listed. |
| What checks happen on modules loaded into the game? | Official EOS violation classes cover `GameFileMismatch`, `RequiredGameFileNotFound`, `UnknownGameFileForbidden`, `SystemFileUntrusted`, `ForbiddenModuleLoaded`, `CorruptedMemory`. The installed driver's `.rdata` contains masked `.text`/`PAGEKD` prologue pattern records and Wintrust/AuthentiCode policy strings, and the decoded module contains certificate/catalogue strings; the actual per-module check code sits in VMProtect bytecode / the in-game EAC runtime and is not statically traced here. |
| Does `--protected` via `start_protected_game.exe` differ from EAC's normal Steam launch? | Not in the bootstrapper's logic. `RobRunLoader --protected` passes one extra positional argument (`"ROB RUN.exe"`); the bootstrapper only interprets `--verbose` and `-anticheat_settings=` and ignores positional arguments. `executable` always comes from `Settings.json`. Differences are external: parent is `RobRunLoader.exe` (not `steam.exe`), `CREATE_NEW_PROCESS_GROUP`, loader env (`SteamAppId`/`SteamGameId`; in fallback `SC_LAUNCH`/`SC_APPINIT`+HKCU), loader/console/D3D11 probe and the kernel transport traces already present, then post-window payload delivery. The genuine EAC module/session is still used; that is also why `E-0503` can still surface. |

---

## 2. Artifact inventory (hashes / signatures / versions)

| Artifact | Size | SHA-256 / SHA-1 | Publisher / version | Timestamp (UTC) |
|---|---:|---|---|---|
| `start_protected_game.exe` | 3,993,896 | SHA-256 `46d2552552ac95c436389a2c9f1aba6fda37ab998acf9b9ee026f3262dd70c53` | Valid, **EasyAntiCheat Oy**; EOS Bootstrapper **1.9.4**, x86-64 | 2026-03-25 05:12:57 (`0x69C36ED9`); PE date string `Mar 25 2026 05:12:33` |
| `ROB RUN.exe` | 677,432 | SHA-256 `2dcc22ca9c5c712df7ee6d2491e6da87347edb1555ee876fbdee8378692ec411` | Valid, **AP Kefir LTD**; Unity 6000.3.29.9884414 | 2026-11-11 20:43:47 (`0x6AF4D383`) |
| `UnityPlayer.dll` | 36,832,680 | SHA-256 `410852b9efc50a720bba9b110930e7d1ab9dbb00f35499b4f84e3d1172f093f1` | Valid, Unity Technologies SF; 6000.3.29.9884414 | 2026-11-11 20:55:44 (`0x6AF4D650`) |
| `GameAssembly.dll` | 148,324,352 | SHA-256 `8587b1e5d74321c855305d3ed38529b857e18c27912859c5d4ffc6bd349c8f7e` | **NotSigned** (normal for IL2CPP output); `.text` 7.87 MB, `il2cpp` section 100.7 MB | 2026-12-11 13:41:35 (`0x6B1BFD8F`) |
| `EOSSDK-Win64-Shipping.dll` | 19,921,848 | SHA-256 `f947866b3a728912c2f7a50894b239a8f0944836aed4dd0e24e270e72a6946da` | Valid, **Epic Games Inc.** | 2026-11-04 00:38:23 (`0x6AEA7E7F`) |
| `EasyAntiCheat_EOS_Setup.exe` (game folder) | 985,896 | SHA-256 `8b60d4e8962ee5b4b7130afabb029673e284367bc22a590293d14f089c9f46a0` | Valid, EasyAntiCheat Oy; setup 1.5.9 | — |
| `EasyAntiCheat_EOS.exe` installed | 1,043,896 | SHA-256 `8f4a4434f796c183b11cdfa281db4d1bc44e09f0ad9cd22db917cfdc485458bf`; SHA-1 `0b4be516011dad41070d597287923d234e467923` | Valid, **Epic Games Inc.**; Product **Easy Anti-Cheat Service (EOS) 1.6.0**, x86-32 | 2026-11-23 06:08:22 (`0x6B03D856`); date string `Nov 23 2026 06:08:10` |
| `EasyAntiCheat_EOS.exe.bak` | 1,041,336 | SHA-256 `0bbe6d48f45fc155f1c1d029df8de67f221b7329010164eda2dd06d7978340b9`; SHA-1 `9c0db18e3d4a22d48954c703ee337d2d4dfd2dcd` | Valid, Epic Games Inc.; **1.5.9** | 2026-09-09 14:20:48 (`0x6AA16B40`); date string — |
| `EasyAntiCheat_EOS.sys` | 48,115,352 | SHA-256 `5f74245c66de71f63c62048b0d9eb619a83ab2de1bad59b37886deb4845f5d9f`; SHA-1 `231684c793ef421c3c6a689f6a673097eebe243b` | Valid, **Epic Games Inc.**; `Easy Anti-Cheat (EOS) driver` **3.2.0**, x86-64, VMProtect 3.x | 2026-12-09 09:48:21 (`0x6B1923E5`) |
| Cached `easyanticheat_x64.eac` | 37,092,280 | SHA-1 `4a71f4403b18dbd72242089e353f4152c1878508` (matches `.metadata` `sha1=`); SHA-256 `0f819b41d981cfcff064110163c27c3d5f3ed9f4116d54c87819ea72beafc086` | keyless tail-to-head coded container; decodes to PE32+ DLL | cache mtime 2026-12-16 18:35:55 |
| Decoded `a.dll` (analysis copy in temp) | 37,092,280 | SHA-256 `731e462978f757996702ebbdff0687501651674b437713ecf51e8e432045ed4b`; SHA-1 `e1f0974fae06205f30b4f25c0199687920dd22ec` | Authenticode Valid, **Epic Games Inc.**; exports `a`..`e`; PE ts `0x6B197FF7` = 2026-12-09 16:21:11 UTC | 2026-12-09 16:21:11 |

**Service state at audit time:** service key `HKLM\SYSTEM\CurrentControlSet\Services\EasyAntiCheat_EOS`: `ImagePath = "C:\Program Files (x86)\EasyAntiCheat_EOS\EasyAntiCheat_EOS.exe"`, `Type = 16` (own-process service), `Start = 3` (demand), `ObjectName = LocalSystem`; **Stopped**. Driver service `EasyAntiCheat_EOSSys` is not present at rest (created/removed transiently by the service/module). `.exe.bak` is the previous shipped 1.5.9 binary and is itself validly Epic-signed — not tampering; EAC's own service update strings include `.bak` handling. `fix_eac.bat` merely runs `EasyAntiCheat_EOS_Setup.exe install <productid>` then `EasyAntiCheat_EOS.exe repair`.

Cache/log directory:
`%APPDATA%\EasyAntiCheat\7bac88ee604f45689f68596156b03a67\ad3b9ef1c6fb44d1b5339d9dbb2033e9\`
contains `easyanticheat_x64.eac`, `.metadata` (`sha1=...`, `etag="f05ad9f6d8e606eb0837f4948dcb9497"`), `anticheatlauncher.log` and timestamped backups.

---

## 3. End-to-end chain

```
steam.exe / steamwebhelper  (normal launch, no extra args)
   OR
RobRunLoader.exe --protected
   │  CreateProcessW("\"start_protected_game.exe\" \"ROB RUN.exe\"",
   │                 cwd=game dir, CREATE_NEW_PROCESS_GROUP, env inherited)
   ▼
start_protected_game.exe  [EAC EOS Bootstrapper 1.9.4, x86-64, signed EasyAntiCheat Oy]
   ├─ reads EasyAntiCheat\Settings.json (product/sandbox/deployment id, executable, title, splash, flags)
   ├─ parses its own command line (only --verbose, -anticheat_settings=; other args ignored)
   ├─ CreateSemaphoreA("EasyAntiCheatLauncherSemaphore") + WaitForSingleObject(0)  -> single instance
   ├─ HTTP(S) GET modules-cdn.eac-prod.on.epicgames.com/modules/<productid>/<deploymentid>/win64
   │     If-None-Match: <etag>; 304 -> reuse cached easyanticheat_x64.eac
   │     200 -> download 37,092,280 B, cache .eac + .metadata
   ├─ decode .eac (keyless byte-chain codec) in memory -> PE32+ module a.dll (Epic Games Authenticode valid)
   ├─ write decoded module to temp file, validate its Authenticode/signing certificate, delete temp file
   ├─ map module in memory; resolve 4 exports (ordinals/indices -3,-4,-5,-9 -> a/b/c/e)
   ├─ call module export a(init struct {tag=2, callback 0x14004BF50, launcher*, product/deployment/sandbox strings})
   │     module `a.dll` internally: SCM/driver/service handshake
   │       - opens/creates Global\EasyAntiCheat_EOSBin / EventModule / EventDriver / EventGame
   │       - starts/validates service EasyAntiCheat_EOS; pushes driver delivery to 96 MiB EOSBin section
   │       - EAC service EasyAntiCheat_EOS.exe (LocalSystem) validates & loads EasyAntiCheat_EOS.sys
   │         (service name EasyAntiCheat_EOSSys), maps Global\EasyAntiCheat_EOSBin, opens game by PID
   │       - export returns 1 (else bootstrapper aborts with "Module initialization failed with {0}")
   ├─ state machine launch:
   │     CreateProcessW(lpApplicationName=<game path from Settings.json>,
   │                    lpCommandLine="\"ROB RUN.exe\" <extra args>",
   │                    bInheritHandles=FALSE, dwCreationFlags=0x04000400,
   │                    lpEnvironment=NULL, lpCurrentDirectory=<work dir>,
   │                    STARTUPINFO{dwFlags=STARTF_USESHOWWINDOW, wShowWindow=SW_SHOWNORMAL})
   │       -> NO CREATE_SUSPENDED, no debug flags
   │     OpenProcess(0x101001, pid) [SYNCHRONIZE|QUERY_LIMITED_INFORMATION|TERMINATE];
   │     AllowSetForegroundWindow(pid)
   ├─ monitors windows for the game window; hides splash/bootstrapper when visible
   └─ wait_for_game_process_exit=true -> WaitForSingleObject(game process),
        GetExitCodeProcess, exits with the game's exit code
   ▼
ROB RUN.exe (Unity 6000.3.29f1 IL2CPP)
   ├─ loads UnityPlayer.dll, GameAssembly.dll, EOSSDK-Win64-Shipping.dll (Epic-signed), Data\Plugins\...
   ├─ managed Battle.AntiCheat.AntiCheatBattleUpdater / EosAntiCheatModel call EOS_AntiCheatClient_BeginSession
   ├─ EOSSDK AntiCheatClient implementation runs the live EAC client (unless EOS_USE_ANTICHEATCLIENTNULL)
   └─ EAC kernel driver (EasyAntiCheat_EOS.sys) / service / EOS layer perform session checks and report
        IntegrityViolation / SecurityViolation -> managed SecurityViolationError -> server disconnect (E-0503)
```

---

## 4. `start_protected_game.exe` static dissection

Image base `0x140000000`. All addresses below are VA unless RVA is stated.

### 4.1 Entry, arguments, options

- `main` implementation `0x14004ACD0`:
  - `GetCommandLineW` → own command line split by Windows-quoted argument parser `0x1400377F0` into `std::vector<std::string>` (UTF-16→UTF-8 via `0x140021FDA0`, which calls `CommandLineToArgvW` + wide conversion, then enters `0x14004ACD0`).
  - Copies argv into launcher object fields `+0x5E8..+0x5F0` (`0x14004B2EF` calls `0x140035CB0`; `0x1400335B0` copies the vector).
  - `0x140035CB0`: option/analytics init; iterates argv looking only for `--verbose` (`0x14003634E`), starts `AnalyticsWorker` thread (`0x140019780`), logs `"Failed to start AnalyticsWorker background thread!"` on failure.
  - `0x140038AB0`: iterates the same argv vector; any arg with prefix `-anticheat_settings=` (`0x140038B18`) overrides the settings file path; otherwise appends `Settings.json` (`0x140038E90`) to the working directory.
  - **No positional-argument handling.** Extra args (e.g. `"ROB RUN.exe"` passed by `RobRunLoader --protected`) are ignored. Game path is always the `executable` field of `Settings.json`.
- Single-instance gate (`0x14004B1BD`..`0x14004B2B1`): `CreateSemaphoreA(NULL, 1, 1, L"EasyAntiCheatLauncherSemaphore")`, `WaitForSingleObject(h, 0)`; on failure/error exits with `"Failed at essential procedures, please run the system repair."` / `"Only a single instance of Easy Anti-Cheat launcher is allowed to run at any given time."`
- Settings parser `0x140047C40` reads JSON keys (strings at `.rdata`):
  `productid` (`0x35E3B0`), `sandboxid` (`0x35E3D0`), `deploymentid` (`0x35E3C0`), `executable` (`0x35E3F8`), `requested_splash` (`0x35E3E0`), `wait_for_game_process_exit` (`0x35E410`), `title` (`0x35E404`), `environment` (`0x35E440`), `hide_gui` (`0x35E430`), `hide_bootstrapper` (`0x35E468`), `allow_null_client` (`0x35E450`), `hide_logo_animation` (`0x35E4A0`).
  Local `Settings.json` uses: title `ROB RUN`, executable `ROB RUN.exe`, productid `7bac88ee604f45689f68596156b03a67`, sandboxid `6e439349f57d46d583e3ef43827245de`, deploymentid `ad3b9ef1c6fb44d1b5339d9dbb2033e9`, requested_splash `EasyAntiCheat/SplashScreen.png`, `wait_for_game_process_exit=true`, `hide_bootstrapper=false`, `hide_gui=false`.
- Environment controls (strings + code):
  - `EOS_USE_ANTICHEATCLIENTNULL` — read in loader init `0x140024E21`; if present the bootstrapper logs "Debug environment variable (%s) was present, launching with null client..." and takes the null-client path. In `0x14004B...` state init it sets `SetEnvironmentVariableW("EOS_USE_ANTICHEATCLIENTNULL", L"1")` into its own process before spawning the game when live module init is deliberately skipped (null-client launch).
  - `EOS_ANTICHEAT_BOOTSTRAPPER_IMMEDIATE_EXIT_ON_ERROR`, `EOS_ANTICHEAT_BOOTSTRAPPER_RUN_IN_HEADLESS_MODE` — UI/lifecycle controls (`0x1400370BA`, `0x1400372BA`).
  - Wine detection (`0x14001CF80`) has separate module-mapping path (`0x140035300` Wine branch → `0x14001D9F0`, exports `a`..`d` by name); native Windows path is described below.

### 4.2 Module acquisition, cache and validation

- Downloader/state machine string refs: CDN URLs at `0x14035C980/0x14035C9E0`, `User-Agent: EasyAntiCheat-Client/1.0`, `Accept: application/octet-stream`, `Accept-Encoding: identity`, `If-None-Match: ` + etag, `ETag`. Function `0x140027520` handles CDN request; `0x140028D0C` handles "Anti-cheat service disabled on backend."; `0x1400276C3` "Downloading undeployed anti-cheat module, build id: ".
- Observed log sequence (latest):
  - `17:35:31.673` Connecting to `https://modules-cdn.eac-prod.on.epicgames.com/modules/7bac88ee604f45689f68596156b03a67/ad3b9ef1c6fb44d1b5339d9dbb2033e9/win64`
  - `17:35:31.926` Connect result `No error (0)` Response Code `304` → `No update needed.`
  - Earlier run `16:30:53→16:31:04` shows Response Code `200`, `Downloaded 37092280 bytes in 9386 ms`.
  - Cache: `%APPDATA%\EasyAntiCheat\<productid>\<deploymentid>\easyanticheat_x64.eac` + `.metadata` (`sha1=<raw-sha1>`, `etag="..."`). Raw SHA-1 matches metadata.
- Codec: same keyless tail-to-head byte-chain codec as `runtime.conf` ([16] §6.1). Decoding the cached `.eac` in full yields a valid PE32+ DLL (MZ at 0, 37,092,280 B) — `a.dll` (internal section/PDB not needed). Decoded image: ImageBase `0x180000000`, EP RVA `0xBF165`, timestamp 2026-12-09 16:21:11 UTC, sections `.text` (0xEF64A RVA), `.rdata` (0x19EF0), `.data` (0x21A03C0 RVA — 35 MB data/VM payload), `.pdata`, `_RDATA`, `.reloc`, unnamed RX section RVA `0x22B2000` size `0xF1000` (VMProtect-style, exports jump into it). Authenticode: **Valid, Epic Games Inc.**
- Exports: ordinal 1 `a` RVA `0xCF47A` → jumps to `0x1822B25B8` (VM section); `b` `0xCF4EA` → `0x1822B8E3D`; `c` `0xCF519` → `0x1822B5A58`; `d` `0x9624` (tiny native helper at `0x180009624`: `ret`, then `0x180009626` computes `(rcx<<0x24)|r8 + 0x38`); `e` `0xCF54A` → VM.
- Imports of decoded module: `KERNEL32.dll` (CloseHandle, CreateEventW, CreateThread, DeleteFileW, GetExitCodeProcess, GetLastError, GetLocaleInfoW, GetModuleHandleW, GetProcessHeap, GetSystemTimeAsFileTime, GetTempPathW, HeapAlloc, HeapFree, LoadLibraryW, MapViewOfFile, OpenEventW, OpenFileMappingW, OpenProcess, OutputDebugStringA, SetEnvironmentVariableW, SetEvent, UnmapViewOfFile, WaitForSingleObject, WaitForSingleObjectEx); `ADVAPI32.dll` (CloseServiceHandle, ControlService, OpenSCManagerW, OpenServiceW, QueryServiceConfigW, QueryServiceStatus, StartServiceW). No `WriteProcessMemory` / `CreateRemoteThread` / `ResumeThread` / `SuspendThread` / `VirtualAllocEx`.
- Native module code calls `OpenSCManagerW` (`0x18009618F`, `0x1800A2833`), `OpenServiceW` (`0x180096210`, `0x1800964C0`, `0x1800A286E`), `QueryServiceStatus` (`0x18009623A`, `0x1800964DD`, `0x1800A297A`), `StartServiceW` (`0x18009663F`, `0x18009A54E`), `ControlService` (`0x18008D0D9`); opens the global events/section with `OpenEventW` (`0x18009A89D/8BC/8EF`), `OpenFileMappingW` (`0x18009A9CA`), `MapViewOfFile` (`0x18009A9F9`). Its wide strings include `EasyAntiCheat_EOS\EasyAntiCheat_EOS.sys`, `Global\EasyAntiCheat_EOSBin`, `Global\EasyAntiCheat_EOSEventModule/Driver/Game`, `Software\Wow6432Node\EasyAntiCheat_EOS`, `ErrRpt_*`, `base.cer`, `runtime.conf`, `EasyAntiCheat\Certificates\`, `EasyAntiCheat/Localization`, `config "EasyAntiCheat_EOS" start= demand`, `McAfee`, `CrowdStrike`, `Windows Defender`, `MsMpeng.exe`, `CSFalconService.exe`, `McSvHost.exe`, and `Anti-Cheat Integrity CA1` / `Anti-Cheat Integrity Intermediate CA1`.
- Cert validation (`0x140035300` non-Wine path → `0x1400355F0`):
  1. Generates a random GUID string, creates a temp file under the EAC cache/temp path (`CreateFileW`, `WriteFile`, `CloseHandle`).
  2. Writes the decoded module bytes to it.
  3. Calls certificate-policy validation helpers (`0x14001C6C0`, `0x14001C810`, `0x14001CAD0`; check result accepted if status == 3 followed by signer checks) — failure in `0x140035300` returns code 2, and `0x140034950` reports `launcher_error.error_certificate_validation` / `"Error validating Easy Anti-Cheat code signing certificate"`.
  4. Deletes the temp file.
- In-memory mapping: `0x1400354A4` allocates a 0x30 module object; `0x140016280` initializes the mapped module (PE/image setup); `0x140016620(module, rdx)` resolves exports with arguments `-3`, `-4`, `-5`, `-9` (stored at launcher object offsets `0x1B8`, `0x1C0`, `0x1C8`, `0x1D0`).
- Module initialization (`0x140034950`, after return code 1): builds init struct at `rbp-0x70`:
  - dword `[rbp-0x70] = 2` (struct version/tag)
  - `[rbp-0x40] = 0x14004BF50` — callback wrapper (calls `0x140026F30`; validates Wine then `0x140026F30` writes launcher field `+0x1F0` and calls launcher event/error sink `0x140026AD0` with event id and message)
  - `[rbp-0x60] = launcher object ptr`; `[rbp-0x58/+0x50/+0x48]` = three strings from launcher object fields `+0x110/+0x130/+0x150` (the product/deployment/sandbox identifiers)
  - Wine-only path also fills `[rbp-0x38]` game path and vector `[rsi+0x1D8..0x1E0]` (args) into the struct.
  - Calls `[launcher+0x1B8]` (export `a`) via CFG dispatch (`0x14022CD50`/`0x14004BF36`). `al==1` → success; else `0x14003505E` formats `"Module initialization failed with {0}"` / `launcher_error.error_module_initialize`.
  - Failure codes from `0x140035300`: 1 = success, 2 = certificate validation error, 3 = module load/mapping failure ("Failed to load the anti-cheat module." / "Failed to map the anti-cheat module."), 0 = internal.

### 4.3 Launch state — `CreateProcessW` exact contract

- State machine `0x140030F80` handles events/actions (switch on `edx`; launcher states `0x1F5..0x259`, launch state `0x3EA`, success code `0x12D = 301`).
- Live-module launch path: `0x140031381` → `mov dl,1; call 0x140033100`.
  - `0x140033100` calls `0x140033960(rcx=[obj+0x10], rdx=[obj+0x428] game path, r8=&[obj+0x448] args vector, r9=&[obj+0x460] working dir, stack byte=1)`.
  - On success stores PID at `[obj+0x480]`, calls `0x140034790` (thread/process state helper) → `[obj+0x488]`, logs `launcher_error.success_loaded` = code 301 (`"Easy Anti-Cheat loaded in-game"`).
- Null-client fallback path: `0x1400313C5` calls `0x140033960` with stack byte `0` (same launch, but inside `0x140033960` at `0x140033C49`: if byte == 0 → `SetEnvironmentVariableW(L"EOS_USE_ANTICHEATCLIENTNULL", L"1")`). This is also the explicit-null-client route logged as `"Launching with null client due to an explicit request."`.
- `0x140033960` command-line construction:
  - `lpApplicationName` = `rdi` = `[obj+0x428]` (game path; settings `executable` resolved to full path).
  - `lpCommandLine` = built at `[rbp+0x70]`: quoted game path `"<path>"` plus each argument in vector `[obj+0x448]`, each quoted and space-separated.
  - `lpCurrentDirectory` = `[obj+0x460]` if non-empty else NULL.
- `CreateProcessW` call at `0x140033E49`:
  - `rcx = lpApplicationName` (`[rbp+0xB0]`)
  - `rdx = lpCommandLine` (`[rbp+0x50]`)
  - `r8 = 0` (lpProcessAttributes), `r9 = 0` (lpThreadAttributes)
  - `[rsp+0x20] = 0` (`bInheritHandles = FALSE`)
  - `[rsp+0x28] = 0x04000400` (`CREATE_NO_WINDOW | CREATE_UNICODE_ENVIRONMENT`); **bit 0x4 CREATE_SUSPENDED is not set**
  - `[rsp+0x30] = 0` (`lpEnvironment = NULL`, child inherits bootstrapper environment)
  - `[rsp+0x38] = lpCurrentDirectory`
  - `[rsp+0x40] = &STARTUPINFOW` at `rbp+0xD0`, `cb=0x68`, `dwFlags=1` (`STARTF_USESHOWWINDOW`), `wShowWindow=1` (`SW_SHOWNORMAL`)
  - `[rsp+0x48] = &PROCESS_INFORMATION` at `rbp-0x20`
- Success path `0x1400344A5`:
  - Reads PID (`[rbp-0x10]`), calls `OpenProcess(0x101001, FALSE, pid)` = `SYNCHRONIZE | PROCESS_QUERY_LIMITED_INFORMATION | PROCESS_TERMINATE`; stores at `[r15+0x358]`.
  - Stores PID at `[r15+0x1F0]`; calls `AllowSetForegroundWindow(pid)`.
  - Closes the original `hThread` and `hProcess` handles from `PROCESS_INFORMATION`.
  - Error path builds `"CreateProcess failed with {0}."` / `launcher_error.error_create_process` (via `FormatMessageW(GetLastError())`).
- No `ResumeThread`, `SuspendThread`, `GetThreadContext`, `SetThreadContext`, `CreateRemoteThread`, `WriteProcessMemory`, `VirtualAllocEx` imports exist in the bootstrapper. It does not inject or touch the game's threads.
- Post-launch:
  - Bootstrapper waits for the game window (`EnumWindows`/`GetWindowThreadProcessId`/`IsWindowVisible` family; strings "The game window has become visible, the bootstrapper will leave the visible state.", "The game window has become visible..." and timeout strings).
  - Log evidence: launch-state completion `Launcher finished with: 301, 'Easy Anti-Cheat caricato in gioco'` at `17:35:33.632`; `The game window has become visible` at `17:35:35.539` (`1906 ms` wait); `Waiting for game process to exit, will return exit code upon termination.`; with `wait_for_game_process_exit=true`, `WaitForSingleObject` on game process → `GetExitCodeProcess` → bootstrapper exits with same code (`Terminating with: 0.`).
  - If `wait_for_game_process_exit=false`, it would not wait for exit; local Settings sets true.

### 4.4 What the bootstrapper does NOT do

- No SCM service creation/start (`advapi32` imports are Crypt*, RegOpenKeyExW/RegQueryValueExW/RegCloseKey only).
- No device IOCTL / named pipe / shared-memory imports (those live in `a.dll`/EAC runtime, not `start_protected_game.exe`).
- No reads of `ROB RUN.exe` except icon extraction (`ExtractIconExW`; logs "Will use the icon extracted from the game executable").
- No hash/catalogue reads of `base.bin`, `ROB RUN.exe`, `GameAssembly.dll` or `UnityPlayer.dll`. CryptoAPI in bootstrapper is used for the module cache/metadata (`sha1=`), random GUID temp filename, and certificate checks.
- No `CREATE_SUSPENDED` and no resume call.

---

## 5. `EasyAntiCheat_EOS.exe` (installed service, v1.6.0) — static findings

Installed binary is **32-bit x86** (`0x14C`), image base `0x400000`, EP `0x83770`, imports only standard Win32/Advapi32/Crypt/WS2_32/TBS/ncrypt/ole32/version; no `CreateProcess*`, `WriteProcessMemory`, `CreateRemoteThread`, `VirtualAllocEx`, `ResumeThread`, `SuspendThread`, `DeviceIoControl`, or `Nt*` imports. (There are `CreateFileW`/`ReadFile`/`WriteFile`/`CreateFileMappingW`/`MapViewOfFile`/`OpenProcess`/`CreateThread` imports.)

### 5.1 Main / SCM dispatch

- `main` (`0x42AD40` area, `StartServiceCtrlDispatcherW` call at `0x42B02F`):
  - `IsWow64Process` must be TRUE, else logs `"Unsupported OS. 64-bit (x86-64) version of Windows is required."` (it's a 32-bit binary that requires WOW64).
  - Calls `StartServiceCtrlDispatcherW` with a two-entry table at `0x4B19F0` (`lpServiceName = 0x4D463C` built at runtime, `lpServiceProc = 0x42B580`).
  - If dispatch returns 0 (not started by SCM), falls through to interactive/setup argument mode (`install`, `uninstall`, `repair`, `qa-factory-reset`, `verify-installation`, `verify-and-install`, `--version`, `--help`, `--elevated`; logs under `%ProgramFiles(x86)%\EasyAntiCheat_EOS\service.log`; local setup usage text).
- `ServiceMain` at `0x42B580`:
  - Registers `RegisterServiceCtrlHandlerExW(L"EasyAntiCheat_EOS", handler=0x42C360)`.
  - Reads `argc`/`argv` from SCM. ServiceMain recognizes only `argc==2` and `argc==3`; any other count sets service status STOPPED with Win32 exit `0x57`.
    - **`argc == 2` branch:** converts `argv[1]` with `0x4984E2` (a `strtoul`-style base-10 parse; detects non-numeric/overflow), requires non-zero result, calls `0x424280(this, value)`. It sets service status RUNNING on success, then calls `0x4254A0` (worker/heartbeat) and `0x424450` (main wait loop).
    - **`argc == 3` branch:** compares `argv[1]` against strings near `0x4BD1F8` / `0xBDD08` (e.g. `"EAC unload timeout"`-related handling) and dispatches; not fully decoded.
  - The `argc==2` numeric argument is used as **game PID**: `0x424280` calls `OpenProcess(0x100000, FALSE, pid)` = **`SYNCHRONIZE` only** and creates an unnamed event via `CreateEventW` using data at `0x4B0D90`; then calls `0x4242F0`.

### 5.2 `0x4242F0` — global shared section + events

- Builds a security descriptor from `D:(A;OICI;GA;;;BG)(A;OICI;GA;;;AN)(A;OICI;GRGWGX;;;AU)(A;OICI;GA;;;BA)` (via `ConvertStringSecurityDescriptorToSecurityDescriptorW`).
- `CreateFileMappingW(INVALID_HANDLE_VALUE, lpAttrs, PAGE_READWRITE=4, 0, 0x06000000, L"Global\\EasyAntiCheat_EOSBin")` → **96 MiB named shared section** (used for driver image/module exchange; corroborated by [13] jhon2f/itsunderscores notes: 28-byte header/status/length/encoded driver payload at larger offsets).
- `MapViewOfFile`.
- Creates three manual-reset global events:
  - `Global\EasyAntiCheat_EOSEventModule`
  - `Global\EasyAntiCheat_EOSEventDriver`
  - `Global\EasyAntiCheat_EOSEventGame`
- Signals its own event (`SetEvent`) and stores handles in the service object.

### 5.3 `0x424450` / `0x424FD0` — wait loop and cleanup

- `0x424450` waits on the game process handle + event handles (`WaitForMultipleObjects` at `0x4244C5`); when the event/worker signals it calls `0x424620`; polls with `Sleep(100)`; on exit or service stop it calls cleanup (`0x424FD0`, TPM/ncrypt provider cleanup etc.).
- `0x424530`: when waiting on event handle index 2 (`cmp eax,2`), reads PID from object (`[eax+0x10]`), calls `OpenProcess(0x101000, FALSE, pid)` = `SYNCHRONIZE | PROCESS_QUERY_LIMITED_INFORMATION` (no VM rights), calls `0x424FD0` and `0x425310`.
- `0x424FD0` touches `"Microsoft Platform Crypto Provider"` / TPM APIs for attestation state.
- The service never writes game memory and never creates a process/thread inside the game.

### 5.4 Driver management in the service

- `0x424620`:
  - Reads driver service name `"EasyAntiCheat_EOSSys"` (`0x4BD28C`) and query service status/config (`0x430AF0`, `0x430E30`); computes/validates size/hash of the driver binary (`0x431960`), checks/creates/deletes backup `.bak` and writes `EasyAntiCheat_EOS.sys` under `C:\Program Files (x86)\EasyAntiCheat_EOS\`.
  - Strings: `"Invalid binary size."`, `"EAC unload timeout"`, `"EasyAntiCheat_EOS.sys"`, `"EasyAntiCheat_EOS.exe"`, `"Error validating the driver code signing certificate."`, `"Unrecognized driver certificate publisher: '%s'."`, `"Operation %u failed with %i."`, `"CreateService failed with %i."`, `"StartService failed with %i."`.
  - Driver service creation/start helpers: `0x428400` sets `lpServiceName`/`lpDisplayName` = `EasyAntiCheat_EOSSys`, `OpenSCManagerW`, `OpenService`/`CreateService`, `StartServiceW` at `0x42848E`.
  - Registry path strings: `SYSTEM\CurrentControlSet\Services\EasyAntiCheat_EOS\Attestation`, `Software\Wow6432Node\EasyAntiCheat_EOS` (`ProductsInstalled`, `ErrRpt_*` values).
  - `EasyAntiCheat_EOS.exe` service itself (`EasyAntiCheat_EOS`) is separate from the driver service (`EasyAntiCheat_EOSSys`); the driver service is transient and not present at rest ([16]).
- Setup-side functions (`install` etc.) copy the service binary to `C:\Program Files (x86)\EasyAntiCheat_EOS`, register service, verify driver signer. `.bak` is created/used by the service update path (`.bak` is the previous 1.5.9 Epic-signed build).

### 5.5 `fix_eac.bat` / `install_script.vdf`

- `fix_eac.bat` reads `productid` from `Settings.json`, runs `EasyAntiCheat\EasyAntiCheat_EOS_Setup.exe install <productid>`, waits 5 s, then runs installed `EasyAntiCheat_EOS.exe repair` (both require admin; repair runs uninstall then install). It does not touch the game.
- `install_script.vdf` runs `EasyAntiCheat_EOS_Setup.exe install 7bac88ee604f45689f68596156b03a67` on Steam install and `uninstall ...` on uninstall; adds firewall entries for `ROB RUN.exe` and `start_protected_game.exe`.

---

## 6. `EasyAntiCheat_EOS.sys` (driver v3.2.0) — what is and is not proven

Full protection/unpack audit is in `07_eac_unpack.md`. Launch-relevant facts:

- PE32+ native driver, image base `0x140000000`, entry `0x1402AC5F8`; sections `.text` (2.8 MB), `.rdata`, `.data`, an all-zero 32 KB section, `.rsrc`, `.reloc`, a **42.3 MB unnamed RX VMProtect section at RVA 0x3B8000**, `.pdata`.
- Only static import: `FLTMGR.SYS!FltRegisterFilter` (IAT RVA `0x34FA88`). `DriverEntry` at `0x1402AC5F8` calls `0x1402AC5C8` (security cookie init) then `0x1400E36A2`, which is `jmp 0x14045A76C` — full VMProtect 3.x virtualized entry (unique per-site seed → dispatcher at `0x141B9D20F`; 8,600+ VMENTER stubs). `0x1402AC5C0` is `jmp qword ptr [FltRegisterFilter]`.
- All other kernel APIs (`PsSet*`, `Ob*`, `Cm*`, `Mm*`, `Zw*`, ETW-TI) are resolved at runtime inside VM code / computed global pointers; `.rdata` contains a masked-code pattern database (`.text`/`PAGEKD` function-prologue records), Wintrust/AuthentiCode policy strings (`WintrustCertificateTrust`, `SoftpubAuthenticode`, `DriverFinalPolicy`, `FltRegisterFilter` etc.), TPM `Spec ID Event03`, hypervisor/kernel names (`\SystemRoot\System32\securekernel.exe`, `hvix64.exe`, `hvax64.exe`), disk/MBR/partition/MAC/IP formatting strings, `\EasyAntiCheat_EOS\` certificate store path, and `SystemCertificates` paths ([07] §5–6).
- Because the callback registration is inside VM bytecode, **this build's exact notification set is not statically proven**. Public late-2026 EAC-EOS reversal/corpus attributes to EAC's driver: `PsSetCreateProcessNotifyRoutineEx` (process create/veto), `PsSetCreateThreadNotifyRoutine` (thread start address classification), `PsSetLoadImageNotifyRoutine` (module load/baseline), `ObRegisterCallbacks` for `PsProcessType`/`PsThreadType` (handle access mask stripping; exact masks unresolved publicly), `CmRegisterCallbackEx`, `FltRegisterFilter` (minifilter callbacks), `KeRegisterBugCheckReasonCallback`, ETW-TI; plus a user-mode VM scanner module (`b.dll` ~24–25 MB per public dumps, manual-mapped, no static imports, direct syscalls) and a small `eac_usermode_<id>.dll` stub that hooks `Nt*VirtualMemory` APIs. These are **[COMM-CLAIM]** for public pins; local `.sys` is a Dec 2026 build giving no clear-text names to verify.
- What is directly observable locally:
  - Driver is loaded transiently around launch (log/registry/service traces), not permanently.
  - Its `.rdata` contains kernel function-pattern/self-integrity data, certificate trust verification strings, HWID/TPM collection strings; likely used for module/hook/HWID checks and anti-VM/environment validation as outlined in [07][13].
  - It does not expose plaintext callback names/IOCTL names on disk.

**Practical answer for notifications:** the EAC architecture relies on kernel notifications (process/thread/image/handle) for attach/open/load detection; the local driver is consistent with that architecture and has the minifilter import + VM code, but the exact registration in this pin needs a live kernel dump (break on `FltRegisterFilter`, dump `FLT_REGISTRATION` + resolved API pointer table). Nothing in the user-mode bootstrapper/service registers Win32 hooks, `SetWindowsHookEx`, `LdrRegisterDllNotification`, or user-mode thread injection.

---

## 7. In-game EOS AntiCheatClient path

- `EOSSDK-Win64-Shipping.dll` (Epic-signed) exports all `EOS_AntiCheatClient_*` APIs: `AddExternalIntegrityCatalog`, `AddNotifyClientIntegrityViolated`, `AddNotifyMessageToPeer/Server`, `AddNotifyPeerActionRequired`, `BeginSession`, `EndSession`, `GetModuleBuildId`, `GetPersistentSetting`, `GetProtectMessageOutputLength`, `GetSystemConfig`, `GetSystemRequirementStatus`, `PollStatus`, `ProtectMessage`, `ReceiveMessageFromPeer/Server`, `RegisterPeer`, `RemoveNotify*`, `SetPersistentSetting`, `UnprotectMessage`, `UnregisterPeer`, plus internal `Epic::OnlineServices::FAntiCheatClient::Init/Shutdown/Tick` and `FAntiCheatClientNull`. Strings include `EOS_USE_ANTICHEATCLIENTNULL` and `EOS_AntiCheatClient_*` export names; standard EOS AntiCheat integration.
- Managed game code (`dump\Battle.dll.cs`): `Game.Battle.AntiCheat.AntiCheatBattleUpdater` (fields `_antiCheatModel`, methods `BeginSession`, lambdas `<BeginSession>b__0`), `Game.Global.EpicOnlineServices.EosAntiCheatModel`; `dump\EpicOnlineServices.SDK.dll.cs` contains P/Invokes for `EOS_AntiCheatClient_BeginSession` and `EOS_AntiCheatClient_AddNotifyClientIntegrityViolated`; `dump\Auth.dll.cs` contains `SecurityViolationError` and `StartGameErrorCode.SecurityViolation`.
- Launch sequence on the EOS side (per API/semantics [DOC] + dump): game starts, Unity/IL2CPP loads, EOS platform starts and `EOS_AntiCheatClient_BeginSession` starts the live client protection session (unless `EOS_USE_ANTICHEATCLIENTNULL` / null-client mode). The client uses EAC's installed driver/service runtime (the 96 MiB section/events are the driver-delivery/service channel; the in-game EAC client talks to the driver via its device/control path — public jhon2f teardown names `\\.\EasyAntiCheat_EOS` with IOCTL range `0x22E007..0x22E06B`, **[COMM-CLAIM]** for this pin).
- If the null client is used (`EOS_USE_ANTICHEATCLIENTNULL` set or `allow_null_client`/module init skipped), `BeginSession` runs `FAntiCheatClientNull`; game works offline/short-term but no genuine EAC protection session; direct-mode story in this repo records ~60 s kick when the EOS AntiCheat initialization is cleared ([15]/[20]).

---

## 8. Game-file hashing, integrity catalogue and modules

### 8.1 Local artifacts

- `...\Rob Run\EasyAntiCheat\Certificates\base.bin` — 151,259 B, `EAC\0` v5, RSA-2048/SHA-256 signature validating under `base.cer`; header candidates: body size 0x24ABF, 0x48260, entry-count candidate 434, decoded size candidate 4.7 MB; body is encoded/high-entropy. No plaintext paths/hashes. Vendor docs identify this shape as the **EasyAnti-Cheat Integrity hash catalogue** ([16] §5).
- `...\base.cer` — 1,165 B trust anchor; `...\runtime.conf` — 1,108 B, decoded: version 1, max active client instances 1, crash reporter `crashpad_handler.exe`, no game binary anti-tamper solution configured ([16] §6).
- `EasyAntiCheat\Localization\en_us.cfg` — `game_error` keys mapping directly to EOS `EAntiCheatClientViolationType` classes (table in [16] §8.1): catalogue missing/corrupt/revoked, `executable_not_hashed`, file version/not found/forbidden, system file untrusted, forbidden module, corrupted memory, forbidden tool, internal error, corrupted network flow, VM not allowed, forbidden system configuration.
- `launcher_error` keys cover debugger, kernel debug, kernel DSE, driver verifier, patched boot loader, forbidden tool/driver, incompatible service/driver, module not found/load/initialize, certificate validation, create process etc.

### 8.2 Who hashes / checks what

| Surface | Hash / check | Evidence tier |
|---|---|---|
| Bootstrapper's own module (`easyanticheat_x64.eac`) | SHA-1 cache metadata (`sha1=`), then decoded PE Authenticode certificate validation via temp file; failure = cert error | **[STATIC]** in `start_protected_game.exe` + decoded `a.dll` valid Epic signature |
| Game files before launch | `base.bin` catalogue produced by Epic `anticheat_integritytool`; EAC validates installed game files against it. No plaintext path list locally; `executable_not_hashed` implies main exe entry expected. | **[DOC]/[COMM-CLAIM]** for exact file list; catalogue file and signature **[STATIC]/[16]**; bootstrapper itself does not perform it **[STATIC]** |
| Game files after launch / in-session | EAC runtime/driver/scanner continues integrity checks against baselines/catalogue; violations reported via EOS `AddNotifyClientIntegrityViolated` (e.g. `GameFileMismatch`, `CorruptedMemory`). | **[DOC]/[COMM-CLAIM]** public EOS + reversal corpus; not locally dynamically traced |
| Loaded modules in game process | `ForbiddenModuleLoaded` violation class; public driver model: `PsSetLoadImageNotifyRoutine` + module baseline/signature checks; local driver has masked prologue patterns + cert policy code. | **[DOC]/[COMM-CLAIM]** for callback specifics; local artifacts consistent **[STATIC]** |
| Driver binary | Service validates `EasyAntiCheat_EOS.sys` binary size/publisher/certificate before CreateService/StartService; replaces/backs up under Program Files | **[STATIC]** in `EasyAntiCheat_EOS.exe` (`0x424620`, `0x428400`) |
| System DLLs / kernel | `.rdata` prologue-pattern DB (`.text`, `PAGEKD`), Wintrust trust strings, `nvix64/hvax64/securekernel`, cert stores | **[STATIC]** artifacts in driver; live semantics VM-protected |

**Timing:** no pre-launch whole-file hash pass exists inside `start_protected_game.exe`; hashing/integrity validation belongs to the module/driver/EOS runtime, which is loaded/initialized before the game process starts and remains active during the session. Catalogue checking logically can start before the game window (module init) and continue after launch; local logs show module init success 1.9 s before window visible but contain no per-file hash evidence.

---

## 9. Suspended launch / process-creation mechanics

- `CreateProcessW` flags `0x04000400` = `CREATE_NO_WINDOW` (0x04000000) + `CREATE_UNICODE_ENVIRONMENT` (0x400). No `CREATE_SUSPENDED` (0x4), `DEBUG_PROCESS` (0x1), `DEBUG_ONLY_THIS_PROCESS` (0x2), `CREATE_BREAKAWAY_FROM_JOB`, `EXTENDED_STARTUPINFO_PRESENT`.
- `bInheritHandles=FALSE`; `lpEnvironment=NULL` (inherits); `STARTUPINFO.wShowWindow=SW_SHOWNORMAL`; `lpApplicationName` and `lpCommandLine` both set (module 1 game path quoted).
- No `ResumeThread`/`SuspendThread`/`NtResumeProcess`/`NtSuspendProcess` imports or calls in bootstrapper or service.
- Therefore user-mode code launches `ROB RUN.exe` running. A kernel-mode process-creation callback (`PsSetCreateProcessNotifyRoutineEx`) could still block creation or synchronize during creation (public model), but that is not visible in user-mode disassembly and is not equivalent to a user-mode suspended launch.

---

## 10. `--protected` via `start_protected_game.exe` vs normal Steam launch

| Aspect | Normal Steam launch | `RobRunLoader --protected` |
|---|---|---|
| Process creating bootstrapper | Steam client (`steam.exe`/`steamwebhelper`) | `RobRunLoader.exe` (`loader_main.cpp:687`; parent is loader) |
| Bootstrapper command line | normally `"start_protected_game.exe"` (Steam launch options may add args) | `"C:\...\Rob Run\start_protected_game.exe" "C:\...\Rob Run\ROB RUN.exe"` |
| Bootstrapper's handling of argv | parses `--verbose`, `-anticheat_settings=` only | same; extra `"ROB RUN.exe"` is ignored |
| Settings source | `EasyAntiCheat\Settings.json` (cwd/exe dir) | same (cwd = game exe dir) |
| `CreateProcessW` of game | same helper `0x140033960`, same flags `0x04000400`, no suspend | same |
| Parent of game process | `start_protected_game.exe` (whose parent is steam) | `start_protected_game.exe` (whose parent is RobRunLoader) |
| Bootstrapper process creation flags | Steam-controlled; typically no `CREATE_NEW_PROCESS_GROUP` | `CREATE_NEW_PROCESS_GROUP`, inherited env block |
| Environment | Steam sets `SteamAppId`/`SteamGameId`, `SteamClientLaunch`, etc. | Loader sets `SteamAppId=4262460`, `SteamGameId=4262460`; primary rr_mapper path sets no `SC_LAUNCH`/`SC_APPINIT`/HKCU (fallback does) |
| EAC module / driver / session | genuine live EAC EOS | genuine live EAC EOS (same `.eac` module, same service/driver/EOS client path); EAC's own behavior unchanged by `--protected` |
| Extra around EAC launch | none from loader; Steam overlay injected by Steam | `RobRunLoader.exe` console, D3D11 probe, `kd2`/vulnerable driver trace then WmPort driver mapped, `rr_mapper` etc. already present; after window, payload manual-mapped and DXGI Present vtable patched |
| Post-window injection visibility | n/a | in-process: threadless/manual map via `rr_mapper`; loader stays running while game runs |

**Conclusion:** `--protected` is a RobRunLoader CLI mode label; it does not select any special bootstrapper/EAC mode. The only argument difference reaching `start_protected_game.exe` is an ignored positional game path. What differs is the **environment/process tree/kernel state and the later payload**, which are precisely the surfaces EAC's session checks can observe. No signature or EAC configuration is invalidated merely by starting through `--protected`.

---

## 11. What can invalidate signatures and what can trigger E-0503

### 11.1 Signature / certificate / configuration failures (bootstrapper or game-start errors, not E-0503)

- Corrupt/modify EAC-signed files (`start_protected_game.exe`, `EasyAntiCheat_EOS.exe`, `.sys`, `base.cer`/`base.bin`/`runtime.conf`, `EOSSDK-Win64-Shipping.dll`): Authenticode or EAC RSA checks fail → launcher/service errors (`error_certificate_validation`, driver cert errors) or anti-cheat integrity violation categories.
- Corrupt/replace cached `easyanticheat_x64.eac` so decoded PE fails certificate validation or metadata `sha1=`/etag mismatch → re-download (if network) or `"Error validating Easy Anti-Cheat code signing certificate"` / `launcher_error.error_certificate_validation`; CDN failure is handled separately ("Could not reach the Easy Anti-Cheat CDN, launching with null client..." or error connection).
- Point `-anticheat_settings=` at malformed/missing JSON or run with wrong cwd such that `EasyAntiCheat\Settings.json` is absent/invalid → `launcher.error_no_settings_file` / `error_invalid_settings_format` / missing required field; invalid EOS identifiers → `error_invalid_eos_identifier`.
- `EOS_USE_ANTICHEATCLIENTNULL=1` or `allow_null_client=true` forces null-client path (no live EAC module) — bypasses live protections but not a signature failure; direct-launch clearing of EOS `HasAntiCheat` leads to `E-0501`/60 s kick per repo history.
- Modifying the game's signed exe/UnityPlayer or IL2CPP output GameAssembly is not checked by the bootstrapper, but is the domain of the EAC catalogue/integrity checks → violations.
- Certificate/store/TPM attestation failures inside `EasyAntiCheat_EOS.exe` (it imports `tbs.dll`, uses `SYSTEM\CurrentControlSet\Services\EasyAntiCheat_EOS\Attestation`, `PcpTpmPersistentKeyBlob`, `Microsoft Platform Crypto Provider`) can block/flag the service independent of game files.

### 11.2 E-0503 (`SecurityViolationError`) triggers — what is known locally

- Repo evidence ([15]): E-0503 is the game's managed `SecurityViolationError` state (`Auth.dll.cs` `StartGameErrorCode.SecurityViolation`; `DisconnectReasons.SecurityViolation`; surfaced through `Game.Network.SecurityViolationCheckUpdater` when EOS integrity/violation callbacks and server disconnect run natively). It is not a launcher error code and no numeric enum table exists in the dump.
- Because genuine protected mode leaves the EOS AntiCheat callbacks and driver active, any EAC violation or server-side flag can surface E-0503. Candidate triggers (prioritized by evidence):
  1. **In-process cheat footprint**: `RobRunInternal.dll` manual-mapped into game (private executable VADs/unbacked memory, vtable patch, TEB/TLS/status blocks) and any injection/thread/module anomalies. Public corpus says EAC scans private executable memory, non-module threads, modified image pages/prologues, handle access; `ForbiddenModuleLoaded`/`CorruptedMemory`/`SystemFileUntrusted` would map to this. Local protected launch at 18:11:05 (per [15]) used latest manual-mapped payload and was followed by E-0503 + ban → highest-probability driver is the payload/session detection, not the `--protected` launch mechanics.
  2. **Kernel footprint present when EAC starts**: `kd2` vulnerable-driver load + WmPort mapped driver (`KernelDelivery\WmPort\kd2.log` 18:11:05), mapped driver without real `PsLoadedModuleList` backing, device/driver objects, system thread; public reporting shows mapped drivers and `KeStackAttachProcess`/`MmCopyVirtualMemory` patterns are high-risk; SmxRing test service residue may also be visible.
  3. **Loader/process tree anomalies**: parent `RobRunLoader.exe` instead of `steam.exe`, console titled `Loader`, loader D3D11 probe/present before game launch, `CREATE_NEW_PROCESS_GROUP`, env variables; lower confidence individually but public EAC checks process/tool/system state.
  4. **Game-file/module hash mismatch**: if any file listed in `base.bin` or loaded module image differs from the catalogue baseline (including hook patches of system DLL prologues) → `GameFileMismatch`/`SystemFileUntrusted` categories.
  5. **Behavioral/server-side**: anomalous gameplay (aim/ESP/shot direction) flagged server-side and classified as security violation; consistent with E-0503 appearing without local crash.
- What does **not** change: `--protected` does not alter bootstrapper's `CreateProcessW` flags (no suspend, no debug), does not invalidate valid EAC signatures, and does not make EAC use a different module or service path. The extra `"ROB RUN.exe"` argument is inert. E-0503 should be sought in the kernel/loader/payload footprint and live EAC session, not in a `--protected` argument signature difference.

---

## 12. Gaps and what a live run would be needed to prove

1. **Driver callback set for this exact `.sys`**: dump `FLT_REGISTRATION` at `FLTMGR!FltRegisterFilter` entry, dump resolved API pointer globals in `.data` after init, map them with `ln`; break on `PsSetCreateProcessNotifyRoutineEx`, `PsSetCreateThreadNotifyRoutine`, `PsSetLoadImageNotifyRoutine`, `ObRegisterCallbacks`, `CmRegisterCallbackEx` if resolved dynamically (VM contexts/pool contain the resolved addresses). This is the only way to move notification claims from [COMM-CLAIM] to [STATIC] for pin 3.2.0.
2. **Base catalogue coverage**: decode `base.bin` body or observe `NtCreateFile`/hash reads at runtime to see whether `ROB RUN.exe`, `GameAssembly.dll`, `UnityPlayer.dll`, `ROB RUN_Data\*` are listed; static file is encoded.
3. **EOS in-game client attach**: live dump/trace of `EOS_AntiCheatClient_BeginSession` in `EOSSDK-Win64-Shipping.dll`, the device path/IOCTLs used, module `b.dll` load timing, and which EAC runtime artifacts appear in the game process. Public jhon2f teardown gives a roadmap but is [COMM-CLAIM] for this build.
4. **Whether a kernel process-creation callback blocks/synchronizes** the game process during launch (timing/PID observation under kernel logging).
5. **Bootstrapper module export behavior**: `a.dll` exports `a..e` are VMProtect entrypoints; only native helper/importer regions are statically readable. Live tracing at `EasyAntiCheat_EOS` service `ServiceMain` (argc/argv) and `OpenServiceW`/`StartServiceW` inside the bootstrapper would confirm exact SCM argument strings (PID etc.).
6. **EAC service v1.6.0 argc==3 branch** (strings near `0xBBD08`) and setup/update commands not fully decoded.

---

## 13. Quick address / artifact appendix

**Bootstrapper (`start_protected_game.exe`, RVA = VA − `0x140000000`)**

| RVA | Role |
|---|---|
| `0x4ACD0` | main launcher body; argv copy, settings path selection |
| `0x377F0` | Windows command-line quoting splitter |
| `0x35CB0` | argv scan for `--verbose`, analytics thread, logger init |
| `0x38AB0` | scan argv for `-anticheat_settings=`; resolve `Settings.json` |
| `0x47C40` | `Settings.json` parser |
| `0x27520` | module CDN download / ETag cache |
| `0x34950` | module load/init orchestration; maps flags from service/status codes |
| `0x35300` | module cert validation + in-memory map + resolve exports |
| `0x355F0` | write decoded module to temp file, WinVerifyTrust/cert policy check, delete temp |
| `0x16280` / `0x16620` | in-memory PE setup / export resolver |
| `0x30F80` | launcher state machine (events/states; launch state `0x3EA`) |
| `0x33100` | launch thunk (live flag = 1) |
| `0x33960` | `CreateProcessW` helper; inline `CreateProcessW` at `0x33E49`; `OpenProcess(0x101001)` at `0x344B5`; `AllowSetForegroundWindow` at `0x344CD` |
| `0x4BF50` | init callback wrapper passed to module export `a` |
| `0x24E21` | `EOS_USE_ANTICHEATCLIENTNULL` environment check string ref |

**Decoded `a.dll` (base `0x180000000`, RVAs)** — exports: `a` `0xCF47A`→`0x22B25B8` (VM), `b` `0xCF4EA`→`0x22B8E3D`, `c` `0xCF519`→`0x22B5A58`, `d` `0x9624` native helper, `e` `0xCF54A`→VM; service-control native code `0x9618F..0x9664x` (`StartServiceW` at `0x9663F`), event/section clients at `0x9A89D..0x9A9F9`; strings: `Global\EasyAntiCheat_EOSEvent*`, `Global\EasyAntiCheat_EOSBin`, `EasyAntiCheat_EOS\EasyAntiCheat_EOS.sys`, `base.cer`, `runtime.conf`, `EasyAntiCheat\Certificates\`, `ErrRpt_*`, `Software\Wow6432Node\EasyAntiCheat_EOS`.

**`EasyAntiCheat_EOS.exe` (base `0x400000`, RVAs)** — `ServiceMain` `0x2B580` (VA `0x42B580`), `RegisterServiceCtrlHandlerExW` call `0x2B5BC`, `ServiceMain` argc==2 parse `0x984E2` (VA `0x4984E2`), worker `0x24280` (VA `0x424280`), `OpenProcess(SYNCHRONIZE)` `0x242A9`, shared section/events setup `0x242F0`, wait loop `0x24450`, driver maintenance `0x24620`, driver service start `0x28400` (`StartServiceW` `0x2848E`), global names in `.rdata`: `Global\EasyAntiCheat_EOSBin` (`0xBD508`), `EventModule` (`0xBDEBA`), `EventDriver` (`0xBD3A2`), `EventGame` (`0xBDE76`), `EasyAntiCheat_EOSSys` (`0xBD28C`), `EasyAntiCheat_EOS.sys` (`0xBD260`), `EasyAntiCheat_EOS` (`0xBE18C`).

**`EasyAntiCheat_EOS.sys`** — image base `0x140000000`, entry `0x1402AC5F8` → `0x1400E36A2` → `jmp 0x14045A76C` (VMProtect entry); `FltRegisterFilter` thunk `0x1402AC5C0` → IAT `0x14034FA88`; VM section RVA `0x3B8000` size `0x2A69000`.

**Cache decode (for reproducibility, read-only temp copy):**

```python
# keyless tail-to-head byte-chain codec (same as 16_eac_config_certs.md §6.1)
def eac_decode(c: bytes) -> bytes:
    b = bytearray(c); n = len(b)
    v = (b[n - 1] - 3 * (n - 1)) & 0xFF; b[n - 1] = v
    for i in range(n - 2, 0, -1):
        v = (b[i] - v - 3 * i) & 0xFF; b[i] = v
    b[0] = (b[0] - b[1]) & 0xFF
    return bytes(b)
# %APPDATA%\EasyAntiCheat\<productid>\<deploymentid>\easyanticheat_x64.eac -> PE32+ a.dll (Epic-signed)
```

**Launch log excerpt (latest `%APPDATA%\EasyAntiCheat\...\anticheatlauncher.log`):**

```
[17:35:31:572] Loaded the following settings .json file: 'c:\program files (x86)\steam\steamapps\common\Rob Run\EasyAntiCheat\Settings.json'
[17:35:31:572]  - ProcessTitle: ROB RUN.  - ExecutablePath: ROB RUN.exe. ...
[17:35:31:607] System name: 'win64'.  Loader initializing with bootstrapper version 1.9.4, architecture: x86-64.
[17:35:31:673] Connecting to URL: https://modules-cdn.eac-prod.on.epicgames.com/modules/<productid>/<deploymentid>/win64
[17:35:31:926] Connect result: No error (0) Response Code: 304 Destination IP: 108.157.188.109 ; No update needed.
[17:35:33:632] Launcher finished with: 301, 'Easy Anti-Cheat caricato in gioco'
[17:35:33:632] Successfully initialized the Easy Anti-Cheat module, waiting for game window to become visible.
[17:35:33:632] Unlocking the launch lock, allowing next game to launch to take place.
[17:35:35:539] The game window has become visible, the bootstrapper will leave the visible state.
[17:35:35:547] Time spent waiting for the game window to become visible: 1906 ms.
[17:35:35:547] Waiting for game process to exit, will return exit code upon termination.
[17:35:55:556] Terminating with: 0.
```

*(Prior 16:30:53 log shows `Response Code: 200`, `Downloaded 37092280 bytes in 9386 ms` — confirming the 37,092,280 B module is downloaded to the cache on first/refreshed run and reused on 304.)*
