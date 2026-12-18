# 05 — EAC EOS user-mode host (`EasyAntiCheat_EOS.exe` vs `.exe.bak`)

**Scope:** static, read-only analysis of `C:\Program Files (x86)\EasyAntiCheat_EOS\EasyAntiCheat_EOS.exe` (1.6.0) and `EasyAntiCheat_EOS.exe.bak` (1.5.9). Files were not modified; no executable was run. The kernel driver `EasyAntiCheat_EOS.sys` is out of scope here (see the separate kernel-driver notes).
**Tools:** `pefile 2024.8.26`, `capstone 5.0.7`, Rizin `rz-bin`/`rz-diff` 0.9.1, PowerShell `Get-AuthenticodeSignature`.
**Address convention:** VAs below are for `EasyAntiCheat_EOS.exe` 1.6.0 with `ImageBase = 0x00400000` unless marked `.bak`. String offsets are **file offsets** (hex).
**PDB:** both builds carry CodeView `RSDS` age 1, path `EasyAntiCheat_EOS_Setup.pdb` (GUIDs differ). This is the Easy Anti-Cheat EOS **setup + service host**, not the kernel driver.

---

## 1. Executive summary

* `EasyAntiCheat_EOS.exe` is a 32-bit (x86) PE32 console binary. It is a **dual-use host**: when started by the Service Control Manager it runs as the user-mode `EasyAntiCheat_EOS` service; when started from the command line it behaves as `EasyAntiCheat_EOS_Setup` (`install`, `uninstall`, `repair`, `qa-factory-reset`, `verify-installation`, `verify-and-install`, `--version`, `--help`, hidden `--elevated`).
* It manages a **user-mode service** `EasyAntiCheat_EOS` (display name `Easy Anti-Cheat (Epic Online Services)`, description `Provides security for online multiplayer games.`) and a **kernel-driver service** `EasyAntiCheat_EOSSys` whose image is `C:\Program Files (x86)\EasyAntiCheat_EOS\EasyAntiCheat_EOS.sys`.
* User-mode ↔ game/client IPC uses **one 96 MiB Global shared section** (`Global\EasyAntiCheat_EOSBin`, `PAGE_READWRITE`, named SDDL allowing everyone read/execute-ish + admins/system) plus **three named events** (`Global\EasyAntiCheat_EOSEventModule`, `Global\EasyAntiCheat_EOSEventGame`, `Global\EasyAntiCheat_EOSEventDriver`). The shared section carries a small header (PID, status, payload length) and the driver image/blob that the service writes to `EasyAntiCheat_EOS.sys`.
* **No named pipes, no ALPC, no DeviceIoControl/IOCTLs, no `\Device\...` opens** exist in this executable. It interacts with the driver only indirectly: SCM (`CreateServiceW`/`StartServiceW`/`DeleteService`), writing/validating the `.sys` file, and event/shared-memory coordination. The only `PeekNamedPipe` reference is inside statically linked libcurl.
* Security/integrity logic in this binary: driver Authenticode + publisher allowlist (`0x4239d0` worker `0x423c80`), installed service EXE version/InternalName check and self-repair (`0x41e490`, `0x42a640`, `0x431960`), TPM 2.0 attestation-key handling (`0x424fd0`), system-wide handle scan to identify a process locking EAC's files (`0x431e80`), process enumeration/watch (`0x428300`, `0x425310`, `0x4327a0`). It does **not** hash or scan game executables/modules itself.
* **1.6.0 vs 1.5.9 delta is small:** +2560 bytes total (icon resource growth + text shrink); imports identical; manifest identical; 2468/2478 functions unchanged; new strings are two telemetry event names (`AntiCheat.Info.LinuxLaunchCompatInfo`, `AntiCheat.Info.LinuxPlatformRequirement`), `Service/1.6.0` and the build date; semantic code edits are the telemetry event-map switch (`0x4132d0`), service-binary version gate (`0x41e490`), and a bounds check in a string validator (`0x4145b0`).

---

## 2. `EasyAntiCheat_EOS.exe` (1.6.0) vs `EasyAntiCheat_EOS.exe.bak` (1.5.9)

### 2.1 File identities

| Item | `EasyAntiCheat_EOS.exe` (1.6.0) | `EasyAntiCheat_EOS.exe.bak` (1.5.9) |
|---|---|---|
| Size (bytes) | 1,043,896 | 1,041,336 (+2,560 in exe) |
| MD5 | `3693c9283155aea6c25191fd08b66a46` | `a49ee812c88fba5bc7753e3b0d9a6bd1` |
| SHA-1 | `0b4be516011dad41070d597287923d234e467923` | `9c0db18e3d4a22d48954c703ee337d2d4dfd2dcd` |
| SHA-256 | `8f4a4434f796c183b11cdfa281db4d1bc44e09f0ad9cd22db917cfdc485458bf` | `0bbe6d48f45fc155f1c1d029df8de67f221b7329010164eda2dd06d7978340b9` |
| Filesystem CreationTime (UTC) | 2026-11-07 19:03:17 | 2026-11-07 19:03:17 |
| Filesystem LastWriteTime (UTC) | 2026-12-11 20:52:56 | 2026-11-07 19:03:22 |
| PE `TimeDateStamp` | `0x6B02E156` = 2026-11-23 06:08:22 UTC | `0x6A9F5D00` = 2026-09-09 14:20:48 UTC |
| Embedded build-time string | `Nov 23 2026 06:08:10` | `Sep  9 2026 14:20:37` |
| FileVersion / ProductVersion | 1.6.0 / 1.6.0 | 1.5.9 / 1.5.9 |
| Version-resource CompanyName / ProductName / FileDescription / InternalName | `Epic Games, Inc.` / `Easy Anti-Cheat Service (EOS)` / `Easy Anti-Cheat Service (EOS)` / `Easy Anti-Cheat Service (EOS)` | same strings, version numbers 1.5.9 |
| Authenticode | **Valid**, CN=`Epic Games Inc.`, O=`Epic Games Inc.`, issuer `DigiCert Trusted G4 Code Signing RSA4096 SHA384 2021 CA1`, serial `098C9339B51A60B6D52F36B70B5FAAA7`, thumbprint `3CD980E3BACD8FB6FB3F532AFF62753FB7DE47A8`, timestamp 2026 | **Valid**, same signer cert/chain/serial/thumbprint; same 2026 DigiCert timestamp cert |
| Signature table | security dir RVA `0xFC400`, size `0x29B8` (overlay starts `0xFC400`, 10,680 bytes) | security dir RVA `0xFBA00`, size `0x29B8` (overlay starts `0xFBA00`, 10,680 bytes) |
| PDB (CodeView) | `EasyAntiCheat_EOS_Setup.pdb` (RSDS, age 1) | `EasyAntiCheat_EOS_Setup.pdb` (RSDS, age 1) |
| PE checksum | `0x0010A40B` (valid) | `0x00101010` (valid) |

Note: the `.bak` is a genuine previous-version backup of the same host, not a decoy or corrupted copy. The embedded self-update logic (`0x42a640`) creates `*.bak` backups when replacing the service binary, consistent with the filesystem timestamps.

### 2.2 PE headers and sections

Both: `Machine = 0x014C` (i386), PE32 (`Optional magic 0x10B`), `Characteristics = 0x0102` (EXECUTABLE_IMAGE | 32BIT_MACHINE), Linker 14.0, `Subsystem = 3` (Windows CUI), `DllCharacteristics = 0xC140` (`DYNAMIC_BASE | NX_COMPAT | GUARD_CF | TERMINAL_SERVER_AWARE`), `ImageBase = 0x400000`, `SizeOfImage = 0x103000`, `AddressOfEntryPoint` exe `0x483770` (`EP RVA 0x83770`) / bak `0x483840` (`EP RVA 0x83840`), no Rich header, no exports, no delay imports.

| Section | exe VA | exe VSize | exe RawPtr | exe RawSize | exe Entropy | bak VA | bak VSize | bak RawPtr | bak RawSize | bak Entropy |
|---|---|---|---|---|---|---|---|---|---|---|
| `.text` | `0x1000` | `0xAED8C` | `0x400` | `0xAEE00` | 6.583 | `0x1000` | `0xAEE5C` | `0x400` | `0xAF000` | 6.583 |
| `.rdata` | `0xB0000` | `0x21134` | `0xAF200` | `0x21200` | 5.476 | `0xB0000` | `0x210F4` | `0xAF400` | `0x21200` | 5.471 |
| `.data` | `0xD2000` | `0x38E8` | `0xD0400` | `0x1C00` | 3.888 | `0xD2000` | `0x38E8` | `0xD0600` | `0x1C00` | 3.907 |
| `.fptable` | `0xD6000` | `0x80` | `0xD2000` | `0x200` | 0.000 | `0xD6000` | `0x80` | `0xD2200` | `0x200` | 0.000 |
| `.tls` | `0xD7000` | `0x9` | `0xD2200` | `0x200` | 0.020 | `0xD7000` | `0x9` | `0xD2400` | `0x200` | 0.020 |
| `.rsrc` | `0xD8000` | `0x22C80` | `0xD2400` | `0x22E00` | 4.363 | `0xD8000` | `0x221D8` | `0xD2600` | `0x22200` | 4.702 |
| `.reloc` | `0xFB000` | `0x70F0` | `0xF5200` | `0x7200` | 6.671 | `0xFB000` | `0x70D4` | `0xF4800` | `0x7200` | 6.673 |

Why sizes differ: `.rsrc` VSize grows by `0xA80` and raw by `0xC00`, offset by `.text` raw shrinking `0x200` (`VSize −0xD0`). The net file delta is `+0xA00` (+2560).

Data directories (exe; bak offsets in parentheses for different ones): Import `0xCBAAC` (`0xCBA6C`), Resource `0xD8000`, Security `0xFC400` (`0xFBA00`), BaseReloc `0xFB000`, Debug `0xCAA98` (`0xCAA58`), TLS `0xBA460` (`0xBA420`), LoadConfig `0xB6400` (`0xB63C0`), IAT `0xCBF6C` (`0xCBF2C`). Neither has Exception or BoundImport directories.

**TLS:** directory present (`Start=0x4D7000`, `End=0x4D7008`, `Index=0x4D4900`, `Callbacks=0x4CBA8C` exe / `0x4CBA4C` bak). The callback slot pointed to begins with a zero DWORD pair (`0x4CBA8C`: `00000000 00000000 e0394900 60cb4a00`), i.e. the TLS callback list is effectively empty/CRT static TLS only; no TLS callback anti-debug gate.
**Load config:** SecurityCookie `0x4D2340`, GuardCFCheckFunctionPointer `0x4CBA18` (bak `0x4CB9D8`), GuardCFDispatchFunctionPointer null, GuardCFFunctionTable `0x4CAE40` (`0x4CAE00`), GuardCFFunctionCount `0x2F6` (both), GuardFlags `0x10500`, SEHandlerTable `0x4CAAE8` (`0x4CAAA8`), SEHandlerCount `0xD6` (both). `/guard:cf` and SafeSEH enabled.
**Debug:** one CodeView entry type 2, size 52, exe RVA `0xC9CB4`/ptr `0xC9CB4`; bak ptr `0xC9E74`.

### 2.3 Imports (identical set in both builds)

Same 245 resolved symbols across the same DLLs; no API added/removed between 1.5.9 and 1.6.0. No `DeviceIoControl`, `CreateNamedPipe*`, `ConnectNamedPipe`, `NtAlpc*`, `NtQueryInformationProcess`, `CheckRemoteDebuggerPresent`, or `NtSetInformationThread`.

| DLL | # | Notable imports / why it matters |
|---|---|---|
| `KERNEL32.dll` | 149 | Service setup/file I/O: `CreateFileW`, `WriteFile`, `ReadFile`, `CreateFileMappingW`, `MapViewOfFile`, `CreateEventW`, `SetEvent`, `WaitForMultipleObjects`, `OpenProcess`, `K32EnumProcesses`, `K32GetProcessImageFileNameW`, `K32GetModuleFileNameExW`, `K32GetProcessImageFileNameW`, `DuplicateHandle`, `QueryDosDeviceW`, `CreateThread`, `TerminateThread`, `IsWow64Process`/`IsWow64Process2`, `IsDebuggerPresent`, `LoadLibraryW/ExW`, `GetProcAddress`, `VirtualProtect`, `GetFinalPathNameByHandleW`, `PeekNamedPipe`, `CreateFileMappingW`, `MoveFileExW`, `MoveFileW`, `GetFileVersionInfo*` (via VERSION.dll), `WinVerifyTrust` (dynamic). |
| `ADVAPI32.dll` | 39 | SCM: `OpenSCManagerW`, `CreateServiceW`, `StartServiceW`, `DeleteService`, `ControlService`, `ChangeServiceConfig2W`, `QueryServiceStatus`, `RegisterServiceCtrlHandlerExW`, `SetServiceStatus`, `StartServiceCtrlDispatcherW`; service DACL: `QueryServiceObjectSecurity`, `SetServiceObjectSecurity`, `BuildExplicitAccessWithNameW`, `SetEntriesInAclW`, etc.; registry: `RegCreateKeyExW`, `RegOpenKeyExW`, `RegQueryValueExW`, `RegSetValueExW`, `RegDeleteKeyW`, `RegDeleteValueW`, `RegGetValueW`, `RegCloseKey`; token: `OpenProcessToken`, `GetTokenInformation`; crypto: `CryptAcquireContextW`, `CryptCreateHash`, `CryptGenRandom`, `CryptHashData`, `CryptGetHashParam`. |
| `SHELL32.dll` | 4 | `SHGetKnownFolderPath` (ProgramFilesX86, LocalAppData), `SHGetFolderPathW`, `SHFileOperationW`, `ShellExecuteExW` (elevation). |
| `WS2_32.dll` | 25 | Winsock for statically linked libcurl HTTPS. |
| `CRYPT32.dll` | 15 | `CertOpenStore`, `CertFindCertificateInStore`, `CertEnumCertificatesInStore`, `CertGetNameStringW`, `CertGetCertificateChain`, `CryptQueryObject`, `CryptDecodeObjectEx`, `CryptStringToBinaryW`, etc. (used by `0x417470`). |
| `ncrypt.dll` | 4 | `NCryptOpenStorageProvider`, `NCryptImportKey`, `NCryptExportKey`, `NCryptFreeObject` (TPM key blob handling). |
| `tbs.dll` | 5 | `Tbsi_Context_Create`, `Tbsi_GetDeviceInfo`, `Tbsip_Submit_Command`, `Tbsip_Cancel_Commands`, `Tbsip_Context_Close` (TPM 2.0). |
| `VERSION.dll` | 3 | `GetFileVersionInfoSizeW`, `GetFileVersionInfoW`, `VerQueryValueW`. |
| `ole32.dll` | 1 | `CoTaskMemFree` (also `CoInitializeEx`/`CoUninitialize` resolved dynamically). |

Dynamic API resolution (via string literals, mostly `0x417470`, `0x409920`, `0x431e80`, ntdll/winhttp helpers): `WinVerifyTrust`, `CryptDecodeObject`, `CryptQueryObject`, `CryptMsgGetParam`, `CryptMsgClose`, `Cert*`, `WTHelperProvDataFromStateData`, `WTHelperGetProvSignerFromChain`, `WTHelperGetProvCertFromChain`, `NtQuerySystemInformation`, `NtQueryObject`, `DebugCreate`, `CoInitializeEx`, `CoUninitialize`, `WinHttpGetIEProxyConfigForCurrentUser`, `WinHttpGetProxyForUrl`, `GetFinalPathNameByHandleW`, `AddDllDirectory`, `if_nametoindex` (libcurl) and Windows event-log `Evt*` (from `wevtapi.dll` string).

### 2.4 Resources, manifest, debug

* **Manifest (RT_MANIFEST id 24/1033, 1515 bytes): byte-identical** between exe and bak (MD5 `6e74d4b1cdb5bff1550e400ecd8726cb`).
* **Version resource (RT_VERSION 16/1033, 752 bytes):** differs only in version fields (1.6.0 vs 1.5.9). FileDescription/InternalName/ProductName remain `Easy Anti-Cheat Service (EOS)`, CompanyName `Epic Games, Inc.`, copyright `Copyright Epic Games, Inc. All Rights Reserved.`.
* **Icons (RT_ICON 3 ids 1–7 + RT_GROUP_ICON 14):** every icon blob hash changed; RT_ICON id 1 grows 13,584 → 16,309 bytes (+2725), which accounts for the `.rsrc` growth; ids 2–7 keep the same sizes (67,624 / 38,056 / 9,640 / 4,264 / 2,440 / 1,128) but different content hashes. Group icon resource 104 bytes changed (exe MD5 `dde8b7efbf1e35819942450b16a7e5ac`, bak `3ffb5158e5b1b248f903a4f149310795`).
* Raw resource MD5s (exe vs bak): id1 `802ec45f…`/`e57766d5…`, id2 `e38751af…`/`08948752…`, id3 `1395cf26…`/`15808cf4…`, id4 `17a4c2c7…`/`537fc148…`, id5 `ff383508…`/`768656e4…`, id6 `8bcf121f…`/`0fed35d3…`, id7 `ed45dca9…`/`baf6be44…`.

### 2.5 String-set diff

Word-filtered extracted strings (ASCII ≥6 / UTF-16 ≥5, file offsets): 2,078 in exe, 2,077 in bak, **2,033 common**. Real differences:

| Change | String | File offset (exe) | File offset (bak) |
|---|---|---|---|
| added | `Service/1.6.0` | `0x0AFB85` | (`0x0AFD85` = `Service/1.5.9` in bak) |
| added | `AntiCheat.Info.LinuxLaunchCompatInfo` | `0x0AFEFE` | — |
| added | `AntiCheat.Info.LinuxPlatformRequirement` | `0x0AFF23` | — |
| added | `Nov 23 2026 06:08:10` | `0x0BB4EA` | — (bak `Sep  9 2026 14:20:37` @ `0x0BB531`) |
| removed | `Sep  9 2026 14:20:37`, `Service/1.5.9` | — | `0x0BB531`, `0x0AFD85` |

All other "only in" strings from naive extraction were disassembly/compressed-resource noise. Section-level string pool layout shifted, so absolute offsets differ throughout `.rdata` (e.g. wide strings in the high `.rdata` block are `+0x1C0` in bak; early ASCII `.rdata` strings are `+0x200`).

### 2.6 Function-level code diff

Rizin found **2,478 functions in both**. Normalized fingerprint (mnemonic + operand-shape, plus size) matched **2,468** functions. The 7 exe functions without an exact shape match:

| exe VA | bak VA | Size exe/bak | Assessment |
|---|---|---|---|
| `0x4132D0` | `0x413440` | 1058 / 963 | **Real change:** telemetry event-ID → event-name switch; adds the two new Linux-related event strings. All 24 previous event names preserved. |
| `0x4145B0` | `0x4146C0` | 1367 / 1303 | **Real change:** bounds/validity check inside a multibyte string/UTF conversion helper: near `0x414bxx` the old tail test (`lea eax,[edi-1]; cmp eax,-3; ja`) was replaced by a length check against the string object (`cmp edi,[ebx+0x10]; jae`). |
| `0x41E490` | `0x41E560` | 1759 / 1759 | **Real change:** installed service-EXE validation; version acceptance constants changed in two comparisons (`6/7` for minor version, `5/9` → `6/0`). Everything else (PE version-resource checks, InternalName equality against `Easy Anti-Cheat Service (EOS)`, copy/retry logic, error strings) identical. |
| `0x43B840` | `0x43B910` | 3680 / 3676 | Reference-only drift: only absolute data/rodata addresses and call targets shifted (`0x4CBA18` guard-CF pointer, string pointers, jump-table base); no logic delta found. |
| `0x485650` | `0x485720` | 1396 / 1396 | `memcpy`-style routine with embedded jump table; only table base shifted and linear disassembly after the tail garbled. Unchanged semantics. |
| `0x490C56` | `0x490D26` | 550 / 550 | Small dispatch/helper with jump table; all call/jump targets resolve to the same shifted functions (`F_490bb5`, `F_4904d4`, `F_4911a4`, etc.). Unchanged. |
| `0x4AD050` | `0x4AD120` | 2275 / 2275 | Rizin over-grouped a code region with embedded FP constants/helpers (SSE rounding helpers). Only SIMD constant addresses shifted; not a meaningful single function. |

Every other matched function differs only by shifted absolute addresses/relocations. The executable has no new exported entry points or new service commands in 1.6.0.

---

## 3. Strings of interest (file offsets, exe 1.6.0; bak offset where present)

Complete curated list (ASCII = A, UTF-16LE = W). All are in `.rdata` unless marked.

| File offset (exe) | Kind | String | Bak offset |
|---|---|---|---|
| `0x0AF894` | W | `\Device\` | `0x0AFA94` |
| `0x0AFA2C` | A | `https://api.epicgames.dev/telemetry/data/datarouter/api/v1/public/data?AppVersion=1.0.0&AppEnvironment=Production&UploadType=sdkevents&AppID=EOSSDK.AntiCheatExt.Service&SessionId=` | `0x0AFC2C` |
| `0x0AFAE0` | A | `https://datarouter.ol.epicgames.com/datarouter/api/v1/public/data?AppVersion=1.0.0&AppEnvironment=Production&UploadType=eteventstream&AppID=easyanticheat&SessionId=` | `0x0AFCE0` |
| `0x0AFB85` | A | `Service/1.6.0` | NEW |
| `0x0AFB94` | W | `SOFTWARE\Microsoft\Windows NT\CurrentVersion` | `0x0AFD94` |
| `0x0AFBEE` | A | `application/json` | `0x0AFDEE` |
| `0x0AFC0C` | A | `Easy Anti-Cheat EOS/1.0.0` | `0x0AFE0C` |
| `0x0AFC31`…`0x0AFF23` | A | `AntiCheat.*` event names (see telemetry section); `0x0AFEFE AntiCheat.Info.LinuxLaunchCompatInfo`, `0x0AFF23 AntiCheat.Info.LinuxPlatformRequirement` are NEW | shifted +0x200 in bak |
| `0x0B080A` | W | `Easy Anti-Cheat (Epic Online Services)` | `0x0B09BA` |
| `0x0B0858` | W | `SYSTEM\CurrentControlSet\Services\Tpm\PlatformQuoteKeys` | `0x0B0A08` |
| `0x0B08C8` | W | `EacQuoteKey` | `0x0B0A78` |
| `0x0B0A06` | W | `TpmCoreProvisioning.dll` | `0x0B0BB6` |
| `0x0B0A36` | A | `TpmRetrieveEkCertificate` | `0x0B0BE6` |
| `0x0B0A50` | W | `SYSTEM\CurrentControlSet\Services\EasyAntiCheat_EOS\Attestation` | `0x0B0C00` |
| `0x0B0CA0` | W | `ProductsInstalled` | `0x0B0E50` |
| `0x0B0DC2` | W | `AttestationKey` | `0x0B0F72` |
| `0x0BAE22` | A | `WinVerifyTrust` | `0x0BAFE2` |
| `0x0BAE8B` | A | `NtQueryObject` | `0x0BB04B` |
| `0x0BAEAB` | A | `EasyAntiCheat` | `0x0BB06B` |
| `0x0BAF45` | A | `WinHttpGetIEProxyConfigForCurrentUser` | `0x0BB105` |
| `0x0BAFA5` | A | `NtQuerySystemInformation` | `0x0BB165` |
| `0x0BB0AE` | A | `DebugCreate` | `0x0BB26E` |
| `0x0BB4EA` | A | `Nov 23 2026 06:08:10` | NEW (bak `Sep  9 2026 14:20:37` @ `0x0BB531`) |
| `0x0BB595` | A | `Easy Anti-Cheat Service (EOS)` | `0x0BB755` |
| `0x0BB637` | A | `This utility installs the Epic Online Services version of Easy Anti-Cheat service.` (start of full CLI help block through ~`0x0BC2BD`) | `0x0BB7F7` |
| `0x0BC3B2` | W | `EasyAntiCheat Oy` | `0x0BC572` |
| `0x0BC3FC` | W | `EAC unload timeout` | `0x0BC5BC` |
| `0x0BC422` | W | `qa-factory-reset` | `0x0BC5E2` |
| `0x0BC444` | W | `EasyAntiCheat` | `0x0BC604` |
| `0x0BC460` | W | `EasyAntiCheat_EOS.sys` | `0x0BC620` |
| `0x0BC48C` | W | `EasyAntiCheat_EOSSys` | `0x0BC64C` |
| `0x0BC4B6` | W | `QuoteKeyStatus` | `0x0BC676` |
| `0x0BC4D4` | W | `ErrRpt_GameCrashExitStatus` | `0x0BC694` |
| `0x0BC568` | W | `runas` | `0x0BC728` |
| `0x0BC57E` | W | `install %s` | `0x0BC73E` |
| `0x0BC594` | W | `repair` | `0x0BC754` |
| `0x0BC5A2` | W | `Global\EasyAntiCheat_EOSEventDriver` | `0x0BC762` |
| `0x0BC5EA` | W | `Microsoft Platform Crypto Provider` | `0x0BC7AA` |
| `0x0BC630` | W | `EasyAntiCheat_Setup.exe.tmp` | `0x0BC7F0` |
| `0x0BC668` | W | `\*.dmp` | `0x0BC828` |
| `0x0BC676` | W | `--help` | `0x0BC836` |
| `0x0BC698` | W | `ErrRpt_LastUnloadDuration` | `0x0BC858` |
| `0x0BC6CC` | W | `verify-installation` | `0x0BC88C` |
| `0x0BC6F4` | W | `--version` | `0x0BC8B4` |
| `0x0BC708` | W | `Global\EasyAntiCheat_EOSBin` | `0x0BC8C8` |
| `0x0BC74E` | W | `wintrust.dll` | (`+0x200`) |
| `0x0BC768` | W | `ntdll.dll` | (`+0x200`) |
| `0x0BC77C` | W | `dbgeng.dll` | `0x0BC93C` |
| `0x0BC792` | W | `crypt32.dll` | (`+0x200`) |
| `0x0BC7AA` | W | `ole32.dll` | (`+0x200`) |
| `0x0BC7BE` | W | `uninstall` | `0x0BC97E` |
| `0x0BC7D2` | W | `verify-and-install` | `0x0BC992` |
| `0x0BC7E8` | W | `install` | — |
| `0x0BC7F8` | W | `.bak` | `0x0BC9B8` |
| `0x0BCE3C` | W | `service.log` | `0x0BCFFC` |
| `0x0BCE54` | W | `Microsoft-Windows-WER-SystemErrorReporting` | `0x0BD014` |
| `0x0BCEAA` | W | `'%s' (pid: %i) is preventing EAC from starting` | `0x0BD06A` |
| `0x0BCF0E` | W | `EasyAntiCheat_EOS.exe` | `0x0BD0CE` |
| `0x0BCF44` | W | `ErrRpt_GameState` | `0x0BD104` |
| `0x0BCF66` | W | `ErrRpt_ServiceState` | `0x0BD126` |
| `0x0BCF9A` | W | `ErrRpt_GameCrashExitTime` | `0x0BD15A` |
| `0x0BCFCC` | W | `ErrRpt_LastInitTime` | `0x0BD18C` |
| `0x0BCFF4` | W | `ErrRpt_GameCrashCreateTime` | `0x0BD1B4` |
| `0x0BD076` | W | `Global\EasyAntiCheat_EOSEventGame` | `0x0BD236` |
| `0x0BD0BA` | W | `Global\EasyAntiCheat_EOSEventModule` | `0x0BD27A` |
| `0x0BD102` | W | `QuoteKeyStatusCode` | `0x0BD2C2` |
| `0x0BD128` | W | ` --elevated` | `0x0BD2E8` |
| `0x0BD140` | W | `ErrRpt_LastInitSandboxId` | `0x0BD300` |
| `0x0BD172` | W | `ErrRpt_LastInitDeploymentId` | `0x0BD332` |
| `0x0BD1AA` | W | `ErrRpt_LastProductId` | `0x0BD36A` |
| `0x0BD1D4` | W | `ErrRpt_LastInitProductId` | `0x0BD394` |
| `0x0BD206` | W | `ErrRpt_GameCrashProductId` | `0x0BD3C6` |
| `0x0BD23A` | W | `Invalid ProductId` | `0x0BD3FA` |
| `0x0BD25E` | W | `ErrRpt_LastInitBuildId` | `0x0BD41E` |
| `0x0BD2D4` | W | `PcpTpmPersistentKeyBlob` | `0x0BD494` |
| `0x0BD304` | W | `OpaqueKeyBlob` | `0x0BD4C4` |
| `0x0BD326` | W | `EasyAntiCheat\Localization\` | `0x0BD4E6` |
| `0x0BD37A` | W | `Software\EasyAntiCheat_EOS` | `0x0BD53A` |
| `0x0BD3C6` | W | `ErrRpt_GameCrashPID` | `0x0BD586` |
| `0x0BD402`…`0x0BD5D0` | W | `ErrRpt_GameCrashInfo01`…`Info14`, `Info07/08/09/10/11/12/13/14` | shifted +0x1C0 |
| `0x0BD5C6` | W | `1001` | — |
| `0x0BD618` | W | `S-1-1-0` | `0x0BD7D8` |
| `0x0BDD76` | W | `Error validating the driver code signing certificate.` | `0x0BDF36` |
| `0x0BDDE2` | W | `Error reading the driver code signing certificate.` | `0x0BDFA2` |
| `0x0BDE48` | W | `Unsupported OS. 64-bit (x86-64) version of Windows is required.` | `0x0BE008` |
| `0x0BE08A` | W | `Unknown driver certificate publisher: '%s'.` | `0x0BE24A` |
| `0x0BE11E` | W | `D:(A;OICI;GA;;;BG)(A;OICI;GA;;;AN)(A;OICI;GRGWGX;;;AU)(A;OICI;GA;;;BA)` | `0x0BE2DE` |
| `0x0BC3F8` | W | `u` (ServiceMain update token) | — |
| `0x0BCF08` | W | `uf` (ServiceMain forced-update token; see note below) | — |
| `0x0BD38C` | W | `EasyAntiCheat_EOS` (service name literal) | `0x0BD54C` |
| `0x0C00E4` | A | `wine_get_version` | `0x0C02A4` |
| `0x0C9CCC` | A | `EasyAntiCheat_EOS_Setup.pdb` (debug path) | `0x0C9E8C` |
| `0x0CBBB6` | A | `IsDebuggerPresent` (import name) | `0x0CBD76` |
| `0x0CC74A` | A | `tbs.dll` (import name) | `0x0CC90A` |
| `0x0B03BE` | W | `K{%08X-%04X-%04X-%02X%02X-%02X%02X%02X%02X%02X%02X}` | `0x0B053E` |
| `0x0B04B0` | A | `%08x-%04x-%04x-%04x-%08x%04x` | (`+0x200`) |
| `0x0B05A8` | W | `<QueryList><Query Path='{{0}}'><Select>{{1}}</Select></Query></QueryList>` | (`+0x200`) |
| `0x0B063C` | W | `Event/System/TimeCreated[timediff(@SystemTime) &lt;= ` | (`+0x200`) |
| `0x0B06A8` | W | ` and Event/System/Provider[@Name='` | (`+0x200`) |
| `0x0B06EE` | W | ` and Event/System/Provider[@EventSourceName='` | (`+0x200`) |
| `0x0B074A` | W | ` and Event/System/EventID=` | (`+0x200`) |

Also present in the CLI help block near `0x0BB6xx`–`0x0BC3xx`: full option syntax and `productid` help text, examples with `95e760e6a6a447c28dc50db3e78d060f`.

---

## 4. Entry flow and command-line (setup/launcher role)

### 4.1 `main` at `0x42AD40` (`EasyAntiCheat_EOS_Setup.pdb`)

1. Joins `argv[0..]` with spaces into a wide command-line string (`0x42AD40`–`0x42AF5A`).
2. Checks admin via `0x41C760` (`OpenProcessToken`/`GetTokenInformation(TokenElevation=0x14)`), initializes logging/registry helpers (`0x41A5A0`, `0x41DBF0`), logs `Started with '%s'.` (`0x41CB60` logger, prefix `[EAC Setup] [`).
3. Copies the service-name literal into global BSS `0x4D463C` and builds the **service table at `0x4B19F0`**:
   * `{ name = "EasyAntiCheat_EOS", ServiceMain = 0x42B580 }`, `{ NULL, NULL }`.
4. Calls `IsWow64Process(GetCurrentProcess(), &isWow64)`. If **not** running under WOW64 (i.e. not a 32-bit process on 64-bit Windows) it logs `Unsupported OS. 64-bit (x86-64) version of Windows is required.` and exits code 12. Otherwise it calls `StartServiceCtrlDispatcherW(0x4B19F0)`. On success (launched by SCM) the process runs the service and exit code is 0.
5. If `StartServiceCtrlDispatcherW` fails (normal interactive process) it falls through to CLI parsing. With no args it prints usage (`0x41DFA0`) and exits 1.
6. CLI tokenizer/parser: option table at `0x4B1A00`; parser `0x42B910`; product-id string parser/validator `0x42C0C0`; logging `0x41CB60`; elevation handler `0x41C7F0`.

### 4.2 Command-line options, actions and elevation

Option table `0x4B1A00` (wide strings, in order):

| Option id | Literal | Needs ProductId | Action id passed to `0x41A930` | Implementation |
|---|---|---|---|---|
| 1 | `install` | yes | 1 | `0x41B030` — install product + user service + copy binaries + registry |
| 2 | `uninstall` | yes | 2 | `0x41BAA0(flags=0)` — remove product/service if last |
| 3 | `repair` | no | 4 | `0x41A930` case 4: read installed product list via `0x42D850`; uninstall via `0x41BAA0`, sleep 100 ms, reinstall via `0x41B030` |
| 6 | `qa-factory-reset` | no | 3 | `0x41A930` case 3 → `0x41BAA0(flags=1, ...)` forced full removal |
| 4 | `verify-installation` | yes | 5 | `0x41C2E0` → returns 0/non-0 status |
| 5 | `verify-and-install` | yes | 6 | verify via `0x41C2E0`; if missing and current token is elevated, installs via `0x41B030`; otherwise triggers elevation |
| 7 | `--version` | no | — | prints `Easy Anti-Cheat Service (EOS)`, version `1.6.0`, copyright (`0x41E420`) and exits |
| 8 | `--help` | no | — | prints full usage block (`0x41DFA0`) and exits |
| 9 | `--elevated` | no | — | hidden flag; memoizes `SetupAction` / loop-guard for elevated relaunch |

Unknown option → `Unrecognized command-line parameters!`; duplicate action → `SetupAction already specified. New option id: %i; Existing SetupAction: %i.`; bad ProductId → `Invalid ProductId` (`0x41C2E0` / `0x42C0C0`); malformed arg → `Malformed command-line parameters (%i)!`.

**Elevation (`0x41C7F0`):** builds current EXE path via `GetModuleFileNameW`, appends the wide literal ` --elevated` (file offset `0x0BD128`; note the leading space, 11 chars) and calls `ShellExecuteExW` with verb `runas` (wide `runas` @ `0x0BC568`), waits for the child (`WaitForSingleObject`), reads `GetExitCodeProcess` and returns it. Logs `Operation requires admin elevation, attempting relaunch with admin privileges.` / `Elevated process failed with %i.` / `Elevated process still lacks admin privileges, terminating.`. The elevated child sees the `--elevated` flag so failed elevation does not loop.

### 4.3 Install path (`0x41A930` → `0x41B030`)

Order of operations in `0x41B030` (product install):

1. `0x431960(0, 1, &path)` builds `%ProgramFiles(x86)%\EasyAntiCheat_EOS\EasyAntiCheat_EOS.exe` (via `SHGetKnownFolderPath(FOLDERID_ProgramFilesX86)`, appending `EasyAntiCheat_EOS\EasyAntiCheat_EOS.exe`; arg1 `0` = exe, `1` = sys; arg2 `1` clears/recreates directory: `SetFileAttributesW(path, 0x80)` then `RemoveDirectoryW` + `CreateDirectoryW`).
2. If not already elevated (`[ctx+0x18]==0`), calls `0x41E490(path, &err)` to **validate/refresh the installed service EXE** (details below).
3. `0x42C610` creates/opens `HKLM\Software\EasyAntiCheat_EOS` and registers the ProductId (and updates `ProductsInstalled` list, a `REG_SZ` value written by `0x42C8E0`).
4. `0x430E30` checks whether user service `EasyAntiCheat_EOS` exists (`OpenSCManagerW`/`OpenServiceW`/`QueryServiceStatus`); if missing or invalid:
   * `0x41EB90` creates the service:
     - `CreateServiceW` service name `EasyAntiCheat_EOS` (wide literal @ `0x0BD38C`), display name `Easy Anti-Cheat (Epic Online Services)` (`0x0B160A` width 0x26), description `Provides security for online multiplayer games.` (`0x0B15AA` width 0x2F, set via `ChangeServiceConfig2W(SERVICE_CONFIG_DESCRIPTION=1)`).
     - Service config dwords from `0x4B1710`: `dwDesiredAccess=0xF01FF` (`SERVICE_ALL_ACCESS`), `dwServiceType=0x10` (`SERVICE_WIN32_OWN_PROCESS`), `dwStartType=3` (`SERVICE_DEMAND_START`), `dwErrorControl=1` (`SERVICE_ERROR_NORMAL`).
     - `lpBinaryPathName` = quoted path to `...\EasyAntiCheat_EOS.exe` (built by appending a leading/trailing `"` around the wstring; no extra arguments are appended in this function). No load-order group, tag, dependencies, start-name or password.
   * `0x431230` opens `SERVICE_ALL_ACCESS` on the service, reads its security descriptor (`QueryServiceObjectSecurity`), resolves `S-1-1-0` (`ConvertStringSidToSidW` + `LookupAccountSidW`), builds an explicit ACE with `BuildExplicitAccessWithNameW(access=0x20030, mode=SET_ACCESS=2, inheritance=0)` and `SetEntriesInAclW`, then writes the new DACL with `SetServiceObjectSecurity`. Mask `0x20030` = `READ_CONTROL | SERVICE_START | SERVICE_STOP` for Everyone — notably it allows any local user to start/stop the EAC service (not query status).
5. On success writes service state/registry markers; errors are formatted and returned as exit code (e.g. `Operation %u completed successfully.` / `Operation %u failed with %i.`).

**Uninstall (`0x41BAA0`):**
* Reads `ProductsInstalled`; if the requested ProductId isn't installed logs `ProductId already not installed, no action needed.`
* Removes product from registry (`0x42D430`/`0x42D700`), and if it was the last product: stops/deletes service (`ControlService(STOP)` via `0x4310B0`, `DeleteService`), removes `EasyAntiCheat_EOS.sys`/`EasyAntiCheat_EOS.exe` files and install dir, deletes `%LOCALAPPDATA%\EasyAntiCheat` cache (`0x431CD0`), removes TPM quote key material (`0x41F300`), deletes `*.dmp` files.
* `0x41F490` handles self-removal of the running setup binary: `GetTempPathW` + `MoveFileW(currentExe, <temp>\EasyAntiCheat_Setup.exe.tmp)` so the file in `Program Files (x86)` can be removed.
* `qa-factory-reset` forces the removal path regardless of remaining product count.

**Verify-installation (`0x41C2E0` / `0x42D850`):** checks `HKLM\Software\EasyAntiCheat_EOS\ProductsInstalled` for the ProductId and reports status.

### 4.4 Installed service EXE validation and self-update (`0x41E490`, `0x42A640`)

* `0x41E490(path, &err)` (called from install/repair):
  * Reads its own path with `GetModuleFileNameW(nullptr, …)`.
  * Calls `0x42A0F0` (wraps `GetFileVersionInfoSizeW` / `GetFileVersionInfoW` / `VerQueryValueW` from `version.dll`) on the target EXE and compares:
    * version-resource string `InternalName` against `Easy Anti-Cheat Service (EOS)` (wide string @ VA `0x4BEEE2`, compared with `pcmpeqw` chunks);
    * numeric version fields against an acceptance threshold (see diff section; 1.6.0 changed constants).
  * If the target is missing/outdated/wrong, `SetFileAttributesW(path, 0x80)`, then `0x4328F0(target, currentModulePath)` copies the current EXE over the target in 0x1000-byte chunks using `ReadFile`/`WriteFile` (`CreateFileW` with `GENERIC_READ` for source and `GENERIC_WRITE`/`CREATE_ALWAYS` for destination), retrying twice with `Sleep(2000)`. Errors: `CopyFileData failed with %i`, `GetModuleFileName failed with %i`, `Empty service executable image path`.
  * After success sets target attributes normal and returns true; blames no one else.
* `0x42A640(currentModulePath, targetPath, forceFlag)` (ServiceMain update mode):
  * Builds `targetPath + ".tmp"` (`0x4BD45E`) or copies current module to `<target>.tmp` (`0x4328F0`), validates that file's Authenticode + version via `0x4239D0` (timeout 4.5 s) / `0x42A0F0`, compares version tuples against the existing target (`0x42A0F0`), and when newer or forced:
  * appends `.bak` (`0x4BD5F8`) to target → `0x432A30` (`MoveFileExW` with `MOVEFILE_REPLACE_EXISTING` after deleting existing destination) renames old target to `<target>.bak`; copies tmp → target; deletes tmp.
  * Error codes: `0xEEAC9002` (sig validation error), `0xEEAC9003` (timeout 2), `0xEEAC9004` (timeout 1), `0xEEAC9005` (bad InternalName/version info), `0xEEAC9006` (version query failed), plus `GetLastError` values. Logs `The following operations are supported:` etc. not here.
  * This explains the `.exe.bak` file in the installation directory.

Helper `0x431960(fileKind, clearDir, &out)` path builder:
* `SHGetKnownFolderPath(FOLDERID_ProgramFilesX86)` (`GUID {7C5A40EF-A0FB-4BFC-874A-C0F2E0B9FA8E}` @ `0x4B1BEC`) + `\` + `EasyAntiCheat_EOS` + `\` + (`1` → `EasyAntiCheat_EOS.sys`, `0` → `EasyAntiCheat_EOS.exe`).
* With `clearDir=1`: `SetFileAttributesW(dir, FILE_ATTRIBUTE_NORMAL)`, `RemoveDirectoryW(dir)`, `CreateDirectoryW(dir, nullptr)`.
Helper `0x431CD0` builds `%LOCALAPPDATA%\EasyAntiCheat\` (`FOLDERID_LocalAppData` `{3EB685DB-65F9-4CF6-A03A-E3EF65729F3D}` @ `0x4B1BFC` + `EasyAntiCheat`).

### 4.5 Registry footprint (user-mode setup/service)

| Key | Value / subkey | Type | Writer / reader |
|---|---|---|---|
| `HKLM\Software\EasyAntiCheat_EOS` | `ProductsInstalled` (REG_SZ list) and ProductId entries | SZ | `0x42C610`, `0x42C8E0`, `0x42CC10`, `0x42D430`, `0x42D700`, `0x42D850` |
| `HKLM\Software\EasyAntiCheat_EOS` | `ErrRpt_*` (ErrRpt_ServiceState, ErrRpt_LastInit*, ErrRpt_LastProductId, ErrRpt_GameState, ErrRpt_GameCrash* incl. PID, create/exit time/status, ProductId, Info01..14, LastUnloadDuration) | — | `0x407A00` (uses `GetSystemTimeAsFileTime`, `RegSetValueExW`) |
| `HKLM\SYSTEM\CurrentControlSet\Services\EasyAntiCheat_EOS\Attestation` | `AttestationKey`, `QuoteKeyStatus`, `QuoteKeyStatusCode` | binary / DWORD | `0x432A90` reads key; `0x428A60` writes `REG_DWORD` status values; `0x424FD0` writes blob |
| `HKLM\SYSTEM\CurrentControlSet\Services\Tpm\PlatformQuoteKeys` | `EacQuoteKey` (exported `OpaqueKeyBlob`) | REG_BINARY | `0x424FD0` writes; `0x41F300` deletes on uninstall |
| `HKLM\SOFTWARE\Microsoft\Windows NT\CurrentVersion` | OS version info for telemetry (`AntiCheat.Warning.BadOSVersion`) | — | string @ `0x0AFB94` |
| `HKLM\SYSTEM\CurrentControlSet\Services\EasyAntiCheat_EOSSys` etc. | SCM-managed driver service key | — | created via SCM `0x428400` |

Also: `%ProgramFiles(x86)%\EasyAntiCheat_EOS\{EasyAntiCheat_EOS.exe, EasyAntiCheat_EOS.sys, EasyAntiCheat_EOS.exe.bak}`, `%LOCALAPPDATA%\EasyAntiCheat\` cache, `%TEMP%\EasyAntiCheat_Setup.exe.tmp`, and `service.log` (written via logger/file helper).

---

## 5. Service role (`ServiceMain` and workers)

### 5.1 Registration and SCM control

* **ServiceMain `0x42B580`** (also stored in table `0x4B19F0`):
  * `RegisterServiceCtrlHandlerExW("EasyAntiCheat_EOS", 0x42C360, nullptr)` → handle saved at `0x4D4660`.
  * `SERVICE_STATUS` struct at `0x4D4670`: starts `dwServiceType=0x10`, `dwCurrentState=2` (`START_PENDING`), `dwWaitHint=0x1388`.
  * Control handler `0x42C360`: `SERVICE_CONTROL_STOP (1)` sets state `3` (`STOP_PENDING`), calls `0x424430` (signals stop events), returns; `SERVICE_CONTROL_INTERROGATE (4)` returns `NO_ERROR`; all other controls return `ERROR_CALL_NOT_IMPLEMENTED` (`0x78`). No SHUTDOWN/PARAMCHANGE/PRESHUTDOWN handling.
* **Argument modes in ServiceMain:**
  * `argc == 2`: parses `argv[1]` as decimal integer with a `wcstoul`-style helper (`0x4984E2`, base 10) → game PID; calls `0x424280(&serviceCtx, pid)`. If that returns false sets `dwWin32ExitCode = 0xEEAC9001` and exits. On success sets `SERVICE_RUNNING`, calls `0x4254A0(ctx)` and then `0x424450(ctx)` main loop.
  * `argc == 3`: requires `argv[1]` to be exactly wide `u` (file offset `0x0BC3F8`) or `uf` (`0x0BCF08`); sets `forceFlag = (argv[1] == "uf")`; calls `0x42A640(argv[0] module path, argv[2] target path, forceFlag)` (self-update path, see 4.4); returns its status as `dwWin32ExitCode`.
  * any other `argc` (including 1): sets `dwCurrentState = SERVICE_STOPPED` with `dwWin32ExitCode = 0x57` (ERROR_INVALID_PARAMETER) and returns. *(Static observation: the installer at `0x41EB90` builds only a quoted EXE path with no arguments, so how SCM is expected to pass `u`/`uf`/PID on a stock install — or whether another component rewrites `ImagePath` before `StartService` — is not resolved from this binary alone.)*
* `argc == 2` mode uses the shared-memory header PID as well (see §6); `0x424280` opens the supplied PID with `PROCESS_SYNCHRONIZE (0x100000)`, creates an anonymous manual-reset event, starts thread `0x423F00`, and calls `0x4242F0` to create the named IPC objects.

### 5.2 Service context and IPC objects (`0x4242F0`)

`0x424280(&ctx, pid)`:
1. Starts thread `0x423F00` (TPM/TBS worker, see below).
2. `OpenProcess(SYNCHRONIZE, FALSE, pid)` → `ctx+0`.
3. `CreateEventW(nullptr, TRUE, FALSE, nullptr)` → anonymous manual-reset event `ctx+0xC`.
4. `0x4242F0(ctx)`:
   * Converts SDDL `D:(A;OICI;GA;;;BG)(A;OICI;GA;;;AN)(A;OICI;GRGWGX;;;AU)(A;OICI;GA;;;BA)` using `ConvertStringSecurityDescriptorToSecurityDescriptorW` (`0x4AFD1A`; SDDL string @ VA `0x4BEF1E`, file offset `0x0BE11E`). This grants **Everyone/Anonymous/Users** object-inherit access (Users `GRGWGX` = generic read/write/execute) plus Builtin Admins/System full.
   * `CreateFileMappingW(INVALID_HANDLE_VALUE, &sa, PAGE_READWRITE=4, 0, 0x6000000, L"Global\EasyAntiCheat_EOSBin")`; handle → `ctx+4`; `MapViewOfFile(h, 0, 0, 0, 0)` → view → `ctx+8`.
   * Initializes view header: `[0]=1`, `[4]=0x06000000` (96 MiB), `[8]=0`, `[0xC]=0x10006`, `[0x10]=0`, `[0x14]=0`, `[0x18]=0`.
   * Creates three manual-reset? Actually `CreateEventW(&sa? nullptr attrs, TRUE=manual reset, FALSE=initial, name)` — code pushes `1` manualReset, `0` initialState:
     * `ctx+0x10` = `Global\EasyAntiCheat_EOSEventModule` (file offset `0x0BD0BA`),
     * `ctx+0x14` = `Global\EasyAntiCheat_EOSEventDriver` (`0x0BC5A2`),
     * `ctx+0x18` = `Global\EasyAntiCheat_EOSEventGame` (`0x0BD076`).
   * On failure returns false and frees the SD (`LocalFree`).
* Thread `0x423F00` (started before `0x4242F0`): loads `tbs.dll` dynamically, resolves `Tbsi_GetDeviceInfo`, calls it with size 0x10; if status indicates TPM 2.0 (field `[..]==2`) loads `TpmCoreProvisioning.dll`, resolves `TpmRetrieveEkCertificate`, calls it (TPM Endorsement Key certificate retrieval). This is best-effort initialization for attestation in the game-session path.

### 5.3 Service wait loops (`0x424450`)

`0x424450(ctx)` runs two phases with `WaitForMultipleObjects(3, ...)`:

**Phase A (module/driver init):** waits on `{ctx+0xC (anonymous event), ctx+0 (game process handle), ctx+0x10 (EventModule)}` with INFINITE.
* If `WAIT_OBJECT_0+2` (EventModule signaled): calls `0x424620(ctx, &errString)`; if it returns false, exits service; if true, switches to Phase B. (Status/result written to shared memory and EventDriver signaled inside `0x424620`.)
* If index 0 or 1 (anonymous event signaled or game process exited) → exits loop immediately.
* Timeout path: 100 ms `Sleep`, retry counter capped at 0x31 (~50 tries / ~5 s) then exits. Loop repeats while waiting.

**Phase B (game session):** third handle becomes `ctx+0x18` (`EventGame`), waits on `{anonymous event, game process handle, EventGame}`:
* If EventGame signaled: reads `*(DWORD*)(shared+0x10)` (PID), `OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION... 0x101000, FALSE, pid)`. If that succeeds: calls `0x424FD0()` (TPM attestation-key provisioning); if it returns `2` (no AttestationKey present), starts thread `0x4252F0` (Sleep 30000 ms then calls `0x424FD0` again); then calls `0x425310(anonymousEvent, procHandle)` (process watcher, see §7.3).
* If handle 0/1 signaled or timeout (100 ms × up to 0x30 retries): exits loop.

Cleanup: thread/event/process handles closed, error strings freed; SCM status set `SERVICE_STOPPED`.

### 5.4 Driver bring-up (`0x424620`, called from Phase A)

This is the core of the module-init transaction. It takes `ctx` and an out error-string pointer.

1. Reads `payloadLen = *(DWORD*)(ctx->sharedView + 0x18)` into `[ebp-0x20]`.
2. Checks service `EasyAntiCheat_EOSSys` state via `0x430E30` (OpenSCManagerW/OpenServiceW/QueryServiceStatus), then `0x430AF0` (start/wait on service with 7500 ms). Checks a magic/version field (`0x05FFFFE5`) in the service status buffer; on error formats `EAC unload timeout` / `Invalid binary size.`.
3. Calls `0x431960(1, 1, &sysPath)` → `%ProgramFiles(x86)%\EasyAntiCheat_EOS\EasyAntiCheat_EOS.sys`, clearing/recreating the directory.
4. `SetFileAttributesW(sysPath, FILE_ATTRIBUTE_NORMAL)`; `CreateFileW(sysPath, GENERIC_WRITE, share=0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL)`.
   * If create fails with `ERROR_SHARING_VIOLATION (0x20)`: `Sleep(5000)` and retry up to two times.
   * If still failing: calls `0x431E80(sysPath, &outPath, &pid)` to find which process holds the `.sys` file open. If found, formats `'%s' (pid: %i) is preventing EAC from starting`, stores error, and records failure; otherwise `CreateFile failed with %i.`.
5. On successful open: `WriteFile(h, ctx->sharedView + 0x1C, payloadLen, ...)`; `CloseHandle`. (I.e. the service writes the **payload supplied through shared memory at `+0x18/+0x1C`** into `EasyAntiCheat_EOS.sys`.)
6. Reopens `sysPath` with `GENERIC_READ`, `FILE_SHARE_READ`, `OPEN_EXISTING`. Calls `0x4239D0(ctx+0x20, sysPath, 5000, &outStr)` which runs the **driver code-signing validation** on the file in worker thread `0x423C80` with a 5 s timeout (details §5.5). `0x4239D0` waits on the worker's completion event and returns 0 for the normal/success completion path, 2 on timeout (with `Code signing certificate validation timed out (1/2|2/2)` text), or a non-zero status on validation failure.
7. Return-code handling:
   * If `0x4239D0` returns `0`: calls `0x428400(sysPath, &err)` to create/start the **kernel driver service** (below); stores resulting handle/status at `ctx+0x1C`; closes read handle; sets `bl=1` if `0x428400` succeeded.
   * If it returns non-zero (timeout/validation failure): closes the read handle and takes the return path at `0x424D4F` (builds error message/status from the validation result; does not start the kernel service).
   * If the reopen itself fails: logs `CreateFile for read failed with %i.` and follows the same error return path.
8. On any exit path: calls `0x428710/0x428950/0x429A80` to build the result message (max 0x1FF wide chars), copies up to 0x200 bytes into `sharedView+0x1C` (`0x49BD90` = `memcpy`-like), sets `*(DWORD*)(sharedView+0x14) = (bl ? 1 : 0)`, calls `SetEvent(ctx->EventDriver)`, and returns `bl`.

**Kernel driver service creation (`0x428400(pathWstring, &errString)`):**
* `OpenSCManagerW(nullptr, nullptr, SC_MANAGER_CONNECT=2? actually push 2 -> SC_MANAGER_CONNECT)`.
* `CreateServiceW(hSCM, L"EasyAntiCheat_EOSSys", L"EasyAntiCheat_EOSSys", dwDesiredAccess=0x00010030, dwServiceType=1 (SERVICE_KERNEL_DRIVER), dwStartType=3 (SERVICE_DEMAND_START), dwErrorControl=0 (SERVICE_ERROR_IGNORE), lpBinaryPathName=pathWstring, NULL, NULL, NULL, NULL, NULL)`.
  * Config dwords read from `0x4B1990`: `[0]=0x00010030` = `SERVICE_QUERY_STATUS (0x4)? no: 0x30=SERVICE_START(0x10)|SERVICE_STOP(0x20)` plus `0x10000=DELETE`; `[1]=1` kernel driver; `[2]=3` demand start; `[3]=0` ignore errors.
  * Path = `%ProgramFiles(x86)%\EasyAntiCheat_EOS\EasyAntiCheat_EOS.sys` (passed from `0x424620`).
* `StartServiceW(hSvc, 0, nullptr)`; accepts `ERROR_SERVICE_ALREADY_RUNNING (0x420)` as success.
* On StartService failure other than 0x420: formats `StartService failed with %i.` and calls `DeleteService` on the handle, then closes handle; returns `0x80070000 | error`-style status? (stores return value).
* `CreateServiceW` failure paths log `OpenSCManager failed with %i.`, `CreateService failed with %i.` (or ignore `ERROR_SERVICE_EXISTS (0x431)`).
* No IOCTL/device open; starting the kernel service is the entire load step from this process.

### 5.5 Driver Authenticode/publisher validation (`0x4239D0` → `0x423C80`)

`0x4239D0(ctxStruct, pathWstring, timeoutMs, outWstring)`:
* Copies `pathWstring` into `ctx+4` (bounded by `ctx+0x18` cap), sets `ctx+0x1C = 2`, clears `ctx+0x20`, creates an event (`0x413C50` ResetEvent etc.) and starts thread `0x413D10(0x423C80, ctx, ...)`; waits on the completion event up to `timeoutMs` (5000 for `.sys`, 4500 for temp service EXE in self-update). Returns nonzero/timeout status and copies `ctx+0x20` message to `outWstring`.
* Worker `0x423C80(ctx)`:
  1. `ctx+0x18 = 1`; calls `0x4172C0(path)`.
     `0x4172C0` ensures dynamic imports are loaded (`0x417470`), checks file exists/readable (`0x40D480`), then calls `WinVerifyTrust` with `WINTRUST_ACTION_GENERIC_VERIFY_V2` (`GUID` @ `0x4D21A8`) on the file. Result classification: returns `3` when signature valid (including allowing `CERT_E_UNTRUSTEDROOT` via flag input); optionally extracts signer cert chain with `WTHelper*` APIs (`WTHelperProvDataFromStateData`, `WTHelperGetProvSignerFromChain`, `WTHelperGetProvCertFromChain`) into output buffer.
  2. If result != 3 → writes `Error validating the driver code signing certificate.` to `ctx+0x1C`, leaves status 1, signals completion.
  3. Calls `0x4176A0(path, buf[0x100])` to obtain signer/publisher name (crypt32 certificate chain: `CryptQueryObject`, `CryptMsgGetParam`, `CertEnumCertificatesInStore`, `CertFindCertificateInStore`, `CertGetNameStringW`).
  4. Calls `0x4178F0(buf)` which allowlists the publisher name (wide strings referenced in `0x4178F0`: `EasyAntiCheat Oy`, `Epic Games Inc.`, `Epic Games, Inc`, `Epic Games, Inc.`, `Epic Games Inc`).
  5. If publisher unknown → `ctx+0x1C = "Unknown driver certificate publisher: '<name>'."`, status error. If all checks pass → `ctx+0x18 = 0` and signals completion (caller sees success via event).
* `0x417470` also dynamically loads `wintrust.dll` and `crypt32.dll` and resolves the full cert/WinVerifyTrust API set listed in §2.3. It is invoked once lazily (function pointer table guarded by global init state).

### 5.6 TPM 2.0 attestation path (`0x424FD0`, `0x41F300`, `0x428A60`, `0x432A90`)

`0x424FD0()` (called from Phase B when EventGame fires, or after 30 s retry thread):
1. `0x428A60(code=8, err=0)` → opens/creates `HKLM\SYSTEM\CurrentControlSet\Services\EasyAntiCheat_EOS\Attestation`; writes `REG_DWORD` `QuoteKeyStatus` and `QuoteKeyStatusCode`.
2. `0x432A90(&buf)` reads `AttestationKey` value from that key.
3. If no key (`0x432A90` returns 0): call `0x428A60(2, 0)` and return `2` → ServiceMain schedules a 30 s retry thread `0x4252F0` (`Sleep(0x7530)` then `0x424FD0`).
4. If key present:
   * `NCryptOpenStorageProvider(&prov, L"Microsoft Platform Crypto Provider", 0)` (`0x4AFD20`).
   * Builds 12-byte import header: magic `0x4D54504B` (`"KTPM"` little-endian), total size 12? and key length; `NCryptImportKey(prov, 0, L"PcpTpmPersistentKeyBlob", nullptr, &key, header, 12, 0)` (`0x4AFD26`).
   * `NCryptExportKey(key, 0, L"OpaqueKeyBlob", 0, ...)` (`0x4AFD32`) to get the opaque blob.
   * `RegOpenKeyExW(HKLM, L"SYSTEM\CurrentControlSet\Services\Tpm\PlatformQuoteKeys", 0, KEY_ALL_ACCESS=0xF003F)` and `RegSetValueExW(h, L"EacQuoteKey", 0, REG_BINARY=3, blob, size)`.
   * `0x428A60(status, lastError)` writes final status/err (`QuoteKeyStatus`, `QuoteKeyStatusCode`). Return `1` on success, `2..7` on specific failures (no key, provider open, import, export, registry open, registry set).
   * `NCryptFreeObject` (`0x4AFD2C`) on both key handles in all paths.

On uninstall (`0x41F300`):
* Deletes `EacQuoteKey` under `HKLM\SYSTEM\CurrentControlSet\Services\Tpm\PlatformQuoteKeys` via `RegOpenKeyExW(KEY_ALL_ACCESS)` + `RegDeleteValueW` + `RegCloseKey`.
* If `AttestationKey` still exists (`0x432A90` returns it, non-empty flag), invokes TBS cleanup sequence: `0x432F70`, `0x433100` (string `USWV`), `0x433200`, `0x433220`, `0x433340`/`0x433390` with TBS command buffers (TPM NV/quote-key cleanup; uses dynamically resolved `tbs.dll` APIs and `NCrypt` handles), then frees buffers.

### 5.7 Self-update inside the service (`0x42A640`)

Covered in §4.4: `.tmp` staging, validation with `0x4239D0` (Authenticode + publisher allowlist) + `0x42A0F0` (version/InternalName), version comparison, backup old target to `.bak` via `MoveFileExW`, install new file, delete temp. Only reachable from ServiceMain `argc == 3` with `argv[1]` `u`/`uf`.

---

## 6. IPC and protocol (launcher ↔ service ↔ driver ↔ game client)

### 6.1 Shared section layout: `Global\EasyAntiCheat_EOSBin`

96 MiB (`0x06000000`), pagefile-backed `PAGE_READWRITE`, created with SDDL `D:(A;OICI;GA;;;BG)(A;OICI;GA;;;AN)(A;OICI;GRGWGX;;;AU)(A;OICI;GA;;;BA)` (Everyone/AN/Users/Builtin Admins & LocalSystem), created by service `0x4242F0`; all clients open `CreateFileMappingW`/`MapViewOfFile` by name.

| Offset | Size | Meaning (as used by code) |
|---|---|---|
| `0x00` | 4 | State/version field initialized to `1` |
| `0x04` | 4 | Mapping size `0x06000000` |
| `0x08` | 4 | 0 |
| `0x0C` | 4 | Flags/constants `0x10006` |
| `0x10` | 4 | Game PID (read by ServiceMain on EventGame; passed to `OpenProcess`) |
| `0x14` | 4 | Result/status written by service (`0`/`1`) before signaling EventDriver |
| `0x18` | 4 | Payload length (used by `0x424620` as `WriteFile` size) |
| `0x1C` | payload | Input payload from client (driver image/blob written to `EasyAntiCheat_EOS.sys`); on output overwritten by service response message (up to 0x200 bytes; code caps at 0x1FF wide chars) |

### 6.2 Named events and state machine

| Event | Created by | Role |
|---|---|---|
| `Global\EasyAntiCheat_EOSEventModule` | service `0x4242F0` (ctx+0x10) | Client → service: "run module/driver init". Wakes ServiceMain Phase A, which calls `0x424620` (write/validate/start driver from shared payload). |
| `Global\EasyAntiCheat_EOSEventDriver` | service `0x4242F0` (ctx+0x14) | Service → client: module/driver init finished; shared `+0x14` has result flag, `+0x1C` has message (e.g. blocker info). Set via `0x424E2F`. |
| `Global\EasyAntiCheat_EOSEventGame` | service `0x4242F0` (ctx+0x18) | Client → service: game session present; ServiceMain reads PID at `shared+0x10`, opens process, runs TPM attestation and process watch. |

Sequence from static paths:
1. Some host (installer/game/EOS launcher) creates/opens shared section and events, writes header/PID/payload, starts or has started the user-mode service with PID/arg.
2. ServiceMain (`argc==2`) opens PID, starts TPM/TBS worker, initializes IPC objects. It waits for `EventModule` (up to ~5 s); if signaled, `0x424620` writes `shared+0x1C[0..len]` to `EasyAntiCheat_EOS.sys`, validates the file signature/publisher, creates+starts kernel service `EasyAntiCheat_EOSSys` pointing at that path, writes result into `shared+0x14`/`+0x1C` and sets `EventDriver`.
3. Loop advances to wait on `EventGame`; when set, opens `shared+0x10` PID, provisions/refreshes TPM `EacQuoteKey`, and calls `0x425310` watcher on that process handle + anonymous event.
4. If module init reports a blocker (`0x431E80`), the response message names the locking process and PID; otherwise error string.

### 6.3 Named pipes / ALPC / IOCTLs / device names

* **Named pipes:** none in this exe. No `CreateNamedPipe*`/`ConnectNamedPipe`/`TransactNamedPipe`/`CallNamedPipe` imports or literals. `PeekNamedPipe` import is referenced only from `0x4972ED` (statically linked libcurl's pipe/read path). No `\\.\pipe\...` strings.
* **ALPC:** none. No `NtAlpc*`/`Alpc*` imports, strings, or syscall stubs.
* **IOCTLs:** none. No `DeviceIoControl` import, no `IOCTL_*` strings, no `\\.\` device opens. The kernel driver's IOCTL protocol is not in this binary (belongs to driver + game client).
* **`\Device\` literal:** exists only as a wide string in `.rdata` (`\Device\` @ file offset `0x0AF894`), with **zero immediate xrefs** found in `.text` (dead/leftover SDK string). No `CreateFileW` call opens a `\Device\...` path.
* The exe's only "driver protocol" is SCM (`CreateServiceW`/`StartServiceW`) + writing/validating the `.sys` file + shared-memory/event IPC.

### 6.4 Telemetry, HTTP, error reporting

* Statically linked **libcurl** (Schannel TLS, WinHTTP proxy detection) inside the exe (many `curl_easy_*`, `schannel`, `FTP`, `SSL` strings).
* `0x412FF0` posts JSON to two Epic endpoints (HTTP headers include `Content-Type: application/json`, `Easy Anti-Cheat EOS/1.0.0`, and a `SessionId=` parameter):
  * `https://api.epicgames.dev/telemetry/data/datarouter/api/v1/public/data?AppVersion=1.0.0&AppEnvironment=Production&UploadType=sdkevents&AppID=EOSSDK.AntiCheatExt.Service&SessionId=` (`0x0AFA2C`)
  * `https://datarouter.ol.epicgames.com/datarouter/api/v1/public/data?AppVersion=1.0.0&AppEnvironment=Production&UploadType=eteventstream&AppID=easyanticheat&SessionId=` (`0x0AFAE0`)
  * JSON fragments in `.rdata` near `0x0AF9B4`: `{"EventName":"`, `"DeploymentId":"`, `"SandboxId":"`, plus event names.
* **Event-name mapping `0x4132D0`** (changed in 1.6.0): switch over an event code returning strings `AntiCheat.Generic.TestValue`, `AntiCheat.Error.*` (`Bugcheck`, `BugcheckDetailed`, `GameTrust`, `GameApplicationError`, `IntegrityViolation`, `GameHardError`, `ServiceUpdateFailed`, `GameException`, `NetworkProtocol`, `Theia`, `Launch`, `ValidateError`, `Undefined`), `AntiCheat.Warning.*` (`ChunkFailure`, `GameTerminationAbnormal`, `AbnormalShutdown`, `BadOSVersion`), `AntiCheat.Info.*` (`DriverInitResult`, `DriverInitTime`, `DriverUnloadDuration`, `SandboxInfo`, `SandboxEventInfoFile`, `SandboxProcess`, and **new** `LinuxLaunchCompatInfo`, `LinuxPlatformRequirement`).
* **ErrRpt registry values** (`0x407A00`) under `HKLM\Software\EasyAntiCheat_EOS`: service/game state, last-init time/product/deployment/sandbox/build IDs/info1-2, game crash PID/create+exit time/exit status/ProductId/Info01..14, last unload duration. These feed error-report/diagnostics events (`AntiCheat.Error.*`).
* **Windows Error Reporting / event log collection (`0x418A80`):** builds an Event Log XPath/XML query (`<QueryList><Query Path='{{0}}'><Select>{{1}}</Select></Query></QueryList>`, filters `TimeCreated[timediff(@SystemTime) &lt;= …]`, `Provider[@Name=…]`, `Provider[@EventSourceName=…]`, `EventID=…`), opens channel `Microsoft-Windows-WER-SystemErrorReporting` (wide string @ `0x0BCE54`) via `wevtapi.dll` (`EvtQuery`/`EvtRender`/`EvtCreateRenderContext` dynamically resolved), uses Event ID `1001` (BugCheck) — used for `AntiCheat.Error.Bugcheck` telemetry. `service.log` (wide string `0x0BCE3C`) also referenced by logging code.

---

## 7. Anti-debug, process scanning, integrity checks

### 7.1 Anti-debug / anti-analysis observations

* **No proactive debugger/VM checks** in normal paths. `IsDebuggerPresent` is imported (IAT `0x4CCC??` → name at file offset `0x0CBBB6`) but its only code references are inside MSVC CRT fail-fast/abort paths (`0x46A3DB` / `0x495E5E`, which call `IsProcessorFeaturePresent` / fast-fail machinery); it is not used as a service/launcher gate.
* `0x409920` lazily loads `dbgeng.dll` + `ole32.dll` and resolves `DebugCreate`, `CoInitializeEx`, `CoUninitialize`; no direct callers found in the analyzed function graph (likely unused/crash-dump helper library code retained by the link).
* `NtQuerySystemInformation` / `NtQueryObject` are used by the **file-handle lock scanner** `0x431E80`, not as debug-object checks (it looks for file handles, not `DebugObject` handles).
* No strings for common anti-debug/VM tools (`x64dbg`, `ScyllaHide`, `VMware`, `VirtualBox`, etc.). `wine_get_version` at `0x0C00E4` is a libcurl/Wine compatibility string, not an EAC check.
* Rizin/pefile show standard MSVC security cookie, SafeSEH, Control Flow Guard and static CRT. No packing/compression on this exe (normal section entropy, no overlay besides Authenticode).

### 7.2 File-lock / blocking-process scanner (`0x431E80`)

Called when `0x424620` cannot write/open `EasyAntiCheat_EOS.sys` due to sharing violation (also reachable for other EAC file paths). Takes `pathWstring`, out `wstring`, out `int* pid`.

1. Allocates a 0x1000-byte working buffer, calls `NtQuerySystemInformation(SystemExtendedHandleInformation=0x40, buf, 0x1000, &retLen)` (`0x44C624` = malloc-like wrapper). If `STATUS_INFO_LENGTH_MISMATCH (0xC0000004)` or buffer needs growth, reallocates (bounded to `0x10000000` bytes) and retries.
2. Enumerates `SYSTEM_HANDLE_TABLE_ENTRY_INFO_EX` entries (x86 stride `0x1C` bytes: `Object +0x00`, `UniqueProcessId +0x04`, `HandleValue +0x08`, `GrantedAccess +0x0C`, `CreatorBackTraceIndex +0x10`, `ObjectTypeIndex +0x12`, `HandleAttributes +0x14`, `Reserved +0x18`). Count limit `NumberOfHandles = [buf+0]`.
3. For each unique PID (skips its own PID), `OpenProcess(PROCESS_DUP_HANDLE=0x40, FALSE, pid)`, `DuplicateHandle(GetCurrentProcess(), ..., GetCurrentProcess(), &dup, 0, FALSE, DUPLICATE_SAME_ACCESS=2)`.
4. Identifies the `File` object type index once: uses `NtQueryObject(dup, ObjectTypeInformation=2, buf2, 0x200, &len)` and compares the returned type name against wide `"File"` (`0x690046`/`0x65006c` in inline DWORD compare); stores its `ObjectTypeIndex`. Handles with a different type index are skipped.
5. For File-type handles: retrieves the object name using `NtQueryObject(dup, ObjectNameInformation=1, ...)` in a helper thread `0x432BE0` that is waited on with 100 ms timeout (`WaitForSingleObject(thread, 0x64)`); if it hangs, the main thread calls `TerminateThread` and closes the handle to avoid a deadlock on stuck file-system drivers.
6. The returned name string is normalized (`0x405940`/`4166B0` etc.) and compared to the target path via `0x497760` (wide-path comparison helper). On a match, calls `0x4327A0(pid, &pathOut)`:
   * `OpenProcess(PROCESS_QUERY_INFORMATION|PROCESS_VM_READ=0x410)` + `K32GetModuleFileNameExW` (`0x4AFD62`) → process image path; stores into out wstring; returns true on success.
7. Returns true with `outPath`/`pid` for the first matching holder; the caller formats `'%s' (pid: %i) is preventing EAC from starting`.

This is a cross-process handle scanner over all system processes (needs no driver; uses documented-ish ntdll APIs resolved by `GetProcAddress(ntdll, "NtQuerySystemInformation"/"NtQueryObject")`). It is also the mechanism behind diagnostics naming the process blocking EAC service/driver replacement.

### 7.3 Process enumeration and watch

* **`0x428300(pathWstring)`** (caller `0x425310`): allocates 0x2000-byte PID array, `K32EnumProcesses(pidArr, 0x2000, &bytes)` (up to 2048 PIDs); iterates:
  * `OpenProcess(0x101000, FALSE, pid)` (looks like `PROCESS_QUERY_LIMITED_INFORMATION(0x1000) | PROCESS_TERMINATE(1) | SYNCHRONIZE(0x100000)`);
  * `K32GetProcessImageFileNameW(h, buf, 0x104)` (device-path form);
  * compares against the argument via `0x497760`; returns the matching PID (or 0), closing each handle. It does not call `TerminateProcess`, despite the access mask.
* **`0x4327A0(pid, wstring* out)`**: `OpenProcess(0x410)`, `K32GetModuleFileNameExW`, normalizes path via `0x40D540`, stores into out; returns bool (used by lock scanner).
* **`0x425310(eventHandle, processHandle)`** (called after EventGame/TPM path): `K32GetProcessImageFileNameW(processHandle, ...)` to get its device path; waits with `WaitForMultipleObjects(2, {anonymousEvent, processHandle}, ...)`; on EventGame side/event, calls `0x428300(pathWstring)` to find another process whose image path matches the watched process path; if found, closes/returns its handle (the caller `0x424450` closes it on return); if the game process handle is signaled, exits. Behaviour is consistent with a helper waiting for another process/module matching the game path (e.g. relaunch/second instance) while the game process lives.

### 7.4 Integrity checks: what is and is not checked here

* **Driver `.sys` file:** Authenticode + signer chain (`0x4172C0`/`0x417470`), publisher allowlist (`0x4176A0`/`0x4178F0`), executed before the kernel service is started (`0x4239D0`/`0x423C80`). Error strings: `Error reading the driver code signing certificate.`, `Error validating the driver code signing certificate.`, `Unknown driver certificate publisher: '%s'.`, `Code signing certificate validation timed out (1/2|2/2)`.
* **Installed service EXE:** PE version resource `InternalName == "Easy Anti-Cheat Service (EOS)"`, version acceptance window, file copy/repair from current module (`0x41E490`), self-update with `.bak` backup (`0x42A640`).
* **Installed kernel/user service configuration:** SCM service creation/start/stop, DACL rewrite to permit start/stop for Everyone, registry product list.
* **Game EXE/modules:** **no game-process memory reads, module hashing, or game-executable signature checks are present in this binary.** `OpenProcess` uses here are for SYNCHRONIZE, PROCESS_DUP_HANDLE (handle scan), or `0x410` (path queries). Actual game-integrity/module checks live in the kernel driver (`EasyAntiCheat_EOS.sys`) / game client integration, not this user-mode host.

---

## 8. Change assessment (1.5.9 → 1.6.0) and operational notes

* The update is a routine build bump: same PDB, same imports, same manifest, same service/CLI commands. New event map entries (`LinuxLaunchCompatInfo`, `LinuxPlatformRequirement`), version string `Service/1.6.0`, build date, refreshed icon set, and a stricter/updated service-binary version check. Code churn is 3 functions out of 2,478 plus address relocations; no change to IPC names, registry paths, driver service name, or command-line syntax.
* The `.bak` file is a previous official 1.5.9 signed binary (same Epic signer cert), kept by the self-update logic (`0x42A640`), and still referenced by the update path (`.bak` suffix at `0x0BC7F8`).
* Not resolved statically (flag for dynamic testing):
  * How `EasyAntiCheat_EOS` service is normally launched with `argc==2` (PID) or `argc==3` (`u`/`uf` + path), given the installer's `lpBinaryPathName` is only a quoted path in `0x41EB90`. Either another component writes `ImagePath` arguments, or service start relies on a different entry path not visible in this binary's service table. Everything else about the service logic is consistent and complete.
  * Exact semantics of a few `0x424620`/`0x424450` status returns (e.g. result flag written to `shared+0x14` for blocker-found vs success) are inferred from control flow and string usage, not executed.
  * Kernel driver IOCTL surface/protocol is not in this executable; the only driver-adjacent actions here are file write + signature validation + SCM start.
