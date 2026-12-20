# 09 — RobRunInternal.dll binary audit

Static audit of the shipped payload and the protected build output, plus the delivery code that determines the mapped-image footprint. No binaries were executed or modified.

## 1. Artifacts compared

| Path | Size | SHA256 |
|---|---:|---|
| `tools\RobRunInternal.dll` | 1,348,096 | `027ABF328C96F880CAA8979C8CE979D399E4A92F92614B86C7985DB7E6DCF133` |
| `build-protected\Release\RobRunInternal.dll` | 1,348,096 | `027ABF328C96F880CAA8979C8CE979D399E4A92F92614B86C7985DB7E6DCF133` |

- `tools\RobRunInternal.dll` and `build-protected\Release\RobRunInternal.dll` are **byte-identical** (same MD5 `aad026df1fc52a257593e11472fbe61a`).
- `build-protected\RobRunInternal.map` is present (941,604 bytes) and its header timestamp `b89383fa` matches the PE `TimeDateStamp` in the DLL. The map lists every function, data symbol, object file and static archive used by the link.
- Supporting delivery artifacts inspected for the mapped-image section: `tools\README.txt`, `KernelDelivery\mapper\rr_mapper.c`, `KernelDelivery\mapper\rr_mapper.h`, `KernelDelivery\inject\kernel_inject.cpp`, and `src\*.cpp/.h` (matching the symbols/RVAs in the shipped DLL and map).

## 2. PE header summary

| Field | Value |
|---|---|
| Format | PE32+ (AMD64), DLL |
| File size | 1,348,096 bytes (`0x149200`) |
| `SizeOfImage` | `0x216000` (2,187,264 bytes) |
| `ImageBase` | `0x180000000` (DYNAMIC_BASE set) |
| `AddressOfEntryPoint` | `0x5B63C` (`_DllMainCRTStartup`) |
| `DllMain` | RVA `0x5400` |
| Machine | `0x8664` |
| `Characteristics` | `0x2022` — `EXECUTABLE_IMAGE | LARGE_ADDRESS_AWARE | DLL` |
| Linker | MSVC 14.44 |
| Timestamp | `0xB89383FA` = 2068-02-17T03:35:22Z; map declares this the reproducible-build file hash, not build time |
| `CheckSum` | `0` |
| Subsystem | 3 (`IMAGE_SUBSYSTEM_WINDOWS_CUI`) |
| `DllCharacteristics` | `0x0160` — `HIGH_ENTROPY_VA (0x20) | DYNAMIC_BASE (0x40) | NX_COMPAT (0x100)` |
| Optional header | Magic `0x20B`; stack reserve `0x100000`, commit `0x1000`; heap reserve `0x100000`, commit `0x1000` |
| Alignment | Section `0x1000`, File `0x200`; headers `0x400` |
| Overlay | 0 bytes (file ends exactly at `0x149200`, last raw section end) |
| Signature | None (`SECURITY` directory zero, `CheckSum` 0) |
| Resources | None |
| Packer/obfuscator | None. Entropy overall `5.6832`; normal MSVC static-CRT build, no VMProtect/Themida/UPX/VM markers |

### Data directories

| Index | Name | RVA | Size |
|---|---|---:|---:|
| 0 | EXPORT | `0x1181F0` | `0x88` (136) |
| 1 | IMPORT | `0x118278` | `0x64` (100) |
| 2 | RESOURCE | 0 | 0 |
| 3 | EXCEPTION | `0x20F000` | `0x4E6C` (20,076) |
| 4 | SECURITY | 0 | 0 |
| 5 | BASERELOC | `0x215000` | `0xAE0` (2,784) |
| 6 | DEBUG | 0 | 0 |
| 7 | ARCHITECTURE | 0 | 0 |
| 8 | GLOBALPTR | 0 | 0 |
| 9 | TLS | 0 | 0 |
| 10 | LOAD_CONFIG | `0x10E9A0` | `0x140` (320) |
| 11 | BOUND_IMPORT | 0 | 0 |
| 12 | IAT | `0x7A000` | `0x4E0` (1,248) |
| 13 | DELAY_IMPORT | 0 | 0 |
| 14 | CLR_RUNTIME | 0 | 0 |
| 15 | RESERVED | 0 | 0 |

### Sections

No section has `MEM_WRITE | MEM_EXECUTE`. No RWX section in the file.

| Section | RVA | VirtualSize | RawPtr | RawSize | Characteristics | Entropy | Access |
|---|---:|---:|---:|---:|---|---:|---|
| `.text` | `0x1000` | `0x783EA` | `0x400` | `0x78400` | `0x60000020` | 6.5284 | R-X (`CNT_CODE`) |
| `.rdata` | `0x7A000` | `0x9F2DE` | `0x78800` | `0x9F400` | `0x40000040` | 5.6050 | R-- (`CNT_INITIALIZED_DATA`) |
| `.data` | `0x11A000` | `0xF4E7C` | `0x117C00` | `0x2B800` | `0xC0000040` | 0.3643 | RW- (initialized + zero-filled BSS tail) |
| `.pdata` | `0x20F000` | `0x4E6C` | `0x143400` | `0x5000` | `0x40000040` | 5.7752 | R-- (exception unwind) |
| `.fptable` | `0x214000` | `0x100` | `0x148400` | `0x200` | `0xC0000040` | 0.0000 | RW- (all-zero page) |
| `.reloc` | `0x215000` | `0xAE0` | `0x148600` | `0xC00` | `0x42000040` | 5.2334 | R-- (`MEM_DISCARDABLE`) |

`.data` has a `0xC96` page virtual tail not present in the raw file (BSS); `.fptable` is 256 bytes of zeros. No `.tls`, no resource section, no `.CRT` output section (CRT tables were folded into `.rdata`).

### Exports

Export DLL name `RobRunInternal.dll`, ordinal base 1, 3 functions / 3 names:

| Ordinal | RVA | Name |
|---:|---:|---|
| 1 | `0x5690` | `RobRunBootstrap` |
| 2 | `0x56A0` | `RobRunInternalInit` |
| 3 | `0x145748` | `g_rrHandoff` |

- `RobRunBootstrap` is `jmp 0x1800034B0` (`InitThread`). It is a dormant thread entry point; the manual-mapped path never calls it.
- `RobRunInternalInit` checks `rcx != 0`, compares `[rcx]` with magic `0x524D70314B434B55`, reads `[rcx+0x1C]` (`initName` status block), writes `PresentDetour`/`ResizeDetour` pointers at `[rcx+0x5C]`/`[rcx+0x64]` and at status `+8`/`+0x10`, publishes status `0xF`, writes `[rcx+0x70]=0xF`, returns 1.
- `g_rrHandoff` is an 8-byte zero-initialized export slot in `.data` at RVA `0x145748` (raw bytes all zero). The mapper writes the handoff pointer into it before invoking the entry point.

### Imports (complete)

No delay imports. 152 named imports from 4 DLLs; no ordinal imports. No `dxgi.dll`/`d3d11.dll` import: those are resolved at runtime with `GetModuleHandleW`/`LoadLibraryW` + `GetProcAddress`.

**KERNEL32.dll (108)**

```
GetModuleHandleW, GetModuleHandleExW, GetProcAddress, RtlCaptureContext, RtlRestoreContext,
RemoveVectoredExceptionHandler, GetSystemInfo, GetCurrentProcess, FlushInstructionCache,
VirtualAlloc, VirtualProtect, VirtualFree, QueryPerformanceCounter, QueryPerformanceFrequency,
SwitchToThread, FlushFileBuffers, GetFileSizeEx, ReadFile, GetLastError, MoveFileExW,
SetLastError, LoadLibraryW, WriteConsoleW, GetModuleFileNameW, HeapSize, GetConsoleMode,
GetConsoleOutputCP, SetStdHandle, GetProcessHeap, FreeEnvironmentStringsW, GetEnvironmentStringsW,
GetCommandLineW, GetCommandLineA, GetOEMCP, GetACP, IsValidCodePage, GetStringTypeW,
SetFilePointerEx, LCMapStringW, DisableThreadLibraryCalls, VirtualQuery, GetTickCount64,
GetLocalTime, GetCurrentThreadId, CreateThread, GetCurrentProcessId, Sleep,
AddVectoredExceptionHandler, SetUnhandledExceptionFilter, CloseHandle, GetTempPathW,
OutputDebugStringA, WriteFile, GetFileAttributesW, DeleteFileW, CreateFileW, HeapReAlloc,
GetEnvironmentVariableW, ReleaseSRWLockExclusive, AcquireSRWLockExclusive,
TryAcquireSRWLockExclusive, LocalFree, FormatMessageA, GetLocaleInfoEx, CreateDirectoryW,
FindClose, FindFirstFileW, FindFirstFileExW, FindNextFileW, GetFileAttributesExW,
GetFileInformationByHandleEx, MultiByteToWideChar, WideCharToMultiByte,
InitializeCriticalSectionEx, GetSystemTimeAsFileTime, RtlLookupFunctionEntry,
RtlVirtualUnwind, UnhandledExceptionFilter, TerminateProcess, IsProcessorFeaturePresent,
IsDebuggerPresent, GetStartupInfoW, InitializeSListHead, RtlUnwindEx, RtlPcToFileHeader,
RaiseException, InterlockedFlushSList, EncodePointer, EnterCriticalSection,
LeaveCriticalSection, DeleteCriticalSection, InitializeCriticalSectionAndSpinCount, TlsAlloc,
TlsGetValue, TlsSetValue, TlsFree, FreeLibrary, LoadLibraryExW, GetCPInfo, ExitProcess,
HeapFree, HeapAlloc, GetStdHandle, GetFileType, FlsAlloc, FlsGetValue, FlsSetValue, FlsFree
```

**USER32.dll (27)**

```
ScreenToClient, GetCursorPos, GetClientRect, ReleaseCapture, SetCapture, GetCapture,
MapVirtualKeyW, GetKeyNameTextA, GetKeyState, IsIconic, LoadCursorW, SetWindowLongPtrW,
GetCursorInfo, ClipCursor, SetCursor, DestroyWindow, IsWindow, CreateWindowExW,
RegisterClassExW, UnregisterClassW, CallWindowProcW, DefWindowProcW, SendInput,
GetWindowThreadProcessId, GetForegroundWindow, GetAsyncKeyState, GetWindowLongPtrW
```

**GDI32.dll (12)**

```
GdiFlush, TextOutW, CreateDIBSection, GetTextMetricsW, SetTextColor, SetBkMode, SelectObject,
GetTextExtentPoint32W, DeleteObject, DeleteDC, CreateFontW, CreateCompatibleDC
```

**ADVAPI32.dll (5)**

```
RegOpenKeyExW, RegDeleteValueW, RegDeleteKeyW, RegCloseKey, RegQueryValueExW
```

Import groups of note:
- VEH/UEF: `AddVectoredExceptionHandler`, `RemoveVectoredExceptionHandler`, `SetUnhandledExceptionFilter`.
- Threading: `CreateThread` (only used by the direct-load DllMain branch), `GetCurrentThreadId`, `Sleep`, `SwitchToThread`.
- File/log I/O: `CreateFileW`, `WriteFile`, `ReadFile`, `MoveFileExW`, `GetTempPathW`, `GetFileAttributesW`, `DeleteFileW`, `CreateDirectoryW`, `FindFirstFileW` etc.
- Registry: `RegOpenKeyExW` (AppInit detection / config), `RegQueryValueExW`, `RegDeleteValueW`, `RegDeleteKeyW`.
- Runtime dynamic loading: `LoadLibraryW`, `LoadLibraryExW`, `GetProcAddress`, `GetModuleHandleW`, `GetModuleHandleExW`.

### TLS directory

**Absent** (`DataDirectory[9] = {0,0}`). No `.tls` section, no `_tls_index` / TLS callback symbols in the map, no TLS callbacks. The static CRT keeps its state in `.data` and uses FLS/TLS imports for per-thread runtime data (`FlsAlloc/Get/Set/Free` and `TlsAlloc/Get/Set/Free`). The mapper's `rr_init_tls()` checks `DataDirectory[TLS]` first and returns success immediately when it is zero, so its TEB TLS-block path is inert for this binary.

### Exception directory

Present: `.pdata` at RVA `0x20F000`, size `0x4E6C` = **1,673 `RUNTIME_FUNCTION` entries** (12 bytes each). First entry `0x1000–0x10D2` (unwind `0x11198C`), last entry `0x79350–0x793EA` (unwind `0x110D38`). Only x64 pdata unwind records; no `.pdata` extra scope tables outside standard C++ unwind data. No EH continuation table in load config.

### Debug directory

**Absent** (`DataDirectory[6] = {0,0}`). No CodeView RSDS record, no PDB path, no `/DEBUG` directory. Full-text scan found no `.pdb`, no `[A-Za-z]:\` path strings, and no source-file paths in the DLL. The only build-path leak is in a runtime string (see §4): `build-protected\RobRunInternal.map`.

### Load config / CFG flags

Present at RVA `0x10E9A0`, size `0x140`. Non-zero fields:

| Field | Value |
|---|---|
| `Size` | `0x140` |
| `SecurityCookie` | `0x180144AC0` (RVA `0x144AC0`, `.data`, map `__security_cookie`) |
| `GuardCFCheckFunctionPointer` | `0x18007A4E0` → contents `0x180008100` (`_guard_check_icall_nop`, RVA `0x8100`) |
| `GuardCFDispatchFunctionPointer` | `0x18007A4F0` → contents `0x180077150` (`_guard_dispatch_icall_nop`, RVA `0x77150`) |
| `GuardXFGCheckFunctionPointer` | `0x18007A4E8` → contents `0x180008100` |
| `GuardXFGDispatchFunctionPointer` | `0x18007A4F8` → contents `0x180077170` (`_guard_xfg_dispatch_icall_nop`) |
| `GuardXFGTableDispatchFunctionPointer` | `0x18007A500` → contents `0x180077170` |
| `CastGuardOsDeterminedFailureMode` | `0x18007A508` → contents `0` |
| `GuardMemcpyFunctionPointer` | `0x18007A510` → contents `0x1800771D0` (`memcpy_$fo_default$`) |
| `GuardFlags` | `0x100` = **CF_INSTRUMENTED only** |
| `VolatileMetadataPointer` | `0x18010F36C` |

Decoded CFG status:
- `GuardFlags 0x100`: only `IMAGE_GUARD_CF_INSTRUMENTED` is set.
- **No `CF_FUNCTION_TABLE_PRESENT (0x400)`**, `GuardCFFunctionTable = 0`, `GuardCFFunctionCount = 0`, `.gfids$y` length 0 in the map.
- No `CF_LONGJUMP_TABLE (0x10000)`, no `EH_CONTINUATION_TABLE (0x400000)`, no `RF_INSTRUMENTED (0x40000)`, no `RETPOLINE_PRESENT (0x200000)`, no `XFG_ENABLED (0x800000)`, no `CASTGUARD (0x1000000)`, no `MEMCPY (0x2000000)`.
- `DllCharacteristics` has no `GUARD_CF (0x4000)` and no `FORCE_INTEGRITY (0x80)`.
- Guard pointers are the linker defaults (`_guard_check_icall_nop` / dispatch nop); no protected-function list exists. The binary is compiled with CF instrumentation calls but is not actually CFG-enforced.
- `__guard_flags` absolute symbol in the map is `0x100`, matching the raw load config.
- `__security_init_cookie` (`0x5BAA8`) is called at entry point (`0x5B63C`) on `DLL_PROCESS_ATTACH`.

### Rich header

**Absent.** No `Rich` signature and no `DanS` marker in the DOS stub; the area before the PE header contains no encoded Rich record. Combined with the reproducible-build timestamp, the linker metadata was stripped/not emitted.

### Embedded strings / PDB

PDB: **none**. RTTI names: 14 `std::` exception/error-category names (`bad_alloc`, `bad_array_new_length`, `error_category`, `system_error`, etc.). CRT local-static-guard strings present (`local static guard`, `local static thread guard`, `anonymous namespace`).

Representative strings present in the DLL (RVA, mostly `.rdata`). Both ASCII and UTF-16LE forms occur; module-name and log-name strings are largely UTF-16LE.

| RVA | String / meaning |
|---|---|
| `0x7A640` | `ROB RUN.exe` (wide) |
| `0x7A7B0` | `dxgi.dll` (wide) |
| `0x7A7C8` | `d3d11.dll` (wide) |
| `0x7A7E0` | `d3d12.dll` (wide) |
| `0x7A7F8` | `UnityPlayer.dll` (wide) |
| `0x7A818` | `GameAssembly.dll` (wide) |
| `0x7A840` | `user32.dll` (wide) |
| `0x7A858` | `ntdll.dll` (wide) |
| `0x7A870` | `kernel32.dll` (wide) |
| `0x7A890` | `win32u.dll` (wide) |
| `0x7A8A8` | `gdi32.dll` (wide) |
| `0x7A8C0` | `dcomp.dll` (wide) |
| `0x7A8D8` | `EOSSDK-Win64-Shipping.dll` (wide) |
| `0x7A918` | `RobRunInternal.dll+0x%llX` |
| `0x7A938` | `GameAssembly.dll` |
| `0x7AF68` | `%srr_%lu_%llu.log` (wide; crash log name pattern) |
| `0x7AF90` | `CRASH BEGIN source=%s code=0x%08lX flags=...` |
| `0x7B240` | `SESSION symbols: resolve RobRunInternal.dll+0xNNN with build-protected\RobRunInternal.map` |
| `0x7B7C0` | `Protected launch: keeping HasAntiCheat set; data/vtable hooks only` |
| `0x7B850` | `Starting runtime v%s (%s): launch=protected(vtable), threadless, view-synced visuals` |
| `0x7B8A8` | `protected(manual-map)` |
| `0x7B97F` | `EOS startup guard` (wide) |
| `0x7BBA0` | `il2cpp_domain_get` (first of ~25 dynamic `il2cpp_*` export names: `domain_get`, `domain_get_assemblies`, `assembly_get_image`, `image_get_name`, `class_from_name`, `class_get_method_from_name`, `class_get_field_from_name`, `field_get_offset`, `runtime_invoke`, `thread_attach`, `thread_current`, `thread_detach`, `class_get_type`, `type_get_object`, `resolve_icall`, `object_get_class`, `class_get_name`, `class_get_namespace`, `class_value_size`, `object_new`, `gchandle_new`, `gchandle_get_target`, `gchandle_free`, `class_get_element_class`, `field_get_type`, `class_from_type`, `class_is_valuetype`) |
| `0x7C758` | `Epic.OnlineServices.AntiCheatClient` |
| `0x7D2F0` | `Main-thread updater connected (vtable): BuiltInUpdater.Update` |
| `0x7DA98` | `Aim input consumer connected (%s): LookInputUpdater.Update` |
| `0x7EC80` | `Silent aim: connected shot-only BattleInputModel...` |
| `0xE0730` | `D3D11CreateDeviceAndSwapChain` |
| `0xE0B78` | `Enable silent aim` |
| `0xE10F8` | `Enable noclip` |
| `0xE19D8` | `Reveal hook` |
| `0xE1AC0` | `Hook strategy` |
| `0xE1CB8` | `Presented frames` |
| `0xE1D28` | `Prefer data hooks` |
| `0xE1DB8` | `PROTECTED (EAC)` |

Other notable strings: `Starting runtime`, `Stopped; all hooks restored`, `Main-thread cleanup timed out`, `UNGUARDED FAULT`, `STACK-LIVE VEH`, `Fault guard`, `Aim scan: generation=... candidates=... in_fov=... blocked=...`, `Aim visibility: ready=... trace_origin=...`, `Protected launch: profile load faulted; running defaults`, `Noclip disabled: %s`, `exit the vehicle before using noclip`, full menu labels (`Aimbot`, `Silent aim`, `Overlay style`, `Preview renders through the exact live overlay pipeline and installed weapon atlas.`, `Presented frames`). Wide strings also include EOS/EAC-related error text and crash-report formatting.

Obvious scanner string hits:
- `RobRunInternal.dll+0x%llX`, `RobRunInternal.dll`, `RobRunBootstrap`, `RobRunInternalInit` (also export names before mapper scrubs them).
- `SESSION symbols: resolve RobRunInternal.dll+0xNNN with build-protected\RobRunInternal.map` — build-tree path disclosure.
- `protected(manual-map)`, `launch=protected(vtable)`, `PROTECTED (EAC)`, `HasAntiCheat`, `EOS startup guard`, `Epic.OnlineServices.AntiCheatClient`, `EOSSDK-Win64-Shipping.dll`.
- `il2cpp_*` export names and `GameAssembly.dll` / `UnityPlayer.dll` module names.
- `CRASH`, `UNHANDLED-FILTER`, `STACK-LIVE VEH`, `Fault guard`, `rr_%lu_%llu.log`.

No packer strings, no VMProtect/Themida/Enigma markers, no `.pdb`, no drive-letter source path, no anti-debug function names beyond CRT's imported `IsDebuggerPresent`, no `NtQueryInformationProcess` / `NtSetInformationThread` / `NtQuerySystemInformation` imports, no syscall stubs, no driver names in the payload.

## 3. Manual-map / protected-launch footprint (what an external scanner sees)

These findings are derived from the shipped delivery code (`KernelDelivery\mapper\rr_mapper.c`, `KernelDelivery\inject\kernel_inject.cpp`) plus the payload's own runtime code. Protected launch flow:

1. Loader/stager (`VtableInject`) reads `tools\rr_mapper.dll` and `tools\RobRunInternal.dll`, resolves `dxgi.dll` and the live `IDXGISwapChain` vtable in `ROB RUN.exe` via kernel transport, allocates and stages both images as raw private memory, and writes a `RR_HANDOFF` block.
2. It installs a one-shot stub into `IDXGISwapChain` vtable slot 8 (`Present`), waits for the game to call `Present`, and the stub calls `rr_mapper.dll!MapAndInit(handoff)` on the game render thread.
3. `MapAndInit` allocates the payload at preferred base `0x180000000` or arbitrary fallback, copies headers/sections, applies relocations, resolves imports, publishes handoff, scrubs, runs `_DllMainCRTStartup`, calls `RobRunInternalInit`, registers `.pdata` with `RtlAddFunctionTable`, applies final section protections, scrubs headers/export names, and reports state/markers.
4. Stager reads `hookPresent`/`hookResize` from the status page and writes the payload's `PresentDetour` (or optional `ResizeDetour`) directly into the live `IDXGISwapChain` vtable.

### 3.1 Payload mapping and section protections

- Allocation: a single `VirtualAlloc(MEM_COMMIT|MEM_RESERVE)` private region of `0x216000` bytes, initially `PAGE_READWRITE`, temporarily made whole-image `PAGE_EXECUTE_READWRITE` while the CRT runs, then protected per section.
- Because `rr_mapper.dll` is mapped first at its own preferred base `0x180000000` (`SizeOfImage 0x1E000`), the payload's preferred base is normally unavailable and it is allocated at an arbitrary address `B` and relocated. Slot/pointer values are `B + RVA` of the relocated image, not fixed addresses.
- Final payload regions and page protections (VirtualProtect rounds each section's `VirtualSize` up to `0x1000`):

| Range relative to payload base `B` | Section | Final protection | Notes |
|---|---|---|---|
| `B+0x000000`–`B+0x001000` | headers | `PAGE_READONLY` | first `0x400` bytes zeroed after CRT init; no MZ/PE headers at runtime |
| `B+0x001000`–`B+0x07A000` | `.text` | `PAGE_EXECUTE_READ` | 0x79000 bytes page-rounded |
| `B+0x07A000`–`B+0x11A000` | `.rdata` | `PAGE_READONLY` | import name strings, export names and DLL name zeroed by mapper/import resolver; other strings intact |
| `B+0x11A000`–`B+0x20F000` | `.data` | `PAGE_READWRITE` | globals, C++ runtimes, vectors, settings, IAT is in `.rdata` |
| `B+0x20F000`–`B+0x214000` | `.pdata` | `PAGE_READONLY` | 1,673 RUNTIME_FUNCTION entries; also copied into ntdll dynamic function table |
| `B+0x214000`–`B+0x215000` | `.fptable` | `PAGE_READWRITE` | all-zero page |
| `B+0x215000`–`B+0x216000` | `.reloc` | `PAGE_READONLY` | relocation directory |

- **No RWX page remains inside the final payload mapping.** No page is left `PAGE_EXECUTE_WRITECOPY`; all executable bytes are private RX pages with no file backing.
- The transient whole-image `PAGE_EXECUTE_READWRITE` window exists only between `rr_init_tls` and `rr_apply_section_protections` (i.e., during `_DllMainCRTStartup` and `RobRunInternalInit`). A scanner sampling at that moment can see a 2.1 MB private RWX region.
- Payload headers are zeroed after init, but some PE-derived data stays recognizable: `.pdata`, `.reloc`, `GuardFlags` are irrelevant to scanners; `.rdata` retains `il2cpp_*` names and all UI/log strings; `.data` still holds complete structures and pointers to all modules.

### 3.2 Other private allocations left by the delivery

| Allocation | Protection | Size | What scanner sees |
|---|---|---:|---|
| `rr_mapper.dll` image (`mapperBase`) | **`PAGE_EXECUTE_READWRITE`** | `0x1E000` (122,880) | Private RWX region. First `0x1000` bytes zeroed by `MapAndInit`, but `.text` at `+0x1000`, `.rdata` strings/import names at `+0xF000`, `.data` and `.pdata` remain intact and executable. **This is the strongest memory-scanner hit in the whole delivery.** It is never re-protected or freed. |
| Stager-present stub page | `PAGE_EXECUTE_READ` after flip | `0x1000` | Private RX page. Contains the ~60-byte `BuildVtableStub` machine code with absolute addresses (`MapAndInit`, handoff page, `realPresent`). After slot 8 is repointed to `PresentDetour`, this stub is orphaned but still committed RX. |
| Status page | `PAGE_READWRITE` | `0x1000` | Private RW page. Holds `state=2` (`RR_STATE_MAPPED`), `result=1` (`RobRunInternalInit` return), `hookPresent = B+0x4CB00`, `hookResize = B+0x4CB50`, and runtime marker values (`runtime::Mark`) at `+36` / `+40` until adoption marker `0x24`. |
| Handoff block | `PAGE_READWRITE` | one page (path + `"RobRunInternalInit"` + handoff, `+0x100` slack) | Private RW page containing the UTF-16 full path to `tools\RobRunInternal.dll`, the literal `RobRunInternalInit`, and the packed `RR_HANDOFF` struct starting at `+0x500`: magic `0x524D70314B434B55`, blob pointer, status pointer, `realPresent` (dxgi `.text` pointer), `vtableSlot` (dxgi vtable pointer), `hookPresent`/`hookResize` (payload addresses), `state=2`, `result=1`. **Very strong scanner signature.** |
| Raw payload blob | `PAGE_READWRITE` | `0x216000` (allocated max(file size, SizeOfImage)) | Private RW region. `MapAndInit` zeroes `internalSize` = `0x149200` bytes (the actual file bytes) at the end; the remaining tail was never written and is zero. Appears as a ~2.1 MB all-zero anonymous RW allocation. |
| Payload image | per-section mix above | `0x216000` | See §3.1. |

- Total mapped private footprint persists for process lifetime. Nothing in the delivery frees mapper image, stub page, status page, handoff page or blob (the unload path in `InitThread` is not used in protected mode).
- No file-backed VAD exists for any of these regions; `VirtualQuery` reports `MEM_PRIVATE` for all of them. `GetMappedFileName` / `QueryFullProcessImageName` cannot attribute them to a DLL path.

### 3.3 PEB loader-list visibility

- **The payload is not in the PEB loader list.** `StageMapper` allocates with the kernel driver's `Alloc`/`AllocAt` and copies bytes; `MapAndInit` is invoked through the vtable stub. No `LoadLibrary`, `LdrLoadDll`, `LdrRegisterDllNotification`, or `PEB->Ldr` insertion occurs anywhere in the path.
- As a result:
  - PEB `InLoadOrderModuleList` / `InMemoryOrderModuleList` / `InInitializationOrderModuleList` do not contain `RobRunInternal.dll` (nor `rr_mapper.dll`).
  - `EnumProcessModules`, `GetModuleHandleW(L"RobRunInternal.dll")`, `RtlPcToFileHeader` on an address inside `B` do not resolve the image.
  - `VirtualQuery` on `B` returns `MEM_PRIVATE` with no `MappedFileName`; the payload is absent from module-integrity/hash catalogues and from standard module enumeration.
- The exception directory **is** registered separately: `RtlAddFunctionTable(B + 0x20F000, 1673, B)` is called before header scrub. `RtlLookupFunctionEntry` therefore returns valid `RUNTIME_FUNCTION` entries for `B`-relative addresses even though the module is invisible to the loader. That mismatch (private RX address range that unwinds through ntdll's dynamic table but is not a loaded module) is itself a scanner lead.

### 3.4 Pointers into the private image

**IDXGISwapChain vtable (dxgi.dll, shared vtable in read-only dxgi image):**

- Slot 8 (`IDXGISwapChain::Present`, offset `+0x40`) is overwritten by the stager with `B + 0x4CB00` (`rr::renderer::PresentDetour`). The stager patches the live vtable slot directly through the kernel driver (`WritePhysical` preferred, `ZwProtectVirtualMemory` + write fallback).
  - `PresentDetour` at RVA `0x4CB00` is a thin wrapper: `Mark(0xB0)` → `call rr::runtime::Adopt (0x1390)` → `Mark(0xB1)` → tail `jmp 0x4BB40` (`Hook_Present`).
  - The stub page previously in slot 8 is orphaned; slot 8 now points directly into the private payload.
- Slot 13 (`ResizeBuffers`, offset `+0x68`) is pointed at `B + 0x4CB50` (`ResizeDetour`) only when `SC_PATCH_RESIZE=1`; otherwise left untouched. `ResizeDetour` jumps to `Hook_ResizeBuffers` at `0x4C000`.
- The direct-launch path is different (`renderer::Initialize` builds a dummy `D3D11CreateDeviceAndSwapChain` device and installs `Hook_Present`/`Hook_ResizeBuffers` via `InstallPointerHook` on the dummy's vtable); protected launch skips `renderer::Initialize` (`main.cpp` gate `!protectedLaunch`) and relies solely on the stager patch above.

**IL2CPP class vtables (heap `Il2CppClass` metadata, not GameAssembly `.text`):**

`PatchClassVirtualSlot` (`0x8FD0`) walks an `Il2CppClass` object from `+0x100` (up to `0x1800` bytes) looking for `VirtualInvokeData{methodPtr, MethodInfo*}` entries whose `method` matches the expected `MethodInfo*`, then replaces `methodPtr` via `InstallPointerHook` (VirtualProtect + `InterlockedExchangePointer`). `PatchClassInterfaceSlot` (`0x8BB0`) resolves interface offset pairs and patches the corresponding interface slot. In protected mode `SetMethodPointer` (`0x9B80`) refuses immediately (`g_cfg.protectedLaunch` check) so no `MethodInfo` writes occur, and `InstallInlineHook` paths are gated off.

Active in protected launch (once `runtime::Tick` / `Adopt` runs):

| Target class / interface | Method | Patched slot target (`B + RVA`) |
|---|---|---|
| `Game.dll` `Game.BuiltInUpdater` (`Core.Updater.IUpdater` slot 0) | `Update()` | `Hook_BuiltInUpdaterUpdate` `B+0xF980` |
| `Battle.dll` `Game.Battle.Inputs.Updaters.LookInputUpdater` | `Update()` | `HookLookInputUpdate` `B+0x23260` |
| `Client.dll` `ClientCore.Prediction.BattleInputUpdater` | `Update()` | `HookUpdaterUpdate` `B+0x27B00` |
| `Global.dll` `Game.Global.Inventory.Reveal.Models.RevealContainerModel` | `ContainsKey(int)`, `get_RevealingCount()` | `HookRevealContainsKey` `B+0x29480`, `HookRevealCount` `B+0x29530` |
| `UnityEngine.CoreModule.dll` `UnityEngine.Rendering.RenderPipelineManager` | `BeginCameraRendering` | `OnBeginCameraRendering` `B+0x3BFE0` |
| `Battle.dll` `Game.Battle.Entities.Player.Recoil.SpriteRecoilModelUpdater` | `Update()` | `Hook_SpriteRecoilUpdate` `B+0x1D9B0` |
| `Battle.dll` `...OpticsShootRecoilAnimationUpdater` | `Update()` | `Hook_OpticsRecoilUpdate` `B+0x1D980` |
| `Battle.dll` `...PlayerCameraShotAnimationUpdater` | `Update()` | `Hook_CamShotAnimUpdate` `B+0x1D890` |
| `Battle.dll` `...PlayerFakeSpreadModelUpdater` | `Update()` | `Hook_FakeSpreadUpdate` `B+0x1D8C0` |
| `Models.dll` `Models.Systems.WeaponSpreadArgsSystem` | `Tick()` | `HookArgsTick` `B+0x44FC0` |
| `Models.dll` `Models.Systems.WeaponSpreadSystem` | `Tick()` | `HookSpreadTick` `B+0x45020` |

Dormant until noclip is enabled in protected mode (`lazyNoclipHooks = true`, so `Initialize` skips `InstallNoclipFeatureHooks()` until `noclipEnabled`):

- `Models.dll`/`Client.dll` six `BroadPhaseCallbacks.*BroadPhaseCallback.HandleContact` vtables → `Hook_HandleContact<0..5>` (`B+0xE640`..`B+0xE8C0`).
- `SimulatePreviousTicksUpdater.Update`, `SimulateNewTickUpdater.Update`, `MovementInterpolationUpdater.OnUpdate`, `PlayerMovementInterpolationUpdater.Update`, `MoveShooterKeyboardInputUpdater.Update`, `JumpInputUpdater.Update`, `CrouchInputUpdater.Update`, `BattleCharacterPhysicsPredictionPositionUpdater.Update`, `UpdateCharactersRuntimeModelsUpdater.Update`, and six `Models.Systems.*` ECS `Tick` classes → hook functions at `B+0xFA50`..`B+0x106C0`.

Observable consequence for an external scanner:
- The device vtable slot and many heap `Il2CppClass` vtable entries contain values in `B .. B+0x216000` — a private, non-module address range. Any scan that resolves a vtable slot's owning module (`RtlPcToFileHeader`, `VirtualQuery` allocation type, module range comparison) sees "pointer outside any mapped image" for these entries.
- The targets are inside `PAGE_EXECUTE_READ` private pages (payload `.text`) and are valid code (not pointers to JIT or heap). The first bytes at each target are the compiled hook body; no inline 14-byte jumps or trampolines are written into `GameAssembly.dll` `.text` in protected mode.
- `PresentDetour` and the IL2CPP hook bodies all reside in the same private allocation. Because the mapping is anonymous, pointer attribution ends at "private RX allocation with no file backing."

### 3.5 Exception handling in the mapped image

Installed by payload code and present in OS structures at runtime:

| Mechanism | Address (`B + RVA`) | When installed | Notes |
|---|---|---|---|
| UEF (`SetUnhandledExceptionFilter`) | `CrashFilter` `B+0x1950` | `DllMain` → manual-map branch → `crash::BeginSession("protected(manual-map)")` → `crash::Install()` (`B+0x3640`, call `[IAT]` at RVA `0x37A1`) | `crash::Install` is inlined into main.obj; disassembly at `0x379A–0x37AD` calls `SetUnhandledExceptionFilter(CrashFilter)` and `GetTickCount64`, storing the arm time. `EnsureFilter` (`main.cpp`) returns early for `protectedLaunch`, so no periodic re-arming. |
| VEH #1 (handler set) | `CrashVeh` `B+0x1970` | Same `crash::Install` (`0x3784–0x3793`: `AddVectoredExceptionHandler(0, CrashVeh)`) | Records first-chance fault-like codes; writes a full report for stack overflow/stack buffer overrun/heap corruption; returns `EXCEPTION_CONTINUE_SEARCH`. |
| VEH #2 (first) | `GuardHandler` `B+0x7EC0` | `Adopt()` → `il2cpp::EnsureFaultGuard()` (`B+0x6B80`, calls `AddVectoredExceptionHandler(1, GuardHandler)` at `0x6B9A`) | SEH-like fault capture for guarded IL2CPP calls (`RtlCaptureContext`, `GuardSlot` contexts, `RtlRestoreContext`). `ShutdownFaultGuard` (`B+0x9BE0`) removes it. |
| Dynamic function table | `B+0x20F000`, 1673 entries, base `B` | `MapAndInit` after `RobRunInternalInit` returns, before export/header scrub | `RtlAddFunctionTable` via `GetProcAddress(ntdll, "RtlAddFunctionTable")`; makes `__try` unwinding work. |
| Static x64 pdata | `.pdata` RVA `0x20F000`, size `0x4E6C` | Always part of image | Remains intact after mapping; directory pointers are scrubbed from headers but table content is still readable. |

- Both VEH nodes and the UEF pointer are **inside the private mapped image** and are visible to `RtlEnumerate...`/`RtlpGetException...`-style inspection through ntdll structures. The OS exception dispatcher will call into private RX pages on faults.
- `crash::WriteReport` opens `%TEMP%\rr_<pid>_<tick>.log` with `CREATE_ALWAYS` + `FILE_ATTRIBUTE_TEMPORARY` on a fault (since `silentDiagnostics` is forced true in protected mode) and closes it after writing; this produces a disk artifact only on crash, not steady state.
- Crash string literals (`CRASH BEGIN`, `UNHANDLED-FILTER`, `STACK-LIVE VEH`, `SESSION ...`) are all in `.rdata`.

### 3.6 Threads / thread start addresses

- **Protected manual-map path is threadless.** `DllMain` (`B+0x5400`) checks `g_rrHandoff` at `0x5478`; when non-zero it sets protected-mode config, calls `crash::BeginSession("protected(manual-map)")`, and returns `TRUE` at `0x54A3`/`0x5660` before the direct-launch `CreateThread` path. No worker thread is created by the payload.
- `rr_mapper.dll!MapAndInit`, `_DllMainCRTStartup`, `RobRunInternalInit`, `Adopt`, `PresentDetour`, `Hook_Present`, `runtime::Tick`, and all vtable hook callbacks execute on the game render thread (the thread that called `IDXGISwapChain::Present`). `runtime::Tick` (`B+0x3EC0`) runs from `Hook_Present`, throttled by a 100 ms `GetTickCount64` gate; no additional thread start address exists.
- `RobRunBootstrap` export (`B+0x5690` → `jmp InitThread` at `B+0x34B0`) is present but never invoked by the mapper/stager. It is a latent thread start / runtime entry that a scanner would only see if something external called it.
- For contrast, direct `LoadLibrary` delivery takes the non-handoff DllMain path and calls `CreateThread(nullptr, 0, InitThread, nullptr, 0, nullptr)`; that would create a thread whose start address is `B+0x34B0` inside the payload and register the module in the PEB. Protected launch avoids both.

### 3.7 CRT / TLS / static initialization

- Full static MSVC CRT is linked (`LIBCMT`, `libucrt`, `libvcruntime`), not dynamic UCRT. Entry point `0x5B63C` is `_DllMainCRTStartup`: calls `__security_init_cookie` (`0x5BAA8`) when `reason == DLL_PROCESS_ATTACH`, then jumps to `dllmain_crt_dispatch` (`0x5B514`).
- The mapper calls `_DllMainCRTStartup(image, DLL_PROCESS_ATTACH, handoff)` directly, so the CRT runs its normal initialization, C++ static constructors, then `DllMain` (`0x5400`), and the image's `.CRT$XCU` initializers execute at map time on the render thread.
- `.CRT$XCU` at RVA `0x7A520`, 12 entries (`0x60` bytes), pointing to initializers at RVAs `0x1000`, `0x10E0`–`0x1160`, `0x11C0`, `0x11D0`. From the map these are the constructors for: `il2cpp::g_instanceFields`, `hooks::g_dataHooks`, `hooks::g_inlineHooks`, `aimbot::g_renderTargets`, `aimbot::g_workTargets`, `aimbot::g_previousTargets`, `aimbot::g_candidates`, `aimbot::g_metadata`, `settings::g_directory`, `settings::g_status`, `renderer::g_vertices`, `renderer::g_textureBatches`.
- CRT init arrays in `.rdata`: `.CRT$XIC` at `0x7A590` (4 entries: `0x5AAA4`, `0x69498`, `0x6D670`, `0x75E14`), terminators at `0x7A5B0`, `0x7A5D8`, `0x7A5E8`.
- No TLS directory and no `.tls` section; no TLS callbacks execute. `rr_init_tls` returns success without allocating a block because `DataDirectory[TLS]` is zero. Therefore no TEB `ThreadLocalStoragePointer` slot is consumed for this image and no TLS index is written.
- `DllMain` calls `DisableThreadLibraryCalls(hModule)` (`IAT` at `0x7A1D0`) before the manual-map branch, so no DLL thread attach/detach notifications arrive.
- Per-thread CRT state uses FLS (`FlsAlloc/FlsGetValue/FlsSetValue/FlsFree` imports) with Tls* imports present as CRT fallback (`__acrt_FlsAlloc`, `__acrt_tls2_supported` in map). `__security_cookie` lives at `B+0x144AC0` and is also present as load-config `SecurityCookie`.
- Mapper note (not payload): `rr_mapper.dll` has its own static CRT and its own no-TLS-directory image; it is raw-mapped at RWX and runs its own CRT without calling its entry point (it calls `MapAndInit` directly, so mapper CRT static init is not run; the mapper code is written in C and avoids CRT init dependencies).

## 4. Scanner signatures in strings and code (summary)

### High-confidence string matches (memory string scan)

1. `RobRunInternal.dll+0x%llX` and `RobRunInternal.dll` / `RobRunBootstrap` / `RobRunInternalInit` export names (export names scrubbed in memory; the literal strings/log format remain).
2. `build-protected\RobRunInternal.map` inside the `SESSION symbols` format string.
3. `protected(manual-map)`, `launch=protected(vtable)`, `Protected launch: keeping HasAntiCheat set`, `PROTECTED (EAC)`, `HasAntiCheat`, `EOS startup guard`, `Epic.OnlineServices.AntiCheatClient`, `EOSSDK-Win64-Shipping.dll`.
4. `il2cpp_domain_get` and the other ~25 `il2cpp_*` API names, `GameAssembly.dll`, `UnityPlayer.dll`, `dxgi.dll`, `d3d11.dll`, `d3d12.dll`, `dcomp.dll`, `EOSSDK-Win64-Shipping.dll`, `ROB RUN.exe`.
5. Crash/log format strings: `CRASH BEGIN source=`, `UNHANDLED-FILTER`, `STACK-LIVE VEH`, `Fault guard`, `rr_%lu_%llu.log`.
6. Menu/overlay labels: `Enable silent aim`, `Enable noclip`, `Reveal hook`, `Hook strategy`, `Prefer data hooks`, `Presented frames`, `Overlay style`, `Aimbot`, `Silent aim`, `PROTECTED (EAC)`.

### Non-string code signatures / structural tells

- Private RX range `B..B+0x216000` that is not file-backed, not in the PEB, not resolvable by `RtlPcToFileHeader`, but present in `RtlLookupFunctionEntry` via `RtlAddFunctionTable`.
- Anonymous **RWX** `0x1E000` region (`rr_mapper.dll` image) at `mapperBase`; header page zeroed but code and strings intact. This alone is a top-tier heuristic hit.
- Orphan private RX `0x1000` stub page containing absolute call/jmp targets (`mov rcx, handoff; mov rax, MapAndInit; call rax; ... jmp [realPresent]`).
- Private RW page containing the ASCII magic `U K C K 1 p M R` (`0x524D70314B434B55` as little-endian bytes `55 4B 43 4B 31 70 4D 52`), `RobRunInternalInit`, and UTF-16 `...\RobRunInternal.dll`.
- `IDXGISwapChain` vtable slot 8 points to a private RX address (`B+0x4CB00`), not to `dxgi.dll`.
- `IL2CPP` heap `Il2CppClass` vtable entries pointing to the same private RX allocation (BuiltInUpdater, LookInputUpdater, BattleInputUpdater, RevealContainerModel, RenderPipelineManager, recoil/spread updaters, weapon spread systems).
- `AddVectoredExceptionHandler` / `SetUnhandledExceptionFilter` registrations whose callback addresses fall in the private RX range.
- Exact byte sequence at `PresentDetour`: wrapper calls `Mark`/`Adopt`/`jmp Hook_Present`; if EAC/signature tooling has a hash of previous builds this is a stable code target (RVA `0x4CB00`).
- `PatchClassVirtualSlot` scans heap `Il2CppClass` objects and writes with `VirtualProtect(PAGE_READWRITE)` + `InterlockedExchangePointer`; `InstallInlineHook` (`0xC940`) contains a recognizable absolute-jump writer (`FF 25 00 00 00 00` + 8-byte target) and nearby `VirtualAlloc` trampoline path, though inline hooks are disabled in protected launch.
- No obfuscation, no string encryption, no syscall stubs, no anti-debug APIs beyond the CRT's `IsDebuggerPresent`, no manual PEB unlinking (nothing was ever linked), no ETW/AMSI hooks, no sleep-mask/stack-spoof code in this DLL.

### Security controls observation

- CFG is not enforced (`GuardFlags 0x100`, no GFIDS table, no `GUARD_CF` DllCharacteristic) despite CF instrumentation and load-config pointers.
- No ASLR weakening: `DYNAMIC_BASE` + relocations present; payload is fully relocatable and in practice relocated.
- `NX_COMPAT` set; static sections are W^X, but the delivery code leaves the separate mapper image RWX and the mappings private/unbacked.
- Binary is unsigned and checksum zero; no certificate table.

## 5. Quick scanner checklist

| Check | Result for protected manual map |
|---|---|
| PEB loader list contains payload | No |
| File-backed VAD for payload | No (`MEM_PRIVATE`) |
| MZ/PE headers at payload base | No (first `0x400` bytes zeroed) |
| Import/export names in mapped image | Import names and export names zeroed by mapper |
| Other strings in mapped image | Present in `.rdata` (large, distinctive set) |
| RWX inside payload mapping | No post-init; transient whole-image RWX during CRT init |
| RWX elsewhere from delivery | Yes: `rr_mapper.dll` image `0x1E000` private RWX; orphan RX stub page `0x1000` |
| Executable private pages | Payload `.text` RX, stub page RX, mapper `.text` in RWX image |
| SwapChain vtable slot 8 → private image | Yes (`B+0x4CB00`); slot 13 optional (`B+0x4CB50`) |
| IL2CPP vtable entries → private image | Yes, multiple class/interface slots (see §3.4) |
| VEH / UEF callbacks in private image | Yes (`CrashVeh`, `GuardHandler`, `CrashFilter`) |
| Dynamic function table | Yes (`RtlAddFunctionTable`, 1,673 entries at `B+0x20F000`) |
| Threads created by payload | None in protected mode (render-thread only) |
| TLS directory / TLS callbacks | None; CRT init via direct `_DllMainCRTStartup` call; FLS/TLS imports from CRT |
| PDB / debug directory / Rich header | All absent |
| Persistent handoff/status/blob pages | Yes; handoff contains path, magic, hook pointers, status contains hook pointers and markers |
