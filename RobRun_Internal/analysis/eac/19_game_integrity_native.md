# 19 — Native/game integrity surface in ROB RUN

**Date:** 2026-12-16
**Task:** analysis-only. No game/EAC files modified, nothing launched.
**Tools:** Python 3.12, `pefile 2024.8.26`, `capstone 5.0.7`, PowerShell `Get-FileHash` / `Get-AuthenticodeSignature`, read-only string and xref scans (RIP-relative scan for x64, absolute-IAT scan for the x86 EAC service exe).

**Question answered here:** does any *native* code in the shipped game binaries (or the plaintext EAC binaries) hash/verify loaded module code, check prologues/imports/sections, hash `global-metadata.dat`, or report tampered memory through `EOS_AntiCheatClient_ProtectMessage`?

**Short version:** no readable native self-integrity was found in `GameAssembly.dll`, `ROB RUN.exe`, `UnityPlayer.dll`, `start_protected_game.exe` or `EOSSDK-Win64-Shipping.dll`. The hashing APIs those files import are used for networking/auth, EAC's own downloaded module metadata, and generic crypto helpers — none is statically wired to a loaded module range. The in-process scanner is the separately delivered, encrypted `easyanticheat_x64.eac` module plus the VMProtect-virtualized `EasyAntiCheat_EOS.sys` (see `07_eac_unpack.md`, `18_eac_memory_scans.md`). EOS `ProtectMessage` is a message-protection wrapper, not the tamper-report channel; integrity violations come through the ClientIntegrityViolated callback / PollStatus (and the game then forwards a violation message to the server).

---

## 1. Inventory and identity facts (confirmed)

| File | Size | SHA-256 (SHA-1 for `.eac`) | Arch / PE timestamp | Signer |
|---|---:|---|---|---|
| `GameAssembly.dll` | 148,324,352 | `8587b1e5d74321c855305d3ed38529b857e18c27912859c5d4ffc6bd349c8f7e` | x64, `0x6b1bfd8f` (2026-12-11) | **NotSigned** |
| `ROB RUN.exe` | 677,432 | `2dcc22ca9c5c712df7ee6d2491e6da87347edb1555ee876fbdee8378692ec411` | x64, `0x6af4d383` | Valid — AP Kefir LTD |
| `UnityPlayer.dll` | 36,832,680 | `410852b9efc50a720bba9b110930e7d1ab9dbb00f35499b4f84e3d1172f093f1` | x64, `0x6af4d650` | Valid — Unity Technologies SF |
| `start_protected_game.exe` | 3,993,896 | `46d2552552ac95c436389a2c9f1aba6fda37ab998acf9b9ee026f3262dd70c53` | x64, `0x69c36ed9` | Valid — EasyAntiCheat Oy |
| `ROB RUN_Data\Plugins\x86_64\EOSSDK-Win64-Shipping.dll` | 19,921,848 | `f947866b3a728912c2f7a50894b239a8f0944836aed4dd0e24e270e72a6946da` | x64, `0x6aea7e7f` | Valid — Epic Games Inc. |
| `C:\Program Files (x86)\EasyAntiCheat_EOS\EasyAntiCheat_EOS.exe` | 1,043,896 | `8f4a4434f796c183b11cdfa281db4d1bc44e09f0ad9cd22db917cfdc485458bf` | x86 (32-bit), `0x6b03d856`, v1.6.0.0 | Valid — Epic Games Inc. |
| `C:\Program Files (x86)\EasyAntiCheat_EOS\EasyAntiCheat_EOS.sys` | 48,115,352 | `5f74245c66de71f63c62048b0d9eb619a83ab2de1bad59b37886deb4845f5d9f` | x64, `0x6b1923e5`, v3.2.0 | Valid — Epic Games Inc. |
| `EasyAntiCheat\EasyAntiCheat_EOS_Setup.exe` | 985,896 | `8b60d4e8962ee5b4b7130afabb029673e284367bc22a590293d14f089c9f46a0` | x86, `0x69c36e84` | Valid — EasyAntiCheat Oy |
| `%APPDATA%\EasyAntiCheat\<productid>\<deploymentid>\easyanticheat_x64.eac` | 37,092,280 | SHA-1 `4a71f4403b18dbd72242089e353f4152c1878508` | not a PE; entropy 8.000 | n/a (metadata: `sha1=4a71…8508`, `etag="f05ad9f6d8e606eb0837f4948dcb9497"`) |
| `ROB RUN_Data\il2cpp_data\Metadata\global-metadata.dat` | 32,056,272 | `ea19d64310eb32cf6bfe5ad39cf8796111f14000c992336a22f020eb7f6ecf95` | data; magic `0xFAB11BAF`, version **39** | n/a |

Cache path used above: `C:\Users\space\AppData\Roaming\EasyAntiCheat\7bac88ee604f45689f68596156b03a67\ad3b9ef1c6fb44d1b5339d9dbb2033e9\easyanticheat_x64.eac` (+ `.metadata`, 88 bytes). The `.metadata` file's SHA-1 matches the `.eac` contents; the bootstrapper log in the same directory records `Connect result: No error (0) Response Code: 304 ... No update needed` and `Successfully initialized the Easy Anti-Cheat module`.

RVAs below are relative to each image's ImageBase (`0x180000000` for GameAssembly / UnityPlayer / EOSSDK, `0x140000000` for `start_protected_game.exe` / `.sys`, `0x400000` for the x86 EAC service exe). VA = ImageBase + RVA.

---

## 2. Verdict matrix

| Check | GameAssembly.dll | ROB RUN.exe | UnityPlayer.dll | start_protected_game.exe | EOSSDK | EasyAntiCheat_EOS.exe | EasyAntiCheat_EOS.sys | .eac cache module | Verdict |
|---|---|---|---|---|---|---|---|---|---|
| Imports `CryptHashData`/`CryptCreateHash` | no (no ADVAPI crypt imports at all) | no | **yes** (ADVAPI32; generic SHA-256 / MD5 helpers) | **yes** (SHA-1/MD5/generic helper) | **yes** (ADVAPI32; generic SHA-256 helper, plus OpenSSL) | **yes** (generic MD5/SHA-256 helpers) | no static imports (only FLTMGR) | n/a encrypted | APIs present only in non-scanner roles (see §3) |
| Imports `BCrypt*` | only `BCryptGenRandom` (IAT `0x679e820`) | no | only `BCryptGenRandom` (IAT `0x1c7e148`) | no | only `BCryptGenRandom` (IAT `0xf34110`) | no | no | – | **No BCrypt hash API anywhere** |
| `FlushInstructionCache` | not imported, 0 strings | not imported | not imported, 0 strings | not imported | not imported | not imported | not imported | – | **Absent from all core binaries** |
| `NtProtectVirtualMemory` / `ZwProtectVirtualMemory` | 0 imports, 0 strings | 0 | 0 | 0 | 0 | 0 | 0 plaintext (syscall stubs could be virtualized) | – | **No static reference** |
| `VirtualProtect` | imported (`0x679e450`), 3 call sites = CRT/`.fptable` only | no | imported (`0x1c7d470`), generic wrapper + PlayerMain alloc | imported (`0x22c718`), helper + CRT `.fptable` | imported (`0xf33368`), generic wrapper only | imported (`0xcc1a0`), CRT `.fptable` only | not imported (0 plaintext refs) | – | **No module-`.text` reprotection found** |
| Direct self-hash of loaded module ranges | none found | none | none found (hash callers = libcurl/AWS SigV4) | none (hashes EAC module metadata) | none (vtable wrappers only) | none visible in plaintext | hash primitives present, code VM-protected | encrypted | **Not confirmed anywhere readable** |
| Section compare / prologue byte checks / import-hook checks | none found | none | none found | none found | none found | none found | not recoverable statically (VMProtect) | not recoverable statically | **Only plausible inside EAC `.eac`/`.sys`** |
| Guard pages | no evidence | no evidence | one VirtualAlloc + VirtualProtect pair on freshly allocated memory in PlayerMain (`0x803637`/`0x803661`); not integrity | no evidence | no evidence | no evidence | not recoverable | – | **No integrity use shown** |
| References `GameAssembly.dll` by name | export-directory name only (`0x7fa2646`) | no | yes (`0x1e26e68`, IL2CPP loader cluster) | no | no | no | no plaintext | – | loader-only |
| References `UnityPlayer.dll` by name | no (only `UnityEngine.Android…UnityPlayerRaw` method string `0x69ed670`) | yes (import name `0x17246`) | export name + PDB/resource strings | no | no | no | no plaintext | – | loader-only |
| References `global-metadata.dat` | yes (`0x7bbc300`, only loader xref `0x6ec690`) | no | no | no | no | no | no plaintext | – | loader-only |

**Guard flags / hardening:**

- `GameAssembly.dll`: `DllCharacteristics = 0x160` → `DYNAMIC_BASE | NX | HIGH_ENTROPY_VA`; **no** `FORCE_INTEGRITY (0x80)`, **no** `GUARD_CF (0x4000)`, no `NO_SEH`. Load config: `SecurityCookie` VA `0x1886750c0` (RVA `0x86750c0`), `GuardCFCheck` VA `0x18679e880` (RVA `0x679e880`), `GuardFlags = 0x100` (CF-instrumented, but CFG PE flag is not set). PE has **no GNU RELRO** concept; the closest facts are: no RWX section at rest, `.rdata`/`.pdata`/`.reloc` read-only, `.data`+`.tls`+`.fptable` writable; `COFF symbol pointer = 0`, `NumberOfSymbols = 0` (fully stripped); no overlay; no CLR header; checksum `0`.
- `EasyAntiCheat_EOS.sys`: `DllCharacteristics = 0x1e0` → `FORCE_INTEGRITY | DYNAMIC_BASE | NX | HIGH_ENTROPY_VA`. Single static import `FLTMGR.SYS!FltRegisterFilter`.
- Signed binaries are Authenticode-valid except `GameAssembly.dll` (NotSigned). `EOSSDK` and EAC binaries are signed by Epic Games Inc.; `start_protected_game.exe` / `EasyAntiCheat_EOS_Setup.exe` by EasyAntiCheat Oy.

---

## 3. Per-binary detail (confirmed facts + RVAs)

### 3.1 `GameAssembly.dll` (IL2CPP runtime + generated code)

**PE layout / metadata (confirmed):**

| Section | RVA | VirtualSize | RawSize | Flags | Entropy |
|---|---:|---:|---:|---|---:|
| `.text` | `0x1000` | `0x7ab800` (8,042,496) | `0x7ab800` | RX code | 6.240 |
| `il2cpp` | `0x7ad000` | `0x5ff074c` (100,665,164) | `0x5ff0800` | RX code | 6.511 |
| `.rdata` | `0x679e000` | `0x1808afc` | `0x1808c00` | R | 5.261 |
| `.data` | `0x7fa7000` | `0x9a5220` | `0x6cf400` | RW | 3.938 |
| `.pdata` | `0x894d000` | `0x488ebc` | `0x489000` | R | 7.109 |
| `.tls` | `0x8dd6000` | `0x9` | `0x200` | RW | 0.020 |
| `.fptable` | `0x8dd7000` | `0x100` | `0x200` | RW | 0.000 |
| `.reloc` | `0x8dd8000` | `0x2767a8` | `0x276800` | R (discardable) | 5.444 |

- ImageBase `0x180000000`, entry RVA `0x773864`, SizeOfImage `0x904f000`, checksum `0`, TimeDateStamp `0x6b1bfd8f`.
- `COFF symbols: PointerToSymbolTable = 0, NumberOfSymbols = 0` — **stripped**. Exports: **371** (`il2cpp_*` API); export directory DLL name `GameAssembly.dll` at RVA `0x7fa2646` (the only occurrence of that literal that is a module name; no code xref).
- Debug directory: type 2 (CodeView RSDS, 16 GUID bytes `19 0d 87 5c 57 78 ff 47 a6 ad 3f 67 91 7d 68 20`, age 1), PDB path `C:\Jenkins\workspace-envs\windows\release\unity\Library\Bee\artifacts\WinPlayerBuildProgram\cmv89\GameAssembly.pdb` (RVA `0x7c39064`); no PDB shipped. Build banner `Unity IL2CPP (Dec 2 2026 11:07:03)` RVA `0x7bc18cf`; headers point at Unity 6000.3.29f1.
- Imports: 257 total. Relevant: `KERNEL32!VirtualProtect` IAT `0x679e450`, `VirtualAlloc` `0x679e240`, `VirtualQuery` `0x679e248`, `IsDebuggerPresent` `0x679e200`, `K32GetModuleBaseNameW` `0x679e278`, `GetModuleHandleExW` `0x679e490`, `GetModuleFileNameA/W` `0x679e178`/`0x679e180`, `LoadLibraryExW`, `GetProcAddress`; `bcrypt!BCryptGenRandom` IAT `0x679e820`. **No `Crypt*`, no `BCryptCreateHash/HashData`, no `FlushInstructionCache`, no ntdll import.**

**`VirtualProtect` call sites (all confirmed, none integrity-related):**

| RVA | Containing function | What it protects |
|---|---|---|
| `0x79636d`, `0x79639e` | `0x796250..0x796402` (MSVC CRT API-set loader: strings `api-ms-`, `ext-ms-`, `FlsGetValue2`, `LoadLibraryExW`, `GetLastError`/`SetLastError`) | `.fptable` at RVA `0x8dd7000`, length `0x100`, `PAGE_READWRITE (4)` → writes one function pointer (`xchg qword ptr [rsi+r12*8], rax`) → restores `PAGE_READONLY (2)` |
| `0x796b70` | tiny wrapper `0x796b50..0x796b80` (`call VirtualProtect; setne al; ret`) | generic CRT helper; no callers to module code found |

**Other memory/debug APIs (dismissed):**

- `VirtualAlloc`/`VirtualQuery` sites are numerous (e.g. `0x73e4d8`/`0x73e53f`, `0x760322`/`0x76036a`/`0x760500`, `0x76449e`/`0x76452f`/`0x764558`, `0x768792`, `0x76affe`/`0x76b041`/`0x76b688`, `0x76bf38`/`0x76c0c3`/`0x76ccbe`/`0x76ce0e`/`0x76d1ba`) — CRT/IL2CPP heap, GC, thread and metadata allocators. No hash calls or module-base arithmetic near them.
- `IsDebuggerPresent` at `0x73e2c4` (2-instruction function `0x73e2c0..0x73e2d4`) and `0x7742df`/`0x78110b` (CRT startup/unhandled-exception path). `GetModuleHandleExW` ref `0x781589` is CRT `mscoree.dll` check. `GetModuleFileNameW` refs `0x739d14`, `0x739eb9`, `0x76d35e` (GC log file `GC_LOG_FILE`/`.gc.log`), `0x7a3757`.
- `K32GetModuleBaseNameW` (`0x771001`) and `BCryptGenRandom` (`0x771043`) are import thunks outside `.pdata` function starts.

**`global-metadata.dat` handling (confirmed):**

- Literal `global-metadata.dat` at RVA `0x7bbc300`; the **only** RIP reference is `0x6ec690` inside function `0x6ec680..0x6ec7d0`.
- `0x6ec680` calls `0x6e4af0` (function `0x6e4af0..0x6e4d48`), which builds `<data folder>/Metadata/global-metadata.dat` using `Metadata` literal `0x7bbb7c0`, `ERROR: Could not open %s` at `0x7bbb7d0`, and `os::File` calls (`0x7398e0`, `0x728ed0`, `0x7394a0`, `0x7293d0`). No hash/CRC call in the function.
- `0x6ec680` stores the mapped-file pointer in global `0x86a63c8`, reads `dword [file+0x100]` → global `0x86a6ca8`, `dword [file+0x10c]` → global `0x86a6c98`, then proceeds to table allocation (`0x7285e0`) and per-section registration (`0x6ed740`, helpers `0x6ec920`/`0x6ed0d0`). It returns `al=1` at `0x6ec7c3`.
- Called once from `0x734182` in function `0x734150..0x734770` (IL2CPP metadata cache initialisation, starts with `test al, al; je fail` and then uses the global tables).
- **No literal `0xFAB11BAF` anywhere in GameAssembly.dll** (0 byte hits), no version/sanity error string, no CRC/SHA/xxhash computation in the metadata path. The IL2CPP runtime in release evidently maps and indexes the file without an integrity hash or magic check in this build. (Corroborating: `global-metadata.dat` header has magic/version 39; there is no companion hash file.)
- Warning against a false positive: `"header crc mismatch"` RVA `0x7c16ad8` (xref `0x75c9ee`) is a **zlib inflate** string, not metadata validation.
- xxHash32/xxHash64 prime constants occur in `.rdata` (e.g. XXH64 primes around `0x5b40c2e`), and `CRC32` poly bytes occur at `0x8ad4eb` etc., but these are library constants (Unity/Sentry/BCL hashing); no reference to module ranges.

**Bottom line for GameAssembly.dll:** it is a normal unsigned IL2CPP build — no native self-integrity, no code hashing, no `FlushInstructionCache`, no metadata hash.

### 3.2 `ROB RUN.exe` (Unity player stub)

- 677,432 bytes, 6 sections, `.text` VSize `0xcdb0` (52,656 bytes). Imports 72: `UnityPlayer.dll!UnityMain2` + KERNEL32 (71). Exports 4: `AmdPowerXpressRequestHighPerformance`, `D3D12SDKPath`, `D3D12SDKVersion`, `NvOptimusEnablement`. Authenticode directory size `0x2838`.
- Only security-relevant API: `IsDebuggerPresent` IAT `0xe050`, refs `0x16d8`, `0x6171` (CRT).
- `UnityPlayer.dll` literal RVA `0x17246` (import name) + manifest identity in `.rsrc`.
- No hashing, no `VirtualProtect`, no `FlushInstructionCache`, no GameAssembly/global-metadata references. **Confirmed: no integrity logic.**

### 3.3 `UnityPlayer.dll` (Unity 6000.3 player runtime)

- 36,832,680 bytes, `.text` VSize `0x1c7b6b0` (29,865,648), ImageBase `0x180000000`, EP `0x1c13ce4`, stripped, 2 exports (`UnityMain`, `UnityMain2`). Authenticode valid (Unity Technologies SF). 551 imports.
- Relevant IAT slots: ADVAPI32 `CryptAcquireContextW 0x1c7d068`, `CryptGetHashParam 0x1c7d078`, `CryptCreateHash 0x1c7d080`, `CryptHashData 0x1c7d088`, `CryptDestroyHash 0x1c7d090`; KERNEL32 `CreateToolhelp32Snapshot 0x1c7d240`, `ReadProcessMemory 0x1c7d2c8`, `VirtualQuery 0x1c7d338`, `VirtualAlloc 0x1c7d468`, `VirtualProtect 0x1c7d470`; `bcrypt!BCryptGenRandom 0x1c7e148`.

**Crypto imports — network/auth, not integrity (confirmed):**

| Function RVA | Role | Evidence |
|---|---|---|
| `0x1bd2c00..0x1bd2c76` | SHA-256 init | `CryptCreateHash` with `edx=0x800c` (`CALG_SHA_256`) at `0x1bd2c48`; logout/cleanup path |
| `0x1bd2d20..0x1bd2e1e` | one-shot SHA-256 (Acquire/Create/HashData/GetHashParam×2/Destroy) | direct callers `0x1b90d6f`, `0x1b9131b` (func `0x1b90c50`, libcurl connection/TLS), `0x1b91397`, `0x1b91417` (func `0x1b90ed0`), `0x1be09a0`, `0x1be0a1d`, `0x1be0ba7` (func `0x1be0947`, AWS SigV4: strings `UNSIGNED-PAYLOAD` `0x1ce2670`, `x-%.*s-content-sha256` `0x1ce2688`, `aws_sigv4: String to sign` nearby) |
| `0x1be5800..0x1be5876` | MD5 init | `CryptCreateHash` with `edx=0x8003` (`CALG_MD5`) at `0x1be5848` |
| `0x1be5880..0x1be5906` | MD5 finish | `CryptGetHashParam(HP_HASHVAL)` and length check `== 0x10` at `0x1be58b6` |
| `0x58e401`, `0xca2e58` | `BCryptGenRandom` | RNG, not hashing |

No caller passes a PE module base/size; the static callers are HTTP/auth code. OpenSSL code (AES/SHA constants at `0x1f68bd0`, `0x1f77410`) is also linked for TLS.

**`VirtualProtect` / memory APIs (confirmed, not integrity):**

- The only direct `VirtualProtect` reference is `0x1bed5ee`, inside generic wrapper `0x1bed520..0x1bed617`: `VirtualProtect(rcx=addr, rdx=len, r8d=newProt, r9=&oldProt)`. Its callers are local write-protect helpers (`0x1bed224`, `0x1bed24b` in `0x1bed1a4`; `0x1bed311` in `0x1bed290`; `0x1bed68d` in `0x1bed618`). They temporarily protect data globals (e.g. `0x21e1298`) around pointer updates; no `.text`/module ranges.
- `0x1bed3ec..0x1bed484`: page-touch helper — `VirtualQuery`; if `[rsp+0x44] & 0x44` (committed, writable-ish), `GetSystemInfo` then `lock or dword ptr [r8], 0` per page. Called only from `0x1bed595`.
- `0x80363d` (`VirtualAlloc`) and `0x803661` (`VirtualProtect(rax+0x1000, 0x1000, PAGE_READWRITE)`) are in PlayerMain (`0x8035d0..0x804e11`): an allocation followed by a protection change on the freshly allocated region (startup/crash infrastructure), not module code.
- `0x16e0f3c` (`VirtualAlloc`) / `0x16e252b` (`VirtualQuery`) — baselib allocator; function `0x16e24d0` references source string `Baselib_Memory_WinApi.inl` / `Baselib_Memory_ReleasePages`.
- `0xa36bdd` `ReadProcessMemory` (func `0xa36bc0..0xa36c11`) and `0xa3d4fe` `CreateToolhelp32Snapshot` (func `0xa3d4b0..0xa3d51b`, calls `GetCurrentProcessId`) — small process/thread helpers (crash reporting/process enumeration); no strings, no hash calls.

**IL2CPP loader references (confirmed strings; no hash):**

- Function `0x8030d4..0x80354a` uses `il2cpp_data` (`0x1e26e58`, ref `0x8030e3`), `etc` (`0x1e26e64`, ref `0x803153`), and error strings `Failed to initialize IL2CPP` (`0x1e26eb0`, ref `0x803530`) and `Failed to load il2cpp` (`0x1e26e80`, ref `0x80353d`). `GameAssembly.dll` (`0x1e26e68`) sits in the same string cluster (direct RIP-ref not found; likely addressed as `il2cpp_data + 0x10`). This is the plain IL2CPP player load path; no hashing call occurs.
- Other strings: `Process is running in low integrity mode...` (`0x1e26f20`); `UnityEngine.Debug::CheckIntegrity_Injected` (`0x1d09350`) appears only in the native method-name string table (no managed `CheckIntegrity` in the installed dump; no code xref localized). Treat as engine plumbing, **not** a confirmed game integrity check.
- `integrity` strings at `0x1ce20f0`/`0x1ce2300` are GSS-API/TLS.
- **Bottom line:** no self-integrity/module hashing in UnityPlayer's readable code; `CryptHashData` belongs to libcurl/AWS SigV4, `VirtualProtect` to generic write-protect helpers.

### 3.4 `start_protected_game.exe` (Easy Anti-Cheat EOS Bootstrapper 1.9.4)

- 3,993,896 bytes, `.text` VSize `0x22ac5c`, `DllCharacteristics = 0xc160` (`GUARD_CF` set), Authenticode valid EasyAntiCheat Oy. 412 imports. No `ReadProcessMemory`, `WriteProcessMemory`, `OpenProcess`, `FlushInstructionCache`.
- EAC strings: `EasyAntiCheatLauncherSemaphore` RVA `0x2a6b10`; `EOS_ANTICHEAT_BOOTSTRAPPER_*` flags `0x35d588`, `0x35d5c0`; CDN URL `https://modules-cdn.eac-prod.on.epicgames.com/modules/{{productid}}/{{deploymentid}}/{{system}}` RVA `0x35c980`; `Downloading undeployed anti-cheat module, build id:` `0x35ca48`; `easyanticheat_` RVA `0x35c798`; architecture tokens `x64` RVA `0x35c7e4` / `win64` RVA `0x35c7e8`; `.eac` RVA `0x35c620`; `sha1=` RVA `0x35c5e8`; `etag=` RVA `0x35c5f0`; `.metadata` RVA `0x35c5c0`; `User-Agent: EasyAntiCheat-Client/1.0` RVA `0x35cb90`; `EOS_USE_ANTICHEATCLIENTNULL` RVA `0x35c628`; `WinVerifyTrust` `0x35c248`; `AntiCheat.Info.Bootstrapper*` telemetry names.
- **Hash usage (confirmed, self-module metadata / generic helpers):**
  - Function `0x20020..0x20261`: one-shot SHA-1 (`CryptCreateHash` with `edx=0x8004` at `0x200dc`, `CryptHashData` at `0x20105`, `CryptGetHashParam` at `0x20127`). Callers: `0x1fe59` (func `0x1fcd0`) and `0x202ca` (func `0x20270..0x20631`).
  - Function `0x20270` builds `<module path>.metadata` (`movsd` of `.metadata` at `0x203be`), parses `sha1=` at `0x2044f` and `etag=` at `0x204a8`, and computes/compares the SHA-1 through `0x20020`. This is integrity checking of **EAC's own downloaded module cache**, not of the game.
  - Generic hash helper (hash block `0x142f80..0x143052` inside function `0x142f50..0x14307d`): takes an algorithm id from caller, `CryptCreateHash` → `CryptHashData` (`0x142ff1`) → `CryptGetHashParam(HP_HASHSIZE=4, HP_HASHVAL=2)`. MD5 stream helpers at `0x146c00` (init, `0x8003`), `0x146c50` (update → `jmp CryptHashData`), `0x146c60` (final).
  - `CryptGenRandom` refs `0x142eb1`.
- **`VirtualProtect`:** `0x16aa1` in a generic protection helper (`0x16a70..0x16aba`, picks protection constants 2/4/0x20/0x40 per flag); `0x18b5e5`/`0x18b616` in the CRT `.fptable` pattern (RVA `0x3ae000`, `PAGE_READWRITE` → pointer store → restore); `0x18c060` same CRT family. No module `.text` writes.
- `CreateToolhelp32Snapshot` is imported and reached through thunk `0x15e759`; `IsDebuggerPresent` refs `0x91e0e`, `0x1627e7`, `0x167c9f` (CRT/anti-debug boilerplate).
- **No references to `GameAssembly.dll`, `UnityPlayer.dll`, or `global-metadata.dat`.** **Bottom line:** bootstrapper downloads, caches, SHA-1/ETag-verifies and starts the EAC module/service; it does not inspect game code.

### 3.5 `EOSSDK-Win64-Shipping.dll` (Epic Online Services SDK 19.9 MB)

- 19,921,848 bytes, `.text` VSize `0xf31bac` (15,932,332), 685 exports, Authenticode valid Epic Games Inc. Sections include `.eos` (RVA `0x138f000`, size `0xa4`), `_RDATA`, TLS, delay-import DSOUND/XAudio2. Imports include ADVAPI32 Crypt*, KERNEL32 `VirtualProtect 0xf33368`, `VirtualAlloc 0xf33370`, `VirtualQuery 0xf335d8`, `CreateToolhelp32Snapshot 0xf33400`, `bcrypt!BCryptGenRandom 0xf34110`, WINTRUST `WinVerifyTrust`, plus full OpenSSL/libcurl/WebRTC strings.
- **Anti-cheat exports are thin vtable forwarders (confirmed):**

| Export | RVA | Behaviour |
|---|---:|---|
| `EOS_AntiCheatClient_AddNotifyClientIntegrityViolated` | `0x691150` | null-checks `rcx, rdx, r9`; `rcx = [rcx]; rax = [rcx]; call qword ptr [rax+0x40]`; null path logs `EOS_AntiCheatClient_AddNotifyClientIntegrityViolated - One or more parameters are null` and returns 0 |
| `EOS_AntiCheatClient_BeginSession` | `0x691220` | interface forwarder |
| `EOS_AntiCheatClient_PollStatus` | `0x691300` | null-checks 4 args; `call [rax+0x60]`; null returns `0xA` (InvalidParameters) |
| `EOS_AntiCheatClient_GetModuleBuildId` | `0x691450` | interface forwarder |
| `EOS_AntiCheatClient_AddExternalIntegrityCatalog` | `0x691620` | null-checks `rcx, rdx`; `call [rax+0x98]`; null returns `0xA` |
| `EOS_AntiCheatClient_ReceiveMessageFromServer` | `0x691690` | interface forwarder |
| `EOS_AntiCheatClient_GetProtectMessageOutputLength` | `0x691700` | interface forwarder |
| `EOS_AntiCheatClient_ProtectMessage` | `0x691770` | null-checks `rcx, rdx, r8, r9`; `call [rax+0xB0]`; null returns `0xA`, logs `EOS_AntiCheatClient_ProtectMessage - One or more parameters are null` (`0x107f090`) |
| `EOS_AntiCheatClient_UnprotectMessage` | `0x6917f0` | interface forwarder |

- **`ProtectMessage` is not a tamper report (confirmed).** Its error/result strings are message-protection errors: `EOS_AntiCheat_ProtectMessageValidationFailed` RVA `0x106f098`, `EOS_AntiCheat_ProtectMessageSessionKeyRequired` RVA `0x106f0c8`, `EOS_AntiCheat_ProtectMessageInitializationFailed` RVA `0x106f1b0`; logs at `0x103c810` (`[AntiCheatClient] EOS_AntiCheatClient_ProtectMessage: Failed with %u`), `0x103c8f0` (`UnprotectMessage`), `0x107f090`/`0x10479b0` (null `OutBuffer`/`Data` parameters). It is the EOS API that wraps/unwraps game network payloads with the anti-cheat session key and returns the protected bytes (`OutBuffer`, `OutBytesWritten`).
- **Integrity-violation reporting is a separate path (confirmed strings; implementation behind vtable):**
  - `[AntiCheatClient] Calling the ClientIntegrityViolated callback with violation information.` RVA `0x103d710` (xref `0x3c1874`; function starts `0x3c1870`).
  - `[AntiCheatClient] PollStatus: Called with NotifyClientIntegrityViolated present, the callback replaces this function` RVA `0x103bf90`.
  - `[AntiCheatClient] AddNotifyClientIntegrityViolated bound with NotificationId=…` / remove messages near `0x103b800`/`0x103b8d0`.
  - Server side: `Client integrity violation` RVA `0x1046c58`; `[AntiCheatServer] [ReceiveMessageFromClient] Client Integrity Violation. Client: %p` RVA `0x1046bb0`.
  - Class names: `Epic::OnlineServices::FAntiCheatClient::Init/Shutdown/Tick` at `0x103cfe8` / `0x103d260` / `0x103d298`; `FAntiCheatClientNull::*` at `0x103dc70..0x103dd18`; `EOS_USE_ANTICHEATCLIENTNULL` string `0x103aa98` (dummy/null client switch).
  - `EasyAntiCheat` wide string RVA `0x103dd98` (xref `0x3bfadf`, length `0xd`) sits beside `settings.bin`/`settings.bin.tmp` (`0x103dd50`/`0x103dd70`), i.e. persistent-setting storage code, not a module-name check.
- **Hash/memory API call sites in EOSSDK are generic/network (confirmed):**
  - Generic SHA-256 helper `0xed49d0..0xed4afd` (`CryptCreateHash` alg `0x800c`, `CryptHashData` `0xed4a6d`, `CryptGetHashParam`×2) and equivalent/OpenSSL hashing around `0xed7b68..0xee0d1e`; `0xde734a`/`0xde75c4` etc. are further crypto wrappers. OpenSSL SHA-256 code/constants at `0x315010`, `0x32b6d0`, `0x338120`; AES S-box and libcurl TLS cipher lists present.
  - `VirtualProtect` ref `0xf2a6d1` is the generic wrapper `0xf2a60c..0xf2a6ee`; `VirtualQuery` ref `0xf2a4fe` is the page-touch helper `0xf2a4e0..0xf2a578` (identical to UnityPlayer `0x1bed3ec`); these are memory utilities, no module-range use shown.
  - `CryptHashData` at `0xed7ba8` is a `jmp` thunk; other sites `0xed7cdd`, `0xee0ccb`.
  - `CreateToolhelp32Snapshot` refs `0x7d6c75`, `0x7d7065` (process/thread enumeration helper).
  - **No plaintext references to `GameAssembly.dll`, `UnityPlayer.dll`, or `global-metadata.dat`.**
- **Bottom line:** EOSSDK is the API/transport shim. It exposes anti-cheat message protection, an external integrity catalog hook, and the integrity-violation callback. The actual in-process scanner/backend lives behind the `FAntiCheatClient` vtable and the separately loaded EAC module; EOSSDK itself contains no readable module-hashing loop.

### 3.6 Easy Anti-Cheat binaries

#### `EasyAntiCheat_EOS.exe` (x86 service/launcher, v1.6.0.0)

- 1,043,896 bytes, ImageBase `0x400000`, EP RVA `0x83770`, Authenticode valid Epic Games Inc. `DllCharacteristics = 0xc140` (GUARD_CF + NX + DYNAMIC_BASE). `.text` VSize `0xaed8c`.
- Imports: ADVAPI32 `CryptAcquireContextW` IAT `0xcc1f4`, `CryptCreateHash 0xcc1f8`, `CryptDestroyHash 0xcc1fc`, `CryptGetHashParam 0xcc204`, `CryptHashData 0xcc208`; KERNEL32 `VirtualProtect 0xcc1a0`, `IsDebuggerPresent 0xcc0c0`, `K32EnumProcesses`/`K32GetModuleFileNameExW`, `OpenProcess` (refs `0x242a9`, `0x2455c`, `0x28393`, `0x32384`, `0x327d6`), etc. Wide strings contain `wintrust.dll`, `ntdll.dll`, `dbgeng.dll`, `crypt32.dll`, `ole32.dll` names (`0xbd54e`..`0xbd592`) consistent with runtime dynamic resolution.
- Hash helpers (confirmed, generic): one-shot hash function `0x65150..0x65222` takes data/len/out/outCap/algId, uses `CryptAcquireContextW` → `CryptCreateHash` → `CryptHashData` (`0x651c4`) → `CryptGetHashParam(HP_HASHSIZE=4, HP_HASHVAL=2)` → destroy; wrappers `0x61810` (pushes `0x8003` = `CALG_MD5`) and `0x61840` (pushes `0x800c` = `CALG_SHA_256`, out size cap `0x18`). Streaming MD5 helpers at `0x654d0` (`CryptHashData` at `0x654e1`) and `0x654f0` (`CryptGetHashParam`, checks 16-byte digest). Callers of `0x65150`: `0x61826`, `0x61856` (the wrappers). Not statically tied to a game module range.
- `VirtualProtect`: refs `0x9f506`, `0x9faef`, `0x9fb17` only — page/CRT function-table manipulation on RVA `0x4d6000` (`.data`), `PAGE_READWRITE (4)` → pointer store → `PAGE_READONLY (2)`; same MSVC CRT pattern as GameAssembly `0x79636d`.
- Telemetry/event descriptor strings (confirmed present, **not** proof of an in-exe scanner): `AntiCheat.Error.IntegrityViolation` RVA `0xb0ac6`, `AntiCheat.Error.GameTrust` `0xb0a87`, `AntiCheat.Error.ValidateError` `0xb0ba9`, `AntiCheat.Error.Theia` `0xb0c8b`, `AntiCheat.Error.GameException` `0xb0c4d`, `AntiCheat.Error.Bugcheck` `0xb0a4d`, `AntiCheat.Error.GameApplicationError` `0xb0aa1`, `AntiCheat.Error.Launch` `0xb0b73`, `AntiCheat.Error.NetworkProtocol` `0xb0c6b`, `AntiCheat.Info.DriverInitResult` `0xb0bc7`, `AntiCheat.Info.SandboxInfo` `0xb0ca1`, etc. These are analytics categories for the service.
- IPC/service wide strings: `EasyAntiCheat_EOS.sys` RVA `0xbd260`, `EasyAntiCheat_EOSSys` `0xbd28c`, `Global\EasyAntiCheat_EOSEventDriver` `0xbd3a2`, `Global\EasyAntiCheat_EOSBin` `0xbd508`, `Global\EasyAntiCheat_EOSEventGame` `0xbde76`, `Global\EasyAntiCheat_EOSEventModule` `0xbdeba`, `EasyAntiCheat_Setup.exe.tmp` `0xbd430`.
- No `GameAssembly.dll` / `UnityPlayer.dll` / `global-metadata.dat` strings. **Bottom line:** setup/service host with generic crypto helpers and telemetry; no readable in-process module scanner.

#### `EasyAntiCheat_EOS.sys` (kernel driver, v3.2.0)

- 48,115,352 bytes, x64, ImageBase `0x140000000`, EP `0x2ac5f8`, `DllCharacteristics = 0x1e0` (`FORCE_INTEGRITY|DYN_BASE|NX|HIGH_ENTROPY_VA`), Authenticode valid Epic Games Inc. Imports: **only** `FLTMGR.SYS!FltRegisterFilter` (IAT RVA `0x34fa88`). No `ntoskrnl` imports — API resolution is internal/protected.
- Sections (see also `07_eac_unpack.md`, `18_eac_memory_scans.md`):

| Section | RVA | VSize | Raw | Entropy |
|---|---:|---:|---:|---:|
| `.text` | `0x1000` | `0x2ab624` | `0x2ab800` | 6.721 |
| `.rdata` | `0x2ad000` | `0xab4e8` | `0xab600` | 6.087 |
| `.data` | `0x359000` | `0x50dc0` | `0x2200` | 3.364 |
| unnamed zero page | `0x3aa000` | `0x80a0` | `0x8200` | 0.000 |
| `.rsrc` | `0x3b3000` | `0x330` | `0x400` | 2.75 |
| `.reloc` | `0x3b4000` | `0x33a4` | `0x3400` | 5.441 |
| **unnamed RX** | `0x3b8000` | `0x2a69000` (44.5 MB) | `0x2a68600` | 6.655 |
| `.pdata` | `0x2e21000` | `0x11000` | `0x10800` | 6.567 |

- Exception dir RVA `0x2e21000` size `0x10668` → 5,598 `RUNTIME_FUNCTION` entries. Entry `0x2ac5f8` calls `0x2ac5c8` then `0xe36a2`; the unnamed RX section starts with valid x64 prologue bytes (`4c 89 6c 24 10 44 0f 11 64 24 18 …`), i.e. it is mapped code, not a packed archive. Sibling report 07 identifies VMProtect 3.x-family virtualization/mutation with section names scrubbed; code is already mapped, no generic unpack step.
- **Hash primitive constants are present in `.rdata` (confirmed bytes):** CRC32 polynomial `0xEDB88320` RVA `0x337bd4`; CRC32C polynomial `0x82F63B78` RVA `0x324920`; SHA-256 K table RVA `0x30a2c0` and `0x32acc0`; SHA-256 IV RVA `0x32ab74`; SHA-1 H IV RVA `0x34467c`. These are generic primitives; the protected/VM code prevents static attribution to a specific module-hash routine.
- **Wide strings (confirmed):** driver policy names `DriverInitializePolicy` `0x34eca8`, `DriverFinalPolicy` `0x34ecd0`, `DriverCleanupPolicy` `0x34ecf4`; hardware/volume formats `%016llx-%016llx`, `:lun=%llx`, `MBR:%08x`, MAC formats `0x34ed22..0x34ee50`; Authenticode/certificate machinery strings `WintrustCertificateTrust` `0x34ee68`, `Softpub*`, `TrustedAppRoot`, `AuthRoot`, `F750E6C3-…`/`00AAC56B-…` policy GUIDs `0x34ee68..0x34f176`; `\EasyAntiCheat_EOS\` `0x34f08e`. No plaintext game-module names.
- No plaintext `FlushInstructionCache` / `NtProtectVirtualMemory` / `GameAssembly` / `UnityPlayer` / `global-metadata.dat`. Any such calls would be dynamically resolved inside the VMP-virtualized code and cannot be confirmed without unpacking/live tracing.
- **Bottom line:** the driver is the protected kernel component; it contains CRC/SHA primitives and WinTrust/hardware-ID logic, but static evidence does not identify a specific module-range hash loop. Treat in-memory module hashing as *plausible* here (public EAC behavior and prior crash notes), not statically confirmed.

#### `EasyAntiCheat_EOS_Setup.exe`
- 985,896 bytes, x86 installer/repair utility, signed EasyAntiCheat Oy. Imports the same ADVAPI32 Crypt* set, `K32EnumProcesses`, TBS/TPM, WinTrust; no game-module references. Install-time integrity/signing utility only.

#### `easyanticheat_x64.eac` (cached in-process EAC client module)
- 37,092,280 bytes at `%APPDATA%\EasyAntiCheat\…\easyanticheat_x64.eac`; **not a PE**: starts `a7 d5 7e 0a 0d 0f 12 19 1c 1b 1e 21 …`; every 2 MB chunk entropy **8.000**; 0 UTF-16 strings, no `PE\0\0`, no readable `EasyAntiCheat`/`ntdll`/`VirtualQuery` strings. `.eac.metadata` (88 bytes) contains `sha1=4a71f4403b18dbd72242089e353f4152c1878508` (matches file SHA-1) and `etag="f05ad9f6d8e606eb0837f4948dcb9497"`.
- Bootstrapper log (`anticheatlauncher.log`): `Loader initializing with bootstrapper version 1.9.4, architecture: x86-64`, `Connect result: No error (0) Response Code: 304`, `No update needed`, `Launcher finished with: 301, 'Easy Anti-Cheat caricato in gioco'`, `Successfully initialized the Easy Anti-Cheat module`.
- This encrypted container is the actual user-mode EAC agent injected/loaded into `ROB RUN.exe`; its in-memory scan logic is not readable statically (consistent with `18_eac_memory_scans.md` §0 and `13_public_research.md`). Any in-memory code hashing / hook / prologue / section compare done by EAC is here, and is **plausible/expected but not statically confirmed by bytes in this dump**.

### 3.7 `global-metadata.dat` (IL2CPP metadata)

- Path: `…\Rob Run\ROB RUN_Data\il2cpp_data\Metadata\global-metadata.dat`; size `32,056,272`; SHA-256 `ea19d64310eb32cf6bfe5ad39cf8796111f14000c992336a22f020eb7f6ecf95`; first 8 bytes `af 1b b1 fa 27 00 00 00` → magic `0xFAB11BAF`, version `39` (0x27). Header fields at `+0x100` and `+0x10c` both read `0xd7` in this file.
- The **only** consumer found statically is `GameAssembly.dll` function `0x6ec680` → `0x6e4af0` (see §3.1). It maps/loads the file and uses its offsets/tables; it does **not** call `Crypt*`/`BCrypt*` hash APIs, does not reference xxHash/CRC constants, and contains no `0xFAB11BAF` immediate (sanity check likely compiled out in release). No other binary references the filename.
- Installed managed dump (`C:\Users\space\AppData\Local\Temp\il2cpp_dump_current\dump.cs`) contains no `global-metadata` string and no game-side metadata hashing.
- EAC's encrypted module or VM-protected driver could still carry a catalog entry for this file; that cannot be ruled out statically. **Confirmed:** no game/engine-side hash or signature check of `global-metadata.dat`.

---

## 4. Game-side EOS anti-cheat flow (installed build)

The checked-in `dump\*.cs` files are from an older GameAssembly build; sibling report `01_securityviolation_updater.md` documents the installed-build dump at `C:\Users\space\AppData\Local\Temp\il2cpp_dump_current\dump.cs`. Installed-build managed facts:

- `Game.Battle.AntiCheat.AntiCheatBattleUpdater` (dump line ~398276): `BeginSession` RVA `0xD4CF40`, `EndSession` `0xD4D2A0`, `OnMessageToServer` `0xD4D4D0`, `SendMessageToServer` `0xD4DAC0`, `ResolveMessagesFromServer` `0xD4D880`, `ReceiveMessageFromServer` `0xD4D6D0`; it holds `_antiCheatModel` and `_messageToServerNotificationId`. It registers EOS message callbacks and forwards EAC protocol messages to/from the battle connection (`OnMessageToServer` → `SendMessageToServer` → network message; `Models.Messages.EOS.AntiCheatClientToServerMessage` line 206xxx cluster).
- `Game.Start.StartGameProcessor.<Process>b__14_0(ref OnClientIntegrityViolatedCallbackInfo data)` RVA `0x10B93B0` (dump line 1708612) — the registered `OnClientIntegrityViolated` handler. Disassembly (`0x10B93B0..0x10B95DD`) loads `violationType` from `[rsi+8]`, `details` from `[rsi+0x10]`, and classifies `violationType` (`type-1 <= 5` or `== 7` branches at `0x10B9441..0x10B944C`), then stores/forwards the violation through game state. This is the EOS callback path, **not** `ProtectMessage`.
- `Game.Global.EpicOnlineServices.EosAntiCheatModel` (dump line ~464143): fields `Queue<byte[]> ServerToClientMessages` (+0x10), `bool BeginSessionRequest` (+0x18), `bool SessionActive` (+0x19), `string SecurityViolationDetails` (+0x20).
- `Game.Network.SecurityViolationCheckUpdater` (dump line 1710980): `.ctor` RVA `0x10E51D0`, `Update` `0x10E5110`, `TryReadSecurityViolationDetailsFromDroppedRequests` `0x10E4ED0` (full analysis in report 01).
- `Models.Messages.EOS.ClientIntegrityViolatedMessage` is a game network message carrying an `int _violationType` (dump line 206724) — i.e. the violation is surfaced to the game/server layer as its own message type.
- `EOS_AntiCheatClient_AddExternalIntegrityCatalog` and `ProtectMessage` are defined in the managed EOS SDK wrapper (dump lines ~1274672, 1274714, 1327551, 1330433, 1330475), but no game class calls `AddExternalIntegrityCatalog` in the managed dump, and no game class calls `ProtectMessage` directly. The game-side anti-cheat client wiring found in the dump is the session/message callback set (`AntiCheatBattleUpdater`) plus the integrity-violated handler (`StartGameProcessor.<Process>b__14_0`).
- **Answer to "does EAC report tampered in-memory code via EOS ProtectMessage?":** **No** — `ProtectMessage` is a payload protection/encryption transform on the EOS AntiCheat client interface (with its own session-key/validation errors), not a verdict channel. Tamper verdicts travel via the client-integrity-violated notification (`AddNotifyClientIntegrityViolated` / `PollStatus`) and the game's `StartGameProcessor.<Process>b__14_0` handler / `ClientIntegrityViolatedMessage`. The EOS server side has a matching `[ReceiveMessageFromClient] Client Integrity Violation` log path.

---

## 5. Confirmed vs plausible / unresolved

**Confirmed by static bytes in this analysis**

1. `GameAssembly.dll` is a stripped, unsigned, normal IL2CPP PE: `.text` VSize/RawSize `0x7ab800`; code split `.text` + `il2cpp` (`0x5ff074c`); no GNU RELRO (PE; no RELRO section/mechanism); `COFF symbols = 0`; no overlay; no CFG PE flag; no `FORCE_INTEGRITY`.
2. No native hash-based self-integrity in `GameAssembly.dll`, `ROB RUN.exe`, `UnityPlayer.dll`, `start_protected_game.exe`, or `EOSSDK` was found: no `BCrypt` hash APIs, no `FlushInstructionCache`, no `NtProtectVirtualMemory`; every `VirtualProtect` call site in those files resolves to a CRT/`.fptable` helper, generic protection wrapper, or PlayerMain startup allocation, not loaded module `.text`.
3. `UnityPlayer.dll`'s `CryptHashData`/`CryptCreateHash` imports are used by SHA-256/MD5 helpers whose callers are libcurl/TLS/AWS SigV4 signing (`UNSIGNED-PAYLOAD`, `x-%.*s-content-sha256`, `aws_sigv4`); `ReadProcessMemory`/`CreateToolhelp32Snapshot` are small process/crash helpers.
4. `start_protected_game.exe` hashes/handles EAC's own `<module>.eac` + `.metadata` (`sha1=`, `etag=`, `.eac` strings; SHA-1 helper `0x20020`, caller `0x20270`); it contains no game-module strings and no RPM/WPM/FlushInstructionCache.
5. `EOSSDK` `EOS_AntiCheatClient_*` exports are vtable forwarders; `ProtectMessage` is message protection (`+0xB0`), not integrity reporting. Integrity violations go through `AddNotifyClientIntegrityViolated` (`+0x40`) / `PollStatus` (`+0x60`); EOS strings and the managed game handler confirm the separate reporting path.
6. `easyanticheat_x64.eac` exists in the per-product/deployment cache, is non-PE with entropy 8.0, and its SHA-1 matches the `.metadata` `sha1=`; the bootstrapper log records loading it into the game.
7. `EasyAntiCheat_EOS.sys` is a valid Epic-signed driver with only `FLTMGR.SYS!FltRegisterFilter` statically imported, a 44.5 MB unnamed RX code section, hash primitive constants in `.rdata`, and no plaintext module-name strings. `EasyAntiCheat_EOS.exe`'s hash/virtualprotect sites are generic helpers/CRT and telemetry event names.
8. `global-metadata.dat` is magic `0xFAB11BAF`, version 39, and `GameAssembly.dll` loads it at `0x6ec680` → `0x6e4af0` with no hash/CRC and no `0xFAB11BAF` sanity comparison in the binary.

**Plausible / not statically confirmed**

1. **Where the in-memory module hashing actually runs.** The EAC client module (`easyanticheat_x64.eac`, pending decryption/live dump) and the VMProtect-virtualized `EasyAntiCheat_EOS.sys` are the only binaries with the capability and the opacity. Their encrypted/VM code is not readable in this pass; exact RVAs for module-section comparisons, prologue byte checks, import-hook checks, or guard-page tricks cannot be given from static bytes. Sibling report `18_eac_memory_scans.md` / `13_public_research.md` and the project's runtime crash notes (`C:\Users\space\Documents\lo\notes\info.txt` §1) indicate this EAC/EOS agent does enforce module `.text` integrity and thread/module-list checks at runtime — consistent with, but not re-proven here.
2. **`EasyAntiCheat_EOS.exe` telemetry categories** (`AntiCheat.Error.IntegrityViolation`, `GameTrust`, `ValidateError`, `Theia`) show that an integrity-violation error class exists in the service's analytics, but the actual detection input is not visible in the 32-bit exe.
3. **`UnityEngine.Debug::CheckIntegrity_Injected`** (`UnityPlayer.dll` RVA `0x1d09350`) is only a method-name string in the tables; no game code calls it (installed dump search: 0 `CheckIntegrity` methods) and no native implementation was located by static xref. Treat as unused engine plumbing, not an active check.
4. **External integrity catalog:** EOS exposes `EOS_AntiCheatClient_AddExternalIntegrityCatalog` (EOSSDK RVA `0x691620`, vtable `+0x98`), but the game's managed code does not call it in the installed dump. Whether EAC's own catalog covers `GameAssembly.dll`/`global-metadata.dat` is unknown from these files.
5. **`EAC_USE_ANTICHEATCLIENTNULL` / null client:** the string exists in EOS SDK (`0x103aa98`) and bootstrapper; this is a debug/null-client switch, not used by the shipped launch configuration (`EasyAntiCheat\Settings.json` productid `7bac88ee604f45689f68596156b03a67`, deploymentid `ad3b9ef1c6fb44d1b5339d9dbb2033e9`).

**Explicitly not found (static negative results)**

- No `FlushInstructionCache` import or string in any of `GameAssembly.dll`, `ROB RUN.exe`, `UnityPlayer.dll`, `start_protected_game.exe`, `EOSSDK-Win64-Shipping.dll`, `EasyAntiCheat_EOS.exe`, `EasyAntiCheat_EOS.sys` (only `sentry.dll` and `crashpad_handler.exe` import it, for crash handling). Two EAC files are excluded from "confirmed absence" because of encryption/virtualization.
- No `NtProtectVirtualMemory` / `ZwProtectVirtualMemory` import or ASCII/UTF-16 string in any analysed file.
- No `BCryptCreateHash`/`BCryptHashData`/`BCryptFinishHash`/`BCryptOpenAlgorithmProvider` imports or strings anywhere; `bcrypt.dll` contributes only `BCryptGenRandom` to GameAssembly, UnityPlayer and EOSSDK.
- No plaintext references to `GameAssembly.dll`, `UnityPlayer.dll`, or `global-metadata.dat` in any EAC/EOS file; the only game-module name references are loader/export/import names in the game's own binaries listed in §2.
- No plaintext section-compare, prologue-byte, or import-hook check logic in the readable game binaries.

---

## 6. Cross-references

- `07_eac_unpack.md` — EasyAntiCheat_EOS.sys VMProtect structure, entry stub, no generic unpacking.
- `18_eac_memory_scans.md` — memory-scan surface, EAC driver/`.eac` scanner split, footprint exposure.
- `13_public_research.md` — public evidence for the EOS/EAC scanner module (`b.dll`, `MEM_HASH_SCAN`, thread/stack/system-DLL checks).
- `01_securityviolation_updater.md` — installed-build `SecurityViolationCheckUpdater` / stale-dump details.
- `C:\Users\space\Documents\lo\notes\info.txt` §1 — prior runtime crash-verified observations (EOS checks module `.text` integrity and thread starts; heap/manual-mapped code survives; Present vtable patch survives).
- Local helper scripts used for this report live under `C:\Users\space\AppData\Local\Temp\opencode\` (`inv_pe.py`, `str_scan.py`, `iat_scan2.py`, `xr.py`, `disx.py`, `callxr.py`, `funcrefs.py`, `x86scan.py`, `disx86.py`); nothing in the game directory was written.
