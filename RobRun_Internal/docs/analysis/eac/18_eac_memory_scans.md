# 18 — EAC EOS memory-scan surface vs. current manual-map + vtable footprint

**Date:** 2026-12-16
**Mode:** Read-only static analysis. No EAC or game files were modified; no live EAC session or live process dump was used.
**Targets analysed:**

| Key | File | Arch | Size | SHA-256 | PE facts |
|---|---|---|---|---|---|---|
| `sys` | `C:\Program Files (x86)\EasyAntiCheat_EOS\EasyAntiCheat_EOS.sys` | x64 PE32+ kernel driver | 48,115,352 | `5f74245c66de71f63c62048b0d9eb619a83ab2de1bad59b37886deb4845f5d9f` | ImageBase `0x140000000`, SizeOfImage `0x2e32000`, EP RVA `0x2ac5f8`, TimeDateStamp `0x6b1923e5`, version 3.2.0 |
| `exe` | `C:\Program Files (x86)\EasyAntiCheat_EOS\EasyAntiCheat_EOS.exe` | x86 PE32 service / setup | 1,043,896 | `8f4a4434f796c183b11cdfa281db4d1bc44e09f0ad9cd22db917cfdc485458bf` | ImageBase `0x400000`, SizeOfImage `0x103000`, EP RVA `0x83770`, TimeDateStamp `0x6b03d856`, version 1.6.0 |
| `sdk` | `C:\Program Files (x86)\Steam\steamapps\common\Rob Run\ROB RUN_Data\Plugins\x86_64\EOSSDK-Win64-Shipping.dll` | x64 PE32+ user DLL | 19,921,848 | `f947866b3a728912c2f7a50894b239a8f0944836aed4dd0e24e270e72a6946da` | ImageBase `0x180000000`, SizeOfImage `0x13b0000`, EP RVA `0xf2ba40`, TimeDateStamp `0x6aea7e7f`, 685 exports |

**Out-of-scope but relevant:** `%APPDATA%\EasyAntiCheat\7bac88ee604f45689f68596156b03a67\ad3b9ef1c6fb44d1b5339d9dbb2033e9\easyanticheat_x64.eac` is 37,092,280 bytes and is not a plaintext PE (starts `a7 d5 7e 0a 0d 0f 12 ...`, high entropy, zero `PE\0\0` hits, zero `EasyAntiCheat`/`ntdll`/`VirtualQuery` strings). The log shows the EAC bootstrapper loading that module into the game. This is almost certainly the actual user-mode scan agent discussed in `13_public_research.md` (publicly `b.dll` / `EasyAntiCheat_EOS.dll`).

**Tooling:** `pefile`, `capstone`, Python 3.12; PE headers, section entropy, imports/exports, relocation distribution, `.pdata` function census, ASCII/UTF-16 string extraction, and RIP-relative/immediate xref disassembly. Cross-checked against `10_kernel_driver_audit.md` (our footprint) and `13_public_research.md` (public EAC scanner evidence).

---

## 0. Bottom line

1. **None of the three user-facing files contains a readable game-memory scanner.**
   - `EOSSDK-Win64-Shipping.dll` is an API surface and message-protection transport (`EOS_AntiCheatClient_*`); it has no `ReadProcessMemory`/`WriteProcessMemory`/`VirtualQueryEx`/`NtQueryVirtualMemory` imports or strings.
   - `EasyAntiCheat_EOS.exe` is the setup utility / service host. It enumerates processes, resolves `NtQuerySystemInformation`/`NtQueryObject`, creates a `dbgeng.dll` debug client, verifies driver/signing/TPM state and talks to the service/network. It does not read game process memory.
   - `EasyAntiCheat_EOS.sys` is the only candidate inside the three files, and it is the real kernel component: a **minifilter** (`FLTMGR.SYS!FltRegisterFilter` is its only static import) with **VMProtect-style virtualization** of the entire driver. Its plaintext strings contain no scan API names and only limited non-virtualized data.
2. **The actual memory scanner is most likely the separately loaded EAC module (the encrypted `easyanticheat_x64.eac`, public name `b.dll`) plus the protected kernel driver.** Report 13 records the public byte-level evidence for that module (private manual map, direct syscalls, `MEM_HASH_SCAN` VM chains, thread/stack checks, system-DLL baselines).
3. **Our footprint does not survive a generic private-executable VAD scan or a vtable/pointer provenance check.** Three private executable regions are left in the game process (the biggest is `rr_mapper.dll` mapped as a whole-image `PAGE_EXECUTE_READWRITE` allocation), and the swapchain Present vtable slot plus heap IL2CPP class-vtable slots point into the unbacked private image. Those are the two highest-ranked tests below.
4. **The things our protected launch deliberately closed are genuinely clean under those tests:** zero cheat-owned threads, zero `.text` writes, zero inline hooks, zero IAT hooks, zero `MethodInfo::methodPointer` writes, no PEB loader entry, and zeroed PE headers. Tests for those do not catch the current footprint.
5. **Local exact RVAs of EAC's scan loops are not recoverable statically.** The driver's code is virtualized; the RVAs below are the verified anchors (entry, VM entry, import thunk, section boundaries, plaintext string data). No claim is made that an API name appears at a readable xref unless listed.

---

## 1. `EasyAntiCheat_EOS.sys` — protected kernel driver (only scanner candidate)

### 1.1 PE layout (RVAs; add `0x140000000` for VA)

| Section | RVA | VirtualSize | Raw pointer | Raw size | Characteristics | Entropy |
|---|---:|---:|---:|---:|---|---:|
| `.text` | `0x1000` | `0x2ab624` | `0x400` | `0x2ab800` | `RX` (`0x68000020`) | 6.721 |
| `.rdata` | `0x2ad000` | `0xab4e8` | `0x2abc00` | `0xab600` | `R` (`0x48000040`) | 6.087 |
| `.data` | `0x359000` | `0x50dc0` | `0x357200` | `0x2200` | `RW` (`0xc8000040`) | 3.364 |
| unnamed #1 | `0x3aa000` | `0x80a0` | `0x359400` | `0x8200` | `R` | 0.000 (zero page) |
| `.rsrc` | `0x3b3000` | `0x330` | `0x361600` | `0x400` | `R` | 2.75 |
| `.reloc` | `0x3b4000` | `0x33a4` | `0x361a00` | `0x3400` | `R` | 5.441 |
| **unnamed #2** | **`0x3b8000`** | **`0x2a69000`** | `0x364e00` | `0x2a68600` | `RX` (`0x68000020`) | 6.655 |
| `.pdata` | `0x2e21000` | `0x11000` | `0x2dcd400` | `0x10800` | `R` | 6.567 |

- SizeOfImage `0x2e32000`; image is ~46 MB.
- The unnamed section at `0x3b8000` is 44.4 MB (`0x2a69000`). Entropy is ~5.9–6.0 in its first 18 × 64 KB chunks, then jumps to ~6.6 for the remaining ~41 MB. That boundary matches the `.pdata` handler range: it is **VM handler code followed by VM bytecode/data**.

### 1.2 Imports, entry, and virtualization

- **Only static import:** `FLTMGR.SYS!FltRegisterFilter`
  - Import name string RVA `0x34fa9a`; DLL name `FLTMGR.SYS` RVA `0x34faac`.
  - IAT slot RVA `0x34fa88` (VA `0x14034fa88`).
  - Thunk at RVA `0x2ac5c0`: `jmp qword ptr [rip + 0xa34c2]` → resolves exactly to the IAT slot at `0x34fa88`.
  - No delay imports, no other imports.
- **DriverEntry RVA `0x2ac5f8`:**
  - `mov [rsp+8], rbx; push rdi; sub rsp, 0x20; mov rbx, rdx; mov rdi, rcx; call 0x2ac5c8` (security-cookie initializer)
  - `mov rdx, rbx; mov rcx, rdi; call 0xe36a2`
  - `0xe36a2` is `jmp 0x45a76c`.
- **At RVA `0x45a76c` (inside the unnamed section):**
  - `lea rsp, [rsp - 0x1c0]`
  - `call 0x3b8000` (VM entry in the unnamed section)
  - `movabs rax, 0x2acc4c67e271d30e; mov [r12], rax`
  - `and rsp, -16; sub rsp, 8; jmp 0x1b9d20f` (VM bytecode)
- **Relocations:** 6,372 in `.rdata` + 96 in `.data`; none in `.text` or the VM section. The VM section is position-independent handler/bytecode code.
- **`.pdata` census:** 5,598 runtime functions = **1,530 in `.text`** (`0x1270`…`0x2ac624`) + **4,068 VM-handler functions in the unnamed section** (`0x3b86a8`…`0x4d53e7`, sizes 34–108 bytes, all operating on a VM context in `r12`). The tail from `0x4d53e7` to `0x2e21000` is not in `.pdata` — VM bytecode/encrypted data.
- **Meaning:** DriverEntry and the driver body are virtualized/mutated. No static xrefs to memory-scanning APIs exist as plain names. Any ntoskrnl API used by the driver must be resolved dynamically inside the VM/protected code; the binary deliberately exposes only `FltRegisterFilter`.

### 1.3 Verified plaintext data in the driver (RVAs)

A full ASCII + UTF-16 scan across `.rdata`/`.data`/resource regions found almost no real strings. The meaningful ones are:

| RVA | String | Relevance |
|---:|---|---|
| `0x34ebcd` / `0x34ebd2` / `0x34ebd7` | `.ocx`, `.sys`, `.dll` | Module/extension filter list |
| `0x34ebdc` | `\SystemRoot\System32\ntoskrnl.exe` | Kernel image path — system-module integrity / validation |
| `0x34ebfe` | `\SystemRoot\System32\securekernel.exe` | VBS / Secure Kernel image |
| `0x34ec24` | `\SystemRoot\System32\hvix64.exe` | Intel hypervisor image (Hyper-V / VBS) |
| `0x34ec44` | `\SystemRoot\System32\hvax64.exe` | AMD hypervisor image |
| `0x34eca8` / `0x34ecd0` / `0x34ecf4` | `DriverCleanupPolicy`, `DriverFinalPolicy`, `DriverInitializePolicy` | Driver policy-related identifiers (UTF-16) |
| `0x34ee68` … `0x34efde` | `WintrustCertificateTrust`, `SoftpubCheckCert`, `FlightRoot`, `TrustedAppRoot`, `AuthRoot`, `SoftpubCleanup`, `Initialization`, `CertCheck`, `SoftpubInitialize`, `Certificate`, `SoftpubLoadSignature`, `SoftpubLoadMessage`, `SoftpubAuthenticode` | Authenticode / trust-chain policy strings |
| `0x34ed22` … `0x34ee50` | `%016llx-%016llx`, `:lun=%llx`, `MBR:%08x`, MAC/Part/CD/IP format strings | HWID / storage / network identity collection |
| `0x34f75c` … `0x34f8f0` | Oodle chunk names: `Fast`, `Kraken`, `Selkie`, `Hydra`, `LZHLW`, `LZBLW`, `LZNIB`, `BitKnit`, `Leviathan`, `Mermaid`, `Optimal*`, `HyperFast*` | Statically linked Oodle decompressor strings (embedded compressed data / helpers) |
| `0x34f9c8` / `0x34f9e0` | `RSDS` / `Core.pdb` | Debug directory / PDB name of the protected "Core" |
| `0x34fa9a` / `0x34faac` | `FltRegisterFilter` / `FLTMGR.SYS` | Only import name-table strings |

**Zero plaintext hits** (case-insensitive ASCII and UTF-16) for: `NtQueryVirtualMemory`, `ZwQueryVirtualMemory`, `QueryVirtualMemory`, `VirtualQueryEx`, `ReadProcessMemory`, `NtReadVirtualMemory`, `MmCopyVirtualMemory`, `KeStackAttachProcess`, `NtQueryInformationProcess`, `NtQueryInformationThread`, `RtlLookupFunctionEntry`, `RtlVirtualUnwind`, `PsSetLoadImageNotifyRoutine`, `PsSetCreateThreadNotifyRoutine`, `ObRegisterCallbacks`, `PAGE_GUARD`, `PAGE_NOACCESS`. (`PEB`, `Crc`, `PAGEKD` appear only inside opaque code/data bytes, not as strings.)

**What the local binary supports directly:**
- A registered filesystem minifilter (`FltRegisterFilter`) — file/image-load visibility and filtering.
- A system-module/kernel-integrity component referencing baseline OS module paths (ntoskrnl, securekernel, hypervisors) and Authenticode policy strings.
- HWID/identity collection strings.
- A protected core whose API calls and scanning routines cannot be named from strings or imports.

**What is inferred, not directly readable:** the scanning body. It cannot be devirtualized in the scope of this pass; exact IOCTL handlers / API call RVAs for private-memory scanning, stack walking or vtable checks are not present as readable artifacts. Detection expectations must come from (a) what our footprint leaves behind and (b) the public scanner corpus in `13_public_research.md`.

---

## 2. `EasyAntiCheat_EOS.exe` — setup / service host (not a game-memory scanner)

- x86 PE32, PDB name `EasyAntiCheat_EOS_Setup.pdb`, registered as `EasyAntiCheat_EOS` service (DEMAND_START, LocalSystem). It is both setup utility and service binary.
- **Relevant direct imports (KERNEL32):** `OpenProcess`, `K32EnumProcesses`, `K32GetModuleFileNameExW`, `K32GetProcessImageFileNameW`, `TerminateProcess`, `TerminateThread`, `VirtualProtect`, `DuplicateHandle`, `IsDebuggerPresent`, `CreateThread`, `CreateToolhelp32Snapshot`, `Process32FirstW`/`Process32NextW` (plus general CRT/file/crypto imports). From ADVAPI32: service control, registry, `Crypt*`, token APIs. From `tbs.dll`: TPM context/command APIs (`Tbsi_Context_Create`, `Tbsip_Submit_Command`, etc.).
- **Absent:** `ReadProcessMemory`, `WriteProcessMemory`, `VirtualQueryEx`, `NtQueryVirtualMemory` (neither imports nor strings). This process does not scan target virtual memory.

Verified dynamic code paths:

| RVA (exe) | What it does |
|---:|---|
| `0x31f34`–`0x31f70` | Resolves `ntdll.dll` via `GetModuleHandleW` (wide string RVA `0xbd568`), then `GetProcAddress("NtQuerySystemInformation")` (string RVA `0xbbda5`) and `GetProcAddress("NtQueryObject")` (string RVA `0xbbc8b`); then calls `QueryDosDeviceW` and walks system/object information (handle/object namespace probing, likely debug/arbitrary-handle detection). |
| `0x9920` | Loads `dbgeng.dll` (wide string RVA `0xbd57c`), resolves `DebugCreate` (string RVA `0xbbeae`), loads `ole32.dll` (wide RVA `0xbd5aa`), resolves `CoInitializeEx`/`CoUninitialize`. A debug-engine client probe (anti-debug / debug-object detection path). |
| String RVA `0xbdcaa` | `'%s' (pid: %i) is preventing EAC from starting` — used with `K32EnumProcesses` / module-path calls to find and act on conflicting/blacklisted user processes (launcher hygiene, not game-memory scanning). |
| `WinVerifyTrust` (ASCII RVA `0xbae22`) + CRYPT32 imports | Driver / service Authenticode verification. TPM attestation goes through `tbs.dll`. |

**Conclusion:** user-mode service/setup work only: process enumeration, debug-engine probe, service/cert/TPM checks, networking. It is not the source of game-process memory scanning.

---

## 3. `EOSSDK-Win64-Shipping.dll` — anti-cheat API surface only

- 685 exports. **27 `EOS_AntiCheatClient_*` exports** (e.g. `EOS_AntiCheatClient_BeginSession` RVA `0x691220`, `EndSession` `0x691290`, `PollStatus` `0x691300`, `GetSystemConfig` `0x691370`, `GetSystemRequirementStatus` `0x6914c0`, `AddExternalIntegrityCatalog` `0x691620`, `ProtectMessage` `0x691770`, `UnprotectMessage` `0x6917f0`, `ReceiveMessageFromServer` `0x691690`), plus `EOS_AntiCheatServer_*` and `EOS_Platform_GetAntiCheatClientInterface` (`0x69b070`). These are API wrappers / session and message plumbing.
- Strings: `EOS_USE_ANTICHEATCLIENTNULL` RVA `0x103aa98`; UTF-16 `EasyAntiCheat` RVA `0x103dd98` (persistent-settings namespace); `FAntiCheatClientNull` / `FAntiCheatClient` class name strings. No EAC device name, driver path, or `EasyAntiCheat_EOS.dll` string is present.
- **Imports/strings absent:** `ReadProcessMemory`, `WriteProcessMemory`, `VirtualQueryEx`, `NtQueryVirtualMemory` all absent (0 hits).
- `VirtualQuery` and `RtlVirtualUnwind` appear only as KERNEL32 import names (hint/name table RVAs `0x120162c` and `0x120147c`) and are used by EOS's own memory/crash/stack helpers (e.g. `VirtualQuery` call site `0x180f2a4fe`; multiple `RtlVirtualUnwind` call sites around `0x18030bfbd`–`0x180329ad6`). They are generic EOS runtime usage, not anti-cheat scanning.
- It imports only `VirtualAlloc`/`VirtualProtect`/`VirtualFree` for ordinary SDK runtime needs, plus thread/process APIs for its own networking and crash handling.

**Conclusion:** EOSSDK exposes the anti-cheat client API and protects messages/session state. It does not scan process memory. The scanning body is the EAC module loaded by the bootstrapper (encrypted `.eac` / public `b.dll`) and/or the protected kernel driver.

---

## 4. What our current footprint actually leaves in `ROB RUN.exe`

Per `10_kernel_driver_audit.md` and source inspection:

| Artifact | Address / size | Protection / visibility | Source |
|---|---|---|---|
| `rr_mapper.dll` manual-mapped image | Preferred `0x180000000`, SizeOfImage `0x1e000`; `.text` RVA `0x1000`, VS `0xdac0` | Allocated via `WM_IO_ALLOC_AT` with **`PAGE_EXECUTE_READWRITE`**, whole image stays RWX; first page (`0x1000`) zeroed after mapping; `MEM_PRIVATE`, not in PEB Ldr | `kernel_inject.cpp:652`, `rr_mapper.c:397`, header `rr_mapper.dll` |
| `RobRunInternal.dll` manual-mapped image | SizeOfImage `0x242000`; `.text` RVA `0x1000`/VS `0x6aeca` (RX), `.rdata` `0x6c000` (R), `.data` `0x10a000` (RW), `.pdata` `0x23a000` (R), `.fptable` `0x23f000` (RW), `.rsrc` `0x240000`, `.reloc` `0x241000` (R) | Allocated by `VirtualAlloc(preferred 0x180000000 …)` (fallback base because mapper already occupies `0x180000000`) → sections mapped → reloc/IAT → TLS → header zeroed → per-section protections applied. Header page `0x1000` zeroed + R; import/export name strings zeroed; raw blob zeroed. `MEM_PRIVATE`, not in PEB Ldr | `rr_mapper.c:321-511`, `il2cpp` |
| Temporary Present stub page | 0x1000 bytes | Initially RW, then RX; holds 68-byte stub `sub rsp,0x58; save rcx/rdx/r8; mov rcx,handoff; mov rax,MapAndInit; call rax; restore; mov rax,realPresent; jmp rax` (absolute pointers to rr_mapper entry and original Present). After final slot patch the page is **orphaned** (unreferenced) but remains mapped RX private | `kernel_inject.cpp:914-943, 1139, 1234-1251` |
| Status page / handoff+path / raw blob / TLS | status 0x1000 RW; handoff+path RW (wide `RobRunInternal.dll` path + ASCII `RobRunInternalInit`); raw internal blob RW (zeroed after map); TLS block RW (`VirtualAlloc`, selected 64-bit TEB TLS slot at `TEB+0x1480`) | All `MEM_PRIVATE`, none in PEB Ldr | `kernel_inject.cpp:763-780, 1084-1102`; `rr_mapper.c:227-288` |
| DXGI Present vtable slot | `dxgi.dll` `IDXGISwapChain` vtable slot 8 (`Present`, vtable+`0x40`) | Overwritten from original `dxgi!Present` to `RobRunInternal!PresentDetour` via `WM_IO_WRITE_PHYS` physical-page write (no `ZwProtectVirtualMemory`, so no PTE protection flip). Slot 13 `ResizeBuffers` untouched by default (`SC_PATCH_RESIZE` gate only) | `kernel_inject.cpp:949-968, 1234-1244`; `wm_drv.c:342-363` |
| IL2CPP class vtable slots | Heap `Il2CppClass::vtable` (`VirtualInvokeData.methodPtr`) entries | `PatchClassInterfaceSlot` / `PatchClassVirtualSlot` rewrite selected heap vtable entries to detours in the mapped image. Active hooks: aim input (`LookInputUpdater.Update`), frame-sync (`BeginCameraRendering`), silent aim (`BattleInputUpdater.Update`), reveal (`RevealContainerModel.ContainsKey`/`get_RevealingCount`), weapon hooks; noclip’s ~20 interface hooks are lazy and only installed when noclip is enabled | `il2cpp.cpp:669-722`, feature files |
| Exception-handler tables | ntdll VEH list + process UnhandledExceptionFilter | `crash::BeginSession` in manual-map DllMain calls `Install()` → `AddVectoredExceptionHandler(0, &CrashVeh)` and `SetUnhandledExceptionFilter(&CrashFilter)`; `EnsureFaultGuard()` adds `GuardHandler` via `AddVectoredExceptionHandler(1, ...)`. All three pointers point into the mapped `RobRunInternal.dll` image | `crash_report.h:548-549`; `il2cpp.cpp:173-178`; `main.cpp:351` |
| Dynamic function table | ntdll dynamic function-table list | `RtlAddFunctionTable(image + exceptionRVA, count, imageBase)` registers the mapped image’s `.pdata` under a non-module base so SEH/unwind works | `rr_mapper.c:463-478` |
| Threads | — | No cheat-owned user threads in protected path: manual-map DllMain returns before `CreateThread`; Present/render thread maps the DLL and runs runtime ticks; hooked game methods execute on game threads | `main.cpp:415-432`, `main.cpp:483` (direct-launch path only) |
| Kernel side | `\Device\<BootId-derived 8hex>[1-9]`, orphan `\Driver\<8hex>` | WmPort driver mapped by `kd2.exe`; no PsLoadedModuleList entry (see report 10 §6); device object persists | `KernelDelivery/WmPort/wm_drv.c`, report 10 |

Footprint facts that **are not present** in protected mode:
- no inline `.text` hooks (`allowInlineFallbacks=false`, every `InstallInlineHook` call gated by `allowInlineFallbacks && !protectedLaunch` or `!preferDataHooksOnly`);
- no `MethodInfo::methodPointer` writes (`SetMethodPointer` returns `false` when `protectedLaunch`);
- no IAT hooks (`InstallIatHook` is unused);
- no `dxgi.dll` `.text` patch (only the vtable slot);
- no new user-mode threads;
- no PEB Ldr entry / unlinked entry (images simply never enter the loader list);
- no PE headers (`MZ`/`NT`) at the mapped image bases (first `0x1000` zeroed; raw blob zeroed);
- no `PAGE_GUARD`/`PAGE_NOACCESS` pages;
- (`SC_PATCH_RESIZE=1` is not set; do not set it — it adds a second modified DXGI vtable slot.)

---

## 5. Ranked tests that detect the current footprint

Ranking = how exposed our artifacts are to that test, weighted by how generic/cheap the test is and what local EAC evidence or public scanner evidence exists. “Confirmed locally” means a readable artifact in the three analysed files supports the test being present; “inferred/public” means the scanner body is VM-hidden locally but the test is documented in report 13 or is a standard capability of the EAC driver/scanner.

| # | Test | What it catches in our footprint | Evidence / confidence |
|---:|---|---|---|
| 1 | **Private executable memory / VAD walk** (`MEM_PRIVATE` + `PAGE_EXECUTE*`) | `rr_mapper` whole-image RWX at `0x1e000`; `RobRunInternal` private RX `.text` (`0x6aeca` bytes); orphan stub page RX `0x1000` | Very high; local `.sys` is VM-protected minifilter, no readable API names; report 13 §1.1–1.2 public scanner corpus |
| 2 | **Vtable / code-pointer provenance** (target must lie in an image-backed module) | `IDXGISwapChain` slot 8 → `RobRunInternal!PresentDetour`; heap `Il2CppClass` vtable entries → mapped image functions | Very high capability; local `.sys` VM-hidden; report 13 §2.1–2.3; ROB RUN empirical says Present slot patch survived (title-rule dependent) |
| 3 | **Live thread stack / RIP unwinding** while hooks execute | `PresentDetour` runs inside mapped RX image every frame on render thread; return addresses in mapped image; IL2CPP hooks when active | High likelihood; public thread/stack scanner evidence in report 13 §1; no local readable EAC stack-walk code |
| 4 | **In-memory image integrity / page hash vs clean baseline** (`dxgi.dll` vtable `.rdata` page) | `dxgi` vtable slot 8 contains mapped-image address instead of `dxgi!Present`; physical write bypassed protection flip but page content differs from disk | Medium-high capability; report 13 §2.1 lists `dxgi.dll`/`d3d11.dll`/`d3d12.dll` hash-scan targets; empirical survival in ROB RUN §2.2 |
| 5 | **Private RX page code/trampoline pattern scan** | orphan stub page code (`48 B9 imm64 48 B8 imm64 FF D0 … 48 B8 imm64 FF E0`, two absolute addresses); mapper/internal code pages | Medium; local `.sys` VM-hidden; subsumed by #1 if VAD walk runs |
| 6 | **Dynamic function table / unwind-metadata validation** (`RtlAddFunctionTable` base outside module list) | Registered `.pdata` for `RobRunInternal` under private image base | Medium-low; our artifact confirmed; no direct local EAC evidence |
| 7 | **VEH / UnhandledExceptionFilter pointer validation** | `CrashVeh`, `GuardHandler` in ntdll VEH list and `CrashFilter` in UEF slot all point into mapped image | Low-medium; our artifact confirmed (`crash_report.h:548-549`, `il2cpp.cpp:175`); generic EAC hardening possible |
| 8 | **RW private memory pointer/string sweep** (handoff, status, TLS, in-image strings/pointers) | status page holds `hookPresent`/`hookResize`; handoff holds hook pointers; path page holds `RobRunInternalInit` + path; TLS block; mapped image contains its own string literals/pointers | Low-medium; useful as secondary confirmation/backend signature; body VM-hidden |
| 9 | **Kernel device / orphan driver / unbacked kernel-image scan** (adjacent to user-memory scans) | WmPort device `\Device\<token>[1-9]` and orphan `\Driver\<8hex>`; manually mapped kernel image (0x8000) with toolkit imports | Medium as a kernel artifact; report 10 §6; outside the three user-facing files' explicit scope |
| 10 | **Protection-change / PTE telemetry on the DXGI vtable page** (conditional) | Current primary path `WM_IO_WRITE_PHYS` avoids it; **fallback** `PatchSlot` `PAGE_READWRITE`+write on `dxgi` vtable page trips it immediately | Low conditional; our own source comment at `wm_drv.c:342-344` says EOS watches this page; not triggered on physical-write success path |

### 5.1 Test 1 — Private executable VAD walk (`MEM_PRIVATE` + `PAGE_EXECUTE*`)

- **How it works:** enumerate the target process’s address space (kernel VAD tree, or from user mode `NtQueryVirtualMemory(MemoryBasicInformation)` / `VirtualQuery` loop); flag committed `MEM_PRIVATE` regions with execute protection, especially if no image section backs them and no PEB `LDR_DATA_TABLE_ENTRY` maps to the base. Typical sub-checks: RWX, transient RW→RX, private RX, entropy, PTE/VAD mismatch.
- **What it sees here:**
  - `rr_mapper.dll`: `0x1e000` bytes at preferred `0x180000000`, **RWX**, MEM_PRIVATE, header zeroed but section pages still RWX. This is the single most blatant artifact in the process.
  - `RobRunInternal.dll`: `0x242000` bytes, MEM_PRIVATE, ~`0x6aeca` bytes RX `.text`, rest R/RW; header zeroed, but still a private executable allocation.
  - Orphan stub: 0x1000 RX private page.
  - Status/handoff/TLS/blob pages are private RW (not executable, so not caught by the executable filter alone).
- **Why our mitigations do not help:** threadless delivery, absent PEB entry, zeroed headers and section protections only change *classification* of the private region; they do not remove the VAD. Every private executable region remains visible to a VAD walk.
- **Confidence:** Very high that this test detects the footprint if EAC runs it. Local EAC files do not expose the scanner routine names (VMProtect); report 13’s public corpus describes private-executable/unbacked-module scanning as a core EAC detection vector, including that EAC’s own `b.dll` tolerates its own private RWX mapping while scanning for others.

### 5.2 Test 2 — Vtable / code-pointer provenance (unbacked target check)

- **How it works:** validate that function pointers used for dispatch point inside executable sections of image-backed modules. Two forms:
  - targeted: read `IDXGISwapChain` / D3D vtables, IL2CPP class vtables, or known dispatch tables and verify each entry lies in `dxgi.dll` / `d3d11.dll` / `GameAssembly.dll` ranges (or matches a clean expected pointer);
  - generic: sweep writable/heap memory for qwords pointing into private executable VADs.
- **What it sees here:**
  - `dxgi.dll` swapchain vtable slot 8 (`vtable + 0x40`) = `rr::renderer::PresentDetour` in mapped `RobRunInternal.dll` (private RX, no image backing). The object’s vptr itself still points into `dxgi.dll` (we did not use a shadow vtable), so only a **slot-target** check catches this, not a naive vptr-range check.
  - Heap `Il2CppClass` vtable entries patched by `PatchClassInterfaceSlot`/`PatchClassVirtualSlot` (aim update consumer, frame-sync camera callback, silent-aim consumer, reveal model `ContainsKey`/`get_RevealingCount`, weapon hooks, lazy noclip hooks once enabled) point into the mapped image instead of `GameAssembly.dll`.
- **Confidence:** Very high capability; enforcement depends on current title rules. Report 13 §2.2 records that in the Nov 2026 ROB RUN tutorial the Present vtable-slot patch survived empirical testing, meaning that specific title did not immediately kick on it; report 13 §2.1 lists vtable-integrity / system-DLL hash checks as public-model and corpus-backed targets. If EAC runs a generic pointer-provenance sweep, it cannot be evaded by header scrubbing or threadlessness.

### 5.3 Test 3 — Live thread stack / RIP validation

- **How it works:** enumerate threads and inspect current RIP or walk stacks (`RtlLookupFunctionEntry` + `RtlVirtualUnwind`, or kernel attach/stack capture); flag instruction pointers or return addresses that fall in non-image-backed executable memory. Separate from thread-start-address checks (see §6).
- **What it sees here:** `PresentDetour` is called through the patched DXGI vtable on every rendered frame while the hook is installed, executing from the mapped private image. Whenever EAC samples the render thread inside our hook (or on a feature vtable hook during game-thread update), the stack contains return addresses into the mapped image. Our registered `.pdata` lets unwinders walk those frames cleanly — they remain visible as return addresses in private RX memory.
- **Confidence:** High likelihood if EAC samples stacks, because Present fires continuously. Public report 13 §1 records the Nov 2026 ROB RUN empirical result: “EOS scans thread start addresses AND stacks”; thread starting outside module list was instant fatal, while threadless Present-vtable work survived. If EAC only validates thread start addresses, we are clean; the exposure is specifically stack/RIP inspection during hook execution.

### 5.4 Test 4 — In-memory image integrity / page hash against clean baseline

- **How it works:** hash or compare loaded module pages against on-disk/clean copies (or expected values), focusing on `.text` and critical tables. Report 13 §2.1 cites EAC scanner machinery (`b.dll` VM `MEM_HASH_SCAN` chains; baseline handling for `dxgi.dll`, `d3d11.dll`, `d3d12.dll`, `ntdll`, `kernelbase`, `win32u`, etc.).
- **What it sees here:** the `dxgi.dll` vtable page in `.rdata` differs from the on-disk file: slot 8 holds a mapped-image address rather than `dxgi!Present`. `WmWritePhysical` avoided `ZwProtectVirtualMemory`, so the PTE stayed read-only and no protection-change event fired, but the **contents** are changed and readable by any process/kernel scanner. No `dxgi` `.text` bytes were changed.
- **Confidence:** Medium-high capability; currently uncertain enforcement for the DXGI vtable page specifically. Report 13 §2.2 records empirical survival of the Present vtable patch on ROB RUN, which suggests that title’s active checks did not hash/validate this page during that window (or only reported to backend). A per-title rule update to compare the vtable slot/hash would immediately catch it.

### 5.5 Test 5 — Private RX page code/trampoline pattern scan

- **How it works:** scan private executable pages for suspicious code shapes: `mov rax, imm64; jmp rax`, `mov rcx, imm64; mov rax, imm64; call rax`, short stub pages surrounded by zeros, absolute addresses embedded in code, or known hook-library prologues.
- **What it sees here:** the orphan 0x1000 RX stub page still contains the exact 68-byte stub with two absolute 64-bit immediates (`MapAndInit` in rr_mapper and `realPresent` in dxgi). It remains mapped after the slot is repointed to `hookPresent`, and is never freed. The `rr_mapper.dll`/`RobRunInternal.dll` images also contain absolute/immediate addresses and normal compiled C++ code, but their code itself is not a trampoline signature.
- **Confidence:** Medium as a standalone test (pattern heuristics vary; the live PresentDetour target is a normal function prologue, not a `jmp` hook stub). It is mostly a secondary catch for the orphan stub; Test 1 catches the same page with higher reliability.

### 5.6 Test 6 — Dynamic function table / unwind metadata validation

- **How it works:** enumerate ntdll’s dynamic function tables (the list populated by `RtlAddFunctionTable`) and check whether each table base belongs to a known image/module; or call `RtlLookupFunctionEntry` on suspicious code addresses and verify the owning image.
- **What it sees here:** `rr_mapper.c:465-478` calls `RtlAddFunctionTable` with `base = mapped RobRunInternal image` (private RX base) and the mapped image’s `.pdata`. The entry remains permanently; any validation that a registered function table belongs to a loader-known module finds an orphan base.
- **Confidence:** Medium-low; capability is generic and the artifact is confirmed, but no readable local EAC code references dynamic-table enumeration (the `.sys` VM hides it). It is also encountered implicitly by any stack unwinder walking our frames (overlaps Test 3).

### 5.7 Test 7 — VEH / UnhandledExceptionFilter pointer validation

- **How it works:** enumerate the ntdll vectored-exception-handler list and/or read `UnhandledExceptionFilter`; flag handlers whose addresses are outside image-backed modules.
- **What it sees here:** protected manual-map `DllMain` calls `crash::BeginSession`, which registers `CrashVeh` (First=0) via `AddVectoredExceptionHandler` and sets `CrashFilter` via `SetUnhandledExceptionFilter`; `Adopt()` calls `EnsureFaultGuard()`, adding `GuardHandler` (First=1). All three addresses are in the mapped private image.
- **Confidence:** Low-medium (artifact confirmed; enforcement by EAC speculative). It is a cheap check for a user-mode anti-cheat agent and survives header scrub.

### 5.8 Test 8 — RW private memory pointer/string sweep

- **How it works:** scan writable/private regions for qwords pointing into executable private memory, or for signature-like strings / pointers to modules. Less specific than Tests 1–2, but useful for reporting/confirmation.
- **What it sees here:** status page contains published `hookPresent`/`hookResize`; handoff block contains those pointers plus `magic`; path/initName page contains the wide path and `RobRunInternalInit`; TLS block is linked from `TEB+0x1480`; mapped image `.data` holds its own function pointers/string literals (including strings listed in report 10 §4.5).
- **Confidence:** Low-medium as an independent detector; strong as a confirming scan or backend signature. Report 13 §1.3 notes EAC string/fingerprint scans against cheat DLLs.

### 5.9 Test 9 — Kernel device / orphan driver / unbacked kernel-image scan (adjacent)

- **How it works:** EAC’s kernel driver enumerates object-manager devices/drivers, kernel pool/big-pool executable pages, and loaded-module lists; flags driver/device objects whose owner has no `PsLoadedModuleList` entry, or executable kernel memory not backed by an image module.
- **What it sees here:** WmPort’s manually mapped kernel image (0x8000) and its `\Device\<token>[1-9]` / orphan `\Driver\<8hex>` objects, per `10_kernel_driver_audit.md` §6. This is not a game-process memory scan, but it is the same kernel component that does the scanning and is the next-most exposed part of the overall protected-launch architecture.
- **Confidence:** Medium as a real artifact; detection depends on EAC’s kernel-side watchdog/pool scan, which report 13 §3 describes as documented/community-reported for kdmapper-style maps.

### 5.10 Test 10 — Protection-change / PTE-write telemetry on DXGI vtable page (conditional)

- **How it works:** watch for `ZwProtectVirtualMemory`/PTE protection changes (or write-protection faults) on known image pages, including `dxgi.dll` `.rdata`.
- **What it sees here:** normally **nothing** — `PatchSlot`’s primary path uses `WM_IO_WRITE_PHYS` (`WmWritePhysical`, physical `MmMapIoSpaceEx` write), so the page stays read-only and no protection change is requested. If write-phys fails and the fallback `VirtualProtect`/`ZwProtectVirtualMemory` path runs, this test fires directly on the `dxgi` vtable page. Our source comment (`wm_drv.c:342-344`) records that EOS watches a protection change on the DXGI vtable page as the reason for the physical-write path.
- **Confidence:** Low conditional (evaded on the working path). Hypervisor/EPT-level write monitoring could observe the physical write anyway, but no local evidence shows EAC does that here.

---

## 6. Tests that do **not** catch the current footprint

These are the vectors already closed by the protected manual-map design; useful when deciding where not to spend effort.

| Test | Result on current protected footprint | Why |
|---|---|---|
| Thread creation notify / thread start address outside known modules | **Clean** | No cheat-owned threads. Manual-map DllMain returns before `CreateThread`; runtime runs on Present/render thread and game update threads. Only `main.cpp:483` direct-launch `DllMain` creates a worker thread; not reached on the manual-map handoff path. |
| Inline-hook prologue byte checks / `.text` CRC on `GameAssembly.dll`, `UnityPlayer.dll`, `EOSSDK`, `ntdll`, `dxgi` `.text` | **Clean** | `protectedLaunch=true`, `allowInlineFallbacks=false`, `preferDataHooksOnly=true`. All `InstallInlineHook` call sites are gated. No `.text` byte written anywhere in protected mode. |
| `MethodInfo::methodPointer` integrity checks | **Clean** | `SetMethodPointer` returns `false` when `g_cfg.protectedLaunch`; all callers are additionally gated by `!protectedLaunch` or `!protected`. Protected mode uses only heap class-vtable/interface-slot writes and the DXGI vtable slot. |
| IAT hook checks | **Clean** | `InstallIatHook` is not called by any feature. No IAT slot in game/system modules is modified. |
| PEB/Ldr module-list consistency, unlinked-module checks, Toolhelp module mismatch | **Clean** | The mapped images never enter the PEB loader list; nothing was unlinked. Module-list-based checks cannot see them at all (they also cannot catch them). |
| PE header (`MZ` / `NT` / section table) scan inside private executable memory | **Clean** | First `0x1000` bytes of `rr_mapper` and `RobRunInternal` images are zeroed; raw internal blob is zeroed; stub/status pages contain no PE headers. Only raw section content remains; header-based heuristics miss it. |
| `PAGE_GUARD` / `PAGE_NOACCESS` trap checks | **Clean** | No guard or no-access pages are used anywhere in the footprint. |
| `dxgi` `ResizeBuffers` prologue/slot check | **Clean by default** | Slot 13 is read only for `Adopt()` and not patched unless `SC_PATCH_RESIZE=1`. Leave that environment variable unset. |
| Heap/VAD region **type** (`MEM_IMAGE`) check alone | Does not help EAC find internal code, but exposes it under Test 1 | Mapped images are `MEM_PRIVATE`; there is no file-backed image to validate, but private executable type itself is the flag. |

---

## 7. Most exposed artifacts (ordered)

1. **`rr_mapper.dll` whole-image `PAGE_EXECUTE_READWRITE` allocation** at preferred `0x180000000`, `0x1e000` bytes, header zeroed but 31 RWX pages remaining (`kernel_inject.cpp:652`, `rr_mapper.c:397`). No scanner needs to be clever: a private RWX region in the game process is the first thing a VAD filter reports.
2. **DXGI `IDXGISwapChain` vtable slot 8 (`vtable+0x40`)** replaced with `RobRunInternal!PresentDetour` in the private mapped image: a single, permanent, trivially located function pointer leaving the `dxgi.dll` module range.
3. **Live execution of mapped-image code on the render thread** (`PresentDetour` every frame) and on game threads when IL2CPP vtable detours fire — puts return addresses in unbacked RX memory on stacks at high frequency.
4. **Heap IL2CPP class-vtable entries** patched to mapped-image functions (`PatchClassInterfaceSlot` / `PatchClassVirtualSlot`): once any feature is enabled, class/interface dispatch entries point outside `GameAssembly.dll`. Lazy noclip hooks reduce count until enabled but do not change Present exposure.
5. **The `RobRunInternal.dll` mapped image itself** (`0x242000` private, RX `.text` `0x6aeca` bytes): cannot be hidden by header scrub from a VAD walk; pointer provenance checks find its base via any hook pointer.
6. **Orphan stub page + auxiliary private pages**: 0x1000 RX stub with absolute addresses; status page with `hookPresent`; handoff/path page with `RobRunInternalInit` and path; TLS block linked from TEB; raw blob allocation.
7. **Exception-handler and unwind metadata**: `RtlAddFunctionTable` entry with private base; VEH list entries `CrashVeh`/`GuardHandler`; UEF `CrashFilter` pointer into mapped image.
8. **Kernel transport artifacts**: WmPort device `\Device\<token>[1-9]` + orphan driver object + unbacked kernel image (outside the user-memory scanner but inside EAC’s kernel).
9. **DXGI vtable page physical-write evidence**: the page contents differ from disk (Test 4) even though PTE protection-change telemetry (Test 10) sees nothing.

---

## 8. Practical reading / exposure reduction notes (not implemented here)

- **Remove the RWX mapper exposure first.** `rr_mapper.dll` only needs RW while staging/relocating. After `StageMapper` resolves imports and after `MapAndInit` zeroes its header, its section protections are never tightened. Applying `rr_apply_section_protections`-equivalent restrictions to `mapperBase` (RX `.text`, R `.rdata/.pdata/.reloc`, RW `.data`) removes the only whole-image RWX allocation. It does **not** remove the private RX VAD finding.
- **Free or overwrite the orphan stub page and status/handoff/path pages after adoption.** The stub is unreferenced after `PatchSlot(vtable+8, hookPresent)`, yet remains an RX page full of recognizable stub code. Zeroing its content (and status/handoff pointers) removes Test 5/8 evidence; the VAD footprint remains unless the pages are released.
- **Vtable-slot pointer exposure cannot be hidden by header scrubbing.** It is the inherent price of `PatchClassInterfaceSlot` and the Present slot swap. Public ROB RUN evidence in report 13 says the Present slot patch survived empirical play, so this may be tolerated by the title’s current rules, but any generic pointer-provenance check or future DXGI page-hash rule catches it immediately.
- **Do not enable `SC_PATCH_RESIZE`, `allowInlineFallbacks`, `guardEosAntiCheatStartup`, or noclip’s eager hooks in protected mode** — each adds either a second modified vtable slot, inline `.text` writes, or EOS class-vtable hooks.
- **Exception-handler registrations and TLS block are only needed for crash handling / static CRT; they persist for process lifetime.** If Test 6/7 ever becomes relevant, those are secondary cleanup targets; this pass does not change code.

---

## 9. Limits / not verified

- No live `ROB RUN.exe` memory dump or EAC session was captured; no dynamic tracing was performed. All footprint addresses are static from source/build artifacts and report 10.
- The EAC driver is virtualized (VMProtect-style). Exact RVAs/function bodies for its scanner API calls, IOCTL handlers, stack walker, and vtable checks cannot be produced from plain strings/imports/xrefs. The RVAs reported for `sys` are proven entry/thunk/section/string anchors only.
- The EAC user-mode scan agent (decrypted `b.dll` / decrypted `easyanticheat_x64.eac`) and `base.bin` integrity catalogue were not reversed in this pass; report 13 captures public scanner evidence for those.
- Whether current EAC rules actually enforce each inferred test on ROB RUN is title/config dependent; empirical survival notes from report 13 are used where relevant.
- No EAC files were modified; `analysis\eac\_*` helper/cache files were not touched.
