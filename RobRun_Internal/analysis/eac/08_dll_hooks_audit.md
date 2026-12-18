# 08 — DLL Hook, Patch, Vtable, Field-Write, Allocation & Callback Audit

**Scope:** static audit of `src/hook_engine.cpp`, `aimbot.cpp`, `silent_aim.cpp`, `renderer.cpp`, `noclip.cpp`, `eac_guard.cpp`, `main.cpp`, `frame_sync.cpp`, `il2cpp.cpp`, `weapon.cpp`, `target_visibility.cpp`, `tools.cpp`, `aim_control.cpp`, `crash_report.h`, `diagnostics.h`, `config.h`, `offsets.h`, plus the delivery/mapper code that determines where the hook code lives. No runtime instrumentation was performed.  
**RVA sources:** target RVAs marked `dump` come from the checked-in `dump/*.cs` files (27 Nov 2026). Fallback RVAs are the constants in `src/offsets.h` (14 Dec 2026). They do **not** agree for several hook-relevant methods; see §9. Detour RVAs come from `build-protected/RobRunInternal.map` (built 16 Dec 2026 18:08).

---

## 1. Highest-risk EAC-visible surfaces (ranked first)

| Rank | Surface | Why it is high risk | Where |
|---|---|---|---|
| **P0** | **DXGI vtable slot 8 (`Present`) / slot 13 (`ResizeBuffers`) points outside `dxgi.dll`** | `IDXGISwapChain` vtable entries are overwritten to point at `PresentDetour`/`Hook_Present` and `ResizeDetour`/`Hook_ResizeBuffers` in the RobRunInternal image. A trivial vtable-owner or vtable-integrity check sees the engine/COM vtable slot pointing at non-dxgi memory. Present is always hooked; ResizeBuffers is hooked on direct and optionally `SC_PATCH_RESIZE=1` protected. | `renderer.cpp:1371-1372`, `renderer.h:12-19`, `main.cpp:391-415`; kernel stager `KernelDelivery/inject/kernel_inject.cpp:1143, 1234-1243` |
| **P0** | **IL2CPP `MethodInfo::methodPtr` and `Il2CppClass` `VirtualInvokeData::methodPtr` point outside `GameAssembly.dll`** | Every data hook replaces a native pointer in IL2CPP metadata with a RobRunInternal detour address. Protected launch alone has ~18+ baseline pointer slots patched (BuiltInUpdater, frame sync, LookInputUpdater, BattleInputUpdater, four recoil/spread updaters, two spread systems, two reveal methods, DXGI Present). Direct launch adds the full noclip set and `MethodInfo+0x00` rewrites. Any scan of IL2CPP metadata/vtable pointers that checks image ownership catches this without scanning code bytes. | `il2cpp.cpp:610-733`, hook sites in §4-§7 |
| **P0** | **Direct-launch inline `.text` detours in `GameAssembly.dll` + unbacked RX trampolines** | `InstallInlineHook` writes a 14-byte `FF 25 00000000 <abs>` jump plus NOP padding into a managed method entry, and allocates a 256-byte near-target RX trampoline. Target `.text` is temporarily `PAGE_EXECUTE_READWRITE`. Base direct launch has at least 7 inline hooks; `preferDataHooksOnly=false` adds more. `.text` hashes, prologue signatures, jump decoding, and unbacked executable-memory scans all see this. | `hook_engine.cpp:185-217, 295-438`; inline sites in §4-§7 |
| **P1** | **VEH chain + unhandled exception filter point into the private image** | Protected and direct both install `CrashVeh` (last VEH) and `SetUnhandledExceptionFilter(CrashFilter)`; `GuardHandler` is installed as the first VEH. All three function pointers resolve into RobRunInternal, not a loaded system module. Enumerating the VEH list or UEF is a direct detection path. | `crash_report.h:521-551`, `il2cpp.cpp:173-184`; RVAs in §8 |
| **P1** | **Thread stacks / return addresses into private image** | `PresentDetour -> Hook_Present -> TickWork` and every vtable/inline detour leave return addresses and saved frames that point outside any loaded module. The original Present call is made from inside the mapped image, so the render thread stack contains a RobRunInternal return address while DXGI executes. | `renderer.cpp:741-864, 906-913`; all managed detours |
| **P1** | **Unbacked private image / unusual allocation topology** | Protected manual map allocates the image with `VirtualAlloc` at preferred base, zeros PE headers after mapping, and never registers it in the PEB loader list. Image pages are RX/RW/R but unbacked. Inline trampolines are private RX allocations within ±`0x70000000` of their targets. The kernel Present stub is another RX page. | `KernelDelivery/mapper/rr_mapper.c:354-425, 490-499`; `hook_engine.cpp:199-217`; `kernel_inject.cpp:1083-1144, 1248-1252` |
| **P1** | **Transient `PAGE_EXECUTE_READWRITE`** | No persistent RWX section exists in the built DLL (PE inspection: `.text` RX, `.rdata` R, `.data` RW, `.fptable` RW, `.pdata` R). However the mapper flips the whole mapped image to `PAGE_EXECUTE_READWRITE` for CRT initialization, and every inline hook install/restore temporarily flips the target page to `PAGE_EXECUTE_READWRITE`. A protection snapshot taken during those windows sees RWX. | `rr_mapper.c:420-425`; `hook_engine.cpp:420-431, 446-449` |
| **P2** | **Optional WndProc subclass points to mapped image** | Direct launch only, only if env `RR_WNDPROC=1`: `GWLP_WNDPROC` is replaced with `Hook_WndProc` in RobRunInternal. Restored on `renderer::Shutdown`, but manual-map teardown never calls `Shutdown`. | `renderer.cpp:766-799, 1394-1401` |
| **P2** | **Dummy D3D11 device + `UnityWndClass` window on direct launch** | `renderer::Initialize` creates a temporary D3D11 device/swapchain and `UnityWndClass` window solely to read the swapchain vtable. It is destroyed immediately, but window/device creation and event traces exist. Protected launch explicitly skips this path. | `renderer.cpp:1311-1382`; `main.cpp:179-183` |
| **P2** | **Synthetic mouse input via `SendInput` in direct-launch aim fallback** | `aim_control::Apply(..., allowMouse=true)` can inject relative mouse movement when the LookInputUpdater hook is missing/timed out. EAC/input stacks can see `LLMHF_INJECTED`/raw-input provenance; protected mode passes `allowMouse=false`. | `aim_control.cpp:353-382, 402-468, 607-615` |
| **P2** | **TEB TLS-slot injection** | Mapper writes a free TEB TLS slot (`TEB+0x1480 + slot*8`) pointing at a private RW TLS block and patches the image's `_tls_index`. This is outside DLL source but is visible process state. | `rr_mapper.c:227-288` |

**No persistent RWX at rest in the DLL itself.** The RWX findings are transient or whole-image-init only.  
**Protected launch is not “data-only” in the sense of minimal surface:** it still installs hooks for disabled features (see §3 and §5.4).

---

## 2. Delivery context — where the hook code lives

### 2.1 Built DLL image

Inspected `build-protected/Release/RobRunInternal.dll` (and `tools/RobRunInternal.dll`):

| Section | RVA | Size (approx.) | Characteristics / protection after mapper |
|---|---:|---:|---|
| `.text` | `0x1000` | `0x783EA` | RX |
| `.rdata` | `0x7A000` | `0x9F2DE` | R |
| `.data` | `0x11A000` | `0xF4E7C` | RW |
| `.pdata` | `0x20F000` | `0x4E6C` | R |
| `.fptable` | `0x214000` | `0x100` | RW |
| `.reloc` | `0x215000` | `0xAE0` | R |

- ImageBase: `0x180000000`; `SizeOfImage`: `0x216000` in the latest protected build. No `.edata` section; exports are `RobRunBootstrap`, `RobRunInternalInit`, `g_rrHandoff`.
- Imports: `KERNEL32.dll`, `USER32.dll`, `GDI32.dll`, `ADVAPI32.dll`.
- All detour functions are compiled into RobRunInternal `.text`. In protected mode the image is manually mapped at its preferred base in a private allocation (if available), with headers zeroed and no PEB module-list entry; the detour addresses are therefore **outside `GameAssembly.dll`, `UnityPlayer.dll`, and `dxgi.dll`**.

### 2.2 Protected launch (default manual-map path)

1. `loader_main.cpp:728-733` calls `rr::kernel::VtableInject` when `rr_mapper.dll` is present.
2. Kernel stager allocates a `0x1000` stub page RW, writes a one-shot stub, flips it RX, and patches `IDXGISwapChain` vtable slot 8 (`vtable + 8*8 = +0x40`) to the stub (`kernel_inject.cpp:1083-1144`).
3. The stub calls `rr_mapper!MapAndInit` once on the render thread. The mapper allocates the RobRunInternal image RW, copies sections, applies relocations/imports, wires a TLS block, flips the whole image to `PAGE_EXECUTE_READWRITE`, runs CRT entry + `DllMain`, calls `RobRunInternalInit(handoff)`, then applies per-section protections RX/RW/R and zeros headers (`rr_mapper.c:354-425, 452-499`).
4. `RobRunInternalInit` publishes `&rr::renderer::PresentDetour` and `&rr::renderer::ResizeDetour` into the handoff and status block (`main.cpp:391-415`).
5. Stager reads those pointers and patches slot 8 to `PresentDetour` via kernel physical write or `Protect+Write` (`kernel_inject.cpp:1204-1236`). Slot 13 is patched only when env `SC_PATCH_RESIZE=1` (`kernel_inject.cpp:1240-1243`). The stub page remains allocated RX.
6. No thread is created in the manual-map `DllMain` (`main.cpp:427-436`). All runtime work runs on the render thread through `PresentDetour -> Hook_Present -> rr::runtime::Tick -> TickWork`. `TickWork` throttles to 100 ms (`main.cpp:286-295`).
7. `Adopt()` on the first `PresentDetour` sets protected flags and reads `vtableSlot[13]` as `realResize` (`main.cpp:371-376`). **If `SC_PATCH_RESIZE=1`, this slot already contains `ResizeDetour`, so `oResizeBuffers` becomes `ResizeDetour` and `Hook_ResizeBuffers` recurses through itself.** See §10.

**Fallback:** if `rr_mapper.dll` is missing, loader falls back to `InjectByPid` / LoadLibrary (`loader_main.cpp:730-736`). The image is then a normal module-backed DLL and `DllMain` starts the worker thread (`main.cpp:483`); this is materially more visible (module list + thread start address).

### 2.3 Direct launch

- `g_cfg.protectedLaunch` stays `false` unless detection/registry/env marker says otherwise (`config.h:212-286`, `main.cpp:468-481`).
- Default direct config: `preferDataHooksOnly=true`, `allowInlineFallbacks=true`, `lazyNoclipHooks=false`, `guardEosAntiCheatStartup=true`, `guardIntegrityCallbacks=true`, `guardSecurityViolation=false`, `sanitizePlayerReport=true`, `silentDiagnostics=false` (`config.h:50-60`).
- `DllMain` normally spawns `InitThread` via `CreateThread` (`main.cpp:483`). `InitThread` loops `TickWork(true)` every 100 ms (`main.cpp:247-280`).
- `renderer::Initialize` runs in-process and creates a dummy D3D11 device/swapchain to patch both `vtbl[8]` and `vtbl[13]` (`renderer.cpp:1311-1382`).
- Direct launch therefore combines: vtable/interface edits + `MethodInfo+0x00` edits + inline `.text` detours + trampolines + EAC guard hooks + worker thread.

### 2.4 Launch-mode gate matrix

| Hook group | Protected manual-map default | Direct loaded default | Gate / source |
|---|---|---|---|
| DXGI Present slot 8 | **Yes** via kernel stager | **Yes** via `renderer::Initialize` | `main.cpp:179-183`; `renderer.cpp:1371`; `kernel_inject.cpp:1234` |
| DXGI ResizeBuffers slot 13 | Only `SC_PATCH_RESIZE=1` | **Yes** | `kernel_inject.cpp:1240-1243`; `renderer.cpp:1372` |
| EAC guard hooks (`eac_guard.cpp`) | **No** (`guardEosAntiCheatStartup=false`, `allowInlineFallbacks=false`, `preferDataHooksOnly=true`) | **Yes** (`guardEosAntiCheatStartup=true`) | `main.cpp:124, 140-142, 344-347, 428-433, 469-476`; `eac_guard.cpp:183-316` |
| BuiltInUpdater.Update | Yes (class vtable + `IUpdater` slot 0; no MethodInfo) | Yes (class vtable + interface + `MethodInfo+0`) | `noclip.cpp:1377-1397` |
| UnityEntry.Update | No | Yes (`MethodInfo+0`; inline only if `!preferDataHooksOnly`) | `noclip.cpp:1361-1375` |
| UpdateCursorLockMode | No | Yes (`MethodInfo+0` + inline) | `noclip.cpp:1403-1416` |
| Frame sync BeginCameraRendering | Vtable only | Inline (default), vtable fallback | `frame_sync.cpp:82-101` |
| Aim control LookInputUpdater.Update | Vtable only | Inline (default), vtable fallback | `aim_control.cpp:503-520` |
| Silent aim | `BattleInputUpdater.Update` vtable only | `BattleInputModel.TryGetInputData` inline | `silent_aim.cpp:384-423` |
| Four aimbot updaters | Vtable + `IUpdater` slot 0 | Vtable + `IUpdater` slot 0 + `MethodInfo+0` | `aimbot.cpp:948-973` |
| WeaponSpreadArgsSystem / WeaponSpreadSystem Tick | Vtable | Vtable + `MethodInfo+0` + inline | `weapon.cpp:50-81` |
| Inventory reveal | `RevealContainerModel` vtable (ContainsKey + RevealingCount) | Inline `InventoryRevealExtensions.GetRevealModel` | `tools.cpp:128-209` |
| Noclip feature hooks (~21 vtable targets) | **Deferred** until `noclipEnabled` | **Yes at startup** | `noclip.cpp:1399-1401`; `main.cpp:148-150`; `main.cpp:1332-1335` |
| WndProc (`RR_WNDPROC=1`) | No (explicitly gated) | Yes if env set | `renderer.cpp:772-799` |
| Worker thread `InitThread` | No in manual-map path | Yes in loaded path | `main.cpp:483`; no thread at `main.cpp:427-436` |
| Inline trampolines | **Zero** | **7 baseline** (see §8.1) | `hook_engine.cpp:295-438` |

---

## 3. IL2CPP hook primitive details

All target-side pointer writes use these primitives (`hook_engine.cpp`, `il2cpp.cpp`):

| Primitive | Exact behavior | Memory protection |
|---|---|---|
| `InstallPointerHook` | Reads old pointer, dedup by slot, `InterlockedExchangePointer` replacement. | If `VirtualQuery` says page is committed and already `PAGE_READWRITE`/`WRITECOPY`/`EXECUTE_READWRITE`/`EXECUTE_WRITECOPY`: direct exchange, no `VirtualProtect`. Otherwise `VirtualProtect(slot, 8, PAGE_READWRITE, &old)`, exchange, restore `old`. Never sets RWX. | `hook_engine.cpp:225-262` |
| `SetMethodPointer` | Refuses immediately if `g_cfg.protectedLaunch`; otherwise writes `MethodInfo + 0x00` via `InstallPointerHook`. | As above; may transiently set RO page to RW if the `MethodInfo` lives in a read-only metadata/image page. | `il2cpp.cpp:610-620`; `offsets.h:11` |
| `PatchClassVirtualSlot` | Requires `Il2CppClass` memory to be committed, readable, and **non-executable**. Scans `+0x100 .. +0x1800` in 8-byte steps for 16-byte `VirtualInvokeData { methodPtr, MethodInfo* }` entries whose `method` equals the expected `MethodInfo`; writes every matching `methodPtr` via `InstallPointerHook`. No fixed vtable slot index. | As `InstallPointerHook`; typically `Il2CppClass` heap is RW, so no protection flip. | `il2cpp.cpp:622-667`; `il2cpp.h:28-32`; `offsets.h:19` |
| `PatchClassInterfaceSlot` | Uses `Il2CppClass + 0xB0` (`InterfaceOffsets`), count `u16` at `+0x12E`; finds interface pair, `offset` at pair `+0x08`; computes `vtable = implClass + 0x138`; writes `vtable[offset + slotIndex].methodPtr` if `methodPtr` equals expected original and `slot.method` equals expected method; falls back to `PatchClassVirtualSlot` when fixed layout validation fails. | As `InstallPointerHook`. | `il2cpp.cpp:669-733`; `offsets.h:16-19` |
| `InstallInlineHook` | Validates target is executable committed memory; decodes up to 14 bytes (at most 28) of prologue; rejects ret/int3 endings; allocates 256 bytes near target; relocates RIP-relative and rel jumps/calls; writes `FF 25 00 00 00 00 <abs64>` patch plus NOP padding; flushes instruction cache. | Target: `VirtualProtect(target, stolen, PAGE_EXECUTE_READWRITE)` for write, then restores old protection. Trampoline: allocated RW, written, then `VirtualProtect(tramp, 256, PAGE_EXECUTE_READ)`. | `hook_engine.cpp:295-438` |
| `InstallIatHook` | Exists but **has zero call sites**. No IAT/EAT hook is installed by the DLL. | N/A | `hook_engine.cpp:264-293` |

**Slot/offset definitions in play:**
- `MethodInfo_MethodPointer = 0x00`
- `Class_InterfaceOffsets = 0xB0`
- `Class_Initialized = 0xE4`
- `Class_InterfaceOffsetsCount = 0x12E`
- `Class_Vtable = 0x138`, entry size 16 bytes
- `IUpdater.Update`: interface slot 0
- `IBroadPhaseCallback.HandleContact`: interface slot 0
- `IEosInitializer.Initialize`: interface slot 0
- `ISimulatePreviousTicksUpdater.Update` / `ISimulateNewTickUpdater.Update`: interface slot 0
- `IClientBuildInspectorReporter.Report`: interface slot **1**

---

## 4. Hook tables — DXGI, render loop, frame sync

`Detour RVA` is the built DLL `.text` RVA (`build-protected/RobRunInternal.map`). `Target RVA` is managed-method dump RVA unless noted.

| Target | Kind / exact slot | Target RVA / offset | Detour / DLL RVA | Protected | Direct | Gate & notes |
|---|---|---|---:|---|---|---|
| `IDXGISwapChain::Present` | **DXGI vtable slot 8** (`vtbl + 0x40`, 8-byte slot) | Live `dxgi.dll` vtable; no static RVA | `PresentDetour 0x4BB00`; `Hook_Present 0x4AB40` | **Always** (kernel stager writes slot 8) | **Always** (`InstallPointerHook(&vtbl[8], Hook_Present)`) | Direct: transient `PAGE_READWRITE` on vtable page. Protected: kernel `PatchSlot` physical/protect write; initial one-shot stub at slot 8. Every call enters mapped image. |
| `IDXGISwapChain::ResizeBuffers` | **DXGI vtable slot 13** (`vtbl + 0x68`) | Live `dxgi.dll` vtable | `ResizeDetour 0x4BB50`; `Hook_ResizeBuffers 0x4B000` | Only env `SC_PATCH_RESIZE=1` | **Always** | Direct: `InstallPointerHook(&vtbl[13], Hook_ResizeBuffers)`. Protected: `Adopt` reads slot 13 as original; if slot was patched, original becomes `ResizeDetour` (recursion). |
| `IDXGISwapChain` window proc | `SetWindowLongPtrW(GWLP_WNDPROC)` -> `Hook_WndProc` | Window handle from swapchain `OutputWindow` | `Hook_WndProc 0x4B180` | **No** | Only if env `RR_WNDPROC=1` | `renderer.cpp:766-799`. Subclass pointer is outside user32/Unity; restored in `Shutdown` only if still current. |
| `Game.dll!Game.BuiltInUpdater::Update` | `Il2CppClass` vtable + `IUpdater` slot 0; direct also `MethodInfo+0x00` | dump `0x108E5B0`; no fallback RVA | `Hook_BuiltInUpdaterUpdate 0x0E980` | **Yes** (vtable + interface only) | **Yes** (vtable + interface + `MethodInfo+0x00`) | Installed by `noclip::Initialize` (`noclip.cpp:1377-1397`). No `SetMethodPointer` under protected. Drives `OnMainThreadTick`; the main-thread anchor on protected. |
| `Game.dll!Start.UnityEntry::Update` | `MethodInfo+0x00`; optional inline at original code | dump `0x10A58E0`; legacy `offsets::rva::UnityEntry_Update = 0x10A8B20` (not used by this hook) | `Hook_UnityEntryUpdate 0x0F5C0` | **No** | **Yes** `MethodInfo+0x00`; **inline only if** `!preferDataHooksOnly` | Direct only: `noclip.cpp:1361-1375`, `EnsureMainThreadHook` `noclip.cpp:1421-1430`; `main.cpp:188-193`. Inline install performs GameAssembly `.text` patch. |
| `UnityEngine.CoreModule.dll!UnityEngine.Rendering.RenderPipelineManager::BeginCameraRendering(int)` | Direct: inline at method pointer (default). Protected/fallback: `Il2CppClass` vtable (`PatchClassVirtualSlot`); direct fallback `MethodInfo+0x00` | dump `0x6339CA0` (2 args: `ScriptableRenderContext` by value + `Camera` by ref) | `OnBeginCameraRendering 0x3AFE0` | **Yes, vtable only** | **Yes, inline if** `allowInlineFallbacks` (default); else vtable; else `MethodInfo` if not protected | `frame_sync.cpp:82-101`. If inline succeeds, no vtable pointer write. `BeginCameraRendering` callback calls `Camera.get_main` via managed pointer in `IsCurrentMainCamera` before thread check; then `aimbot::OnCameraRender`. |
| `Game.dll!Game.BuiltInUpdater::UpdateCursorLockMode` | `MethodInfo+0x00` + inline | dump `0x108E550`; legacy `offsets::rva::BuiltInUpdater_UpdateCursorLockMode = 0x10915A0` (not used) | `Hook_UpdateCursorLockMode 0x0F6C0` | **No** | **Yes** (`SetMethodPointer` + inline if `allowInlineFallbacks`) | `noclip.cpp:1403-1416`; direct only. When `menuOpen`, detour skips original and forces cursor state. |
| `dxgi.dll!IDXGISwapChain` vtable direct install | `IDXGISwapChain` dummy vtable lookup | Dummy device window `UnityWndClass` | N/A | No | Yes | `renderer.cpp:1311-1382`; creates a real D3D11 device/swapchain; temporary window/device activity. |

---

## 5. Hook tables — aim, input, spread, reveal

### 5.1 Input / aim / silent aim

| Target | Kind / slot | Target RVA / fallback | Detour / DLL RVA | Protected | Direct | Gate & notes |
|---|---|---|---:|---|---|---|
| `Battle.dll!Game.Battle.Inputs.Updaters.LookInputUpdater::Update` | Direct: inline; else `PatchClassVirtualSlot` + (direct) `MethodInfo+0x00` | dump `0xA95B30`; no fallback RVA | `HookLookInputUpdate 0x22260` | **Yes, vtable only** | **Yes, inline if** `allowInlineFallbacks && !protectedLaunch`; default inline | `aim_control.cpp:494-529`. Direct default: inline only, no vtable/MethodInfo. Hook callback invokes `Apply` (managed `SetRotation`, possibly `target_visibility`). |
| `Models.dll!Models.Prediction.BattleInput.BattleInputModel::TryGetInputData` | Direct: inline only | dump `0x455D9B0`; no fallback | `HookCapture 0x26A00` | **No** (goes to `BattleInputUpdater.Update` path) | **Yes, inline if** `allowInlineFallbacks && !protectedLaunch`; default inline | `silent_aim.cpp:384-400`. If inline fails, returns false; does not fall through to updater hook in direct. Live fields written around original call and restored. |
| `Client.dll!ClientCore.Prediction.BattleInputUpdater.BattleInputUpdater::Update` | `PatchClassVirtualSlot` + (direct) `MethodInfo+0x00` | dump `0xE7FF60`; no fallback | `HookUpdaterUpdate 0x26B00` | **Yes, vtable only** | Only when `allowInlineFallbacks=false` or inline condition false | `silent_aim.cpp:402-423`. Comment says `IBattleInputUpdater::Update`, but code does **not** call `PatchClassInterfaceSlot`; class vtable only. |

### 5.2 Aimbot recoil / spread updater hooks

`aimbot.cpp:948-1025`. Each of the four uses:
- `PatchClassVirtualSlot(cls, Update, detour, &orig)` always.
- `PatchClassInterfaceSlot(cls, IUpdater, slot 0, detour, &orig, mUpd)` always when `IUpdater` found.
- `SetMethodPointer` if `!protectedLaunch` (so direct performs `MethodInfo+0x00` too).
- If not hooked and direct + `allowInlineFallbacks` + `!preferDataHooksOnly` + fallback RVA: `InstallInlineHook` at method pointer or fallback RVA.

| Target (`Battle.dll`) | Target RVA / fallback RVA | Detour / DLL RVA | Extra interface |
|---|---|---|---|
| `Game.Battle.Entities.Player.Recoil.SpriteRecoilModelUpdater::Update` | dump `0xB248D0` / `0x0B2F2E0` | `Hook_SpriteRecoilUpdate 0x1C9B0` | `IUpdater` slot 0 |
| `Game.Battle.EntityModel.Player.Weapon.OpticsShootRecoilAnimationUpdater::Update` | dump `0xC71A00` / `0x0C83FC0` | `Hook_OpticsRecoilUpdate 0x1C980` | `IUpdater` slot 0 |
| `Game.Battle.Entities.Player.Shoot.Updaters.PlayerCameraShotAnimationUpdater::Update` | dump `0xB1F580` / `0x0B29F90` | `Hook_CamShotAnimUpdate 0x1C890` | `IUpdater` slot 0 |
| `Game.Battle.Entities.Player.Spread.PlayerFakeSpreadModelUpdater::Update` | dump `0xB1FF30` / `0x0B2A940` | `Hook_FakeSpreadUpdate 0x1C8C0` | `IUpdater` slot 0 |

### 5.3 Weapon spread systems

`weapon.cpp:50-81`: `PatchClassVirtualSlot` always; `SetMethodPointer` direct only; **inline fallback installed on every direct launch** where `allowInlineFallbacks && !protectedLaunch` (does not check `preferDataHooksOnly`), at the original method address. Protected: vtable only.

| Target (`Models.dll!Models.Systems`) | Target RVA | Detour / DLL RVA | Protected | Direct |
|---|---|---|---:|---|
| `WeaponSpreadArgsSystem::Tick` | `0x4373CE0` | `HookArgsTick 0x43FC0` | vtable only | vtable + `MethodInfo+0x00` + inline |
| `WeaponSpreadSystem::Tick` | `0x4374000` | `HookSpreadTick 0x44020` | vtable only | vtable + `MethodInfo+0x00` + inline |

### 5.4 Inventory reveal (tools)

`tools.cpp:119-210`.

| Target | Kind / slot | Target RVA | Detour / DLL RVA | Protected | Direct | Notes |
|---|---|---|---:|---|---|---|
| `Global.dll!Game.Global.Inventory.Reveal.Models.RevealContainerModel::ContainsKey` | `PatchClassVirtualSlot` + (if direct in this branch) `MethodInfo+0x00` | `0x35BBC90` | `HookRevealContainsKey 0x28480` | **Yes** (data-only branch) | Only if `!allowInlineFallbacks` | Branch condition is `!g_cfg.allowInlineFallbacks \|\| g_cfg.protectedLaunch`. Installed during TickWork whenever tools is not yet hooked, **regardless of `instantLootReveal`**. |
| `RevealContainerModel::get_RevealingCount` | Same | `0x7AB170` | `HookRevealCount 0x28530` | **Yes** | Only if `!allowInlineFallbacks` | Same; always installed in protected even when feature disabled. |
| `Battle.dll!Game.Battle.Inventory.Reveal.InventoryRevealExtensions::GetRevealModel` | Direct: inline only | `0xA633F0` | `HookGetRevealModel 0x282B0` | **No** | **Yes, default** (`allowInlineFallbacks=true`) | This is an **inline `.text` patch** in direct default, despite `preferDataHooksOnly=true`. |

---

## 6. Hook table — noclip feature hooks

All rows below are installed by `InstallNoclipFeatureHooks()` (`noclip.cpp:959-1095`).

**Timing / gates:**
- **Direct launch default:** installed at `noclip::Initialize()` startup (`noclip.cpp:1399-1401`), even if `noclipEnabled=false`.
- **Protected launch:** `lazyNoclipHooks=true`; `Initialize` skips `InstallNoclipFeatureHooks`, and `OnMainThreadTick` installs the entire set only when noclip is enabled (`main.cpp:1332-1335`, `noclip.cpp:1399`). Until then no noclip feature slots are patched.
- Each vtable row calls `PatchClassVirtualSlot`; rows with an interface also call `PatchClassInterfaceSlot(..., slot 0, ...)`; direct launch also calls `SetMethodPointer` (`noclip.cpp:944-957`; feature loop `noclip.cpp:986-992`).
- All detours are in RobRunInternal `.text` (RVAs below from build-protected map).

### 6.1 BroadPhase callbacks

| Target | Image / class | Dump RVA | Interface | Detour / DLL RVA |
|---|---|---|---:|---|
| `HandleContact` | `Client.dll!ClientCore.Physics.BroadPhase.BroadPhaseCallbacks.ClientShooterBroadPhaseCallback` | `0xE814B0` | `IBroadPhaseCallback` slot 0 | `Hook_HandleContact<0> 0x0D640` |
| `HandleContact` | `Models.dll!Models.Physics.BroadPhase.BroadPhaseCallbacks.ShooterBroadPhaseCallback` | `0x4637AF0` | `IBroadPhaseCallback` slot 0 | `Hook_HandleContact<1> 0x0D6C0` |
| `HandleContact` | `Models.dll!Models.Physics.BroadPhase.BroadPhaseCallbacks.HubBroadPhaseCallback` | `0x4614730` | `IBroadPhaseCallback` slot 0 | `Hook_HandleContact<2> 0x0D740` |
| `HandleContact` | `Models.dll!Models.Physics.BroadPhase.BroadPhaseCallbacks.PrisonBroadPhaseCallback` | `0x46168E0` | `IBroadPhaseCallback` slot 0 | `Hook_HandleContact<3> 0x0D7C0` |
| `HandleContact` | `Models.dll!Models.Physics.BroadPhase.BroadPhaseCallbacks.DefaultBroadPhaseCallback` | `0x46144C0` | `IBroadPhaseCallback` slot 0 | `Hook_HandleContact<4> 0x0D840` |
| `HandleContact` | `Models.dll!Models.Physics.BroadPhase.BroadPhaseCallbacks.DefaultPCMBroadPhaseCallback` | `0x46144E0` | `IBroadPhaseCallback` slot 0 | `Hook_HandleContact<5> 0x0D8C0` |

The `0..5` in `Hook_HandleContact<Idx>` is the per-target original-pointer array index (`oBroadPhase[6]`), not the interface slot; every interface write is slot 0.

### 6.2 Prediction / interpolation / input updaters

| Target | Image / class | Dump RVA | Extra interface / slot | Detour / DLL RVA |
|---|---|---|---:|---|
| `Update` | `Client.dll!ClientCore.Prediction.SimulatePreviousTicksUpdater.SimulatePreviousTicksUpdater` | `0xE77830` | `IUpdater` slot 0 + `ISimulatePreviousTicksUpdater` slot 0 | `Hook_SimPrevTicksUpdate 0x0F2C0` |
| `Update` | `Client.dll!ClientCore.Prediction.SimulateNewTickUpdater.SimulateNewTickUpdater` | `0xE77790` | `IUpdater` slot 0 + `ISimulateNewTickUpdater` slot 0 | `Hook_SimNewTickUpdate 0x0F1A0` |
| `OnUpdate` | `Battle.dll!Game.Battle.EntityModel.BattleCharacter.Movement.MovementInterpolationUpdater` | `0xCD5380` | None | `Hook_MovementInterpUpdate 0x0ED20` |
| `Update` | `Battle.dll!Game.Battle.EntityModel.Player.Movement.PlayerMovementInterpolationUpdater` | `0xC79C20` | `IUpdater` slot 0 | `Hook_PlayerMovementInterpUpdate 0x0EF80` |
| `Update` | `Battle.dll!Game.Battle.Inputs.Keyboard.MoveShooterKeyboardInputUpdater` | `0xA96550` | `IUpdater` slot 0 | `Hook_MoveShooterInputUpdate 0x0EC10` |
| `Update` | `Battle.dll!Game.Battle.Inputs.JumpInputUpdater` | `0xA7CE10` | `IUpdater` slot 0 | `Hook_JumpInputUpdate 0x0EBC0` |
| `Update` | `Battle.dll!Game.Battle.Inputs.CrouchInputUpdater` | `0xA73670` | `IUpdater` slot 0 | `Hook_CrouchInputUpdate 0x0EA00` |
| `Update` | `Battle.dll!Game.Battle.EntityModel.BattleCharacter.Movement.BattleCharacterPhysicsPredictionPositionUpdater` | `0xCC6A80` | `IUpdater` slot 0 | `Hook_PredPosUpdaterUpdate 0x0F0C0` |
| `Update` | `Client.dll!ClientCore.Updaters.UpdateCharactersRuntimeModelsUpdater` | `0xE7B8C0` | `IUpdater` slot 0 | `Hook_UpdateCharsUpdaterUpdate 0x0F600` |

### 6.3 ECS systems (`Models.dll!Models.Systems`)

| Target | Dump RVA | Detour / DLL RVA |
|---|---:|---|
| `CharacterControllerGroundAndWaterCheckBySphereCastSystem::Tick` | `0x3F8B9D0` | `Hook_GroundSphereCastTick 0x0EA50` |
| `CharacterControllerStateByGroundAndWaterSystem::Tick` | `0x3F90C60` | `Hook_StateByGroundTick 0x0F380` |
| `CharacterControllerStateInAirSystem::Tick` | `0x3F910D0` | `Hook_StateInAirTick 0x0F400` |
| `CharacterControllerStuckInFallingSystem::Tick` | `0x40F1FE0` | `Hook_StuckInFallingTick 0x0F540` |
| `BattleCharacterInterruptionsByCharacterControllerSystem::Tick` | `0x3F7B450` | `Hook_InterruptByControllerTick 0x0EB10` |
| `StopActionsOnMoveSystem::Tick` | `0x4366150` | `Hook_StopActionsOnMoveTick 0x0F480` |

### 6.4 Inline noclip fallbacks (direct only, when `preferDataHooksOnly=false`)

`noclip.cpp:1063-1086`. These are **inline `.text` hooks**, only installed when `allowInlineFallbacks && !preferDataHooksOnly && !protectedLaunch`.

| Target | Kind | Dump RVA | `offsets.h` fallback RVA | Detour / DLL RVA |
|---|---|---:|---:|---|
| `Client.dll!ClientCore.Updaters.UpdateCharactersRuntimeModelsUpdater::NeedUpdateCharacter` (3 args) | Inline (method pointer preferred, else fallback RVA) | `0xE7B580` | `0x0E7C6F0` | `Hook_NeedUpdateCharacter 0x0EEB0` |
| `Client.dll!ClientCore.Prediction.PredictionSimulationModel::IsNeedReconciliation` (0 args) | Inline (method pointer preferred, else fallback RVA) | `0xE72850` | `0x0E739C0` | `Hook_IsNeedReconciliation 0x0EBB0` |

Noclip timing note: all hooks in §6 are installed on the main thread in protected mode when noclip becomes enabled (first `OnMainThreadTick` after toggle); direct launch installs them from `noclip::Initialize`, which can run on `InitThread` (worker thread) depending on which `TickWork` wins. `Hook_HandleContact` functions call the original and may write `BattleContactInfo.IsShouldContact` / `IsTriggerContact` (§9.1).

---

## 7. Hook table — EAC guard hooks (`eac_guard.cpp`)

**Protected launch:** `g_cfg.guardEosAntiCheatStartup=false` (`main.cpp:344, 429, 472`), `eac_guard::Initialize` is not called from `TickWork` (`main.cpp:124, 140-142`), and `MaintainStartupGuard` returns immediately (`eac_guard.cpp:156`). These hooks are **direct-launch only** in practice. `SetMethodPointer` itself refuses under `protectedLaunch` (`il2cpp.cpp:613`).

**Direct launch:** `guardEosAntiCheatStartup=true` default; `eac_guard::Initialize` runs from `TickWork` when `!allFeaturesReady` and guard flag is set (`main.cpp:124, 140-142`). `guardIntegrityCallbacks=true`, `sanitizePlayerReport=true`, `guardSecurityViolation=false` defaults.

| Target | Kind / slot | Dump RVA | `offsets.h` fallback RVA | Detour / DLL RVA | Notes |
|---|---|---:|---:|---|---|
| `Game.dll!Game.Start.EosInitializer::Initialize` (2 args) | `MethodInfo+0x00` + `PatchClassInterfaceSlot(IEosInitializer, slot 0)` | `0x10A6BB0` | `0x10A9DF0` | `Hook_EosInitializerInitialize 0x0C810` | Direct only. Inline fallback if `allowInlineFallbacks && !preferDataHooksOnly` (and metadata pointer missing): `InstallInlineHook` at method pointer or fallback RVA. Detour clears `HasAntiCheat`, then calls original. |
| `Game.dll!Game.Start.StartGameProcessor::SendViolationType` (1 arg) | `MethodInfo+0x00` | `0x10B4AB0` | `0x10B8120` | `Hook_SendViolationType 0x0C9F0` | Direct only; inline fallback under same condition. |
| `Game.dll!Game.Start.StartGameProcessor::<Process>b__14_0` (1 arg) | `MethodInfo+0x00` | `0x10B4CD0` | `0x10B8340` | `Hook_OnIntegrityViolated 0x0C990` | Direct only; inline fallback under same condition. |
| `EpicOnlineServices.SDK.dll!Epic.OnlineServices.AntiCheatClient.OnClientIntegrityViolatedCallbackInternalImplementation::EntryPoint` (1 arg) | `MethodInfo+0x00` | `0x1085CF0` | `0x10885A0` | `Hook_OnEosIntegrityEntryPoint 0x0C970` | Direct only; inline fallback under same condition. |
| `Game.dll!Game.ClientBuildInspector.PlayerInfoReporter::Report` (1 arg) | `MethodInfo+0x00` + `PatchClassInterfaceSlot(IClientBuildInspectorReporter, slot 1)` | `0x10DD000` | `0x10E0C10` | `Hook_PlayerInfoReport 0x0C9B0` | Direct only; no inline fallback in the fallback block. |
| `Game.dll!Game.Network.SecurityViolationCheckUpdater::Update` (0 args) | `MethodInfo+0x00` + `PatchClassInterfaceSlot(IUpdater, slot 0)` | `0x10DF870` | `0x10E3480` | `Hook_SecurityViolationCheckUpdate 0x0C9D0` | Only if `g_cfg.guardSecurityViolation=true` (default false); no inline fallback. |

`EnsureEosPInvokeGuard` is an empty function; lazy EOS P/Invoke pointer slots are not touched (`eac_guard.cpp:178-181`).

---

## 8. Allocations, trampolines, threads, callbacks

### 8.1 Executable / hook allocations

| Allocation | Size / protection | Count / gate | Lifetime | Source |
|---|---|---|---|---|
| `AllocNearbyMemory` trampoline | `256` bytes; `VirtualAlloc(MEM_COMMIT \| MEM_RESERVE, PAGE_READWRITE)`, then `VirtualProtect(..., PAGE_EXECUTE_READ)` | One per successful `InstallInlineHook`. Protected: **0**. Direct default: **7** expected: `BeginCameraRendering`, `LookInputUpdater.Update`, `BattleInputModel.TryGetInputData`, `InventoryRevealExtensions.GetRevealModel`, `WeaponSpreadArgsSystem.Tick`, `WeaponSpreadSystem.Tick`, `BuiltInUpdater.UpdateCursorLockMode`. With `preferDataHooksOnly=false`, add UnityEntry inline + `NeedUpdateCharacter` + `IsNeedReconciliation` + four EAC guard inline fallbacks = **14+** | `RemoveAllHooks(false)` **does not free trampolines** (`main.cpp:275`); they stay RX until process exit. Manual-map path never runs `RemoveAllHooks`. | `hook_engine.cpp:199-217, 331-333, 412-433, 440-452` |
| Near-target search | Tries below/above target at allocation granularity within ±`0x70000000` (1.75 GB); fallback anywhere | Each inline hook | — | `hook_engine.cpp:199-217` |
| Mapped RobRunInternal image (external mapper) | `SizeOfImage` `0x216000` approx, preferred base `0x180000000`; initial allocation RW; temporarily whole-image RWX during CRT init; then per-section RX/RW/R | One protected manual map | Process lifetime; no unmap | `rr_mapper.c:354-425, 493` |
| Mapper TLS block (external) | `VirtualAlloc` RW, template size + zero-fill; TEB slot points to it | One per mapped image | Process lifetime | `rr_mapper.c:227-288` |
| Kernel Present stub + status pages (external) | `0x1000` stub page RW -> RX; `0x1000` status page RW | Protected `VtableInject` always | Stub left RX; status page left RW | `kernel_inject.cpp:1083-1144, 1248-1252` |
| `RaycastModel` managed object + pinned GC handle | `il2cpp_object_new` + `il2cpp_gchandle_new(instance, true)` | One cached per `target_visibility` runtime; created on first clear/blocked check when aim/silent wall checks run | Freed only in `Release()`/`ShutdownOnMainThread` or base change | `target_visibility.cpp:231-243, 104-109` |
| Managed array from `Object.FindObjectsOfType` | IL2CPP managed heap allocation | Protected fallback only, once per cached `UnityEntry` resolution | GC-managed | `il2cpp.cpp:302-323, 786-801` |
| Renderer GPU resources | D3D11 textures (font atlas + up to 32 image textures), shader resource views, vertex/index buffers, blend/raster/depth/sampler states, vertex vectors | Direct and protected on first successful Present with resources | Released in `renderer::Shutdown` only; not called on manual-map path | `renderer.cpp:224-263, 386-559, 1311-1382` |

No `VirtualAlloc`/`VirtualProtect` calls exist in the DLL source outside `hook_engine.cpp`. No `HeapAlloc`/remote allocation in the DLL itself.

### 8.2 Threads

| Thread | Origin | Work / lifetime | Observable |
|---|---|---|---|
| `InitThread` (`main.cpp:247-280`) | `CreateThread` in DllMain when not manual-mapped (`main.cpp:483`); `RobRunBootstrap` export calls same function | Loops `TickWork(true)` until `g_unloadRequested`; then waits up to 500 ms for main-thread cleanup, calls `tools::ShutdownOnMainThread`, clears callback, stops renderer, `RemoveAllHooks(false)`, detaches IL2CPP thread, exits | Worker thread start address is in RobRunInternal image; executes hook initialization and file I/O. Attached to IL2CPP via `il2cpp_thread_attach` (`il2cpp.cpp:486-496`); detached on exit. |
| Render/Present thread | Game thread calling `PresentDetour`/`Hook_Present` | Protected manual-map: **all `TickWork`**, feature initialization, `Adopt`, status marker writes | In protected manual map, this thread is attached to IL2CPP on first `TickWork` and never detached. Stack contains RobRunInternal frames. |
| Game/main thread callbacks | Unity engine invoking the hooked managed methods | All vtable/inline detours; `BuiltInUpdater.Update` -> `OnMainThreadTick`; `UnityEntry.Update` direct; `BeginCameraRendering`; EAC guard; noclip/aimbot callbacks | Execution enters RobRunInternal image from GameAssembly dispatch. |
| `InitThread` shutdown cleanup | Worker thread | Main-thread wait + hook restoration | `RemoveAllHooks(false)` restores inline targets and pointer slots; trampolines left allocated. Manual-map path never runs this. |

No `SetWindowsHookEx`, no `std::thread`, no remote thread creation in DLL source.

### 8.3 Exception / window / main-thread callbacks

| Callback | Registration / address | Notes |
|---|---|---|
| `GuardHandler` | `AddVectoredExceptionHandler(1, &GuardHandler)` — **first** VEH (`il2cpp.cpp:173-184`); RVA `0x06EC0` | Installed lazily by `EnsureFaultGuard` (from `Adopt`, `InitThread`, and `il2cpp` calls). Handles AV/in-page/illegal/privileged/alignment/div-zero; restores captured context via `RtlRestoreContext` if guarded stack slot is live. Used by `RunGuarded`/`SafeRead`/`SafeWrite` in manual maps. |
| `CrashVeh` | `AddVectoredExceptionHandler(0, &CrashVeh)` — **last** VEH (`crash_report.h:521-551`); RVA `0x00970` | Installed in `BeginSession` on both protected manual-map `DllMain` and direct loaded `DllMain` (`main.cpp:434, 481`). Records first-chance faults; writes a crash report (to temp file in silent/protected mode) on stack overflow/buffer overrun/heap corruption. |
| `CrashFilter` | `SetUnhandledExceptionFilter(&CrashFilter)` (`crash_report.h:521-551`); RVA `0x00950` | Installed at `BeginSession`. Direct launch `EnsureFilter` re-arms every 3 s (`crash_report.h:553-562`; `main.cpp:100-102`). Protected launch does **not** re-arm (`silentDiagnostics=true`), but the initial registration remains. |
| `Hook_WndProc` | `SetWindowLongPtrW(window, GWLP_WNDPROC, &Hook_WndProc)` (`renderer.cpp:789-793`); RVA `0x4B180` | Direct only, only when env `RR_WNDPROC=1`; stores per-window original in `g_windowBindings`. |
| `g_mainThreadExtraCallback` | Set to `&rr::tools::OnMainThreadTick` (`main.cpp:145`); invoked in `noclip::OnMainThreadTick` (`noclip.cpp:1354`) | A second main-thread work callback layered behind the Unity updater hook; performs inventory-reveal container clearing. |
| Managed callbacks in engine loops | `Hook_HandleContact`, updater hooks, `Hook_UnityEntryUpdate`, `Hook_BuiltInUpdaterUpdate`, `Hook_EosInitializerInitialize`, etc. | Invoked directly by Unity/IL2CPP; no trampoline callback registration beyond the pointer detour itself. |

---

## 9. Field / data writes

### 9.1 Raw `SafeWrite` / direct managed heap field writes

| Gate | Target object | Field and offset | Value / type | Source |
|---|---|---|---|---|
| Direct, `guardEosAntiCheatStartup=true` | `Options` -> `EosOptions` (`Options_EosOptions=0x98`) | `HasAntiCheat` `+0x28` | `uint8_t 0` | `eac_guard.cpp:64-88`, path `83-92` |
| Same | `EosGlobalModel` | `HasAntiCheat` `+0x10` | `uint8_t 0` | `eac_guard.cpp:64-92` |
| `noRecoil` and hooked `SpriteRecoilModelUpdater.Update` | `SpriteRecoilModel` (`thisPtr`) | `Target +0x38` Vec2, `Current +0x48` Vec2 | `{0,0}` | `aimbot.cpp:520-531`; `offsets.h:271-274` |
| Same | `SpriteRecoilModel` -> `_recoilModel +0x30` -> `RecoilModel` | `Offset +0x10` Vec2 | `{0,0}` | `aimbot.cpp:525-528` |
| `noSpread` and hooked `PlayerFakeSpreadModelUpdater.Update` | `PlayerFakeSpreadModelUpdater` -> `_model +0x10` -> `FakeSpreadModel` | `Spread +0x10`, `Air +0x14`, `Move +0x18` | `float 0` | `aimbot.cpp:544-555`; `offsets.h:275-278` |
| `noSpread` (`ClearLocalSpread` from weapon hooks / `OnMainThreadTick`) | `BattleCharacterModel` (`battleCharacter +0x10` private) -> `+0x220` `WeaponSpreadArgs` | `HasSpread +0x10` u8=0; `Spread +0x14` f32=0; `OffsetX +0x20` f32=0; `OffsetY +0x24` f32=0 | zero | `weapon.cpp:21-34`; `offsets.h:265-270` |
| Direct inline silent-aim capture (`silent_aimEnabled`, shot, gates passed) | Live `BattleInputModel` (`input`) | `_lookDirection +0x18` (yaw,pitch float pair); `<IsLookDirectionChanged> +0x32` u8; `<ShotLookOffset> +0x38` i32 | desired angles, `1`, `0`; **previous values restored in `__finally` after original call** | `silent_aim.cpp:190-230`; constants `16-24` |
| Protected vtable silent-aim path (`silent_aimEnabled`, shot, gates passed) | `BattleInputDataModel` captured input record (`dataModel`) | dynamic: `dataBase = offsetof(InputData)`; then `dataBase + isLookDirectionInput` u8, `+ lx` f32, `+ ly` f32, `+ shotLookOffset` i32 | `1`, desired yaw, desired pitch, `0`; partial-failure rollback only; **not restored on success** | `silent_aim.cpp:307-355`; offsets from metadata `249-273` |
| Noclip active + `noclipServerSync` | `BattleInputModel` / `PlayerMovementInputModel` | `MoveDirection +0x10` Vec2; `Move +0x10` Vec2; `SprintInput +0x48` ptr | computed steering / zero / sprint description | `noclip.cpp:451-505`; `offsets.h:206-211` |
| Noclip active | `LastPositionModel` | `LastPosition_X +0x10` Vec3 | current/desired position | `noclip.cpp:507-515`; `offsets.h:226-227` |
| Noclip active + `zeroGravityInNoclip` | `CharacterVelocityModel` | `X/Y/Z +0x10/+0x14/+0x18` f32 | zero | `noclip.cpp:521-528`; `offsets.h:233-236` |
| Noclip active, ground model `Found == 0` | `CharacterControllerGroundModel` | `Found +0x18` u8=1; `Point +0x1C` Vec3; `Normal +0x28` Vec3 | grounded at current pos, up `(0,1,0)` | `noclip.cpp:533-543`; `offsets.h:213-216` |
| Noclip active (`WriteClientSetMovement`) | `SetMovementModel` | `X/Y/Z +0x10/+0x14/+0x18`; `Vx +0x1C`; `Vz +0x20` | desired position; zero velocity | `noclip.cpp:557-564`; `offsets.h:183-188` |
| Noclip active, broadphase contact with local body | `BattleContactInfo` (`result`) | `IsShouldContact +0x10` u8=0; if `disableTriggerContacts`, `IsTriggerContact +0x11` u8=0 | zero | `noclip.cpp:616-638`; `offsets.h:238-241` |
| Noclip active (`Hook_PredPosUpdaterUpdate`) | `BattleCharacterPhysicsPredictionPositionUpdater` | `OffsetVec +0x30` Vec3 | zero | `noclip.cpp:812-823`; `offsets.h:281-282` |
| `menuOpen` in `Hook_UpdateCursorLockMode` / `Hook_BuiltInUpdaterUpdate` | `BuiltInUpdater` (`thisPtr`) | `LastCursorLockMode +0x44` i32 | `-1` | `noclip.cpp:908-916, 931-935`; `offsets.h:147` |
| Direct `InitThread` cleanup / weapon off | `CharacterVelocityModel` | `X/Y/Z +0x10/+0x14/+0x18` | zero when noclip toggled off | `noclip.cpp:1307-1318` |

### 9.2 Managed setters / engine calls (not raw `SafeWrite`, but state changes)

| Gate | Call / method | Effect | Source |
|---|---|---|---|
| `menuOpen` | `Cursor.set_lockState(0/1)`, `Cursor.set_visible(true/false)` | `ForceCursorMenuState`; called from cursor/built-in update hooks and `OnMainThreadTick` | `il2cpp.cpp:934-967`; `noclip.cpp:909-910, 932, 1328-1330` |
| `customFovEnabled` or restore | `Camera.set_fieldOfView` / `get_fieldOfView` | FOV override/restore | `il2cpp.cpp:1198-1238`; `aimbot.cpp:484-518, 1816-1823` |
| Noclip `TeleportTo` / drift restore | `TransformModel` / `CharacterTransformModel` / `ITransformModel` slot 0 `SetPosition` | Moves server/client transform models | `il2cpp.cpp:1147-1196`; `noclip.cpp:1162-1197` |
| Noclip active | `PhysicsSceneModel.Awake`, `SetLinearVelocity(zero)`, `Warp(pos, identity)` | Native physics body warp | `noclip.cpp:606-614, 1151-1174` |
| Noclip `StabilizeLocalGroundedState` | `CharacterControllerStateDescription` primitive `set_Value(Grounded)`; `TimeFallingModel.set_Value(0)` | Forces grounded state/time-falling state | `noclip.cpp:545-554` |
| Noclip stop actions | `HasMovementIntention` primitive `set_Value(false)` | Suppresses movement intent | `noclip.cpp:790-808` |
| Noclip safe door request | `LocationSafeDoorModel.set_IsUnlocked` | Local door state | `noclip.cpp:1208-1222` |
| Aimbot active | `PlayerRotationInputModel.SetRotation(yaw,pitch,roll)` | View-model rotation | `aim_control.cpp:286-351` |
| Direct aim fallback | `SendInput` relative mouse | Synthetic mouse movement; omitted protected | `aim_control.cpp:353-382, 607-615` |
| Panic / aim fallback | `silent_aim` / `weapon` / `aim_control` / `noclip` internal reads/writes on managed objects | See raw table and source refs above | — |
| Inventory reveal | `RevealContainerModel.Clear` | Clears snapshot when `instantLootReveal` active | `tools.cpp:212-239` |
| Target visibility | `RaycastModel.ctor`, `ShotDirectionRaycast`, `RaycastUtils.GetClosestContactFromResult`, `PhysicsBodiesModel.TryGetEntityId` | Allocates/queries scratch raycast object; writes inside its native result only | `target_visibility.cpp:169-281` |

**No raw write exists for:** `MethodInfo+0x08`, `+0x10`, `+0x20`; no `VirtualProtect` in renderer; no IAT edits.

---

## 10. Managed methods called off the main thread

The code has explicit `allowMainThreadApis` checks in parts of `aimbot` (`aimbot.cpp:1139-1145`), but several paths bypass or precede them. All of the following can execute managed/IL2CPP methods from the **render/Present thread** in protected manual-map mode before `BuiltInUpdater.Update` establishes `g_status.mainThreadId`, or from whichever thread invokes a callback.

| Path | Off-main trigger | Managed / IL2CPP calls executed | Source |
|---|---|---|---|
| `TickWork` protected fallback | `protectedLaunch && runtimeStarted && !mainThreadActive`, called from `PresentDetour -> Hook_Present -> runtime::Tick` (render thread) | `il2cpp::UpdateGamePointersOnMainThread()`: `Object.FindObjectsOfType(Type,bool)` via `runtime_invoke` (first resolution), `LocationSafeDoorModel.get_IsUnlocked`, `Camera.get_main`; plus `object_get_class`/field metadata calls | `main.cpp:166-173`; `il2cpp.cpp:302-323, 786-843, 895-908` |
| `TickWork` protected feature fallback | Same condition; if any of `espEnabled`, `aimbotEnabled`, `silentAimEnabled` and local player/entities/camera exist | `aimbot::OnCameraRender(mainCamera)` -> `UpdateCameraFov()` -> `Camera.get_fieldOfView` / `set_fieldOfView`; `CollectTargets(true)` -> `GetMainCameraBasis` (`Component.get_transform`, `Transform.get_forward`, `get_right`, `get_position`) when wall checks needed; `aim_control::ApplyPendingOnMainThread()` -> `Apply` -> `PlayerRotationInputModel.SetRotation`, `GetMainCameraBasis`, and `target_visibility::Check` (`RaycastModel.ShotDirectionRaycast`, `GetClosestContactFromResult`, `TryGetEntityId`) if aimbot active | `main.cpp:195-201`; `aimbot.cpp:484-518, 1805-1814, 1139-1196`; `aim_control.cpp:402-468, 607-615`; `target_visibility.cpp:174-281` |
| `OnBeginCameraRendering` | Hook on Unity SRP event; no main-thread check in callback | `IsCurrentMainCamera` -> `Camera.get_main` before `CollectTargets`; then `OnCameraRender` as above | `frame_sync.cpp:30-59` |
| Aim/input/updater detours | Invoked by whichever engine thread calls the hooked method | `HookLookInputUpdate` -> `Apply` -> `SetRotation`/`target_visibility`; `HookUpdaterUpdate`/`HookCapture` -> `Prepare` -> `GetMainCameraBasis`/`target_visibility`; `Hook_SpriteRecoilUpdate` etc. read/write managed objects; `Hook_HandleContact` -> `StabilizeLocalGroundedState` managed calls | `aim_control.cpp:471-485`; `silent_aim.cpp:120-188, 276-375`; `aimbot.cpp:520-555`; `noclip.cpp:616-811` |
| `target_visibility::Run` | First caller claims runtime; explicitly rejects a second thread | `il2cpp_object_new`, `il2cpp_gchandle_new`, `RaycastModel..ctor`, `ShotDirectionRaycast`, `GetClosestContactFromResult`, `TryGetEntityId` | `target_visibility.cpp:185-186, 230-281` |
| `InitThread` direct loaded | Worker thread | `il2cpp::Initialize` attaches worker thread (`thread_attach`); metadata APIs during hook init; no main-thread gameplay calls expected | `main.cpp:247-259`; `il2cpp.cpp:486-496` |

`rr::il2cpp::Initialize` attaches the first calling thread to IL2CPP if not already attached (`il2cpp.cpp:486-496`). In protected manual map this is the render thread; `DetachWorkerThread` is never called in that path. `target_visibility`'s owner-thread check is the only explicit thread-affinity guard in that subsystem.

---

## 11. RVA drift — `dump/*.cs` vs `offsets.h` fallback constants

`src/offsets.h` says its RVAs are verified for the installed build, but the checked-in `dump/*.cs` gives different RVAs for the following hook-relevant methods. This matters because `aimbot.cpp:970-971`, `noclip.cpp:1063-1085`, and `eac_guard.cpp:271-299` fall back to the `offsets.h` constants when metadata lookup fails. A wrong fallback patches the wrong native address (crash or unintended code modification).

| Hooked method | `dump` RVA | `offsets.h` fallback RVA | Delta |
|---|---:|---:|---:|
| `SpriteRecoilModelUpdater.Update` | `0xB248D0` | `0x0B2F2E0` | `+0xAA10` |
| `OpticsShootRecoilAnimationUpdater.Update` | `0xC71A00` | `0x0C83FC0` | `+0x125C0` |
| `PlayerCameraShotAnimationUpdater.Update` | `0xB1F580` | `0x0B29F90` | `+0xAA10` |
| `PlayerFakeSpreadModelUpdater.Update` | `0xB1FF30` | `0x0B2A940` | `+0xAA10` |
| `EosInitializer.Initialize` | `0x10A6BB0` | `0x10A9DF0` | `+0x3240` |
| `SecurityViolationCheckUpdater.Update` | `0x10DF870` | `0x10E3480` | `+0x3C10` |
| `PlayerInfoReporter.Report` | `0x10DD000` | `0x10E0C10` | `+0x3C10` |
| `StartGameProcessor.SendViolationType` | `0x10B4AB0` | `0x10B8120` | `+0x3670` |
| `StartGameProcessor.<Process>b__14_0` | `0x10B4CD0` | `0x10B8340` | `+0x3670` |
| `OnClientIntegrityViolatedCallbackInternalImplementation.EntryPoint` | `0x1085CF0` | `0x10885A0` | `+0x28B0` |
| `UpdateCharactersRuntimeModelsUpdater.NeedUpdateCharacter` | `0xE7B580` | `0x0E7C6F0` | `+0x1170` |
| `PredictionSimulationModel.IsNeedReconciliation` | `0xE72850` | `0x0E739C0` | `+0x1170` |
| `BuiltInUpdater.UpdateCursorLockMode` (legacy constant not used as fallback) | `0x108E550` | `0x10915A0` | `+0x3050` |
| `UnityEntry.Update` (legacy constant not used as fallback) | `0x10A58E0` | `0x10A8B20` | `+0x3240` |

UnityEngine.CoreModule RVAs in `offsets.h` match the dump (`Camera.get_main 0x623CA00`, `Camera.get_fieldOfView 0x623C320`, `Camera.set_fieldOfView 0x623F890`, `Transform.get_forward 0x632C050`, `Transform.get_right 0x632C9E0`, `Transform.get_position 0x632C940`, `Cursor.set_lockState 0x62AE060`, `Cursor.set_visible 0x62AE0A0`). The mismatch is concentrated in Models/Battle/Client/Game/SDK methods and suggests one RVA set is from a different build than the other.

---

## 12. Code-path risks noticed during the audit

1. **`SC_PATCH_RESIZE=1` protected launch is self-referential.** `Adopt` reads `vtableSlot[13]` as `realResize` (`main.cpp:371-376`), but with `SC_PATCH_RESIZE=1` the stager already set slot 13 to `ResizeDetour` (`kernel_inject.cpp:1240-1243`). `SetInjectedOriginals(realPresent, ResizeDetour)` makes `Hook_ResizeBuffers` call `ResizeDetour` as its original. The comment at `renderer.cpp:803-807` explicitly assumes ResizeBuffers is not hooked; do not enable that env without fixing original delivery.
2. **Inline hook install is not thread-safe.** `InstallInlineHook` does not suspend other threads and writes a 14+ byte jump with `memcpy` (`hook_engine.cpp:420-432`). Direct loaded launch can run `aimbot::Initialize`/`noclip::Initialize` from `InitThread` while the game is already rendering. Even if EAC does not catch it, another thread executing the prologue can fault.
3. **Protected baseline hooks disabled features.** `aimbot::Initialize()` always attempts all recoil/spread/aim/silent/frame hooks, and `tools::Initialize()` always installs `RevealContainerModel` hooks, regardless of `aimbotEnabled`, `silentAimEnabled`, `noRecoil`, or `instantLootReveal`. Turning features off does not remove pointers from GameAssembly.
4. **No teardown in manual-map protected path.** `RemoveAllHooks`/`ShutdownFaultGuard`/`renderer::Shutdown` are only called from `InitThread` cleanup (`main.cpp:261-278`). Protected manual map creates no thread, so hooks/VEH/trampolines/GPU resources remain until process termination; only `DLL_PROCESS_DETACH` calls `crash::EndSession`.
5. **Trampoline leak.** `RemoveAllHooks(false)` intentionally does not free inline trampolines (`main.cpp:275`); any direct launch teardown leaves private RX pages allocated.
6. **`silent_aim` comment/code mismatch.** Comment says `IBattleInputUpdater::Update`; code only calls `PatchClassVirtualSlot` on `BattleInputUpdater` and does not patch `IBattleInputUpdater` interface slot (`silent_aim.cpp:402-423`). Functionality depends on class vtable lookup succeeding.
7. **Frame-sync protected path has no MethodInfo fallback.** Protected launch skips inline and skips `SetMethodPointer`; if `PatchClassVirtualSlot` finds no matching `VirtualInvokeData` for static `RenderPipelineManager.BeginCameraRendering`, frame sync silently fails (`frame_sync.cpp:82-101`). Direct launch can fall back to inline/MethodInfo.
8. **`InstallIatHook` is dead code.** No IAT hook is installed; do not list one as a detection surface.
9. **`EnsureFilter` re-arm pattern.** Direct launch calls `SetUnhandledExceptionFilter(&CrashFilter)` every 3 s (`crash_report.h:553-562`, `main.cpp:100-102`); repeated UEF installs are themselves an observable pattern (and are suppressed in protected mode).

---

## 13. Bottom-line EAC surface summary

| Surface | Present? | Details |
|---|---|---|
| Vtable slots pointing outside `GameAssembly`/`UnityPlayer`/original module | **Yes, every launch** | DXGI slots 8 (always) and 13 (direct / optional protected); ~18+ baseline IL2CPP `Il2CppClass`/interface `methodPtr` slots protected; that baseline plus the full noclip set plus `MethodInfo` writes direct. |
| Patched image bytes | **Yes** | Protected: `dxgi.dll` vtable array bytes (data pointer slots) changed; no GameAssembly `.text` byte patches. Direct: same DXGI vtable + GameAssembly `.text` inline detour prologues (`FF 25` + NOPs). |
| Persistent `PAGE_EXECUTE_READWRITE` | **No** | DLL PE sections are RX/RW/R; mapper sets whole image RWX only during CRT init; inline hook install/restore temporarily sets target `.text` RWX; trampolines are RW->RX. |
| Thread stack / return addresses into private image | **Yes** | Present/render thread, main-thread managed detours, VEH/unhandled handlers, original Present call from mapped image; direct launch adds worker thread start in image. |
| VEH | **Yes, both modes** | First VEH `GuardHandler`, last VEH `CrashVeh`, plus UEF `CrashFilter`, all point into RobRunInternal. |
| Unbacked executable/private image | **Yes (protected default)** | Image is VirtualAlloc'd, headers zeroed, absent from PEB module list; RX `.text` in private allocation; kernel stub RX page; direct inline trampolines private RX near targets. |
| TLS / TEB anomaly | **Yes (protected manual map)** | TEB TLS slot points to private TLS block; image-private `_tls_index` patch. |
| Window procedure outside engine | **Direct only, opt-in** | Only `RR_WNDPROC=1`. |
| Synthetic input | **Direct fallback only** | `SendInput` mouse movement when aim hook absent/timed out. |
| Diagnostics I/O | Direct: log file + `OutputDebugStringA`; protected: memory rings only until crash, then temp crash file | `diagnostics.h:13-174`, `crash_report.h:419-435`; not a hook but observable if EAC monitors disk/debug output. |
