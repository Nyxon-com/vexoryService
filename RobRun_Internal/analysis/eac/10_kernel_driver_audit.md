# 10 — Kernel Driver & Delivery Audit (WmPort / kd2 / rr_mapper / kernel_inject)

**Scope:** `KernelDelivery\WmPort\wm_drv.c`, `wm.h`, `kernel-mode.sys`, `driver.sys`, `kd2.exe`, `map-driver.cmd`, `KernelDelivery\mapper\rr_mapper.c`, `KernelDelivery\inject\kernel_inject.cpp`
**Method:** source review + static PE/binary inspection (PE headers, imports, strings, hashes, embedded PE extraction to temp, Authenticode check). **No files in the repository were modified and no driver was loaded or executed.**
**Target protection context (per source comments):** EAC (strips `PROCESS_VM_OPERATION` / `PROCESS_VM_WRITE` from usermode handles; DSE stays on) with EOS user-mode protections in the game.

---

## 1. Artifact Inventory (verified)

| File | Size | SHA-256 | Notes |
|---|---:|---|---|
| `KernelDelivery\WmPort\kernel-mode.sys` | 13,824 | `007E49B551DDFE83B05CE42B22924383906696EB07CAE5CA3CF31B209C04EC0D` | Identical bytes to `driver.sys` and `x64\Release\driver.sys`. PE32+ native driver, subsystem 1, 5 sections (`.text`, `.rdata`, `.data`, `.pdata`, `INIT`), EP `0x1000`, ImageBase `0x140000000`, SizeOfImage `0x8000`, dllchars `0x160`, timestamp `0xD1611D66` (repro-build hash), no export dir, no debug dir, no Rich header, **no SECURITY dir → NotSigned** |
| `KernelDelivery\WmPort\driver.sys` | 13,824 | same | Same build copy |
| `KernelDelivery\WmPort\x64\Release\driver.sys` | 13,824 | same | Same build copy |
| `KernelDelivery\WmPort\kd2.exe` | 224,256 | `9747005AF344961EDE64A4A76E1452E56DB7B34BB58C370F537DD851ADE57395` | PE32+ console, timestamp 2026-11-19 13:34:00 UTC, **NotSigned**, Rich header present, PGO debug entry (type 13) present. Embeds full signed Intel `iQVW64.SYS` at file offset `0x265F0` |
| Embedded `iQVW64.SYS` inside `kd2.exe` | 34,568 (`0x8708`) | `4429F32DB1CC70567919D7D47B844A91CF1329A6CD116F582305F3B7B60CD60B` | PE32+ native, timestamp 2013-11-14 15:22:43 UTC, 6 sections, SizeOfImage `0x5D4000`, v1.03.0.7 "Intel(R) Network Adapter Diagnostic Driver". Authenticode **Valid**: `CN=Intel Corporation, OU=LAN Access Division, O=Intel Corporation`, issuer VeriSign Class 3 Code Signing 2010 CA, valid 2012-05-17 → 2015-05-31. Device names `\Device\Nal`, `\DosDevices\Nal`, `\??\Nal`. Classic BYOVD driver `iqvw64e.sys` |
| `KernelDelivery\mapper\rr_mapper.dll` | 107,008 | `F61C74E71C59D8E80972BCB6FF3B359D7806C1D5511C95E17BA3A94CB6227736` | Same bytes as `tools\rr_mapper.dll`. PE32+ DLL, EP `0x1F18`, ImageBase `0x180000000`, SizeOfImage `0x1E000`, timestamp `0xD9B1C0E5` (repro hash), 6 sections incl. `.fptable`, exports `MapAndInit`, imports **KERNEL32.dll only (77 functions)**, NotSigned, no debug dir, no Rich |
| `KernelDelivery\WmPort\map-driver.cmd` | 490 | — | Runs `kd2.exe "kernel-mode.sys"`, then `taskkill /F /IM kd2.exe`, then `del /q kd2.log` |
| `KernelDelivery\WmPort\kd2.log` | 974 | — | Present despite `map-driver.cmd` deleting it. Contains two failed attempts + two successful mapping sessions (timestamps 14:22:20, 14:23:21, 14:25:24, 18:11:05 local) |

Cross-ref: `tools\RobRunInternal.dll` (`027ABF32…`) = `build-protected\Release\RobRunInternal.dll`; preferred ImageBase `0x180000000`, SizeOfImage `0x216000`, NotSigned, exports `RobRunInternalInit` + `g_rrHandoff`.

---

## 2. Priority Summary

| ID | Priority | Finding | Primary EAC visibility |
|---|---|---|---|
| P0-1 | **Critical** | Manually mapped, unsigned kernel image with no `PsLoadedModuleList` entry; orphan driver object created via `IoCreateDriver` (`\Driver\<8hex>`) owning device `\Device\<8hex>`; unbacked executable kernel memory; transient system thread started from unbacked image | `\Driver`/`\Device` object enumeration, driver-object `DriverStart/Size == 0`, kernel module list cross-check, unbacked-memory/PE scan, thread notify |
| P0-2 | **Critical** | BYOVD: `kd2.exe` embeds signed vulnerable Intel `iQVW64.SYS` 1.03.0.7 (2013) and loads it via `NtLoadDriver` to map kernel-mode.sys; "trace cleaning" claimed in log, unverifiable statically; log and loader binary left on disk | Loaded/unloaded driver lists, `PiDDBCacheTable`, `MmUnloadedDrivers`, known-vulnerable-driver checks, registry/temp/service residue, unsigned `kd2.exe` + `kd2.log` |
| P0-3 | **Critical** | Persisting device object `\Device\<8hex token>[0-9]` with 15 exposed METHOD_BUFFERED IOCTLs (key = 32-bit SplitMix64(BootId ^ salt), derivable from readable HKLM `BootId`); no symlink; no unload; no `RequestorMode`/caller check | Device-tree enumeration, default device DACL, key derivable from HKLM, full IOCTL contract below |
| P1-1 | High | `DriverEntry` spawns system thread at unbacked start address; `WM_IO_THREAD` uses `RtlCreateUserThread` via kernel handle; `WM_IO_HIJACK` suspends an existing thread and rewrites RIP/RCX | Kernel thread-create notify when EAC is loaded at map time; thread enumeration; thread start address / context checks |
| P1-2 | High | Memory primitives: `MmCopyVirtualMemory(KernelMode)` any-PID R/W/batch, `ZwAllocateVirtualMemory` / `ZwProtectVirtualMemory` / `ZwQueryVirtualMemory` on kernel handles, arbitrary `protect` in `WM_IO_ALLOC_AT`/`WM_IO_PROTECT`, VA→PA walk + `MmMapIoSpaceEx` physical write bypassing PTE read-only | No usermode handles on game (kernel handles); visible through target-memory state, vtable integrity, physical page divergence |
| P1-3 | High | Threadless protected delivery: `IDXGISwapChain` vtable slot 8 (Present) overwritten via physical write to an unbacked RX stub, then to internal's detour in relocated manual-mapped image; no `LoadLibrary`, no new thread, no LoadImage notify; private RWX/RX/RW pages in game; TEB `TlsSlots` written directly at `TEB+0x1480`; `RtlAddFunctionTable` for unbacked image | Kernel VAD/private-executable scans, vtable slot outside module, dxgi `.rdata` image-vs-disk mismatch, TEB TLS-slot inspection, in-process string scans |
| P1-4 | High | `kernel-mode.sys` image has no signature; mapped image retains PE headers/import names (standard kdmapper mapping) that name `MmCopyVirtualMemory`, `IoCreateDriver`, `RtlCreateUserThread`, `KeStackAttachProcess`, `PsGetContextThread`, `ZwProtectVirtualMemory` | Unbacked kernel PE scan / import-name signature |
| P2-1 | Medium | Stale `README.md` claims `HKLM\SYSTEM\WmPort` / `BootState` / `Stage` registry state and `\Device\WmPort*` names / DOS link; current driver does **no registry writes** and creates **no symlink** | Registry residue only if an older build ran on host |
| P2-2 | Medium | `kd2.log`, `kd2.exe` (Rich + PGO debug), `kd2.cfg` / `cleanup=0` strings, `kernel-mode.sys` on disk, loader strings (`kernel-mode`, `kd2`, `map-driver`, `WmPort`) — unsigned delivery chain and on-disk history | Disk/process sweeps, UAC `runas` cmd → kd2.exe → taskkill chain |
| P2-3 | Medium | Legacy `SmxRing` delivery left in repo: `SmxRing.sys` (signed with local test cert), `SmxRing.pfx` private key (password `bench`), `install-driver.cmd` (`bcdedit /set testsigning on`, `sc create SmxRing`), `install.log` (service created, start failed 577). Legacy names `\Device\SmxRing` / `\??\SmxRing`, IOCTLs `0x222000`/`0x222004` | Host state leftovers: test-signing BCD, `SmxRing` service key, LocalMachine cert store, service registry |
| P2-4 | Low | Client/docs drift and fallback-only risky paths: `ManualMapInject` permanently patches `kernel32!Sleep` first 16 bytes (`mov rax, entry; jmp rax`); `PatchSlot` fallback uses `ZwProtectVirtualMemory` on dxgi vtable page; `SC_VT_NOOP` allocates 0x100 RWX stub; `SC_MAP_ONLY` leaves forwarding stub; `WmAllocAtRemote`/`WmProtectRemote` do not validate `protect` | Only if fallback/diagnostic paths are triggered |

---

## 3. Verified Kernel-Visible Artifacts

### 3.1 Load path — manual map, not `MmLoadDriver`

- `kernel-mode.sys` is **not signed** (no `SECURITY` directory, Authenticode `NotSigned`) and has no service/registry entry of its own. It is delivered by `map-driver.cmd` → `kd2.exe "kernel-mode.sys"` (elevated through `ShellExecuteExW("runas")` from `driver_bootstrap.cpp`).
- `kd2.exe` is a kdmapper-family BYOVD mapper:
  - Imports: `ntdll!NtLoadDriver`, `NtUnloadDriver`, `RtlAdjustPrivilege`, `NtQuerySystemInformation`; `ADVAPI32!RegCreateKeyW`, `RegSetKeyValueW`, `RegDeleteTreeW`, `RegOpenKeyExW`, `RegGetValueW`, `RegOpenKeyW`, `RegEnumKeyExW`; `KERNEL32!GetTempPathW`, `CreateFileW`, `DeviceIoControl`, `DefineDosDeviceW`, `FindFirstFileW`, `GetFileAttributesExW`, `WriteFile`, `FlushFileBuffers`, `VirtualAlloc`, etc.
  - Strings: `[Kd Mapper][`, `kd2.log`, `kd2.cfg`, `cleanup=0`, `unknown error`. (Other wide strings are encoded/obfuscated blobs.)
  - Embedded at `0x265F0`: full signed **Intel `iQVW64.SYS` v1.03.0.7 (2013-11-14)**, the well-known `iqvw64e.sys` BYOVD driver (Authenticode Valid, Intel Corporation, VeriSign 2010 CA; hash `4429F32D…`).
  - `kd2.log` lines (Italian system message on failed attempts):
    - `14:22:20`, `14:23:21` — `Vulnerable driver load failed: {Accesso negato} Un processo ha richiesto di accedere ad un oggetto ma non ha ottenuto i diritti di accesso.`
    - `14:25:24`, `18:11:05` — `Vulnerable driver loaded` → `Cleaning driver traces` → `Mapping kernel driver` → `DriverEntry STATUS_SUCCESS (0x0)` → `Cleaning driver traces` → `Vulnerable driver unloaded`.
- Inference vs. fact: *Fact* — kd2 embeds iqvw64e, imports load/unload + registry/temp/device APIs, and its log states it loaded a vulnerable driver, cleaned driver traces, mapped the image and unloaded the vulnerable driver. *Not statically verified* — whether its "Cleaning driver traces" reliably removes both `MmUnloadedDrivers` and `PiDDBCacheTable` entries for the iqvw64e service on every Windows build, and exact temp file/service key names (strings are obfuscated). `kd2.cfg` / `cleanup=0` indicates a cleanup toggle.
- The WmPort image itself is **never** loaded via `NtLoadDriver`/`MmLoadDriver`: no `\SystemRoot\System32\drivers\*.sys` file, no service key, no `PsLoadedModuleList` / `SystemModuleInformation` entry, not in `MmUnloadedDrivers`, not in `PiDDBCacheTable`. An EAC kernel driver cannot find it through loaded-module lists; it finds it through object-manager and unbacked-memory/thread inspection instead (section 6).

### 3.2 Object-manager artifacts created by `wm_drv.c`

Source flow (`wm_drv.c:1191-1303`):
1. `DriverEntry(parameterOne, parameterTwo)` ignores both parameters. It calls `PsCreateSystemThread(&thread, THREAD_ALL_ACCESS, NULL, NULL, NULL, WmStartup, NULL)`, closes the handle, returns `STATUS_SUCCESS` (`wm_drv.c:1291-1303`).
2. The spawned **System thread (PID 4)** runs `WmStartup` (`wm_drv.c:1243-1286`):
   - Reads `HKLM\SYSTEM\CurrentControlSet\Control\Session Manager\Memory Management\PrefetchParameters\BootId` (REG_DWORD) via `ZwOpenKey(KEY_READ)` / `ZwQueryValueKey` (`wm_drv.c:206-240`). On failure/zero, falls back to `KeQuerySystemTime` XOR — **note:** client always derives from registry `BootId`, so fallback makes device/key unreachable to client.
   - Derives `g_key = SplitMix64(BootId ^ 0x5D3A17C9)` (0 → `0x6C2D91E7`) and an 8-hex-character name token `g_nameToken = hex(SplitMix64(BootId ^ 0xA7C41E63))` (`wm_drv.c:178-245`).
   - Loops up to 10 attempts calling `IoCreateDriver(&"\Driver\<token>[suffix]", WmInit)` on collision, suffix `1..9` decimal (`wm_drv.c:1262-1283`).
   - Terminates itself with `PsTerminateSystemThread(STATUS_SUCCESS)`.
3. `WmInit` runs inside `IoCreateDriver` on that system thread (`wm_drv.c:1191-1234`):
   - Loops up to 10 attempts `IoCreateDevice(driverObject, 0, &"\Device\<token>[suffix]", FILE_DEVICE_UNKNOWN /*0x22*/, FILE_DEVICE_SECURE_OPEN /*0x100*/, FALSE /*Exclusive*/, &device)` on collision (`wm_drv.c:1201-1221`).
   - Device flags: `device->Flags |= DO_BUFFERED_IO; device->Flags &= ~DO_DEVICE_INITIALIZING;` (`wm_drv.c:1226-1227`).
   - Majors: `IRP_MJ_CREATE = WmCreateClose`, `IRP_MJ_CLOSE = WmCreateClose`, `IRP_MJ_DEVICE_CONTROL = WmDispatch` (`wm_drv.c:1229-1231`). No other majors, no `DriverUnload`, no `IRP_MJ_UNLOAD` handler, no fast I/O.

**Resulting persistent artifacts (for the life of the boot):**

| Artifact | Value / properties | Detection notes |
|---|---|---|
| Driver object | `\Driver\<8hex>[1-9]` from `IoCreateDriver` | Created by `IoCreateDriver`, **not tied to a mapped module image**: expected `DriverStart == NULL`, `DriverSize == 0`, `DriverSection == NULL`; name is random-looking 8 uppercase hex derived from public `BootId`. Never unloaded; re-mapping creates suffixed duplicates |
| Device object | `\Device\<8hex>[1-9]`, type `FILE_DEVICE_UNKNOWN` (0x22), characteristics `FILE_DEVICE_SECURE_OPEN` (0x100), Exclusive `FALSE`, 0-byte extension | `DO_BUFFERED_IO` set, `DO_DEVICE_INITIALIZING` **cleared** → looks fully initialized. No explicit security descriptor (relies on `IoCreateDevice` default DACL; client opens with `GENERIC_READ|GENERIC_WRITE` via `NtCreateFile`). Owned by the orphan driver object above |
| Symbolic link | **None.** No `IoCreateSymbolicLink` import or call; no `\??\`, `\DosDevices\`, `\\.\` strings in source/binary | Client does not use a DOS link; opens `\Device\<token>` directly via `NtCreateFile` and probes suffixes `9..0` (`kernel_inject.cpp:103-131`) |
| Unbacked kernel image | `kernel-mode.sys` manually mapped by kd2, SizeOfImage `0x8000` (32 KB), no module entry | Mapped pool is executable/unbacked; headers/import names likely still present (kdmapper-style map copies headers). No `DriverEntry`-owned pool/tag; any allocation belongs to kd2/vulnerable-driver path |
| Kernel threads | Transient only: the system thread running `WmStartup`/`WmInit` starts in the unbacked mapped image and terminates itself. No persistent kernel thread in WmPort | If EAC is already loaded when kd2 maps (not the documented "once per boot, before launch" path), a `PsSetCreateThreadNotifyRoutine` / thread scan sees a KernelMode thread in PID 4 with module-less start address. Steady-state: none |
| Registry | **None written by driver.** Only read of `…\PrefetchParameters\BootId` | `HKLM\SYSTEM\WmPort` / `BootState` / `Stage` in `README.md` is **stale** (no such path or write in `wm_drv.c`; no `ZwCreateKey`/`ZwSetValueKey` imports). Check host only if older builds ever ran |
| Pool tags | **None.** Zero `ExAllocate*` imports/calls; driver uses only static globals (`g_key`, `g_nameToken`; `g_veil` array belongs to unreferenced dead code) | No tag signatures to hunt for in WmPort itself |
| Callbacks | **None.** No `PsSetCreateProcessNotifyRoutine`, `PsSetLoadImageNotifyRoutine`, `PsSetCreateThreadNotifyRoutine`, `ObRegisterCallbacks`, registry callbacks | Driver registers nothing; no handle stripping of game processes by this driver |
| APC / attach | **No APC queuing.** `KeStackAttachProcess` used only in `WmTranslatePhysical` (read CR3) and `WmThreadRegs` (read thread context); `KeUnstackDetachProcess` paired | No `KeInitializeApc`/`KeInsertQueueApc` imports |
| File object / symlink | None | Device only |

### 3.3 Dispatch and gating (`WmDispatch`, `wm_drv.c:871-1187`)

- `WmCreateClose`: always `STATUS_SUCCESS`, `Information = 0`. Any opener succeeds.
- `WmDispatch`:
  - Reads `IoControlCode`, `SystemBuffer`, `InputBufferLength`, `OutputBufferLength`.
  - If `InputBufferLength >= 4` and `SystemBuffer != NULL`, peeks first `ULONG key`. `key != g_key` → `STATUS_ACCESS_DENIED`. (A wrong/short buffer → `STATUS_INVALID_PARAMETER`.) No `RequestorMode` check, no caller process/identity check, no allow-list.
  - Compares the **full raw 32-bit** control code (not `CTL_CODE` fields). Unknown code with valid key → `STATUS_INVALID_PARAMETER`.
  - Whole body wrapped in `__try/__except`; exceptions returned as status.
  - Completes IRP with `IO_NO_INCREMENT`.
- `WmArg`/key secrecy is cosmetic: `BootId` is readable by normal users from `HKLM\SYSTEM\CurrentControlSet\Control\Session Manager\Memory Management\PrefetchParameters`, and both salts + SplitMix64 algorithm are in the client source and in the unsigned binary. Any EAC component that enumerates the device can derive the key and send IOCTLs if it wanted to probe.
- `.h` wire contract (`wm.h:19-40`): `WM_TYPE = 0x29`, `WM_CTL(fn) = (0x29 << 16) | (fn << 2)`. Low 2 bits are `00` → **METHOD_BUFFERED**; bits 14–15 are `00` → **FILE_ANY_ACCESS**; DeviceType field = `0x29` (custom; device itself is created as `FILE_DEVICE_UNKNOWN`).

### 3.4 IOCTL surface (complete)

| IOCTL (hex) | `fn` | Name | Request struct (packed size) | Reply / behaviour | Limits / notes |
|---|---|---|---|---|---|
| `0x292284` | 0x8A1 | `WM_IO_READ` | `WM_PACKET` (24 B: `key,size,pid,pad,address`) | `SystemBuffer[0..size)` = target memory read via `MmCopyVirtualMemory(target→PsGetCurrentProcess, PreviousMode=KernelMode)` | `size` 1..`0x10000`, `size <= OutputBufferLength`; `Information = size` |
| `0x292288` | 0x8A2 | `WM_IO_BASE` | `WM_PACKET` | 8-byte image base read from target PEB+0x10 (`PsGetProcessPeb` + `MmCopyVirtualMemory`) | `OutputBufferLength >= 8` |
| `0x29228C` | 0x8A3 | `WM_IO_UNLOAD` | `WM_PACKET` | **No-op** → `STATUS_SUCCESS` ("No DOS link exists; mapped image is resident") | Dead |
| `0x292290` | 0x8A4 | `WM_IO_WRITE` | `WM_PACKET` + payload | Writes payload at `SystemBuffer+24` into target via `MmCopyVirtualMemory(PsGetCurrentProcess→target, KernelMode)` | `size` 1..`0x10000`, `size <= InputBufferLength-24` |
| `0x292294` | 0x8A5 | `WM_IO_PEB` | `WM_PACKET` | 8-byte `PsGetProcessPeb(process)` pointer | `OutputBufferLength >= 8`; no reference kept on PEB |
| `0x292298` | 0x8A6 | `WM_IO_REGION` | `WM_PACKET` | `ObOpenObjectByPointer(PROCESS_QUERY_INFORMATION, OBJ_KERNEL_HANDLE)` → `ZwQueryVirtualMemory(MemoryBasicInformation=0)` → `WM_REGION` (32 B: `state,protect,type,pad,base,size`) | `OutputBufferLength >= 32` |
| `0x29229C` | 0x8A7 | `WM_IO_BATCH` | `WM_BATCH` (16 B header + 64 × `WM_ITEM` 16 B = **1040 B**) | Reply overwrites buffer: `total` data bytes + `count` status flags; zeroes whole reply first. Up to 64 reads in one call | `count` 1..64; `total + count <= OutputBufferLength`; `total <= 0x10000`; overflow-safe range checks; per-item `MmCopyVirtualMemory` |
| `0x2922A0` | 0x8A8 | `WM_IO_VEIL` | — | **No-op** → `STATUS_SUCCESS` ("Process-list unlinking stayed out of this build (PatchGuard)") | `WmSetVeil`/`WmLinkOffset`/`WmIsProcessList`/`g_veil` are unreachable static code and dropped by `/OPT:REF`; no ActiveProcessLinks writes at runtime |
| `0x2922A4` | 0x8A9 | `WM_IO_ALLOC` | `WM_ALLOC_REQ` (24 B: `key,pid,protect,pad,size`) | `ObOpenObjectByPointer(PROCESS_VM_OPERATION, OBJ_KERNEL_HANDLE)` → `ZwAllocateVirtualMemory(MEM_COMMIT|MEM_RESERVE)` → reply 8-byte address | `size` 1..`0x2000000`; `protect` restricted to `PAGE_READWRITE`/`PAGE_EXECUTE_READ`/`PAGE_EXECUTE_READWRITE` |
| `0x2922B4` | 0x8AD | `WM_IO_CONTEXT` | `WM_CTX_REQ` (8 B: `key,tid`) | `PsLookupThreadByThreadId` → `KeStackAttachProcess(PsGetThreadProcess(thread))` → `PsGetContextThread(thread, UserMode)` → `WM_REGS` (40 B: `tid,ok,rflags,rbp,rsp,rip`) | Unknown `tid` → lookup failure. Returns registers of any thread by TID |
| `0x2922B8` | 0x8AE | `WM_IO_THREAD` | `WM_THREAD_REQ` (32 B: `key,pid,start,parameter,flags,pad`) | `ObOpenObjectByPointer(PROCESS_CREATE_THREAD, OBJ_KERNEL_HANDLE)` → `RtlCreateUserThread(hProc, NULL, FALSE, 0,0,0, start, parameter, &hThread, &cid)` → reply 4-byte TID | Creates a usermode thread in target process at arbitrary `start` with `RCX=parameter`; kernel handle, not game handle |
| `0x2922BC` | 0x8AF | `WM_IO_HIJACK` | `WM_HIJACK_REQ` (32 B: `key,tid,start,parameter,flags,pad`) | `PsLookupThreadByThreadId` → `ObOpenObjectByPointer(THREAD_SUSPEND_RESUME|THREAD_GET_CONTEXT|THREAD_SET_CONTEXT, OBJ_KERNEL_HANDLE)` → `ZwSuspendThread` → `PsGetContextThread`/`PsSetContextThread` (Rip=start, Rcx=parameter) → `ZwResumeThread` | No new thread; suspend/context/resume of an existing thread. Note: `PsGet/SetContextThread` called on `threadObject` after `ObDereferenceObject` (handle keeps object alive, but sloppy) |
| `0x2922C0` | 0x8B0 | `WM_IO_PROTECT` | `WM_PROTECT_REQ` (32 B: `key,pid,protect,pad,address,size`) | `ObOpenObjectByPointer(PROCESS_VM_OPERATION, OBJ_KERNEL_HANDLE)` → `ZwProtectVirtualMemory` → reply 4-byte old protection | **`protect` is not validated**; any value reaches `ZwProtectVirtualMemory` |
| `0x2922C4` | 0x8B1 | `WM_IO_ALLOC_AT` | `WM_ALLOC_AT_REQ` (32 B: `key,pid,protect,pad,address,size`) | `ZwAllocateVirtualMemory` at caller-supplied address → reply 8-byte address | `size` 1..`0x2000000`; **`protect` not validated** (unlike `ALLOC`) |
| `0x2922C8` | 0x8B2 | `WM_IO_WRITE_PHYS` | `WM_PACKET` + payload | `WmTranslatePhysical`: `KeStackAttachProcess(process)` → `__readcr3` (DTB) + `__readcr4` (LA57 bit 12 → 4/5-level walk) → reads PTEs via `MmMapIoSpaceEx(page, 0x1000, PAGE_READWRITE)`; then maps each physical page RW and `RtlCopyMemory` payload directly into physical page, unmaps | `size` 1..`0x10000`, `size <= InputBufferLength-24`. Bypasses PTE read-only / `ZwProtectVirtualMemory` entirely. Supports 1 GB / 2 MB large pages |

Removed/unused: `WM_IO_V2P` commented as removed (no handler). No IOCTL for `0x8AA..0x8AC`, `0x8B3+`. Client (`kernel_inject.cpp`) sends only `READ` (0x8A1), `WRITE` (0x8A4), `PEB` (0x8A5), `ALLOC` (0x8A9), `THREAD` (0x8AE), `PROTECT` (0x8B0), `ALLOC_AT` (0x8B1), `WRITE_PHYS` (0x8B2); `WM_IO_BASE` is declared but unused; `REGION`, `BATCH`, `VEIL`, `CONTEXT`, `HIJACK`, `UNLOAD` are never called by this client but remain exposed.

### 3.5 Kernel-mode.sys string & binary content audit

- All strings in the driver (both ASCII ≥4 and UTF-16 ≥4 scanned across all sections):
  - `.rdata` (UTF-16 only): `0123456789ABCDEF`, `\Registry\Machine\SYSTEM\CurrentControlSet\Control\Session Manager\Memory Management\PrefetchParameters`, `BootId`, `\Device\`, `\Driver\`
  - `INIT` section: the 32 import names listed below.
  - **No `WmPort`, no `Veil`, no `SmxRing`, no `SymLink`, no `DosDevices`, no `\??\`, no PDB path, no source path, no debug strings.**
- 32 imports, all `ntoskrnl.exe`: `RtlInitUnicodeString`, `MmUnmapIoSpace`, `MmMapIoSpaceEx`, `PsCreateSystemThread`, `PsTerminateSystemThread`, `IofCompleteRequest`, `IoCreateDevice`, `IoGetCurrentProcess`, `ObfDereferenceObject`, `ZwClose`, `ZwOpenKey`, `ZwQueryValueKey`, `PsGetProcessPeb`, `PsLookupProcessByProcessId`, `MmCopyVirtualMemory`, `IoCreateDriver`, `ZwAllocateVirtualMemory`, `PsLookupThreadByThreadId`, `PsGetContextThread`, `ZwSuspendThread`, `ZwResumeThread`, `PsSetContextThread`, `ZwProtectVirtualMemory`, `KeStackAttachProcess`, `KeUnstackDetachProcess`, `PsGetThreadProcess`, `ObOpenObjectByPointer`, `ZwQueryVirtualMemory`, `RtlCreateUserThread`, `__C_specific_handler`, `PsProcessType`, `PsThreadType`.
- Import directory itself lives in the discardable `INIT` section (`IMPORT` dir RVA `0x7000`), no exports, no debug dir, no Rich header.
- Constants confirm binary matches `wm_drv.c`: salts `0x5D3A17C9` and `0xA7C41E63` found at file offsets `0x1952`/`0x19AF`; all fifteen IOCTL dwords `0x292284`..`0x2922C8` found in `.text`. `WmTrace()` is compiled as an empty stub.
- **Capability signature if mapped headers survive:** the unbacked image's PE header + `INIT` import names advertise `MmCopyVirtualMemory`, `IoCreateDriver`, `RtlCreateUserThread`, `KeStackAttachProcess`, `PsGetContextThread/PsSetContextThread`, `ZwProtectVirtualMemory`, `ZwAllocateVirtualMemory`, `MmMapIoSpaceEx`, `PsLookupProcessByProcessId` — a compact "kernel memory/thread toolkit" import fingerprint that no legitimate production driver needs in this combination.

---

## 4. Mapper and Delivery Logic (rr_mapper.c / kernel_inject.cpp)

### 4.1 `StageMapper` (`kernel_inject.cpp:618-830`)

- Loader (RobRunLoader.exe) reads `rr_mapper.dll` and `RobRunInternal.dll` from disk, opens the WmPort device (`Device::Open`: reads BootId, derives key/token, probes `\Device\<token>9..0` via `NtCreateFile`, verifies key with a self-read through `WM_IO_READ`).
- Allocates the mapper at its preferred base `0x180000000` via `WM_IO_ALLOC_AT` with **`PAGE_EXECUTE_READWRITE`** (fallback `WM_IO_ALLOC` RWX + local relocation fix-up), writes PE headers + raw sections via `WM_IO_WRITE` (`0x8000`-byte chunks), resolves its KERNEL32 IAT in the loader process (`LoadLibraryA`/`GetProcAddress`) and writes IAT pointers through the driver.
- Allocates a raw blob (`PAGE_READWRITE`, size = max(file size, internal `SizeOfImage`)) and writes full `RobRunInternal.dll` bytes. Allocates a RW handoff/path block: writes internal path, `"RobRunInternalInit"` string, `MapperHandoff` magic `0x524D70314B434B55` (`"RRMp1KCKU"`), blob pointer, mapper base, flags.
- Resolves `kernel32.dll` base in the target by **PEB walk** (`WM_IO_PEB` → PEB+0x18 Ldr → Ldr+0x10 InLoadOrderModuleList → entry+0x30 DllBase, entry+0x58 BaseDllName; up to 512 entries) and resolves `kernel32!Sleep` by **remote export-table parsing** (`RemoteExport`: reads DOS/NT headers, export dir, names, ordinals, functions via many small `WM_IO_READ` calls). Retries 40×25 ms.
- Reads original 16 bytes at `Sleep`. Stores `sleepAddress/sleepOriginal` in handoff (leftover from old Sleep-hook path; unused in vtable path).

### 4.2 `VtableInject` — protected threadless path (`kernel_inject.cpp:1022-1274`)

- Local diagnostic probe (`ProbeDxgiVtable`): loader creates hidden window + D3D11 device/swapchain in its own process to obtain `dxgi.dll` vtable RVA, Present slot RVA, ResizeBuffers slot RVA (loader imports d3d11/dxgi; no hardcoded OS offsets).
- Allocates:
  - `stubAddress`: `WM_IO_ALLOC(0x1000, PAGE_READWRITE)`, zeroes 0x100, writes a 68-byte hand-built x64 stub (saves rcx/rdx/r8, `mov rcx, handoff; mov rax, mapperEntry; call rax`, restores args, `mov rax, realPresent; jmp rax`), then flips page to **`PAGE_EXECUTE_READ`** via `WM_IO_PROTECT`.
  - `statusBlock`: `WM_IO_ALLOC(0x1000, PAGE_READWRITE)`, zeroes 0x100; handoff `initName` points here.
- Resolves `dxgi.dll` base via PEB walk (retries 600×50 ms), reads live `vtable[8]` (Present) and `vtable[13]` (ResizeBuffers) via `WM_IO_READ`.
- Patches `vtable[8]` to the stub with `PatchSlot`: **primary = `WM_IO_WRITE_PHYS` (physical page write, no protection change, no `ZwProtectVirtualMemory`)**, fallback = `WM_IO_PROTECT(PAGE_READWRITE)` + `WM_IO_WRITE` + restore.
- Polls status block (48-byte `WM_IO_READ` every 25 ms, up to 1200 tries) until mapper publishes `RR_STATE_MAPPED (2)`.
- Reads `hookPresent`/`hookResize` from status block (fallback handoff offsets), patches `vtable[8]` to `hookPresent` (detour inside mapped internal image) via `PatchSlot`; patches `vtable[13]` only if env `SC_PATCH_RESIZE=1`.
- Flips stub page RX again (already RX), polls status+36 for detour marker 40×50 ms.
- No new thread, no `LoadLibrary`, no image load notification, no `.text` write in the normal path. `Present` is invoked by the render thread; the mapper entry runs once on that thread.
- Diagnostic env gates: `SC_VT_NOOP` → `VtableNoopTest` (allocates 0x100 **RWX** stub, patches vtable[8], never frees); `SC_MAP_ONLY=1` → stops with forwarding stub still installed.

### 4.3 `MapAndInit` (`rr_mapper.c:321-511`)

- `VirtualAlloc(preferred, SizeOfImage, MEM_COMMIT|MEM_RESERVE, PAGE_READWRITE)`. **Important interaction:** `rr_mapper.dll` and `RobRunInternal.dll` share preferred ImageBase `0x180000000`; when the mapper was placed at preferred, the internal image's `VirtualAlloc` at preferred fails and it falls back to `VirtualAlloc(NULL)` — internal is relocated (`rr_apply_relocations` with delta) into an arbitrary address. If mapper got another base, internal may take preferred.
- Maps sections (`rr_map_sections`), resolves imports from inside the target (`GetModuleHandleA` + `GetProcAddress`) and **zeroes import-name strings and DLL-name strings in the mapped copy** while resolving; zeroes raw blob header later.
- Publishes `g_rrHandoff` export slot, then `rr_zero_guarded(blob, SizeOfHeaders)` and **zeroes mapper's own header page** (`rr_zero_readonly_guarded(h->mapperBase, 0x1000)`). The rest of the mapper image (up to `0x1e000`) stays in its kernel-allocated **RWX** private pages.
- TLS hack (`rr_init_tls`, `rr_mapper.c:227-288`): allocates a `PAGE_READWRITE` TLS template block via `VirtualAlloc`, scans the current TEB `TlsSlots` array at `TEB + 0x1480` for a free slot, writes `slots[slot] = block` directly, writes `tls->indexAddress = slot`. Does **not** call `TlsAlloc` / loader TLS registration.
- Flips whole internal image to **`PAGE_EXECUTE_READWRITE`** (`VirtualProtect`), runs CRT entry (`_DllMainCRTStartup`) and `RobRunInternalInit(h)`.
- Registers `.pdata` unwind table via `GetProcAddress(ntdll, "RtlAddFunctionTable")` for the mapped image base.
- Scrub phase: zeroes export name strings + DLL name (export directory entries stay), applies declared section protections (RW/RX/RWX if a section is execute+write — headers page `PAGE_READONLY`), zeroes mapped image headers (`SizeOfHeaders`), zeroes raw blob again (`internalSize`).
- If `RR_FLAG_EXIT_THREAD` set, `ExitThread(0)`; in VtableInject flags=0, returns to stub.
- **Not scrubbed:** `.rdata`/string literals inside `RobRunInternal.dll` remain (see section 4.5) and the mapped image itself remains private unbacked memory not present in PEB `Ldr`.

### 4.4 `ManualMapInject` fallback (`kernel_inject.cpp:1276-1299`)

- `StageMapper(..., flags=1)`; then `WM_IO_PROTECT(PAGE_EXECUTE_READWRITE)` on `kernel32!Sleep` page, writes 16 bytes `48 B8 <entry> FF E0 90 90 90 90` (`mov rax, entry; jmp rax`) over `Sleep`, restores protection. Does **not** restore `Sleep` afterwards. If this path is ever used: permanent inline `.text` patch of `kernel32!Sleep` (kernel32 image page + private COW), `Sleep()` no longer sleeps (jumps to mapper entry which returns immediately), and `ZwProtectVirtualMemory` on kernel32 `.text` is visible to protection telemetry. (Not the live protected path — header comment describes old "one-shot Sleep hook".)

### 4.5 User-mode / in-process surfaces relevant to EAC kernel correlation

Although the explicit kernel artifacts are in sections 3–4, EAC's kernel driver can read the game's address space/VADs and correlate:

- **Vtable hook (protected path):** `dxgi.dll` `IDXGISwapChain` vtable slot 8 (Present) points to private unbacked RX memory (mapper stub, then internal detour), eventually outside `dxgi.dll`. The dxgi `.rdata` page was modified by **physical write** (no COW, no PTE protection flip); the physical page may differ from on-disk dxgi mapping / from clean-system expectations (and physical write could affect other processes sharing the image page if not COW — architecture risk). EAC in-process/ module-integrity checks or kernel page-read comparisons can see it. The source comment explicitly notes protection changes on the DXGI vtable page are watched, which is why `WM_IO_WRITE_PHYS` is used.
- **Private unbacked pages in game process** (typical VtableInject session): mapper image `0x1e000` at `0x180000000` **RWX** (only first 0x1000 header page zeroed); raw internal blob RW (zeroed after map, allocation may remain — not freed); internal image RX/RW/R (relocated, headers zeroed, `.rdata` strings intact); stub page RX (68-byte forward stub); status page RW (mapping state/hook pointers/breadcrumbs); handoff+path page RW (contains full wide path to `RobRunInternal.dll` plus `"RobRunInternalInit"`, magic `"RRMp1KCKU"`).
- **PEB walk via kernel driver:** repeated `WM_IO_READ` reads of PEB/Ldr/name strings and export table for `kernel32.dll`/`dxgi.dll` (hundreds of IOCTLs). Not directly visible in game process memory, but no PEB module entry exists for either mapped image.
- **In-memory strings of `RobRunInternal.dll`** (runtime-visible regardless of header scrub): `RobRunInternal.dll+0x%llX`, `dxgi.dll`, `EOSSDK.dll`, `Protected launch: keeping HasAntiCheat set; data/vtable hooks only`, `EOS startup guard`, `EOS startup guard cleared HasAntiCheat before initialization`, `HasAntiCheat`, `Options.HasAntiCheat`, `Starting runtime %s ... launch=protected(vtable), threadless, view-synced visuals`, `Main-thread updater connected (vtable): BuiltInUpdater.Update`, `Silent aim: connected shot-only BattleInputUpdater.Update consumer (vtable)`, `Scope`/`Tools` strings, `Reveal hook`, `Hook strategy`, `Prefer data hooks`, crash/session strings. Export/import names `RobRunInternalInit`, `g_rrHandoff` are zeroed in mapped copy; the on-disk `tools\RobRunInternal.dll` is unsigned and retains them.
- **`InjectByPid` (non-threadless LoadLibrary route, if invoked):** `WM_IO_ALLOC` RW buffer + path write, then `WM_IO_THREAD` `RtlCreateUserThread(start=kernel32!LoadLibraryW, parameter=path)`. Kernel `PsSetLoadImageNotifyRoutine` sees `RobRunInternal.dll` loaded through normal loader (path + unsigned image); thread-creation notify sees the kernel-created thread, though `Win32StartAddress` is module-backed `LoadLibraryW`.
- **TEB TLS slot tampering:** slot at `TEB+0x1480` points to a `VirtualAlloc` RW block that is not loader-registered; a kernel TLS/PEB sanity check can read it.
- **Dynamic function table:** `RtlAddFunctionTable` entry for a base outside any loaded module (used for SEH in mapped image).

---

## 5. `kernel_inject.cpp` client — transport details

- `Device::Open()` (`kernel_inject.cpp:93-134`): `NtCreateFile` on `\Device\<token>` (n=0) and `\Device\<token>9..0` with `GENERIC_READ|GENERIC_WRITE`, `FILE_SHARE_READ|FILE_SHARE_WRITE`, `FILE_OPEN`, `OBJ_CASE_INSENSITIVE`; picks last successful open (highest suffix). Verifies key with a self-read probe (`KeyWorks`). Opens a real user-mode handle to the device in loader's handle table while open (header says loader closes cached handle via `ReleaseDevice()` so it isn't held during protected game run; transient probes via `DriverAvailable()` still open/close).
- Reads `BootId` from HKLM PrefetchParameters; derives key/token identically to driver (`Mix`, `MixKey`, `MakeNameToken` at lines 326-366).
- Handoff struct (`MapperHandoff`, lines 584-603) packed byte-for-byte with `rr_mapper.h`; magic `0x524D70314B434B55`; `sleepOriginal[16]`/`sleepLength` fields retained though unused in vtable path.
- Client does no registry writes. All R/W/alloc/protect/thread requests go through the WmPort IOCTLs listed in 3.4.

---

## 6. What EAC's Kernel Driver Can Enumerate (mapping artifact → detection)

| Enumeration capability | What it sees for this build | Verdict |
|---|---|---|
| Loaded module list (`PsLoadedModuleList`, `NtQuerySystemInformation(SystemModuleInformation[Ex])`, `EnumDeviceDrivers`) | `kernel-mode.sys` image absent; no driver file in `System32\drivers` | **Blind to image via module list**; only object/memory/thread artifacts expose it |
| Driver objects (`\Driver` directory / `ObQueryDirectoryObject` / `ObReferenceObjectByName`) | `\Driver\<8hex>[1-9]` created via `IoCreateDriver`; `DriverStart`/`DriverSize`/`DriverSection` expected NULL/0 (no module association); driver object persists for boot, duplicated on re-map | **Strong indicator**: orphan driver object not corresponding to any loaded module |
| Device objects (`\Device` directory, `IoGetDeviceObjectPointer`, object type `IoDeviceObjectType`) | `\Device\<8hex>[1-9]` type `FILE_DEVICE_UNKNOWN` (0x22), `FILE_DEVICE_SECURE_OPEN`, `DO_BUFFERED_IO` set, `DO_DEVICE_INITIALIZING` cleared, no symlink, owning driver = orphan driver object; default DACL (no explicit SD) likely openable; key derivable from HKLM `BootId` | **Strong indicator / probe-able**: random 8-hex unrecognized device with raw custom IOCTLs 0x2922xx |
| Unloaded drivers (`MmUnloadedDrivers`) & `PiDDBCacheTable` | WmPort never loaded normally → absent. iqvw64e loaded/unloaded by kd2; kd2 log claims trace cleaning but implementation is obfuscated/unverified (and `cleanup=0` string suggests toggle) | **Residual risk** if cleanup misses entries (build-dependent pattern scanning); EAC known-vulnerable-driver blocklist |
| Kernel threads (`PsGetNextProcessThread`, thread-create notify) | Transient system thread in PID 4 executing `WmStartup`/`WmInit` from unbacked mapped image; terminates at end of startup. No persistent WmPort kernel thread. If `WM_IO_THREAD` used: new usermode thread in game created by kernel handle, `Win32StartAddress = kernel32!LoadLibraryW`, `RCX` = private RW path buffer; `WM_IO_HIJACK` modifies existing thread's RIP/RCX | **Strong if observed at map time**; steady-state no thread. Thread-start module mismatch is the key signal |
| Kernel memory / pool (`BigPool` / executable unbacked page scan, PE hunt) | Mapped image 0x8000 bytes in executable kernel memory outside all module ranges; likely retains MZ/PE header + `INIT` import names (`MmCopyVirtualMemory`, `IoCreateDriver`, `RtlCreateUserThread`, `KeStackAttachProcess`, `PsGetContextThread`, `PsSetContextThread`, `ZwProtectVirtualMemory`, `ZwAllocateVirtualMemory`, `MmMapIoSpaceEx`); no pool tag from WmPort itself (allocation owned by kd2/iqvw64e path) | **Strong indicator**: unbacked executable pool with toolkit import fingerprint |
| Callbacks (`PsSetCreateProcessNotifyRoutine`, `LoadImageNotify`, `ObRegisterCallbacks`, registry callbacks) | WmPort registers **none**; no handle stripping by this driver; EAC's own callbacks intact | **No callback-based detection from this driver**; conversely WmPort does not strip EAC handles |
| Handles (`SystemExtendedHandleInformation`, object handle tables) | Loader holds user-mode handle to `\Device\<8hex>` while injecting (SystemHandleInformation shows process → device object); driver's process/thread opens use `OBJ_KERNEL_HANDLE` (kernel handle table, not game's user handle table) and are short-lived | Medium (loader is separate unelevated process; handle closed before/around game run per `ReleaseDevice`) |
| Target process memory/VADs & module integrity | Private unbacked pages in game: mapper RWX image (0x1e000), internal RX/RW image (relocated, headers zeroed), raw blob RW, stub RX, status RW, handoff/path RW; no PEB `Ldr` entries for either mapped DLL; `dxgi.dll` vtable slot 8 pointing outside `dxgi.dll`; dxgi `.rdata` physical page modified (no protection flip in primary path); internal `.rdata` strings + user-mode hook state; TEB `TlsSlots` slot pointing at unbacked block; dynamic function table entry | **Strong**, provided EAC inspects private executable VADs, vtable/module integrity, TEB, and in-process strings. Physical-write path was specifically chosen to avoid the protection-change watch noted in `wm_drv.c:342-344` |
| Registry / file / services | WmPort driver writes nothing. kd2 user-mode side creates/removes temporary service key + temp file for iqvw64e; `kd2.log` remains on disk; unsigned `kernel-mode.sys` / `driver.sys` / `kd2.exe` / `rr_mapper.dll` on disk; `map-driver.cmd` invoked elevated via `runas`, `taskkill /F /IM kd2.exe`; `RobRunLoader.exe` contains delivery-folder strings (`kd2`, `kernel-mode`, `map-driver`, `WmPort`, `Present vtable`, `SC_MAP_ONLY`) | Disk/forensic/process-chain indicators; likely outside EAC's runtime kernel scope but relevant to manual/forensic review |
| Process attach / APC | `KeStackAttachProcess` in `WmTranslatePhysical` + `WmThreadRegs`; no APC queueing; `MmCopyVirtualMemory(KernelMode)` requires no target handle and creates no visible usermode handle | Not separately observable in steady state; no APC artifact |

---

## 7. Stale Documentation and Leftover Artifacts (hygiene)

1. **`README.md` is stale relative to `wm_drv.c`/`kernel_inject.cpp`:**
   - Claims `reg query HKLM\SYSTEM\WmPort /v BootState` and `BootState=0x0 Stage=0x3`. Current driver never writes registry; no `\SYSTEM\WmPort` key path exists in source/binary. If an older build ever ran on the test host, that key may still exist and is a direct driver residue — not verifiable without live host query (not performed).
   - Claims `\Device\WmPort9`…`\Device\WmPort1` names and `\\.\WmPort` DOS link. Current driver uses BootId-derived 8-hex token names (`\Device\<token>[1-9]`), creates **no symbolic link**, and client opens `\Device\...` directly.
   - Mechanism section describes `LoadLibraryW` injection (`InjectByPid`); the live protected launch uses `VtableInject` manual map with no `LoadLibrary` and no new thread. README also references `..\1_run\` copy targets not present in this tree.
2. **`kd2.log`** remains in the delivery folder despite `map-driver.cmd`'s `del /q kd2.log` — contains exact local timestamps of two successful vulnerable-driver load/map/unload cycles and two failed attempts. Plain-text forensic evidence of BYOVD use.
3. **`kd2.exe` metadata:** unsigned, Rich header not stripped, PGO debug entry (type 13, `GCTL`), timestamp 2026-11-19; embeds full signed Intel iqvw64e image. `kd2.cfg`/`cleanup=0` strings; no `kd2.cfg` present. `map-driver.cmd` kills kd2 with `taskkill /F /IM kd2.exe` (may prevent graceful log deletion → explains leftover log).
4. **Legacy `SmxRing` chain in `KernelDelivery\driver\` + `install-driver.cmd` + `install.log`:**
   - `SmxRing.sys` (9,592 bytes, signed with local self-signed cert `CN=Bench SmxRing`, `SmxRing.pfx` private key present in repo, password `bench`), `SmxRing.inf`, `.cer`, `.pfx`, `.obj`, `.vcxproj`.
   - `SmxRing.c`: `\Device\SmxRing` + symbolic link `\??\SmxRing`; `IOCTL_SMX_INJECT = CTL_CODE(FILE_DEVICE_UNKNOWN, 0x800, METHOD_BUFFERED, FILE_ANY_ACCESS)` = `0x222000`; `IOCTL_SMX_PING` = `0x222004`; uses `MmGetSystemRoutineAddress("ZwCreateThreadEx")`, `KeStackAttachProcess` allocation, `ZwOpenProcess(PROCESS_ALL_ACCESS)`, thread start at caller-supplied `LoadLibraryW`. Has `DriverUnload` deleting symlink/device.
   - `install-driver.cmd` creates LocalMachine code-signing cert, runs `bcdedit /set testsigning on`, `sc create SmxRing type= kernel binPath= ...SmxRing.sys`, `sc start SmxRing`. `install.log` confirms cert creation, signing, test-signing set, `CreateService` succeeded, `StartService` failed with error 577 (unsigned/untrusted after no reboot), then instructs reboot.
   - Host-state residues possible if this was ever run: `testsigning` in BCD, LocalMachine `My`/`Root` cert `CN=Bench SmxRing`, `HKLM\SYSTEM\CurrentControlSet\Services\SmxRing`, leftover `SmxRing.sys`. Testsigned environment was explicitly tied to EAC error 30007 in README; should be confirmed cleaned on any host used for protected launches.
5. **Client/header drift:** `kernel_inject.h:28-34` says `ManualMapInject` fires "a one-shot Sleep hook"; implementation patches `kernel32!Sleep` in place with a permanent jmp to mapper entry and never restores original bytes. `wm.h` comments reference `2_src_port/rr_mem.c` and `aio_launcher.c` not present in this tree. `WmAllocAtRemote`/`WmProtectRemote` skip protection validation; `WM_IO_ALLOC_AT` allows arbitrary protection values.

---

## 8. Limitations / Not Verified

- No runtime execution; the driver was not loaded and no live system queries were made. Findings about `IoCreateDriver`/`IoCreateDevice` object visibility and `DriverStart == NULL` are derived from documented Windows semantics + source; not observed on a live object directory.
- Whether kd2 zeroes `PiDDBCacheTable` / `MmUnloadedDrivers` entries for iqvw64e (or only service key/temp file) could not be confirmed statically because its strings are obfuscated; the log text claims "Cleaning driver traces" in both phases. Whether Windows vulnerable-driver blocklist / HVCI would block iqvw64e on the current host is untested (log shows it loaded successfully on 2026-12-15/16 local timestamps).
- Whether the manually mapped kernel image retains its PE headers in memory depends on kd2's mapping implementation; kdmapper-family mappers normally map headers, and WmPort performs no header scrubbing of its own (it cannot; it has no mapping cleanup code). Treat as high-likelihood, not observed.
- `MmMapIoSpaceEx` on RAM PFNs via `WM_IO_WRITE_PHYS` is assumed to function per code intent; not verified on this machine (Hyper-V/HVCI/EPT may alter behavior).
- Whether current host has leftover `HKLM\SYSTEM\WmPort`, `SmxRing` service/cert, `testsigning on`, or a stale `kd2.log` outside the repo was not checked.

---

## 9. Source Reference Index

- `KernelDelivery\WmPort\wm_drv.c`: salts/derivation 178-245; remote copy 249-287; physical read/write 290-367; alloc/thread/context/hijack/protect 372-602; image base 604-626; dead veil code 630-859; dispatch 863-1187; init 1191-1234; startup/entry 1238-1303.
- `KernelDelivery\WmPort\wm.h`: wire/IOCTL constants 19-40; packed structs 42-160.
- `KernelDelivery\WmPort\build_driver.bat`: flags `/W3 /O2 /Gy /Brepro /MT /GS-`, `/NODEFAULTLIB /DEBUG:NONE /OPT:REF /OPT:ICF`, `strip_pe_debug.py` run before copy.
- `KernelDelivery\mapper\rr_mapper.c`: section map 83-98; import resolve + string scrub 102-133; relocations 135-162; export lookup 164-179; section protections 184-207; TLS/TEB slot 218-288; `MapAndInit` 321-511 (alloc 354-359, RWX + CRT 420-450, `RtlAddFunctionTable` + export scrub 457-488, protections + header/blob scrub 490-504).
- `KernelDelivery\mapper\rr_mapper.h`: handoff/flags/state 5-51.
- `KernelDelivery\inject\kernel_inject.cpp`: `Device` + key/token/probe 87-384; PEB walk/remote export 399-504; `StageMapper` 618-830; dxgi probe 848-909; vtable stub 914-943; `PatchSlot` 949-970; `VtableNoopTest` 975-1018; `VtableInject` 1022-1274; `ManualMapInject` 1276-1299; `InjectByPid` 1310-1361.
- `loader\driver_bootstrap.cpp`: elevated `map-driver.cmd` launch via `ShellExecuteExW("runas")`, 15×400 ms `DriverAvailable()` polling (lines 14-16, 59-100, 116-133).
- `KernelDelivery\WmPort\kd2.log`: full run log (20 lines).
- `KernelDelivery\install-driver.cmd`, `install.log`, `driver\SmxRing.c`: legacy SmxRing artifacts (test-signing, cert, service, device/symlink, IOCTL `0x222000`/`0x222004`).
