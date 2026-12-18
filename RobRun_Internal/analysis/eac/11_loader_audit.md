# Loader Audit — `--protected` Option 1 (EAC-facing observable surface)

Date: 2026-12-16
Scope: `loader/loader_main.cpp`, `loader/dll_loader.cpp`, `loader/driver_bootstrap.cpp`, `loader/*.h`, `KernelDelivery/inject/kernel_inject.{h,cpp}`, `KernelDelivery/mapper/rr_mapper.{c,h}`, `KernelDelivery/WmPort/*`, `tools/RobRunLoader.exe`, `tools/rr_mapper.dll` (plus `tools/RobRunInternal.dll` only where its load/behaviour is caused by the loader).
Method: source review + static PE/string inspection + read-only host state checks. No loader was executed and no repo files were modified by this audit.

Caution: another process had an idle interactive `tools\RobRunLoader.exe` running (PID 10008, started 18:11:00, no arguments, parent `cmd.exe` 8444). It was only inspected read-only and was not touched.

---

## 1. Bottom line

With `rr_mapper.dll` present beside `RobRunLoader.exe`, `--protected` (and interactive Option 1) is **threadless in the game process, skips `VirtualAllocEx` / `CreateRemoteThread`, skips the `cache_<pid>.tmp` markers, skips `HKCU\Software\SysCache`, and does not load `RobRunInternal.dll` through `LoadLibraryW` / PEB**. That part of the claim is real.

The residual exposure is not in the legacy injection path. It is in:

1. **The WmPort kernel driver** mapped via `kd2.exe` (BYOVD using `iqvw64e.sys`), resident until reboot with no backing module, visible as `\Driver\<token>` / `\Device\<token>` objects, and auto-mapped at launch if not already live.
2. **The `dxgi.dll` `IDXGISwapChain` vtable overwrite via physical-memory write**, followed by a second overwrite to point `Present` at the manually mapped image. The final vtable slot points into private, non-module RX memory.
3. **The manual-mapped payload and leaked staging allocations** (private RX image with scrubbed headers but live strings, zeroed-but-still-committed 2.2 MB RW blob, RW handoff/status pages, `RtlAddFunctionTable` entry, render-thread RIP inside unbacked memory on every `Present`).
4. **Launch lineage / loader process artefacts** (`RobRunLoader.exe` as parent of `start_protected_game.exe`, `SteamAppId`/`SteamGameId` set by the loader, console title `Loader`, temporary `RRVtableProbe` window + D3D11 device in the loader, elevation chain `cmd.exe → kd2.exe` on first launch).
5. **On-disk residue and unsigned binaries**: `kd2.log` still present with the 18:11:05 run, unsigned loader/mapper/payload/kd2/wm_drv binaries, leftover `SmxRing` service and test-signed driver from the earlier test-signing route, stale docs claiming traces are cleaned.
6. **The silent fallback when `rr_mapper.dll` is missing**: it drops straight to the old kernel `LoadLibraryW` thread path (PEB module, new thread, temp markers, volatile registry key, no wait/verification). Every clean claim above is conditional on `rr_mapper.dll` existing next to the loader.

---

## 2. Prioritized findings

### P0-1 — Unbacked WmPort kernel driver + BYOVD bootstrap visible to EAC's kernel component

Files: `loader/driver_bootstrap.cpp`, `loader/loader_main.cpp:639-642,971-994`, `KernelDelivery/WmPort/map-driver.cmd`, `KernelDelivery/WmPort/wm_drv.c`, `KernelDelivery/inject/kernel_inject.cpp:93-134,1301-1304`.

- `--protected` calls `BootstrapKernelDriver()` **before** creating `start_protected_game.exe` (`loader_main.cpp:642`). If `DriverAvailable()` is false, it locates `KernelDelivery\WmPort\map-driver.cmd` relative to the loader exe and runs it through `ShellExecuteExW(..., lpVerb="runas", ...)` — one UAC consent, then an elevated `cmd.exe` console.
- `map-driver.cmd` runs `kd2.exe "kernel-mode.sys"`, then `taskkill /F /IM kd2.exe`, then `del /q kd2.log`. `kd2.exe` loads the signed Intel vulnerable driver (`iqvw64e.sys` strings in `kd2.exe`: `iqvw64e.pdb`, `Nal Windows Driver ...`, Symantec timestamp signer), maps `kernel-mode.sys`, unloads the vulnerable driver, and exits.
- **EAC's service / kernel driver is a boot-time service, not something the game launch starts.** "Before the EAC session is live" only means before `start_protected_game.exe`; `kd2.exe` + `iqvw64e.sys` load is still visible to an already-running EAC service/kernel driver via process creation, image load, and driver-load telemetry/callbacks.
- `wm_drv.c` creates a real driver object through `IoCreateDriver(\Driver\<8hex>[N], WmInit)` from a system thread started in `DriverEntry` (`wm_drv.c:1243-1303`), and `IoCreateDevice` creates `\Device\<8hex>[N]` (`wm_drv.c:1191-1234`).
  - `<8hex>` = `SplitMix64(BootId ^ 0xA7C41E63)` (high 32 bits as hex), where `BootId` is read from `HKLM\SYSTEM\CurrentControlSet\Control\Session Manager\Memory Management\PrefetchParameters\BootId`.
  - The IOCTL key `g_key` = `SplitMix64(BootId ^ 0x5D3A17C9)` (same salt as `kernel_inject.cpp`).
  - No symbolic link / DOS device is created. `kernel_inject.cpp`'s comment about `\\.\WmPort` is stale; the client probes `\Device\<token>9` down to `\Device\<token>`.
  - No registry key is written by the driver. The `HKLM\SYSTEM\WmPort` / `BootState` / `Stage` query in `KernelDelivery/README.md` is from an older driver and will not exist.
  - The mapped driver has **no module backing** in `PsLoadedModuleList`, is resident until power-off, has no unload path (`WM_IO_UNLOAD` is a no-op success), and each `kd2` re-map adds another `\Driver\...N` / `\Device\...N` pair (suffix 1..9; client opens the highest-numbered live one).
- Driver exposes powerful primitives to any caller with the BootId-derived key: process memory R/W, allocation, protection change, PEB leak, thread creation (`RtlCreateUserThread`), thread hijack, batch read, and **physical page write** (`WM_IO_WRITE_PHYS`, `wm_drv.c:342-367`). `WmCreateClose`/`WmDispatch` enforce only the shared key (`wm_drv.c:863-891`), no per-process/caller restriction.
- `WM_IO_VEIL` (process-list unlink) source remains in `wm_drv.c:628-859` but dispatch returns `STATUS_SUCCESS` without acting (`wm_drv.c:1169-1171`). No `Veil` string exists in `tools\RobRunLoader.exe` or the compiled driver.
- Client-visible device probing: `Device::Open()` calls `NtCreateFile` on `\Device\<token>9..0` and sends an `IOCTL` self-read (`KeyWorks`) each time. `DriverAvailable()` opens a local `Device` (open + probe + close), then `StageMapper` opens the shared device again and keeps it open until `ReleaseDevice()` after `VtableInject` returns (`loader_main.cpp:739`).

Why EAC cares: driver objects with no corresponding loaded kernel module, a `FILE_DEVICE_UNKNOWN` device object with a BootId-derived name, and a BYOVD load during an active EAC service are all standard anti-cheat kernel telemetry. The BootId-derived names are not secret from a kernel component (and the derivation is in the unsigned loader binary on disk).

### P0-2 — `dxgi.dll` `IDXGISwapChain` vtable is overwritten through physical memory; final `Present` slot points into unbacked private RX memory

Files: `KernelDelivery/inject/kernel_inject.cpp:945-970,1022-1274`, `KernelDelivery/WmPort/wm_drv.c:289-367`, `tools/rr_mapper.c:100-133,184-207` (source `KernelDelivery/mapper/rr_mapper.c`), `src/main.cpp:391-415`.

- `VtableInject` first probes `dxgi.dll` in the **loader** via `ProbeDxgiVtable()` (`kernel_inject.cpp:848-909`): creates window class `RRVtableProbe`, creates a 64×64 `WS_OVERLAPPEDWINDOW` window titled `""` (not visible), creates a real hardware `ID3D11Device` + `IDXGISwapChain` with `D3D11CreateDeviceAndSwapChain`, records `vtableRva`, `Present` slot 8, `ResizeBuffers` slot 13, then tears the window/device down. The loader therefore creates a GPU device and a temporary window/class in its own process before every protected injection.
- `ProbeDxgiVtable` assumes the DXGI module/vtable RVA is session-wide and uses the loader's `dxgi.dll` base/RVA against the target's `dxgi.dll` base found by kernel PEB walk (`kernel_inject.cpp:1045-1055`).
- `PatchSlot()` (`kernel_inject.cpp:949-970`) writes the 8-byte slot via `Device::WritePhysical` first. Fallback is `ZwProtectVirtualMemory(RW) → write → restore` through the driver.
- `WmWritePhysical` (`wm_drv.c:345-367`) walks the target's page tables using CR3/CR4 (`WmTranslatePhysical`), takes the hardware PFN, calls `MmMapIoSpaceEx(page, 0x1000, PAGE_READWRITE)`, copies the bytes into the mapped physical page, and unmaps. **It never breaks copy-on-write / never makes the image page private.**
  - If the `dxgi.dll` vtable page is still the shared file-backed image page (the normal state for `.rdata`; nothing else had written it), this writes the **shared physical page** used by other processes mapping the same image page, not just the game's address space. That is both a system-wide correctness hazard and a page-integrity anomaly for any process/EAC check that compares `dxgi` pages to their disk backing.
  - Even if the PTE happened to be private at that moment, the target's `dxgi` vtable no longer matches its disk image, and `ZwProtectVirtualMemory` is deliberately avoided because a protection flip on that page is a known watched event (`wm_drv.c:342-344` comment). This code path shifts detection risk from a protection-change event to a file-backed page mismatch / `MmMapIoSpaceEx` kernel pattern.
- The slot is patched **twice**:
  1. `vtable[8] = stubAddress` (private RX page containing the stub built by `BuildVtableStub`), before the mapper runs.
  2. After the mapper reaches `RR_STATE_MAPPED` and publishes `hookPresent`, `vtable[8] = hookPresent`, which is `RobRunInternal!PresentDetour` inside the manually mapped private image.
- `ResizeBuffers` (slot 13) is only patched when env `SC_PATCH_RESIZE=1` (`kernel_inject.cpp:1240-1243`); default leaves it pointing at `dxgi`. `Present` is always redirected.
- A present-time check of the `IDXGISwapChain` vtable (or of the `Present` pointer/return address) sees a pointer outside `dxgi.dll` and outside every loaded module.

### P1-1 — Manual map leaves multiple private, non-file-backed regions and an unwind-table registration in the game

Files: `KernelDelivery/inject/kernel_inject.cpp:618-1043`, `KernelDelivery/mapper/rr_mapper.c:321-511`, `src/main.cpp:388-415,417-436`.

Staging allocations done through the kernel driver into `ROB RUN.exe` (all `ZwAllocateVirtualMemory` in target; no usermode game handle):

| Region | Size | Protection | Contents / state | Freed? |
|---|---:|---|---|---|
| Mapper image (`rr_mapper.dll`) | `0x1E000` (preferred base `0x180000000`, fallback any + reloc) | `PAGE_EXECUTE_READWRITE` at alloc; header page zeroed by mapper; **section protections never re-applied** | Headers+`.text/.rdata/.data/.pdata/.fptable/.reloc` of mapper; strings like `rr_mapper.dll`, `MapAndInit`, `RobRunInternalInit`, `g_rrHandoff`, CRT RTTI remain in `.rdata` | No (lives for process) |
| Raw `RobRunInternal.dll` blob | `SizeOfImage` (`0x216000` ≈ 2.18 MB) | `PAGE_READWRITE` | Full raw PE written, later zeroed (`rr_zero_guarded(blob, internalSize)`) — **committed RW page remains** | No |
| Handoff block | `len(path)*2 + 0x100 + sizeof(RR_HANDOFF) + 0x100` (~1 KB) | `PAGE_READWRITE` | Absolute DLL path (`...\RobRunInternal.dll`), `"RobRunInternalInit"`, magic `0x524D70314B434B55`, blob ptr/size, `pathAddress`, `sleepAddress` + 16 original bytes at `kernel32!Sleep`, `mapperBase`, `realPresent`, `vtableSlot` (`&vtable[8]`), `hookPresent`, `hookResize`, state/result | No |
| Vtable stub page | `0x1000` | `RW` → `RX` before slot arm; stays RX | First `0x100` cleared; stub code (`BuildVtableStub`) + status block at page base | No |
| Status page | `0x1000` | `PAGE_READWRITE` | Mapper progress/state, `hookPresent`/`hookResize`, trace marker/counter; first `0x100` cleared | No |

In-game actions on the render thread when the first `Present` hits the stub (`MapAndInit`):

- `h->state = MAPPING`; allocates `VirtualAlloc(preferredImageBase, SizeOfImage, RW)` and falls back to arbitrary base. Note both DLLs are linked with preferred base `0x180000000`; if the mapper got its preferred base, the payload's preferred allocation necessarily collides and the payload is relocated to a random base. If mapper allocation had already failed, payload may or may not land at `0x180000000`.
- Copies sections, applies base relocations, resolves imports via `GetModuleHandleA`/`GetProcAddress` against existing modules (so no loader API and no new PEB module entry), then **zeroes every import name string and import DLL name string** in the mapped image.
- Publishes `g_rrHandoff` export slot, zeroes raw blob headers and the mapper's first `0x1000` header page (`rr_zero_readonly_guarded` on `h->mapperBase`). Mapper **section data is not scrubbed**, only its header page.
- TLS: allocates a separate RW block via `VirtualAlloc(NULL, total, RW)`, copies the image TLS template, writes the slot directly into the TEB TLS array (`teb + 0x1480`; picks highest free index 63..0), sets `tls->indexAddress` (`rr_mapper.c:227-288`). This assumes the TEB's inline slot table is the active one (true when `ThreadLocalStoragePointer` points at it); it is an unbacked RW allocation with no module association.
- `VirtualProtect(image, imageSize, PAGE_EXECUTE_READWRITE)` for the entry point. Calls image entry `_DllMainCRTStartup(image, DLL_PROCESS_ATTACH, h)`. Because `g_rrHandoff` is set before entry, `DllMain` takes the manual-map branch (`src/main.cpp:427-436`): no worker thread, no crash-filter install, `BeginSession("protected(manual-map)")`, returns TRUE.
- Calls exported `RobRunInternalInit(h)`, which writes `hookPresent = &PresentDetour`, `hookResize = &ResizeDetour` into handoff and status, returns 1. No `InitThread` / `CreateThread` is created on this path.
- Calls `RtlAddFunctionTable(image + .pdata VA, count, imageBase)` — **registers the private mapping as a dynamic function table with ntdll**. SEH/unwind works across the mapped image, and the entry is a non-module address range in the dynamic function table list (visible in-process and to kernel stack walkers).
- Zeoes export name strings and export DLL name, applies section protections from section characteristics (`RX`/`RW`/`R`; header page `PAGE_READONLY`), zeroes image headers (`SizeOfHeaders`, likely 0x1000), re-zeroes the raw blob.
- Sets `state = MAPPED` (2) and returns; stub jumps to `realPresent`.

Resulting in-game artifacts after the loader exits:

- Present vtable slot 8 → `RobRunInternal!PresentDetour` in a private RX allocation with no `MZ` header at base.
- Private RX image region (~2.18 MB, no module backing) with strings/code intact; import/export names scrubbed; header page zeroed.
- Private RX mapper image region (`0x180000000` or relocated) still containing mapper `.text`/`.rdata`; its header page zeroed.
- Committed RW regions: zeroed raw blob (2.18 MB, never released), handoff block, status page, TLS block.
- One `RtlAddFunctionTable` entry pointing at the private image's `.pdata`.
- No new PEB module entry, no new thread count, no `RobRunInternal.dll` file handle/section held by the game.
- Every frame, `PresentDetour` executes from the private RX region on the game's render thread. Any kernel/in-process sample of the render thread's RIP or stack during `Present` can land outside all loaded modules. "Threadless" removes the thread-start signal; it does not remove the unbacked-execution signal.

### P1-2 — Loader process, launch lineage, window/console, and environment visible around the launch

Files: `loader/loader_main.cpp:37-53,494-500,609-789,973-994`, `loader/driver_bootstrap.cpp:59-100`, `KernelDelivery/inject/kernel_inject.cpp:848-909`.

- Loader is a console-subsystem binary (`Subsystem=3`) with manifest `requestedExecutionLevel level='asInvoker' uiAccess='false'`. `InitConsole()` calls `SetConsoleTitleW(L"Loader")`; in a new console or attached console the title becomes `Loader`. Console output includes line-by-line delivery details (staging addresses, dxgi bases, "patched through physical page", "Present vtable delivery committed", etc.). In `--protected` the process exits right after success (`WaitBeforeExitIfNeeded(!ok)` with `ok=true`); in interactive Option 1 it stays at the menu.
- Process creation: `CreateProcessW(launcherPath, "\"<launcherPath>\" \"<exePath>\"", ..., CREATE_NEW_PROCESS_GROUP, env=NULL, workDir=<game exe dir>)`. No `CREATE_SUSPENDED`, no handle inheritance, no redirected stdio. The child is `start_protected_game.exe` whose **parent is `RobRunLoader.exe`**, not `steam.exe`.
- Before spawning, loader sets in its own environment (inherited by `start_protected_game.exe` and its children): `SteamAppId=4262460`, `SteamGameId=4262460` (`loader_main.cpp:657-658`). In the primary vtable path it does **not** set `SC_LAUNCH`, `SC_APPINIT`, or any other custom variable.
- Loader reads Steam install info at startup (`loader_main.cpp:140-162`): `HKCU\Software\Valve\Steam` → `SteamPath` (tries `KEY_READ|KEY_WOW64_32KEY` first, then plain `KEY_READ`) and `HKLM\SOFTWARE\Valve\Steam` → `InstallPath` (same fallback), then `GetFileAttributesW` on `steamapps\common\Rob Run\ROB RUN.exe` under those roots and hard-coded `C:\Program Files (x86)\Steam`, `C:\Program Files\Steam`, `D:\SteamLibrary`, `E:\SteamLibrary`. This happens even when `--exe` is supplied. `launcherPath` defaults to `<dir of exePath>\start_protected_game.exe`.
- Startup checks: `ValidateDll(dllPath)` opens `RobRunInternal.dll` with `GENERIC_READ`, `FILE_SHARE_READ|WRITE|DELETE`, reads DOS/NT headers, closes (`dll_loader.cpp:189-225`). `steam.exe` presence is checked via process snapshot (warning only if absent). No existing-instance guard in `--protected`: `interactive` is passed `false` (`loader_main.cpp:1094`), so the "terminate existing game/launcher?" branch is skipped. `WaitForProtectedGame` picks `running.front()` — the first `ROB RUN.exe` returned by `CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS)` — with no parent/child check. A pre-existing or stale `ROB RUN.exe` can be latched onto, while the new launcher is still starting, and a visible window belonging to that PID satisfies `HasVisibleWindowForPid`.
- Polling: every 25 ms up to 30 s, `CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS)` + `Process32First/Next` looking for exact `ROB RUN.exe`; also `GetExitCodeProcess` on the launcher handle. After detection, polls `GetExitCodeProcess` + `EnumWindows`/`IsWindowVisible`/`GetWindowRect` (>120×120) up to 90 s, then hard `Sleep(3000)` before staging. It does **not** wait for `GameAssembly.dll` in this path (that is `--launch` only).
- Handles held while waiting: `pi.hThread` + `pi.hProcess` for `start_protected_game.exe` (opened by `CreateProcessW` with full process/thread access), toolhelp snapshots opened/closed each poll, no handle to `ROB RUN.exe`. During staging/injection: plus kernel device handle `\Device\<token>` held in `kernel_inject.cpp`'s `Shared()` `Device`, released by `ReleaseDevice()` immediately after `VtableInject` returns (`loader_main.cpp:739`), then launcher handles are closed. On mapper failure diagnostics only, `OpenProcess(SYNCHRONIZE|PROCESS_QUERY_LIMITED_INFORMATION, gamePid)` is opened and closed (`kernel_inject.cpp:1184-1193`).
- Loader-created window/class: `RRVtableProbe` class + hidden 64×64 window `""` + D3D11 hardware device and swapchain in the loader process during `ProbeDxgiVtable`, destroyed before staging. The loader statically imports `d3d11.dll` (which pulls `dxgi.dll`), so both are in the loader's module list for its whole lifetime. Live idle loader observation confirmed `d3d11.dll`, `dxgi.dll`, and NVIDIA overlay `nvspcap64.dll` loaded.
- Loader's post-attach output checks whether any `start_protected_game.exe` is still in the process snapshot to decide "EAC session active" vs "launcher no longer running". This is name-only, not a handle to EAC.

### P1-3 — On-disk binaries, strings, kd2 residue, and stale docs

Static inspection of `tools\`:

| File | Size | Signature | SHA-256 | Notes |
|---|---:|---|---|---|
| `RobRunLoader.exe` | 291,840 | NotSigned, no cert table | `0594212B96FD9FC307463E25183A4FCD5648DDA20B1F956938771BD69AF7B093` | PE32+ console, ImageBase `0x140000000`, no version resource, no debug dir, TimeDateStamp decodes to 2092-10-18 (`/Brepro`); same binary as `build-protected\Release\RobRunLoader.exe` |
| `rr_mapper.dll` | 107,008 | NotSigned, no cert table | `F61C74E71C59D8E80972BCB6FF3B359D7806C1D5511C95E17BA3A94CB6227736` | PE32+ DLL, ImageBase `0x180000000`, SizeOfImage `0x1E000`, no debug/version, timestamp 2085-09-27 |
| `RobRunInternal.dll` | 1,348,096 | NotSigned, no cert table | `027ABF328C96F880CAA8979C8CE979D399E4A92F92614B86C7985DB7E6DCF133` | ImageBase `0x180000000`, SizeOfImage `0x216000`, timestamp 2068-02-17 |
| `KernelDelivery\WmPort\kd2.exe` | 224,256 | NotSigned | `9747005AF344961EDE64A4A76E1452E56DB7B34BB58C370F537DD851ADE57395` | Embeds/loads `iqvw64e.sys` (NAL/Intel vulnerable driver); logs to `kd2.log` |
| `KernelDelivery\WmPort\kernel-mode.sys` / `driver.sys` / `x64\Release\driver.sys` | 13,824 | NotSigned | `007E49B551DDFE83B05CE42B22924383906696EB07CAE5CA3CF31B209C04EC0D` | All three identical; WmPort driver |
| `KernelDelivery\driver\SmxRing.sys` | 9,592 | Signed by `CN=Bench SmxRing` (test cert, `UnknownError`) | `E470767991B8DCAE04AF74A7F2E005278AE8618B680524E54A23E75F04327A47` | Legacy test-signing route; not used by loader; service remains registered |

Loader binary surface:

- Static imports: `KERNEL32.dll`, `USER32.dll`, `ADVAPI32.dll`, `SHELL32.dll`, `d3d11.dll`. No WinHTTP/WinINet/WS2_32; no network code.
- Present strings (ASCII/UTF-16) include: `RobRunInternal.dll`, `rr_mapper.dll`, `RobRunInternalInit`, `KernelDelivery\WmPort` (and relative variants), `map-driver.cmd`, `kd2.exe`, `kernel-mode.sys`, `RRVtableProbe`, `Present vtable`, `patched through physical page`, `staged: mapper ... blob`, `WriteProcessMemory`, `VirtualAllocEx`, `CreateRemoteThread`, `LoadLibraryW`, `Software\SysCache`, `cache_%lu.tmp`, `SC_LAUNCH`, `SC_APPINIT`, `SC_MAP_ONLY`, `SC_PATCH_RESIZE`, `SC_VT_NOOP`, `SetConsoleTitleW`, `Loader`, `SteamAppId`, `SteamGameId`.
- No `Veil` string in loader or compiled driver (`WM_IO_VEIL` exists only as a macro/source comment; its dispatch branch is a no-op). `WmPort` appears in the loader only as the folder path `KernelDelivery\WmPort`; the compiled `kernel-mode.sys` does not contain the literal `WmPort`.
- Loader messages reference `fix_eac.bat` and `fix-driver.log`; neither file exists in the repo and no current code creates them.

`rr_mapper.dll` strings: `MapAndInit`, `g_rrHandoff`, `RobRunInternalInit`, `rr_mapper.dll`, `KERNEL32.dll`, `ntdll.dll`, `RtlAddFunctionTable`, `VirtualAlloc`, `VirtualProtect`, `GetModuleHandleA`, `GetModuleHandleW`, `GetProcAddress`, plus static CRT/RTTI and locale tables. Imports only `KERNEL32.dll`. No `RobRunInternal.dll` string (path comes from handoff). Note the C++ static CRT/RTTI strings remain after mapping — the mapper zeroes only its header page, not `.rdata`.

`kd2.log` residue: `KernelDelivery\WmPort\kd2.log` is present at audit time, 974 bytes, mtime 2026-12-16 18:11:05, containing timestamped `[Kd Mapper]` entries ending in `Vulnerable driver loaded`, `Mapping kernel driver`, `DriverEntry STATUS_SUCCESS (0x0)`, `Vulnerable driver unloaded` for 14:22/14:23 (failed loads), 14:25, and 18:11:05. Despite the comment in `map-driver.cmd` ("remove it so launches leave no accumulating history"), the log was not absent after the 18:11 run — either the `taskkill`/`del` sequence raced the file lock or `kd2.exe` was run directly. This is a readable host artifact that names the exact time of the BYOVD and confirms the driver load.

### P2-1 — Missing `rr_mapper.dll` silently downgrades to the old kernel `LoadLibraryW` thread path

Files: `loader/loader_main.cpp:281-346,659-676,730-752`, `KernelDelivery/inject/kernel_inject.cpp:1310-1361`, `KernelDelivery/WmPort/wm_drv.c:480-509`, `src/main.cpp:467-486`, `src/config.h:212-286`.

`manualMap` is just `FileExistsW(exeDir\rr_mapper.dll)`. If that file is absent or renamed, `--protected`:

1. Sets `SC_LAUNCH=1` and `SC_APPINIT=1` in the loader environment (inherited by launcher).
2. Creates volatile `HKCU\Software\SysCache` with `Mode=1` (`REG_OPTION_VOLATILE`).
3. Calls `MarkProtectedLaunch(gamePid, fullPath)` immediately before inject → creates **zero-byte `cache_<pid>.tmp`** (`FILE_ATTRIBUTE_TEMPORARY`) in **both** `%TEMP%` and the directory containing the validated DLL (e.g. `tools\cache_<pid>.tmp`).
4. Calls `rr::kernel::InjectByPid(gamePid, fullPath)`: kernel opens device, resolves `kernel32!LoadLibraryW` in the target (PEB walk of `InLoadOrderModuleList` for `kernel32.dll`; remote export parse only if target base differs from loader's), `WM_IO_ALLOC`s a RW buffer for the UTF-16 DLL path, writes it, then `WM_IO_THREAD` → driver `WmStartThread` → `RtlCreateUserThread` at `LoadLibraryW` with the path in RCX. It returns immediately without waiting for `LoadLibraryW`, without verifying the module load, and without freeing the remote path allocation.
5. `RemoveProtectedMarkers` + `ClearProtectedModeRegistry` delete markers and the volatile key (only after inject returns; hard kill between steps leaves them).

In the game, `RobRunInternal.dll` is then a real loaded module: `LoadLibraryW` maps it, PEB loader list/`Toolhelp` show it, the DLL's `DllMain` sees `SC_APPINIT`/`SC_LAUNCH`/marker and takes the `"protected(loaded)"` path, and creates `InitThread` via `CreateThread`. This is the path `tools\README.txt` itself says EAC's module/hash catalogue flags. The loader prints only a `WARN` before doing it. Any clean claim in this report is **conditional on `rr_mapper.dll` staying beside the loader**.

### P2-2 — Payload-side files in `%TEMP%` / `%LOCALAPPDATA%` / game dir during a protected launch

Files: `src/diagnostics.h:13-56,99-163`, `src/crash_report.h:407-435,564-623`, `src/settings.cpp:295-312,467-559`, `src/main.cpp:363-368`.

- In the manual-map path, `DllMain` sets `silentDiagnostics = true`. `rr::diagnostics::Log()` returns before `OutputDebugStringA` and before `LogHandle()` when `silentDiagnostics` is true and `SC_DEBUG` is not `1`. Therefore on a normal protected launch the payload creates **no `RobRunInternal.log`** in the game directory and emits no debug-string output. (The loader banner saying "Runtime startup is reported separately in RobRunInternal.log" is misleading for this mode; the log only appears if `SC_DEBUG=1` is set or on a non-protected load.)
- The log filename `RobRunInternal.log` is stored XOR-encoded (`^ 0x37`) in diagnostics.h, and the log path is computed from `GetModuleFileNameW(g_selfModule)` with fallback to `GetModuleFileNameW(nullptr)` (the exe path). If `SC_DEBUG=1` is present in the environment, normal logging writes `RobRunInternal.log` next to `ROB RUN.exe` (or next to the real module in fallback LoadLibrary mode).
- On every protected launch, `TryLoadProfile()` → `settings::Initialize()` resolves `%LOCALAPPDATA%\SysCache\profiles\settings.ini` and, if it exists, opens it with `CreateFileW(GENERIC_READ, FILE_SHARE_READ|FILE_SHARE_DELETE, OPEN_EXISTING)`. Current host has `C:\Users\space\AppData\Local\SysCache\profiles\settings.ini` (1,799 bytes, 16/12 17:44). Saving a profile from the menu creates the directory and writes a temp file then `MoveFileExW(REPLACE_EXISTING|WRITE_THROUGH)` to `settings*.ini`.
- **Crash path leaves a file**: when `silentDiagnostics` is on and an unhandled exception reaches `WriteReport`, it creates `%TEMP%\rr_<pid>_<tick>.log` with `CREATE_ALWAYS | FILE_ATTRIBUTE_TEMPORARY`, writes the full report (stack, module bases, markers, recent log ring, `"Protected launch: keeping HasAntiCheat set; data/vtable hooks only"`, runtime strings) and closes it. It does **not** delete the file. `FILE_ATTRIBUTE_TEMPORARY` is only a cache hint; the file persists after process death. A crash under EAC therefore leaves an explicit cheat log in `%TEMP%` named `rr_<pid>_<tick>.log`.
- Loader/mapper themselves create no files in the game directory. `tools\README.txt`'s statement that protected launch writes `cache_<pid>.tmp` / HKCU mode handoff describes the fallback path, not the primary pre-VtableInject path; current code skips both when `rr_mapper.dll` is found (`loader_main.cpp:644-676,728`).
- No named events, mutexes, or pipes are created by loader, mapper, driver bootstrap, or payload (all `std::mutex` usage in payload is in-process only; driver uses no named events/objects besides its device/driver names).

### P2-3 — Privileges and elevation

Files: `loader/driver_bootstrap.cpp:104-133`, `loader/loader_main.cpp`, manifest strings in `tools\RobRunLoader.exe`.

- Loader does **not** call `AdjustTokenPrivileges`, `LookupPrivilegeValue`, or enable `SeDebugPrivilege`/`SeLoadDriverPrivilege`; no such imports/strings exist. `IsProcessElevated()` is defined (`driver_bootstrap.cpp:104-114`) but never called; the loader neither requires nor rejects elevation.
- The kernel load is performed by `kd2.exe` launched with `ShellExecuteExW(..., "runas")` through `map-driver.cmd`, so the UAC-elevated `cmd.exe`/`kd2.exe` carry the admin token and whatever privileges kd2 uses (`NtLoadDriver`/`NtUnloadDriver` imports in kd2). If the user starts `RobRunLoader.exe` elevated, nothing prevents the launcher/game child from inheriting the elevated context, which is both an EAC compatibility issue and a visible token difference.
- No debugger APIs are used by loader code (`IsDebuggerPresent` string comes from the static CRT).

### P3 — Smaller issues / stale text / robustness

- `KernelDelivery/README.md` is stale for the current build: it describes the **Mechanism** as `LoadLibraryW` resolved from the PEB and says the loader "prints `Usermode injection unavailable; switching to WmPort kernel delivery`" then "Kernel injection committed". Current `--protected` prints `Patching Present vtable (threadless manual map).` and never attempts usermode injection; the README's mechanism now describes only the fallback. It also tells the user to `reg query HKLM\SYSTEM\WmPort /v BootState`; current `wm_drv.c` writes no registry, so that key/value does not exist (confirmed absent on host).
- `tools/README.txt` says protected launch markers `cache_<pid>.tmp` and the HKCU mode handoff are one-shot and removed — true only for the fallback path; primary path never writes them. It also calls the kernel transport "probed ... (`..\KernelDelivery\WmPort`)" while `driver_bootstrap.cpp` searches six relative layouts including `KernelDelivery\WmPort` beside the exe.
- `kernel_inject.cpp` comments (DOS link `\\.\WmPort`, "EAC strips PROCESS_VM_OPERATION..." root comment) are from earlier WmPort revisions; current driver creates no DOS link.
- `StageMapper` has no rollback on partial failure: earlier allocations (mapper image, blob, handoff) stay committed in the target if a later step fails; only the status-poll timeout restores the Present slot.
- `tools/` contains `_ga_path.txt` (2 bytes, content `ok`) — a build/packaging remnant, not used by the loader.
- Loader code paths for `--launch`, `--wait`, `--pid`, `--launch-and-attach` still compile/import the classic `VirtualAllocEx` + `WriteProcessMemory` + `CreateRemoteThread` injector (`dll_loader.cpp`), so those injection API names are present in the binary even under `--protected`.

---

## 3. Exact `--protected` Option 1 timeline (happy path, `rr_mapper.dll` present)

1. **Loader init**: console subsystem; `SetConsoleTitleW(L"Loader")`; UTF-8 console CP; reads `HKCU\Software\Valve\Steam\SteamPath` and `HKLM\SOFTWARE\Valve\Steam\InstallPath`; probes candidate `ROB RUN.exe` paths; DLL path defaults to `<loader dir>\RobRunInternal.dll` else CWD.
2. **Validate**: `GetFullPathNameW`; `CreateFileW(RobRunInternal.dll, GENERIC_READ, share R/W/D, OPEN_EXISTING)` → reads PE headers → closes. Checks `ROB RUN.exe` and `start_protected_game.exe` exist via attributes. `steam.exe` process snapshot warning only. (`--protected` is non-interactive: no kill-existing prompt, no `--no-pause` needed on success.)
3. **Kernel bootstrap** (before launcher): `rr::kernel::DriverAvailable()`:
   - `Device::Open`: reads `HKLM\...\PrefetchParameters\BootId`; derives key `Mix(BootId ^ 0x5D3A17C9)` and 8-hex name token `Mix(BootId ^ 0xA7C41E63)`; probes `\Device\<token>9`..`\Device\<token>` with `NtCreateFile(GENERIC_READ|WRITE, FILE_SHARE_READ|WRITE, FILE_OPEN)`; sends a key-check read IOCTL (`WmCtl(0x8A1)`) of `0x5A5A1234` from its own PID to verify the key; closes local probe.
   - If not reachable: finds `KernelDelivery\WmPort\{map-driver.cmd,kd2.exe,kernel-mode.sys}` relative to exe; `ShellExecuteExW("runas", map-driver.cmd, cwd=that dir, SW_SHOWNORMAL)`; waits up to 120 s for cmd exit; then probes `DriverAvailable()` up to 15×400 ms. This step is where UAC prompt, elevated cmd console, `kd2.exe`, `iqvw64e.sys` load/unload, `taskkill /F /IM kd2.exe`, `del kd2.log`, and the timed `kd2.log` write occur.
   - If already live: prints "Kernel transport live." No elevation.
4. **Resolve mapper**: `<loader dir>\rr_mapper.dll` exists → `manualMap=true`. No `SC_LAUNCH`/`SC_APPINIT`, no HKCU write, no markers.
5. **Environment**: `SetEnvironmentVariableW(SteamAppId=4262460)`, `SteamGameId=4262460` in loader process only (not persisted).
6. **Launch**: `CreateProcessW(start_protected_game.exe, "\"<launcher>\" \"<exePath>\"", cwd=game dir, CREATE_NEW_PROCESS_GROUP, inherit=false, env=NULL)`. Process tree: `RobRunLoader.exe` → `start_protected_game.exe` → EAC/game processes. Loader holds launcher `hProcess`/`hThread`.
7. **Wait for game**: Toolhelp snapshot every 25 ms (≤30 s) until any `ROB RUN.exe` appears; grabs first PID. Then waits for visible top-level window of that PID >120×120 (≤90 s) or launcher exit, then `Sleep(3000)`.
8. **Probe dxgi (loader process)**: env check `SC_VT_NOOP`; `ProbeDxgiVtable`: `GetModuleHandleW(dxgi.dll)` (already loaded via static d3d11 import; falls back to `LoadLibraryW`), registers class `RRVtableProbe`, creates hidden `""` 64×64 window, `D3D11CreateDeviceAndSwapChain(HARDWARE, ...)`, records vtable/Present/Resize RVAs against local dxgi base, releases objects, destroys window, unregisters class.
9. **Stage mapper (kernel transport)**:
   - Reads `rr_mapper.dll` and `RobRunInternal.dll` fully into loader memory (`CreateFileW GENERIC_READ`, share READ, close).
   - Opens shared `Device` (re-probes device names, `KeyWorks`), held until step 12 completes.
   - `AllocAt(pid, rr_mapper ImageBase 0x180000000, SizeOfImage 0x1E000, PAGE_EXECUTE_READWRITE)`; on collision `Alloc(any, RWX)` + applies base relocations to the mapper image.
   - Writes mapper headers/sections via chunked `WM_IO_WRITE` (`0x8000` chunks); for each import descriptor `LoadLibraryA(name)` + `GetProcAddress` in loader; writes resolved pointers into target IAT.
   - `Alloc(pid, internal mappedImageSize = 0x216000, PAGE_READWRITE)`; writes full raw `RobRunInternal.dll`.
   - `Alloc(pid, path + 0x100 + sizeof(RR_HANDOFF) + 0x100, RW)`; writes UTF-16 DLL path, `"RobRunInternalInit"`, and handoff block (magic, blob ptr/size, path ptr, status ptr placeholder, Sleep addr, Sleep original 16 bytes, flags=0, mapperBase).
   - PEB-walks target's `kernel32.dll` (up to 40 tries × 25 ms), resolves `Sleep` via PE export parse (fallback local addr); reads 16 bytes at target `Sleep` (40 tries × 25 ms) and stores in handoff (not patched in vtable path).
   - Allocates stub page `0x1000` RW and status page `0x1000` RW; zeroes 0x100 bytes each; builds `BuildVtableStub(entry, handoff, status+4, realPresent)` and writes stub; sets `handoff.initName = statusBlock`; reads back handoff to verify; prints status pre-poll bytes.
   - `WmProtect(stub page, PAGE_EXECUTE_READ)`; reads live vtable, prints probe/target addresses; sets handoff `realPresent`, `vtableSlot` and writes back.
   - `PatchSlot(vtable + 8*8, stubAddress)`: `WritePhysical` (CR3 walk → `MmMapIoSpaceEx` → copy → unmap) or fallback protect/write/restore.
   - Polls 48-byte status block via kernel reads every 25 ms up to 1200 attempts (30 s). Meanwhile in game:
     - Next `Present` enters stub → `MapAndInit` (allocations + mapping + TLS + DllMain + `RobRunInternalInit` + `RtlAddFunctionTable` + header/export/blob scrub + section protections) → returns `MAPPED`; stub restores vec/regs and jumps to `realPresent`.
   - Loader reads `hookPresent`/`hookResize` from status block; `PatchSlot(vtable + 8*8, hookPresent)` → Present now points at `PresentDetour` in the private image. Optional Resize detour only if `SC_PATCH_RESIZE=1`.
   - `WmProtect(stub page, PAGE_EXECUTE_READ)` again; polls status block+36 (marker/count) up to 40×50 ms (2 s); returns success.
10. **Teardown (loader)**: `rr::kernel::ReleaseDevice()` closes `\Device\<token>` handle; `RemoveProtectedMarkers`/`ClearProtectedModeRegistry` (no-ops here); closes launcher `hThread`/`hProcess`; optional 30×120 ms post-attach check of launcher exit/visible window; prints success banner, "EAC session active..." (by process-snapshot name), exits 0.

Total loader-resident window after `start_protected_game.exe`: up to ~90 s waiting for window + 3 s sleep + mapper/stager time (bounded at ~30 s poll + 2 s marker poll). Kernel device is held only during `VtableInject` and released before loader exit.

---

## 4. Observable artifacts by category

### 4.1 Files opened/created (loader)

| Time | Path | Access | Created? |
|---|---|---|---|
| startup | `RobRunInternal.dll` (default beside loader, else CWD) | `GENERIC_READ`, share R/W/D, `OPEN_EXISTING`; reads headers; closed | No |
| startup | candidate `...\steamapps\common\Rob Run\ROB RUN.exe` paths | `GetFileAttributesW` | No |
| startup | `KernelDelivery\WmPort\map-driver.cmd`, `kd2.exe`, `kernel-mode.sys` (if transport absent) | attribute checks, then execute | No |
| bootstrap | `KernelDelivery\WmPort\kd2.log` (by `kd2.exe`) | append log | **Yes** (script tries `del /q kd2.log` afterwards; log still present at audit, 974 B, 18:11:05) |
| bootstrap | `kernel-mode.sys` (by kd2) | map file | No |
| bootstrap | `kd2.exe` itself | loaded image | No (kd2 may drop/delete its own vulnerable driver temp copy; logs "Cleaning driver traces"; not observable in repo/temp after run) |
| injection | `rr_mapper.dll` beside loader | `GENERIC_READ`, share READ, whole file | No |
| injection | `RobRunInternal.dll` | `GENERIC_READ`, share READ, whole file | No |
| injection | `%TEMP%` / game dir | nothing | No (no `cache_<pid>.tmp`, no `rr_*.flag` in primary path) |
| env | `HKCU\Software\Valve\Steam`, `HKLM\SOFTWARE\Valve\Steam` | read-only registry | No |
| env | `HKLM\...\PrefetchParameters\BootId` | read-only registry | No |
| env | `HKCU\Software\SysCache` | not touched in primary path | No |
| driver | registry | none written by `wm_drv.c` | No |
| payload (in-game) | `%LOCALAPPDATA%\SysCache\profiles\settings.ini` | read-only open if exists; Save writes `settings*.ini` via temp+rename | Only on menu Save (profile currently exists) |
| payload (in-game) | game dir `RobRunInternal.log` | not opened on normal protected launch (`silentDiagnostics`); opened if `SC_DEBUG=1` | No normally |
| payload (in-game) | `%TEMP%\rr_<pid>_<tick>.log` | created only on unhandled-exception report | **Yes on crash; never deleted** |

No temp `.sys` drop was found; the driver image is mapped from the repo folder `KernelDelivery\WmPort\kernel-mode.sys` (identical to `driver.sys`).

### 4.2 Registry keys / values

| Key | Primary `--protected` (rr_mapper present) | Fallback (rr_mapper missing) |
|---|---|---|
| `HKCU\Software\Valve\Steam` (`SteamPath`) | Read (`KEY_READ|KEY_WOW64_32KEY`, fallback `KEY_READ`) | same |
| `HKLM\SOFTWARE\Valve\Steam` (`InstallPath`) | Read | same |
| `HKLM\SYSTEM\CurrentControlSet\Control\Session Manager\Memory Management\PrefetchParameters` (`BootId`) | Read (client; driver reads same in kernel) | same |
| `HKCU\Software\SysCache` | Not read/written | Created `REG_OPTION_VOLATILE` with `Mode=1`; deleted value+key after inject attempt; volatile only (no hive flush) |
| `HKLM\SYSTEM\WmPort` | Not created by current driver (README query stale; confirmed absent) | same |
| Services key | Not created by loader/kd2 WmPort path; **`HKLM\SYSTEM\CurrentControlSet\Services\SmxRing` persists on host from earlier manual test-signing install** (`Start=3`, `ImagePath=\??\...\KernelDelivery\driver\SmxRing.sys`, stopped) | same |

Live host check (2026-12-16): `HKCU\Software\SysCache` absent; `HKLM\SYSTEM\WmPort` absent; `AppInit_DLLs` empty and `LoadAppInit_DLLs=0`; `%TEMP%` has no `cache_*.tmp` and no `rr_<pid>_<tick>.log`; `%LOCALAPPDATA%\SysCache\profiles\settings.ini` exists; `SmxRing` service registered/stopped; `KernelDelivery\WmPort\kd2.log` present; game dir has no matching `RobRun*`/`cache_*`/`*.tmp` residue at check time.

### 4.3 Named events / mutexes / pipes / devices

- Loader, mapper, bootstrap: none (no `CreateMutex`, `CreateEvent`, `CreateFileMapping`, `CreateNamedPipe` calls or imports).
- Driver: device object `\Device\<token>` / `\Device\<token>1..9` (`FILE_DEVICE_UNKNOWN`, `FILE_DEVICE_SECURE_OPEN`, `DO_BUFFERED_IO`), driver object `\Driver\<token>` / suffixed; no symbolic link; no DOS device. Created via `IoCreateDevice`/`IoCreateDriver`.
- Payload (game): no named kernel objects; only `std::mutex` in-process.
- Windows: loader's console window (title `Loader` if it owns a console); transient loader window class `RRVtableProbe` + hidden 64×64 window `""` + D3D11 swapchain during probe. Protected payload does **not** create the old `UnityWndClass` dummy device window because `renderer::Initialize()` is skipped when `protectedLaunch` is true (`src/main.cpp:179-183`).

### 4.4 Services / drivers / kernel objects

- WmPort mapped image (`kernel-mode.sys`): no service entry, no symbolic link, no registry, driver object + device object + system thread created in `DriverEntry`; resident until reboot; multiple mappings per boot create suffixed instances. Backing module absent from `PsLoadedModuleList` (kd2 manual mapping, not `NtLoadDriver`).
- `kd2.exe` bootstrap: user-mode process, elevated via `runas`; internally `NtLoadDriver`/`NtUnloadDriver` of the signed Intel `iqvw64e.sys` service, then manual map of `kernel-mode.sys`, then unload + trace cleanup. Manifests as process creation of `RobRunLoader.exe → cmd.exe → kd2.exe`, a console window, UAC prompt if not elevated/admin.
- `SmxRing` kernel service: registered from the earlier test-signing attempt (`KernelDelivery\install-driver.cmd`, `install.log`); stopped at audit time, not used by `--protected`, but its service key/image path under the repo and the `CN=Bench SmxRing` test certificate/driver remain on disk as host residue EAC service/driver can enumerate.

### 4.5 Command lines / process creations

- Loader `--protected`: `"C:\...\tools\RobRunLoader.exe" --protected` (console).
- Loader → launcher: `"<game dir>\start_protected_game.exe" "<game dir>\ROB RUN.exe"` with cwd `<game dir>`, `CREATE_NEW_PROCESS_GROUP`, inherited env including `SteamAppId=4262460`, `SteamGameId=4262460`; parent `RobRunLoader.exe`.
- Loader → elevation (only if driver not live): `ShellExecuteExW("runas", "<...>\KernelDelivery\WmPort\map-driver.cmd", cwd="<...>\KernelDelivery\WmPort", SW_SHOWNORMAL)` → `cmd.exe /c ...map-driver.cmd` → `kd2.exe "kernel-mode.sys"`; script also runs `taskkill /F /IM kd2.exe` and `del /q kd2.log`.
- No child process is created by the mapper or the payload on the primary path; mapper runs on the existing game render thread.
- Fallback path (no `rr_mapper.dll`) creates no extra process either, but starts a new in-game thread via `RtlCreateUserThread` through WmPort.

### 4.6 Handles

- Loader holds `pi.hProcess` + `pi.hThread` for `start_protected_game.exe` from `CreateProcessW` through post-attach check, then closes both.
- Toolhelp process snapshot handles (`CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS)`) opened/closed in every 25 ms wait loop and at the final "EAC session active" check.
- Loader holds `RobRunInternal.dll` and `rr_mapper.dll` file handles only for the duration of `ValidateDll`/`ReadWholeFile` (both closed before/at staging).
- Loader holds kernel device handle `\Device\<token>` in `Shared()` from `StageMapper` through status polling and second Present patch, then `ReleaseDevice()` closes it before success banner/exit.
- No user-mode handle to `ROB RUN.exe` in the primary path; only on failure diagnostics (`OpenProcess(SYNCHRONIZE|PROCESS_QUERY_LIMITED_INFORMATION)`, closed immediately). Driver uses transient `PsLookupProcessByProcessId` references and kernel handles (`ObOpenObjectByPointer` with `OBJ_KERNEL_HANDLE`) that are closed after each operation.
- In-game loaded modules: loader adds **no** module to the game PEB; `RobRunInternal.dll` and `rr_mapper.dll` exist only as private allocations (no file handle held by the game). Mapper's import resolution uses already-loaded `KERNEL32.dll` (and `GetModuleHandleA` names from payload imports: KERNEL32/USER32/GDI32/ADVAPI32, all already present in the game). `LoadLibraryA` calls in the loader are only for the mapper's own `KERNEL32.dll` import descriptor.
- Fallback path: `LoadLibraryW` in game maps `RobRunInternal.dll` as a real module; remote path allocation is never freed; new `InitThread` handle closed immediately by `CreateThread` caller.

### 4.7 DLL names loaded — loader vs game

- **Loader process**: `RobRunLoader.exe`, `ntdll.dll`, `KERNEL32.DLL`, `KERNELBASE.dll`, `apphelp.dll`, `USER32.dll`, `win32u.dll`, `GDI32.dll`, `gdi32full.dll`, `msvcp_win.dll`, `ucrtbase.dll`, `ADVAPI32.dll`, `msvcrt.dll`, `sechost.dll`, `RPCRT4.dll`, `SHELL32.dll`, `d3d11.dll`, `dxgi.dll`, `powrprof.dll`, `IMM32.DLL`, `UMPDC.dll`, `Windows.Storage.dll`, `combase.dll`, `bcryptPrimitives.dll`, `SHCORE.dll`, `shlwapi.dll`, `kernel.appcore.dll`, `uxtheme.dll`, `ole32.dll`, `PROPSYS.dll`, `OLEAUT32.dll`, `clbcatq.dll`, plus GPU/DXGI dependency chain (observed on live idle loader: `urlmon`, `iertutil`, `srvcli`, `netutils`, `SspiCli`, `virtdisk`, `profapi`, `CFGMGR32`, `edputil`, `Wldp`, `pcacli`, `MPR`, `sfc_os`, `ServicingCommon`, `MSCTF`, `dxcore`, `CRYPT32`, `directxdatabasehelper`, `VERSION`, `msasn1`, `cryptnet`, `cryptbase`, `drvstore`, `devobj`, `wintrust`, `imagehlp`, `CRYPTSP`, `rsaenh`, `bcrypt`, `nvspcap64.dll` (NVIDIA ShadowPlay overlay injection), `ntmarta`, `Setupapi`, `nvppex.dll`). The loader never loads `rr_mapper.dll` or `RobRunInternal.dll` as modules; it only reads their bytes.
- **Game process (added by loader/mapper)**: none in the PEB module list. `rr_mapper.dll` is copied into an RWX-then-partially-zeroed private allocation at `0x180000000` (or fallback) and executed at `MapAndInit`; `RobRunInternal.dll` is manually mapped into a `VirtualAlloc` region; its imports resolve against pre-existing `KERNEL32.dll`, `USER32.dll`, `GDI32.dll`, `ADVAPI32.dll`. `dxgi.dll` `IDXGISwapChain` vtable slot 8 is the only existing-module data modified (via physical write), with slot 13 untouched unless `SC_PATCH_RESIZE=1`.

### 4.8 Network

No network activity in the loader path: no WinHTTP/WinINet/WinSock imports or calls, no sockets, no HTTP, no telemetry. D3D11 device creation can load vendor GPU user-mode components (observed `nvspcap64.dll` / `nvppex.dll` in the loader), which is local driver loading, not loader network code. `--steam` uses `ShellExecuteExW("steam://rungameid/4262460")` only when that mode is chosen (not `--protected`).

### 4.9 Window / console titles / debug output

- Console window title set to `Loader` via `SetConsoleTitleW(L"Loader")` (`loader_main.cpp:40`); console subsystem binary.
- Transient hidden window class `RRVtableProbe`, title `""`, `WS_OVERLAPPEDWINDOW`, 64×64, in the loader (`kernel_inject.cpp:858-865`); destroyed before staging. No overlay window from mapper.
- Protected payload does not subclass the game window by default (`RR_WNDPROC=1` opt-in only, and the dummy-device `UnityWndClass` window creation path is skipped when `protectedLaunch` is true).
- `OutputDebugStringA` in `rr::diagnostics::Log` is skipped while `silentDiagnostics` is true (normal protected mode); if `SC_DEBUG=1` is inherited, debug strings and `RobRunInternal.log` become active.

---

## 5. Protected-launch claim verification

| Claim | Source | Verdict |
|---|---|---|
| No `VirtualAllocEx` / `WriteProcessMemory` / `CreateRemoteThread` in `--protected` | `loader_main.cpp:726-753`; `dll_loader.cpp` only used by `--launch/--wait/--pid/--launch-and-attach` | **VERIFIED for primary path** (`rr_mapper.dll` present). Those APIs are still linked/imported into the loader binary (strings present) but not reached by `--protected`. The in-game mapper does call `VirtualAlloc` in-process. |
| Thread started via PEB `LoadLibraryW`? | primary vs fallback | **Not in primary path**: no `WM_IO_THREAD`, no `LoadLibraryW`, no new game thread. **Only the missing-`rr_mapper.dll` fallback** uses kernel `InjectByPid` → `WM_IO_THREAD` → `RtlCreateUserThread` at `LoadLibraryW` (target `kernel32` base resolved by PEB walk; export table parsed only if base differs). |
| Threadless / no new thread in game | `kernel_inject.cpp:1022-1107`, `rr_mapper.c:321-511`, `main.cpp:417-436` | **VERIFIED primary**: no thread creation IOCTL; DllMain manual-map branch returns before `CreateThread`; mapper runs inline from the Present detour; payload adopts on render thread. Caveat: render thread RIP is inside private RX memory during every `Present`. Fallback creates thread + `InitThread`. |
| `RobRunInternal.dll` not registered in PEB / no LoadLibrary | `rr_mapper.c:100-133,354-390` | **VERIFIED primary**: in-process section copy + IAT resolve; export/import strings scrubbed. Caveat: mapper `.rdata` is not scrubbed, headers of mapped image zeroed but private RX pages and strings remain, and `RtlAddFunctionTable` registers a non-module function table. |
| No HKCU `SysCache` / no `cache_<pid>.tmp` markers | `loader_main.cpp:644-676,728` | **VERIFIED primary and live host state clean**: skipped when `rr_mapper.dll` is found. **Fallback** creates volatile HKCU key + temp/DLL-dir markers + env vars. |
| No registry key/service for WmPort | `wm_drv.c`, `map-driver.cmd` | **VERIFIED**: driver writes no registry and creates no service; `HKLM\SYSTEM\WmPort` absent. Residual: unbacked `\Driver\<token>` / `\Device\<token>` objects and resident mapped image until reboot; `kd2.log` left by kd2. README registry query is stale. |
| DSE stays on / no test signing needed | `README.md` | **By design**: kd2 uses signed vulnerable `iqvw64e.sys` load/unload; SmxRing test-signing service is leftover and unused. The BYOVD load itself is the detectable event. |
| No `.text` writes in game modules | `kernel_inject.cpp` | **VERIFIED** for loader/mapper: only `dxgi` vtable slot (data) and stub page are modified by the stager; payload later restricted to data/vtable hooks (`allowInlineFallbacks=false`, `preferDataHooksOnly=true`). Physical-memory write to the vtable page is still an image-page integrity anomaly (see P0-2). |
| No usermode handle into game | loader | **VERIFIED primary** (none held on `ROB RUN.exe`; only launcher `hProcess`/`hThread` and the kernel device handle during injection). **Partial**: on failure diagnostics, `OpenProcess(SYNCHRONIZE|PROCESS_QUERY_LIMITED_INFORMATION)` on game; launcher handle is held for the full wait/attach window. |
| Loader stays unelevated | `driver_bootstrap.h:27-28` | **VERIFIED** loader token is not elevated by code (asInvoker manifest, no privilege calls), but when bootstrap runs it spawns an elevated `cmd.exe`/`kd2.exe` via `runas` and does not check or reject being started elevated itself. |
| No debug privileges (`SeDebugPrivilege`, `SeLoadDriverPrivilege`) | loader sources | **VERIFIED**: no `AdjustTokenPrivileges`/`LookupPrivilegeValue` calls or strings; only the UAC-elevated `kd2` helper has an admin token. |
| "Cleans its own traces" / no accumulating history | `map-driver.cmd` comment, README | **FAILED / unreliable**: `KernelDelivery\WmPort\kd2.log` is present with the 18:11:05 successful-map run; `SmxRing` service and test-signed driver remain from the earlier route; driver objects persist until power-off; re-maps create suffixed instances. |
| No temp files left behind | loader/mapper | **Conditional**: primary loader/mapper leave none (no markers); payload leaves `%LOCALAPPDATA%\SysCache\profiles\settings.ini` (persistent profile) and, on crash only, `%TEMP%\rr_<pid>_<tick>.log` (never deleted). `kd2.log` remains in `KernelDelivery\WmPort`. |
| Unsigned binary on disk / strings | static PE + strings | **CONFIRMED**: `RobRunLoader.exe`, `rr_mapper.dll`, `RobRunInternal.dll`, `kd2.exe`, `kernel-mode.sys` all NotSigned, no version resources/debug dir, `/Brepro` hash-derived timestamps decoding to 2068/2085/2092. Loader strings include `RobRunInternal.dll`, `rr_mapper.dll`, `RobRunInternalInit`, `KernelDelivery\WmPort`, `kd2.exe`, `kernel-mode.sys`, `map-driver.cmd`, `RRVtableProbe`, `Present vtable`, `patched through physical page`, injection APIs. No `Veil` string; `WmPort` only as path string. |

---

## 6. Old behavior comparison

| Era / artefact | What it did | Evidence |
|---|---|---|
| Nov 30 – Dec 1 loaders (`build\startup-diagnostics\before-*-RobRunLoader.exe`, `build\loader-tests\before-bin-*\RobRunLoader.exe`) | Steam launch only / classic user-mode `VirtualAllocEx` + `WriteProcessMemory` + `CreateRemoteThread` injection; no WmPort strings | strings in old loaders contain `VirtualAllocEx`, `CreateRemoteThread`, `LoadLibraryW`; no `WmPort`/`Present vtable` |
| Dec 2–14 protected-launch flags | Old protected-detection wrote `rr_protected_<pid>.flag` marker files; ~200 zero/2-byte files accumulated in `archive\protected-launch-flags` (02–14 Dec). No current binary contains `rr_protected` | archive directory + binary scan |
| Dec 3 `bin\RobRunLoader.exe` | Already had `Present vtable` + `WmPort` delivery strings, including kernel `WmPort start thread at LoadLibraryW` / `Injected via WmPort`; `KernelDelivery\README.md` still describes that as the mechanism and claims loader prints "Usermode injection unavailable; switching to WmPort kernel delivery" | `bin\RobRunLoader.exe` strings; `KernelDelivery\README.md:49-61` |
| Dec 16 current (`tools\RobRunLoader.exe`, 291,840 B, 18:08:50; `rr_mapper.dll` 15/12) | Added `driver_bootstrap.cpp` auto-map of WmPort each boot (previously manual `map-driver.cmd` once per boot per README). Protected launch now stages a threadless Present-vtable manual map via kernel transport; markers/HKCU/env skipped when `rr_mapper.dll` exists; kernel `LoadLibraryW` path demoted to silent fallback | source + strings |
| Persisting from old era | Payload still contains the AppInit-era guard (`SC_APPINIT`, `HKLM\...\Windows\LoadAppInit_DLLs` query) and consumes `HKCU\Software\SysCache\Mode` / `SC_LAUNCH` / `cache_<pid>.tmp` if DLL-loaded; loader still sets those only on fallback. `rr_<pid>_<tick>.log` crash dump naming persists from older payload design. | `src/main.cpp:438-465`, `src/config.h:212-286`, `src/crash_report.h:421-434` |

Current loader is materially quieter than the old loaders in user-mode/temp/registry terms; it trades those for kernel-driver and in-memory artifacts.

---

## 7. EAC visibility matrix

| Artefact | EAC kernel driver (`EasyAntiCheat.sys`/EAC driver) | EAC service (boot-time user-mode service) | Game process (in-process integrity / reads) |
|---|---|---|---|
| WmPort mapped driver/device `\Driver\<token>`, `\Device\<token>` | **High**: object-manager enumeration, unbacked kernel driver objects, driver object with no loaded module, `IoCreateDriver` pattern, device IOCTL surface | Indirect (driver load events, handles/process) | Not directly visible |
| `kd2.exe` + `iqvw64e.sys` BYOVD at bootstrap | **High** if bootstrapped while EAC service live: vulnerable driver load/unload telemetry, process/thread creation from elevated cmd, device handles | **High**: process creation (`cmd.exe`, `kd2.exe`) from `RobRunLoader.exe`, image load, UAC/elevation chain | Not visible |
| `kd2.log` in `KernelDelivery\WmPort` | Host disk artefact; EAC generally doesn't scan arbitrary Documents paths, but it records exact run timestamps if collected | Same | Not visible |
| `SmxRing` service + test-signed SmxRing.sys | Service/driver enumeration at boot (`HKLM\Services\SmxRing`, ImagePath to user repo); test-signed cert | Service control manager enumeration | Not visible |
| `dxgi.dll` vtable slot 8 → private RX stub/image | **High**: file-backed page checksum mismatch vs disk `dxgi.dll`, PFN/physical write via `MmMapIoSpaceEx` pattern, kernel page-table walk; `IDXGISwapChain` vtable pointer not in any module | n/a | **High**: reading `IDXGISwapChain` vtable / `Present` pointer shows non-`dxgi` address; `Present` call target outside module |
| Private RX mapped image (`RobRunInternal`) + mapper image + zeroed blob/RW pages | **High**: private executable memory with no `FILE_OBJECT` backing, headerless/zeroed MZ, large committed RW blob, dynamic function table entry (`RtlAddFunctionTable`) | n/a | **High**: `VirtualQuery` walks show private RX ~2 MB region and leaked blob; strings/code in `.rdata`; `PresentDetour` return address on render-thread stack during `Present` |
| Render thread RIP in private mapping each frame | **Medium-High**: kernel thread context/RIP sampling or stack walk sees RIP outside all modules (unwind works due to dynamic table) | n/a | **Medium**: stack/return-address scans during `Present` |
| `RtlAddFunctionTable` dynamic table | **Medium**: kernel stack walk resolves .pdata in private memory; in-process list of dynamic tables points at unbacked range | n/a | **Medium-High** |
| Loader process (`RobRunLoader.exe`, console `Loader`, `RRVtableProbe` window, D3D11 device, `SteamAppId` env), parent of `start_protected_game.exe` | Process callbacks/creation, window/class enumeration if sampled, D3D device/GPU driver activity | **Medium**: bootstrapper parent is not `steam.exe`; env `SteamAppId/SteamGameId` set outside Steam; command line `"start_protected_game.exe" "ROB RUN.exe"`; loader alive during wait/stage; UAC child `cmd → kd2` | Not in game unless enumerated externally |
| `%LOCALAPPDATA%\SysCache\profiles\settings.ini` | Not visible (disk) | Not normally | **Low-Medium**: game opens file `...\SysCache\profiles\settings.ini` via `CreateFileW` on adoption (in-process file-handle/ETW file I/O monitor can see it) |
| `%TEMP%\rr_<pid>_<tick>.log` on crash | Visible if crash report collection/host scan | Visible to file scanners | **High on crash**: explicit `Protected launch...` text, stack, module bases, runtime strings left in `%TEMP%` |
| `RobRunInternal.log` in game dir | Not created normally (silent diagnostics); if `SC_DEBUG=1` present it is created next to exe | Same | **Medium if SC_DEBUG set** |
| Fallback `cache_<pid>.tmp` / `HKCU\Software\SysCache` / kernel `LoadLibraryW` thread / PEB module | **High**: new thread with start in `kernel32!LoadLibraryW` created by unbacked driver (`RtlCreateUserThread`), module mapped into PEB, markers/registry readable | **Medium-High**: temp/DLL-dir marker files, volatile HKCU key during launch, env `SC_LAUNCH/SC_APPINIT` | **High**: `RobRunInternal.dll` in PEB module list (`Toolhelp`, `EnumProcessModules`), hash/catalog detection as README notes, `CreateThread` in DllMain |
| Named events/mutexes/pipes | None | None | None |

---

## 8. Prioritized remediation list (for the loader design, if the goal is reducing the surface above)

1. **Remove the auto-elevating BYOVD bootstrap from the launch path.** Map the transport manually before launch (or accept "driver already live" as an explicit precondition) and fail closed instead of spawning an elevated `cmd → kd2` on Option 1. At minimum, never do it while the EAC service is running, and do not leave `kd2.log`/`SmxRing` behind.
2. **Stop patching `dxgi.dll`'s read-only vtable page via raw PFN writes.** A proper COW-break + per-process private page (or a hook target that does not mutate a shared file-backed image page) is required; also avoid two live writes to slot 8. Assume any `IDXGISwapChain::Present` redirection pointing outside `dxgi` is integrity-visible.
3. **Reduce persistent private-memory surface**: free or reuse the 2.2 MB zeroed blob after mapping, release handoff/staging pages the payload no longer needs, restore/avoid leaving mapper `.rdata` strings, and account for `RtlAddFunctionTable` + render-thread RIP in unbacked memory as first-class detection vectors (the threadless design only removes one of several signals).
4. **Make the missing-`rr_mapper.dll` case fail closed.** The silent kernel `LoadLibraryW` fallback reintroduces PEB module load, a new thread, temp markers, volatile HKCU key, and env handoff with no post-inject verification; do not let a missing file silently select the detected path. If fallback is kept, clean up `remotePath`, wait/verify load, and delete markers on all failure paths.
5. **Fix the `--protected` launch context**: check for and refuse (or handle explicitly) an already-running `ROB RUN.exe` before spawning; verify the game PID is a descendant of the launched `start_protected_game.exe` instead of "first process named ROB RUN.exe"; consider launching through Steam's normal path so `start_protected_game.exe`'s parent is `steam.exe` rather than `RobRunLoader.exe`, and avoid leaving a console titled `Loader` plus a probe window/D3D11 device in the parent while EAC starts.
6. **On-disk hygiene**: remove `KernelDelivery\WmPort\kd2.log` at the end of bootstrap even when launched via script (fix the taskkill/del race; hold no handle), remove the legacy `SmxRing` service and test-signed `SmxRing.sys`/cert from the host, correct stale `tools/README.txt` and `KernelDelivery/README.md` claims, and remove dead references (`fix_eac.bat`, `fix-driver.log`, `\\.\WmPort`).
7. **Payload crash path**: do not leave `%TEMP%\rr_<pid>_<tick>.log` behind in protected sessions; use `FileFlagDeleteOnClose` or delete after writing (or suppress report file creation entirely when `silentDiagnostics` is set), and delete the file after collection.
8. **Elevation check**: call `IsProcessElevated()` and refuse/warn if the loader itself is elevated so the launcher child does not inherit an admin token.

---

## 9. Key constants / addresses (quick reference)

- Loader PE: ImageBase `0x140000000`, SizeOfImage `0x4D000`, 7 sections (`.text .rdata .data .pdata .fptable .rsrc .reloc`), imports `KERNEL32/USER32/ADVAPI32/SHELL32/d3d11`, no cert, no debug dir.
- `rr_mapper.dll`: ImageBase `0x180000000`, SizeOfImage `0x1E000`, export `MapAndInit`, imports only `KERNEL32.dll`.
- `RobRunInternal.dll`: ImageBase `0x180000000`, SizeOfImage `0x216000`, exports include `RobRunInternalInit`, `RobRunBootstrap`, `g_rrHandoff`; imports `KERNEL32/USER32/GDI32/ADVAPI32`.
- WmPort IOCTL type `0x29` (`WmCtl(fn) = (0x29<<16)|(fn<<2)`): `READ 0x8A1`, `BASE 0x8A2`, `UNLOAD 0x8A3`, `WRITE 0x8A4`, `PEB 0x8A5`, `REGION 0x8A6`, `BATCH 0x8A7`, `VEIL 0x8A8`, `ALLOC 0x8A9`, `CONTEXT 0x8AD`, `THREAD 0x8AE`, `HIJACK 0x8AF`, `PROTECT 0x8B0`, `ALLOC_AT 0x8B1`, `WRITE_PHYS 0x8B2`; `WM_MAX_TRANSFER 0x10000`, allocation cap `0x2000000`, veil max 16.
- Key/name derivation: `Mix(seed)` = SplitMix64 finalizer, `key = Mix(BootId ^ 0x5D3A17C9)` (non-zero), `token = hex8(Mix(BootId ^ 0xA7C41E63))`; both loader and driver read `BootId` from the same `PrefetchParameters` key.
- Handoff magic `0x524D70314B434B55` (`RRMp1KCKU`), states 0..3, flags `RR_FLAG_RESTORE_SLEEP 0x1` (used by `ManualMapInject` Sleep-hook path, not by `VtableInject`) and `RR_FLAG_EXIT_THREAD 0x2` (only for thread-entry invocation).
- `VtableInject` timeouts: dxgi PEB wait up to 600×50 ms (30 s); status poll 1200×25 ms (30 s); trace poll 40×50 ms (2 s); loader pre-attach waits 30 s process + 90 s window + 3 s sleep; loader post-attach check 30×120 ms.
- Environment debug gates read by loader/kernel client (absent by default): `SC_VT_NOOP` (runs `VtableNoopTest`), `SC_MAP_ONLY` (leaves forwarding stub armed), `SC_PATCH_RESIZE` (also patches `ResizeBuffers` slot 13). Payload reads `SC_DEBUG`, `RR_WNDPROC`, and `SC_APPINIT`/`SC_LAUNCH` (fallback only), `SteamAppId/SteamGameId` (loader/child).
