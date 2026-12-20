# EasyAntiCheat_EOS.sys — Static PE Analysis (04)

- **Target:** `C:\Program Files (x86)\EasyAntiCheat_EOS\EasyAntiCheat_EOS.sys`
- **Mode:** analysis-only static review (file was not modified; EAC service not started or stopped)
- **Tools:** Python 3.12 (`pefile` 2024.8.26, `capstone` 5.0.7, `cryptography`), Rizin quick inspection (`iI`, `iS`, `ii`, `ie`, `pd @ entry0`), PowerShell `Get-AuthenticodeSignature`.
- **Address convention:** `ImageBase = 0x140000000`; `VA = 0x140000000 + RVA`.
- **RVA → file offset:** `.text = RVA-0xC00`; `.rdata = RVA-0x1400`; `.data = RVA-0x1E00`; `.rsrc = RVA-0x51A00`; section 6 = `RVA-0x53200`; `.pdata = RVA-0x53C00`.

---

## 1. File identity / hashes

| Item | Value |
|---|---|
| Size | `48,115,352` bytes (`0x2DE2E98`) |
| SHA-256 | `5f74245c66de71f63c62048b0d9eb619a83ab2de1bad59b37886deb4845f5d9f` |
| SHA-1 | `231684c793ef421c3c6a689f6a673097eebe243b` |
| MD5 | `fbe48776fad4596e9d1daa0df261142d` |
| PE TimeDateStamp | `0x6B1923E5` = **2026-12-09 09:48:21 UTC** (Rizin: Wed Dec 9 10:48:21 2026 UTC+1) |
| Linker | `14.0` (VS2022-era) |
| PDB (CodeView RSDS) | `Core.pdb`, GUID `7574003A-0ED3-5A7F-4C4C-44205044422E`, age `1` |
| Authenticode status | **Valid** (`Get-AuthenticodeSignature`, signer Epic Games Inc.) |
| FileVersion (fixed info) | `3.2.0.0` (MS=`0x00030002`, LS=`0`) |
| ProductVersion | `3.2.0` (`Easy Anti-Cheat (EOS)`) |
| On-disk LastWriteTime | 2026-12-16 18:35:32 (copy/install time; PE timestamp is 2026-12-09) |

---

## 2. PE header summary

### DOS / COFF / Optional

| Field | Value |
|---|---|
| DOS `e_magic` / `e_lfanew` | `0x5A4D` ("MZ") / `0x78` (standard DOS stub) |
| Machine | `0x8664` (AMD64) |
| NumberOfSections | `8` |
| Characteristics | `0x0022` = `EXECUTABLE_IMAGE | LARGE_ADDRESS_AWARE` (not DLL; relocs not stripped) |
| OptionalHeader Magic | `0x20B` (PE32+) |
| SizeOfOptionalHeader | `0xF0` |
| AddressOfEntryPoint | `0x2AC5F8` (VA `0x1402AC5F8`, file `0x2AB9F8`) |
| BaseOfCode | `0x1000` |
| ImageBase | `0x140000000` |
| SectionAlignment / FileAlignment | `0x1000` / `0x200` |
| Major/Minor OS Version | `10.0` |
| Major/Minor Image Version | `10.0` |
| Major/Minor Subsystem Version | `10.0` |
| SizeOfImage | `0x2E32000` (48,439,296 bytes) |
| SizeOfHeaders | `0x400` |
| SizeOfCode / InitializedData / UninitializedData | `0x2D14800` / `0xCA200` / `0` |
| CheckSum (header / computed) | `0x2DE8578` / `0x2DE8578` — **matches** |
| Subsystem | `1` = `IMAGE_SUBSYSTEM_NATIVE` |
| DllCharacteristics | `0x01E0` = `HIGH_ENTROPY_VA | DYNAMIC_BASE | FORCE_INTEGRITY | NX_COMPAT` |
| Stack reserve/commit | `0x100000` / `0x1000` |
| Heap reserve/commit | `0x100000` / `0x1000` |
| Rich header | **Absent** (no "Rich" signature in DOS stub/header) |

### Data directories

| Directory | RVA / offset | Size | Notes |
|---|---|---|---|
| Import | `0x34FA50` | `0x28` | one descriptor + null |
| Resource | `0x3B3000` | `0x330` | RT_VERSION only |
| Exception (`.pdata`) | `0x2E21000` | `0x10668` | 5,598 RUNTIME_FUNCTION entries |
| Security (cert table) | `0x2DDDC00` (file offset) | `0x5298` | WIN_CERTIFICATE / PKCS#7 |
| Base relocation | `0x3B4000` | `0x33A4` | 33 blocks, 6,468 DIR64 entries |
| Debug | `0x34F990` | `0x38` | CodeView RSDS + type 20 |
| Load config | `0x309EF0` | `0x140` | SecurityCookie + CFG pointers |
| IAT | `0x34FA88` | `0x10` | FltRegisterFilter slot |
| Export / TLS / Bound / Delay / CLR | — | 0 | **absent** |

### Overlay

`pefile` reports an overlay starting at file offset **`0x2DDDC00`**, length **`21,144` bytes (`0x5298`)**. This is **entirely the WIN_CERTIFICATE Authenticode table**, not an extra payload:

- `dwLength = 0x5298`, `wRevision = 0x0200` (WIN_CERT_REVISION_2_0), `wCertificateType = 0x0002` (PKCS_SIGNED_DATA)
- PKCS#7 blob length `0x5290`, starts at `0x2DDDC08`
- table ends at `0x2DE2E98` = exact EOF; **0 bytes after it**

---

## 3. Section table

| # | Name | RVA (VA) | VirtualSize | RawPtr (file) | RawSize | Characteristics | Entropy |
|---|---|---|---|---|---|---|---|
| 0 | `.text` | `0x1000` (`0x140001000`) | `0x2AB624` | `0x400` | `0x2AB800` | `0x68000020` = CNT_CODE\|MEM_EXECUTE\|MEM_READ\|MEM_NOT_PAGED | 6.7211 |
| 1 | `.rdata` | `0x2AD000` (`0x1402AD000`) | `0xAB4E8` | `0x2ABC00` | `0xAB600` | `0x48000040` = CNT_INITIALIZED_DATA\|MEM_READ\|MEM_NOT_PAGED | 6.0874 |
| 2 | `.data` | `0x359000` (`0x140359000`) | `0x50DC0` | `0x357200` | `0x2200` | `0xC8000040` = CNT_INIT_DATA\|MEM_READ\|MEM_WRITE\|MEM_NOT_PAGED | 3.3637 |
| 3 | *(unnamed)* | `0x3AA000` (`0x1403AA000`) | `0x80A0` | `0x359400` | `0x8200` | `0x48000040` = CNT_INITIALIZED_DATA\|MEM_READ\|MEM_NOT_PAGED | 0.0000 |
| 4 | `.rsrc` | `0x3B3000` (`0x1403B3000`) | `0x330` | `0x361600` | `0x400` | `0x48000040` = CNT_INITIALIZED_DATA\|MEM_READ\|MEM_NOT_PAGED | 2.7503 |
| 5 | `.reloc` | `0x3B4000` (`0x1403B4000`) | `0x33A4` | `0x361A00` | `0x3400` | `0x42000040` = CNT_INITIALIZED_DATA\|MEM_READ\|MEM_DISCARDABLE | 5.4407 |
| 6 | *(unnamed)* | `0x3B8000` (`0x1403B8000`) | `0x2A69000` | `0x364E00` | `0x2A68600` | `0x68000000` = MEM_EXECUTE\|MEM_READ\|MEM_NOT_PAGED *(no CNT_CODE)* | 6.6549 |
| 7 | `.pdata` | `0x2E21000` (`0x142E21000`) | `0x11000` | `0x2DCD400` | `0x10800` | `0x48000000` = MEM_READ\|MEM_NOT_PAGED *(no CNT_INIT_DATA bit)* | 6.5665 |

Notes:

- Section 6 is the dominant object: **44,470,272 bytes virtual / 44,467,712 bytes raw (91.5% of the file)**, readable+executable, non-paged, **without** `CNT_CODE`. It ends exactly at `0x2E21000`, where `.pdata` begins.
- Section 3 is a **32,928-byte all-zero, read-accessible section** at `0x3AA000` (raw 0x8200 zero bytes). No static VA pointers, RIP-relative references, or relocations into it were found in .rdata/.data/code; purpose unresolved (likely reserved BSS/scratch or packer artifact).
- `.data` has only `0x2200` bytes of initialized raw data; the remaining ~`0x4EBC0` bytes are uninitialized virtual space (BSS, extends to `0x3A9DC0`).
- `.rdata` per-64KB entropy is bimodal: low/zero-filled tables in `0x2AD000–0x30D000` (entropy ~0–6) and `0x351000–0x3584E8` (~3.0–3.8); a high-entropy region around `0x30D000–0x34D000` (7.0–7.99) containing signature records, pointer tables and random-looking blobs; tail string/import tables at `0x34E800–0x34FB00`.
- Section 6 entropy is uniform ~6.60–6.66 across all 1 MB chunks, with 2–3% zero bytes; samples at many RVAs disassemble as heavy x86-64 arithmetic/jump code (see §6).

---

## 4. Resources, debug, load config, relocations

### 4.1 Resources (`.rsrc`)

Only **RT_VERSION (type 16), ID 1, lang `0x0409`**, data at RVA `0x3B3060` (720 bytes). No manifest, icon, dialog, or embedded payload resource.

- `CompanyName = EasyAntiCheat Oy`
- `LegalCopyright = Copyright Epic Games, Inc. All Rights Reserved.`
- `ProductName = Easy Anti-Cheat (EOS)`
- `ProductVersion = 3.2.0`
- `FileDescription = Easy Anti-Cheat (EOS) driver`
- `InternalName = EasyAntiCheat_EOS.sys`
- `VarFileInfo Translation = 0x0409, 0x04B0` (US English, Unicode)
- `VS_FIXEDFILEINFO`: signature `0xFEEF04BD`, File/Product version `3.2.0.0`, FileOS `VOS_NT_WINDOWS32`, FileType `3` (`VFT_DRV`), FileSubtype `7` (`VFT2_DRV_SYSTEM`).

### 4.2 Debug directory (RVA `0x34F990`, size `0x38`)

| Entry | Value |
|---|---|
| Type 2 (CodeView), at RVA `0x34F990` | timestamp `0x6B1923E5`, size `0x21`, data RVA `0x34F9C8` / file `0x34E5C8` |
| RSDS payload | `RSDS` + GUID `7574003A-0ED3-5A7F-4C4C-44205044422E` + age `1` + `Core.pdb\0` |
| Type 20 (`EX_DLLCHARACTERISTICS`), RVA `0x34F9EC` | 4-byte data `0x00000001` |

### 4.3 Load config (RVA `0x309EF0`, size `0x140`)

| Field | Value |
|---|---|
| Size | `0x140` |
| SecurityCookie | `0x140359190` (RVA `0x359190`, `.data`) |
| SEHandlerTable / Count | 0 / 0 |
| GuardCFCheckFunctionPointer | `0x14034F9F0` → RVA `0x34F9F0` (contains `0x1402ABF90`) |
| GuardCFDispatchFunctionPointer | `0x14034F9F8` → RVA `0x34F9F8` (contains `0x1402ABFE0`) |
| GuardCFFunctionTable / Count | 0 / 0 |
| GuardFlags | `0x100` (`IMAGE_GUARD_CF_INSTRUMENTED`) |

`__security_check_cookie` at RVA `0x2AC5C8` reads cookie at `0x359190`, compares with default `0x2B992DDFA232`, and calls `int 0x29` on failure.

### 4.4 Relocations (`.reloc`)

- 33 blocks, 6,468 entries, **all type 10 (`IMAGE_REL_BASED_DIR64`)**.
- Targets: `.rdata` 6,372 entries, `.data` 96 entries, no code relocations.
- Relocation-dense pages exist over `.rdata` pointer/table regions (`0x300000`, `0x325000–0x326000`, `0x32A000`, `0x33A000–0x33E000`, `0x345000–0x34D000`, `0x34F9F0–0x34FA18`). Some dense ranges (e.g., `0x345000–0x34CFFF`, 8 × 512 entries) cover random-looking qwords — likely obfuscated/encoded pointer data or reloc decoys; not resolved further.

---

## 5. Imports and entry point

### 5.1 Imports — exactly one

| Item | RVA | Value / detail |
|---|---|---|
| Import descriptor | `0x34FA50` (file `0x34E650`) | `OriginalFirstThunk=0x34FA78`, `TimeDateStamp=0`, `ForwarderChain=0`, `Name=0x34FAAC`, `FirstThunk=0x34FA88` |
| ILT (`OriginalFirstThunk`) | `0x34FA78` | `[0x34FA98, 0]` |
| Hint/Name | `0x34FA98` | hint `0x00B2`, name `FltRegisterFilter` (at `0x34FA9A`) |
| IAT (`FirstThunk`) | `0x34FA88` | `[0x34FA98, 0]` — VA `0x14034FA88` |
| DLL name | `0x34FAAC` | `FLTMGR.SYS` |
| Import thunk | RVA `0x2AC5C0` (file `0x2AB9C0`) | `FF 25 C2 34 0A 00` = `jmp qword ptr [rip+0xA34C2]` → IAT `0x34FA88` |

- **No exports, no TLS directory/TLS callbacks, no delay imports, no bound imports, no CLR directory.**
- All other kernel APIs (`Ps*`, `Ob*`, `Io*`, `Ex*`, `Mm*`, `Etw*`, `FltStartFiltering`, etc.) would have to be resolved dynamically/hash-based or hidden inside obfuscated code; no plaintext API-name strings were found (see §8).

### 5.2 DriverEntry (RVA `0x2AC5F8`, file `0x2AB9F8`, 44 bytes)

RVA `0x2AC5F8–0x2AC624` (`.pdata` unwind `0x350958`):

```
1402ac5f8  mov  [rsp+8], rbx          ; standard x64 prologue
1402ac5fd  push rdi
1402ac5fe  sub  rsp, 0x20
1402ac602  mov  rbx, rdx              ; RegistryPath
1402ac605  mov  rdi, rcx              ; DriverObject
1402ac608  call 0x1402ac5c8           ; __security_check_cookie
1402ac60d  mov  rdx, rbx
1402ac610  mov  rcx, rdi
1402ac613  call 0x1400e36a2           ; real init target
1402ac618  mov  rbx, [rsp+0x30]
1402ac61d  add  rsp, 0x20
1402ac621  pop  rdi
1402ac622  ret
```

Entry chain:

1. `DriverEntry` at `0x2AC5F8` (RVA) → `call 0xE36A2`.
2. `0xE36A2` is a 5-byte thunk `E9 C5 70 37 00` = **`jmp 0x45A76C`** (not in `.pdata`).
3. `0x45A76C` (inside the unnamed executable section) is the entry of an obfuscated/VM-style routine:

```
0x45a76c  lea  rsp, [rsp-0x1C0]
0x45a774  call 0x3B8000              ; save full register/context state
0x45a779  movabs rax, 0x2ACC4C67E271D30E
0x45a783  mov  [r12], rax
0x45a787  and  rsp, -16
0x45a78b  sub  rsp, 8
0x45a78f  jmp  0x1B9D20F             ; context arithmetic + computed jump
```

`0x1B9D20F` performs arithmetic on `[r12]`/`[r12+0x198]` and ends in a computed `jmp rcx` (indirect dispatch). `0x3B8000` saves r13–r15, r9/r11/r12/rbx/rax/r14/r15/r8/rsi/rdx/rbp/rcx/rdi and XMM0–XMM15 into a 0x1C0-byte context then `ret`s to the caller with `r12 = context pointer`; `0x3B812E` restores the context. This save/restore idiom recurs thousands of times throughout the big section.

---

## 6. Packer / protector / obfuscation assessment

**Assessment: custom in-house obfuscation + control-flow virtualization/rewrite ("Core" driver build), not a commercial packer/protector signature and not a compressed/UPX-style packed image.**

Evidence:

- **No commercial protector markers found:** zero occurrences of `VMProtect`, `Themida`, `WinLicense`, `Enigma`, `Obsidium`, `ASProtect`, `Armadillo`, `PELock`, `.vmp0/.vmp1`, `.themida`, `UPX!`, `MPRESS`, or their section names; no packer import stub; no recognizable unpacking stub at entry.
- **Image is not compressed:** sections map directly and contain executable x86-64 instructions; entry code executes straight from `.text` then jumps into section 6, which begins with valid code. Imports, CFG table, load config, debug/PDB and resource are intact. File entropy is 6.685 overall (high for normal code, far below compressed data).
- **Massive post-link code expansion/virtualization:**
  - `.text` = 2.8 MB / 1,530 `.pdata` functions; unnamed section 6 = **44.47 MB** / 4,068 `.pdata` functions, all in RVA `0x3B86A8–0x4D53E7`, max function size `0x6C`; 4,033 of them are <100 bytes (tiny context/dispatcher stubs). The rest of section 6, `0x4D53E7–0x2E21000` (~43.3 MB), has **no unwind entries** and is full of flattened/leaf obfuscated code.
  - Section 6 contains **31,498 direct `E8` calls** to targets inside itself: **9,440 calls to `0x3B8000`** (save-context stub), **9,787 calls to `0x3B812E`** (restore-context stub), **3,537 calls to `0x3B837E`**, **3,172 calls to `0x3B8253`**. There are also **10,685 `E9` jumps from section 6 into `.text`** and 165 direct `E8` calls from section 6 into `.text`.
  - Opaque arithmetic (`movabs` 64-bit constants + `imul`/`xor`/rotate chains) is extensive; e.g., the largest `.text` function `0x237BAF` (22,843 bytes) starts with standard prologue then immediately executes constant-generating `movabs/imul/xor` chains before touching arguments.
  - Section 6 functions use `r12` as a saved-register/VM context pointer, with computed indirect jumps (`jmp rcx`/`jmp rbp` patterns); example `0x45A76C` chain above.
- **Linker/header clues:** two unnamed sections, one huge executable section without `CNT_CODE`, **no Rich header**, `.text`/`.rdata`/`.data`/section 6 all have `MEM_NOT_PAGED`; original MSVC-style PDB path (`Core.pdb`) and linker 14.0 retained.
- **Not a straightforward compiler output:** likely a post-link/custom build-time obfuscator ("Core" build; internal compression-library strings remain). Exact tool/vendor not identified by signature; label **custom/unknown (non-commercial protector)**.

If a name is required for triage: **custom EAC "Core" obfuscation/VM-style code transformation (in-house)**; do not classify as VMProtect/Themida.

---

## 7. Notable literal strings

Only two clean string regions exist: `.rdata` `0x34E800–0x34FB00` (ASCII + UTF-16) and the version resource. `.text` and section 6 contain no genuine user strings (extracted ASCII runs there are code-byte noise). The `.rdata` high-entropy region also contains signature names `.text`, `PAGE`, `PAGEKD` and the literal `Spec ID Event03`.

### 7.1 Kernel/hypervisor image paths (ASCII)

| RVA | File off | String |
|---|---|---|
| `0x34EBCD` | `0x34D7CD` | `.ocx` |
| `0x34EBD2` | `0x34D7D2` | `.sys` |
| `0x34EBD7` | `0x34D7D7` | `.dll` |
| `0x34EBDC` | `0x34D7DC` | `\SystemRoot\System32\ntoskrnl.exe` |
| `0x34EBFE` | `0x34D7FE` | `\SystemRoot\System32\securekernel.exe` |
| `0x34EC24` | `0x34D824` | `\SystemRoot\System32\hvix64.exe` |
| `0x34EC44` | `0x34D844` | `\SystemRoot\System32\hvax64.exe` |

### 7.2 HWID / disk / volume / network formatting (UTF-16LE)

| RVA | File off | String |
|---|---|---|
| `0x34ED22` | `0x34D922` | `%016llx-%016llx` |
| `0x34ED42` | `0x34D942` | `:lun=%llx` |
| `0x34ED56` | `0x34D956` | `MBR:%08x` |
| `0x34ED68` | `0x34D968` | `%02x%02x:%02x%02x:%02x%02x:%02x%02x:%02x%02x:%02x%02x:%02x%02x:%02x%02x` |
| `0x34EDF8` | `0x34D9F8` | `%02x:%02x:%02x:%02x:%02x:%02x` |
| `0x34EE34` | `0x34DA34` | `Part:%u` |
| `0x34EE44` | `0x34DA44` | `CD:%u` |
| `0x34EE50` | `0x34DA50` | `%u.%u.%u.%u` |

All are referenced by the single large function at RVA `0xA8E56–0xAA8F9` (6,819 bytes): xref sites `0xA95B7` (`CD`), `0xA97E8` (`%02x%02x...`), `0xA9EFD` (`%u.%u.%u.%u`), `0xAA0D6` (`%02x:%02x...`), `0xAA283` (`%016llx-%016llx`), `0xAA36A` (`:lun=%llx`), `0xAA6E7` (`MBR:%08x`), `0xAA741` (`Part:%u`).

### 7.3 Wintrust / Authenticode / certificate-store strings

| RVA | File off | String |
|---|---|---|
| `0x34ECA8` | `0x34D8A8` | `DriverCleanupPolicy` |
| `0x34ECD0` | `0x34D8D0` | `DriverFinalPolicy` |
| `0x34ECF4` | `0x34D8F4` | `DriverInitializePolicy` |
| `0x34EE68` | `0x34DA68` | `WintrustCertificateTrust` |
| `0x34EE9A` | `0x34DA9A` | `SoftpubCheckCert` |
| `0x34EEBC` | `0x34DABC` | `FlightRoot` |
| `0x34EED2` | `0x34DAD2` | `TrustedAppRoot` |
| `0x34EEF0` | `0x34DAF0` | `AuthRoot` |
| `0x34EF02` | `0x34DB02` | `SoftpubCleanup` |
| `0x34EF20` | `0x34DB20` | `Initialization` |
| `0x34EF3E` | `0x34DB3E` | `CertCheck` |
| `0x34EF52` | `0x34DB52` | `SoftpubInitialize` |
| `0x34EF76` | `0x34DB76` | `Certificate` |
| `0x34EF8E` | `0x34DB8E` | `SoftpubLoadSignature` |
| `0x34EFB8` | `0x34DBB8` | `SoftpubLoadMessage` |
| `0x34EFDE` | `0x34DBDE` | `SoftpubAuthenticode` |
| `0x34F006` | `0x34DC06` | `Blob` |
| `0x34F010` | `0x34DC10` | `_64_` |
| `0x34F01A` | `0x34DC1A` | `%s\SOFTWARE\Microsoft\SystemCertificates\%s\Certificates\` |
| `0x34F08E` | `0x34DC8E` | `\EasyAntiCheat_EOS\` |
| `0x34F0BC` | `0x34DCBC` | `ROOT` |
| `0x34F12C` | `0x34DD2C` | `F750E6C3-38EE-11D1-85E5-00C04FC295EE` (WINTRUST_ACTION_TRUSTED_PUBLISHER GUID) |
| `0x34F176` | `0x34DD76` | `00AAC56B-CD44-11D0-8CC2-00C04FC295EE` (WINTRUST_ACTION_GENERIC_VERIFY_V2 GUID) |

Related code references:
- `0x172073`/`0x172093`/`0x17209C`/`0x17208A` inside function `0x17201C–0x1722B2` (662 bytes): `FlightRoot`/`TrustedAppRoot`/`AuthRoot`/`ROOT`.
- `0x1725F0` inside function `0x172591–0x17260C` (123 bytes): `%s\SOFTWARE\Microsoft\SystemCertificates\%s\Certificates\`.
- `0xD15A8` inside function `0xD10FD–0xD249C` (5,023 bytes): `\EasyAntiCheat_EOS\`.
- `.rdata` pointer table `0x3250E0–0x3251C8` holds 30 pointers to these policy/name/GUID strings.

### 7.4 Path helpers and odd fragments (UTF-16LE)

| RVA | File off | String / bytes |
|---|---|---|
| `0x329800` | `0x328400` | `\??\UNC\\\.\\\?\` (raw: `5c00 3f00 3f00 5c00 5500 4e00 4300 5c00 5c00 5c00 2e00 5c00 5c00 5c00 3f00 5c00`) |
| `0x335464` | `0x334064` | `\??\` |
| `0x332160` | `0x330D60` | `\Dos` (4 UTF-16 chars embedded in a metadata table; not full `\DosDevices\`) |
| `0x3321E0` | `0x330DE0` | `\Dos` |
| `0x23014FF` | `0x22AE2FF` | `\??\` built inline as a 64-bit immediate in section 6 code (`movabs rcx, 0x005C003F003F005C`) |

No complete `\Device\...`, `\DosDevices\...`, `\BaseNamedObjects\...`, symbolic-link, named-pipe, or `\Registry\...` literals were found. `\??\UNC\\\.\\\?\` is the well-known Win32 path-normalization edge-case string.

### 7.5 Signature table names (ASCII, inside `.rdata` data region)

- `.text` (24 occurrences in signature records, first at `0x30D070`)
- `PAGE` (26 records across `0x312A60–0x34475A`)
- `PAGEKD` (1 record at `0x30D168`)
- `Spec ID Event03` at RVA `0x3339C0` (file `0x3325C0`) — TPM 2.0 / TCG event-log "Spec ID" signature; embedded in the high-entropy `.rdata` data region, no direct RIP-relative xref found.

### 7.6 Oodle / NewLZ compression-engine strings (ASCII)

Codec/level name block RVA `0x34F758–0x34F8F7`:

`raw`, `Fast`, `Kraken`, `normal`, `Normal`, `None`, `Selkie`, `lamsub`, `sub`, `Hydra`, `LZHLW`, `LZBLW`, `LZH`, `LZNIB`, `LZA`, `LZNA`, `LZB16`, `o1`, ` identity`, `VeryFast`, `SuperFast`, `default`, `BitKnit`, `Leviathan`, `Too High`, `subandf`, `aggressive`, `disable`, `Mermaid`, `Optimal5`, `HyperFast4`, `Optimal4`, `HyperFast3`, `Optimal3`, `suband3`, `HyperFast2`, `Optimal2`, `HyperFast1`, `Optimal1`.

Debug/log format strings:

| RVA | File off | String | Referenced from `.text` |
|---|---|---|---|
| `0x34F8F8` | `0x34E4F8` | `multiarray%s %d->%d : {\n` | `0x2A5BCF` (fn `0x2A5AE0–0x2A6CB7`) |
| `0x34F918` | `0x34E518` | `newlz chunk type %d = %s [%d->%d]\n` | `0x2930F2` (fn `0x2930A0–0x293867`) |
| `0x34F940` | `0x34E540` | `newlzf chunk type %d = %s [%d->%d]\n` | `0x2A0832` (fn `0x2A07E0–0x2A0EB2`) |
| `0x34F968` | `0x34E568` | `newlzhc chunk type %d = %s [%d->%d]\n` | `0x29A63C` (fn `0x29A5E0–0x29B012`) |

### 7.7 Debug / import literals

| RVA | File off | String |
|---|---|---|
| `0x34F9E0` | `0x34E5E0` | `Core.pdb` |
| `0x34FA9A` | `0x34E69A` | `FltRegisterFilter` |
| `0x34FAAC` | `0x34E6AC` | `FLTMGR.SYS` |

---

## 8. Embedded data, scan/signature store, configuration

### 8.1 Section-scan pattern store in `.rdata` (RVA ~`0x30D050–0x34478E`)

A structured **masked byte-pattern database** is present inside the high-entropy `.rdata` region. Record format (little-endian):

```
group := u64 count; count × record
record := char name[8] (NUL-padded; ".text", "PAGE", "PAGEKD")
          u32 pattern_len
          u32 flags            (0x00000000 or 0x80000000)
          u8  pattern[pattern_len]
          u8  mask[pattern_len]    (0xFF = exact byte, 0x00 = wildcard)
```

Walk result: **32 strict groups, 51 records** — **24 `.text`**, **26 `PAGE`**, **1 `PAGEKD`**; lengths 3–32 bytes; 35 records flag `0x80000000`, 16 flag `0x00000000`. Largest group header count is 5 (`0x344520`).

Representative records:

| Group RVA | Name | Len | Flags | Pattern (hex) | Mask |
|---|---|---|---|---|---|
| `0x30D068` | `.text` (×3) | 32 | 0 | `488bc4488958004889680048897000488978004155415641574883ec00418b10` | `ffffffffffff00ffffff00ffffff00ffffff00ffffffffffffffffff00ffffff` |
| `0x30D160` | `PAGEKD` | 9 | `0x80000000` | `44882d000000007400` | `ffffff00000000ff00` |
| `0x312A58` | `PAGE` | 10 | `0x80000000` | `488bd5488bc8488bd8e8` | `ffffffffffffffffffff` |
| `0x324B20` | `.text` | 6 | `0x80000000` | `488b5600488b` | `ffffff00ffff` |
| `0x324B48` | `.text` | 3 | `0x80000000` | `4c8d84` | `ffffff` |
| `0x3288F8` | `.text` (×3) | 12/5/10 | `0x80000000` | `e80000000033c985c0488b05`, `8b70008bd6`, `e80000000085c08bcf48` | `ff00000000ffffffffffffff`, `ffff00ffff`, `ff00000000ffffffffff` |
| `0x344520` | `.text` (×5) | 9/18/18/9/17 | 0 | e.g. `48895c24004c894c24` | `ffffffff00ffffffff` |
| `0x3446D8` | `PAGE` (×3) | 25/20/18 | `0x80000000` | `e80000000065488b0c2500000000e800000000488b4c240033`, … | ... |

Most patterns are **standard x64 function prologues/call epilogues** (`mov rax/rsp`, `mov [rsp+..],rbx/rsi/rdi/rbp/r12–r15`, `push rbp/r14/r15`, `call rel32`, `gs:[0]` access, `mov [rcx], …`). Section selectors `.text`, `PAGE`, `PAGEKD` are Windows kernel-module section names. This is consistent with a **kernel code scanner / function-pattern locator** (module/hook scanning or locating functions to hook), not a file-integrity checksum table. The high-entropy bytes between groups are random/encrypted-looking and not decoded.

### 8.2 Other data tables / pointers

- `.rdata` VA-pointer tables (relocated qwords): `0x300098` (2 × `.text` codec fns `0x291B20`, `0x2921C0`), `0x3000C0` (12 × `.text` fns `0x293940…0x299240`), `0x300598` (21 × `.text` fns `0x2A33D0…0x2A40D0`), `0x3250E0` (30 Wintrust name/GUID strings), `0x325910–0x326608` (416 pointers into `.data` BSS), `0x32A090` (256-entry pointer table), `0x33A1A8…` (pointer+`0xffffffff` record tables).
- `.data` raw (`0x359000–0x35B200`) contains the **Oodle/NewLZ codec configuration tables**: pointers to codec/level name strings at `0x359020–0x359128`, function pointers at `0x3591A0–0x3591C8` (`0x2912D0`, `0x2912E0`, `0x2912F0`, `0x291300`), small-int config structs at `0x359200+`, and an ASCII byte table `00010203...` at `0x359290`.
- `.rdata` tail `0x351000–0x3584E8` is mostly zero-padded tables; not decoded.

### 8.3 Embedded EOSSDK / module binaries / configuration?

**No embedded EOSSDK or anti-cheat module binaries were found.**

- Only one MZ/PE header exists: the file's own header at offset 0.
- No ZIP (`PK\x03\x04`), 7z, XZ, Zstd, CAB, RAR, SQLite, or .NET (`BSJB`) structures; single "gzip"/"upx" byte hits are random code fragments, not headers.
- `.rsrc` contains only version info; no manifest or binary resources.
- No `EOSSDK`, `EOS_`, `EpicOnline`, `start_protected`, `BattlEye`, `anticheat`, `Bootstrap`, `EasyAntiCheat_EOS.exe` strings.
- The only "configuration-like" data is the **51-record section-pattern store** (§8.1), the Oodle/NewLZ codec tables, and generic pointer/model tables.
- **Inference (not proof of embedded content):** presence of the full Oodle/NewLZ decompression engine, NewLZ chunk loggers, and small message/marshalling helper functions (error codes `0x90005`/`0x90006` at `.text` `0x1000`) suggests the driver can receive and decompress compressed module/config frames from its user-mode service at runtime; no compressed module payload was found embedded in this file.

---

## 9. Driver architecture and anti-cheat / scan indicators

### 9.1 Minifilter

- Only import is `FLTMGR.SYS!FltRegisterFilter`; import thunk at `0x2AC5C0` jumps through IAT `0x34FA88`.
- This is the hallmark of a **file-system minifilter** registration (Filter Manager). The `FLT_REGISTRATION` structure and any callbacks are not statically identifiable (likely built at runtime/inside obfuscated code). No direct `FltStartFiltering`/`FltCreateCommunicationPort` strings exist (resolved dynamically if used).
- No direct cross-reference to the `0x2AC5C0` thunk was found by plain `E8`/RIP-relative scan; call site is reached through the obfuscated section-6 dispatch or indirectly.

### 9.2 Observed anti-cheat / check-related behavior indicators

| Area | Evidence in binary | Assessment |
|---|---|---|
| Minifilter / file-system monitoring | `FLTMGR.SYS!FltRegisterFilter` import (only import); `\??\` path prefix; `.ocx/.sys/.dll` extension strings | **Confirmed** filter registration; likely file/image activity monitoring |
| Kernel / hypervisor integrity | `\SystemRoot\System32\ntoskrnl.exe`, `securekernel.exe`, `hvix64.exe`, `hvax64.exe` (hard-coded full image paths) | Likely checks on core kernel / VBS / Hyper-V images (anti-patch / anti-VM / integrity); exact use not statically traced |
| Hardware / disk fingerprinting (HWID / anti-VM / DMA environment) | Function `0xA8E56` (6,819 B) referencing `MBR:%08x`, `:lun=%llx`, `Part:%u`, `CD:%u`, `%u.%u.%u.%u`, MAC-style `%02x:%02x:...`, 16-byte hex GUID format `%02x%02x:...`, `%016llx-%016llx` | Strong indicator of volume/MBR/CD-ROM/MAC/SMBIOS-UUID collection for HWID or anti-VM checks |
| Authenticode / Wintrust / certificate policy | Wintrust policy provider names (`Softpub*`, `WintrustCertificateTrust`, `CertCheck`, driver policies `DriverInitializePolicy`/`DriverFinalPolicy`/`DriverCleanupPolicy`), root store names (`ROOT`, `AuthRoot`, `TrustedAppRoot`, `FlightRoot`), `SystemCertificates` registry path, `WINTRUST_ACTION_*` GUIDs, `.sys/.dll/.ocx` strings | Likely **driver/module signature verification** or trust-policy checks for loaded modules; code at `0x17201C`, `0x172591` |
| Kernel code pattern scanning | 51 masked signature records tagged `.text`/`PAGE`/`PAGEKD` in `.rdata` (§8.1) | Likely **scan rules for kernel modules/code sections** (locate functions / detect hooks or modifications); exact targets unresolved |
| TPM / platform event-log parsing | ASCII literal `Spec ID Event03` (`0x3339C0`) inside `.rdata` data | Possible TPM 2.0 event-log parsing for virtualization/firmware checks; no xref recovered, low confidence on use |
| Compressed module transport / unpacking | Full Oodle/NewLZ decompressor code strings + logs + codec tables; small stream/marshal helpers at `.text` `0x1000` returning `0x90005`/`0x90006` | Likely handles compressed frames/modules from service; no embedded module payloads |
| Process-notify / image-notify / Ob callbacks / ETW | **Zero occurrences** of `PsSetCreateProcessNotifyRoutine`, `PsSetLoadImageNotifyRoutine`, `ObRegisterCallbacks`, `EtwRegister`, `FltCreateCommunicationPort`, `FltStartFiltering` in ASCII or UTF-16; no `\Device`/`\DosDevices`/`SymbolicLink`/`IRP_MJ_`/`IOCTL` strings | **Not statically observable**; may be resolved dynamically/hash-based or absent. No direct evidence to confirm these mechanisms |

### 9.3 Device names / symlinks / IOCTL dispatch

- **No device name, `\Device\...`, `\DosDevices\...`, symbolic link, named-pipe, or `\Registry\Machine\...\Services\...` literal exists in the file.** Only the generic `\??\` prefix, the `\??\UNC\\\.\\\?\` path-normalization edge-case, `\Dos` fragments, and `\EasyAntiCheat_EOS\`.
- **No IOCTL codes or IRP major-function dispatch table are statically recoverable.** No `IRP_MJ_*`, `IOCTL`, `METHOD_BUFFERED`, or `IoCreateDevice` strings. If this is a minifilter-only driver, user-mode communication would be via Filter Manager communication port / message callbacks whose names and dispatch are built at runtime in the obfuscated code. No such port name literal found.
- **Pool tags:** no plaintext 4-char pool-tag strings were found (expected pool allocation APIs such as `ExAllocatePool2` are not in the import table and names are absent). Unable to recover pool tags statically from this build; would need dynamic analysis or devirtualization of the allocator wrapper.

---

## 10. Major functions / code regions

### 10.1 Entry and runtime/VM infrastructure

| RVA | Size | Role / evidence |
|---|---|---|
| `0x2AC5F8–0x2AC624` | 44 B | `DriverEntry` (`.pdata` unwind `0x350958`); calls cookie check then `0xE36A2` |
| `0x2AC5C0–0x2AC5C6` | 6 B | `jmp qword ptr [IAT FltRegisterFilter]` import thunk (not in `.pdata`) |
| `0x2AC5C8–0x2AC5F7` | 48 B | `__security_check_cookie` using cookie at `0x359190`, default `0x2B992DDFA232`, `int 0x29` fail path |
| `0xE36A2` | 5 B | `jmp 0x45A76C` (DriverEntry's real init target; gap, no `.pdata`) |
| `0x45A76C` | — | VM/obfuscated entry: saves context via `0x3B8000`, writes context constant, jumps into computed chain at `0x1B9D20F` |
| `0x3B8000–0x3B8110` | 0x110 B | Context-save stub: saves GPRs/XMM/flags into 0x1C0 frame, sets `r12=ctx`, returns to caller; **9,440 calls** from section 6 |
| `0x3B812E–…` | — | Context-restore stub; **9,787 calls** from section 6 |
| `0x3B8253`, `0x3B837E` | — | Additional VM/context stubs; **3,172** and **3,537 calls** from section 6 |
| `0x2ABF90`, `0x2ABFE0`, `0x2AC000` | small | CFG guard target/check/dispatch helpers; `0x34F9F0`/`0x34F9F8` point at `0x2ABF90`/`0x2ABFE0` |

### 10.2 Largest `.text` functions (from `.pdata`)

| RVA–end | Size | Notes |
|---|---|---|
| `0x237BAF–0x23D4EA` | 22,843 B | largest; prologue then heavy opaque arithmetic |
| `0x10CD3B–0x111B97` | 20,060 B | obfuscated heavy function |
| `0x106CC8–0x10AFD2` | 17,162 B | |
| `0x12856C–0x12C783` | 16,919 B | |
| `0x69ACC–0x6D71C` | 15,440 B | |
| `0x78184–0x7BCA4` | 15,136 B | |
| `0x1A40B4–0x1A7873` | 14,271 B | |
| `0x17260C–0x175D18` | 14,092 B | adjacent to Wintrust helpers |
| `0x74BD8–0x78184` | 13,740 B | |
| `0x22C345–0x22F2FD` | 12,216 B | |
| `0x232BAD–0x235B53` | 12,198 B | |
| `0x19E561–0x1A1446` | 12,005 B | |

`.pdata` totals: **5,598 functions** — 1,530 begin in `.text`, 4,068 begin in section 6 (`0x3B86A8–0x4D53E7`, all ≤0x6C bytes). Sum of listed function sizes `0x195D41` (~1.66 MB), so most of `.text` and section 6 is leaf/unwind-less code.

Most-called `.text` targets from direct `E8` calls (all sections): `0x291320` (54), `0x291340` (54), `0x1090` (41), `0x10E0` (37), `0x1190` (28), `0x1140` (27), `0xBD49C` (22), `0x2A3220` (22), `0x28FA4C` (17), `0x6100` (16), `0x55D0` (13), `0x5880` (12).

### 10.3 Functionally identified routines (via string xrefs)

| RVA range | Size | Evidence / probable role |
|---|---|---|
| `0x1000–…` | small | Stream/message helpers in `.text` start; returns `0x90005`/`0x90006` error codes (null/truncation) |
| `0xA8E56–0xAA8F9` | 6,819 B | Disk/volume/MBR/CD/MAC/UUID formatter: xrefs to HWID format strings listed in §7.2 |
| `0x17201C–0x1722B2` | 662 B | Wintrust root-store policy helper: xrefs to `FlightRoot`, `TrustedAppRoot`, `AuthRoot`, `ROOT` |
| `0x172591–0x17260C` | 123 B | Certificate-store registry query helper: xref to `%s\SOFTWARE\Microsoft\SystemCertificates\%s\Certificates\` |
| `0xD10FD–0xD249C` | 5,023 B | Path/registry helper: xref at `0xD15A8` to `\EasyAntiCheat_EOS\` |
| `0x291B20`, `0x2921C0` | — | Function-pointer entries in `.rdata` table `0x300098` |
| `0x2930A0–0x293867` | 1,991 B | NewLZ chunk logger/utility: xref to `newlz chunk type …` at `0x2930F2` |
| `0x29A5E0–0x29B012` | 2,610 B | `newlzhc` chunk logger: xref at `0x29A63C` |
| `0x2A07E0–0x2A0EB2` | 1,746 B | `newlzf` chunk logger: xref at `0x2A0832` |
| `0x2A5AE0–0x2A6CB7` | 4,567 B | identity/multiarray logger: xrefs at `0x2A5BB3`, `0x2A5BCF` |
| `0x2912D0`, `0x2912E0`, `0x2912F0`, `0x291300` | — | `.data` `0x3591A0–0x3591C8` codec function pointers |

Oodle/NewLZ decompression engine occupies much of `.text` around `0x28A000–0x2A7000` with tables in `.data` `0x359000–0x35A200` and `.rdata` `0x300098–0x300638`, `0x32A090`.

---

## 11. Certificates (Authenticode)

### 11.1 WIN_CERTIFICATE / PKCS#7

- File offset `0x2DDDC00`, `dwLength=0x5298` (21,144), revision `0x0200`, type `0x0002`
- PKCS#7 `SignedData` DER length `0x5290`, SHA-256 `35f43176e10c667501f2a9f3ca4aa9ad3dc2061953ffe1ea120d078d3f41f578`
- `SpcIndirectDataContent` OID `1.3.6.1.4.1.311.2.1.4` at pkcs7 offset `0x2D`; **SHA-256 Authenticode digest `c910a2c2130e214dbcb89ba19bc380109fd3dfcff1e17c95b05177dfabea6b01`**
- Independently computed Authenticode SHA-256 (excluding checksum field, security directory entry and certificate table) = **`c910a2c2130e214dbcb89ba19bc380109fd3dfcff1e17c95b05177dfabea6b01` — matches**
- Signing-time attribute OID `1.2.840.113549.1.9.5` at pkcs7 offset `0x26E8`: **`2026-12-09 09:50:51 UTC`**
- Embedded PKCS#7 certs: 2 (leaf + issuing CA)

### 11.2 Signer certificate

| Field | Value |
|---|---|
| Subject | `CN=Epic Games Inc., O=Epic Games Inc., L=Cary, S=North Carolina, C=US, SERIALNUMBER=D03752763, 2.5.4.15=Private Organization, 1.3.6.1.4.1.311.60.2.1.2=Maryland, 1.3.6.1.4.1.311.60.2.1.3=US` |
| Issuer | `CN=DigiCert Trusted G4 Code Signing RSA4096 SHA384 2021 CA1, O="DigiCert, Inc.", C=US` |
| Serial | `098C9339B51A60B6D52F36B70B5FAAA7` (`0x098c9339b51a60b6d52f36b70b5faaa7`) |
| Validity | 2026-02-02 00:00:00 UTC → 2029-02-01 23:59:59 UTC |
| Public key | RSA 4096 |
| Signature algorithm | `sha256WithRSAEncryption` (1.2.840.113549.1.1.11) |
| SHA-1 thumbprint | `3CD980E3BACD8FB6FB3F532AFF62753FB7DE47A8` |
| SHA-256 fingerprint | `62DB4DB551211D6BE39734365DB1735697B995CB663BB48429A69129800673CC` |
| Extensions | BasicConstraints CA=false; KeyUsage digitalSignature; EKU codeSigning; AIA OCSP `http://ocsp.digicert.com`; CRL `http://crl3.digicert.com/DigiCertTrustedG4CodeSigningRSA4096SHA3842021CA1.crl`; policy `2.23.140.1.3` |

### 11.3 Issuing CA certificate (embedded)

| Field | Value |
|---|---|
| Subject | `CN=DigiCert Trusted G4 Code Signing RSA4096 SHA384 2021 CA1, O="DigiCert, Inc.", C=US` |
| Issuer | `CN=DigiCert Trusted Root G4, OU=www.digicert.com, O=DigiCert Inc, C=US` |
| Serial | `08AD40B260D29C4C9F5ECDA9BD93AED9` |
| Validity | 2021-04-29 00:00:00 UTC → 2036-04-28 23:59:59 UTC |
| Public key | RSA 4096 |
| Signature algorithm | `sha384WithRSAEncryption` (1.2.840.113549.1.1.12) |
| SHA-1 thumbprint | `7B0F360B775F76C94A12CA48445AA2D2A875701C` |
| SHA-256 fingerprint | `46011EDE1C147EB2BC731A539B7C047B7EE93E48B9D3C3BA710CE132BBDFAC6B` |
| Constraints | CA=true, pathlen=0; KeyUsage keyCertSign/crlSign; EKU codeSigning; AIA/CRL DigiCert URLs |

### 11.4 Timestamp

- Signing time attribute: `2026-12-09 09:50:51 UTC`
- **TimeStamperCertificate** (from `Get-AuthenticodeSignature`; nested in signature, not returned by simple PKCS#7 cert list):
  - Subject: `CN=DigiCert SHA256 RSA4096 Timestamp Responder 2026 1, O="DigiCert, Inc.", C=US`
  - Issuer: `CN=DigiCert Trusted G4 TimeStamping RSA4096 SHA256 2025 CA1, O="DigiCert, Inc.", C=US`
  - Serial: `084FDC334F7E454EDBC30F8FF9921835`
  - Validity: 2026-05-08 → 2037-05-11
  - SHA-1 thumbprint: `51D9ABDA034973D84F4266ACA48248E6B369C439`
- `Get-AuthenticodeSignature` Status: **Valid**; SignatureType Authenticode; `IsOSBinary=False`.

---

## 12. Gaps / unverified (static limits)

- Section 6 (~44.47 MB) and parts of `.text` are custom-obfuscated/virtualized; no full devirtualization was performed. API resolution mechanism, IOCTL/communication-port dispatch, callback registrations, pool tags, and exact scan-store consumers are not statically recovered.
- No direct code xrefs were found for several literals (`Spec ID Event03`, `ntoskrnl.exe` paths, `Kraken` list, `Core.pdb`), likely because they are reached via pointer tables, relative offsets, or obfuscated computations.
- The 51-record pattern store was parsed from bytes heuristically; some additional records/groups may be hidden in non-matching/adjacent formats (56 loose candidates parsed initially; 51 strict records in 32 groups).
- No live-system or dynamic checks were performed; EAC service/files were not touched.
