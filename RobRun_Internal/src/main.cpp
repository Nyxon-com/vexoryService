#include "config.h"
#include "il2cpp.h"
#include "hook_engine.h"
#include "eac_guard.h"
#include "noclip.h"
#include "aimbot.h"
#include "aim_control.h"
#include "silent_aim.h"
#include "weapon.h"
#include "frame_sync.h"
#include "target_visibility.h"
#include "renderer.h"
#include "runtime.h"
#include "diagnostics.h"
#include "crash_report.h"
#include "settings.h"
#include "tools.h"
#include "world_esp.h"
#include "character_models.h"
#include "skin_changer.h"
#include "obf_str.h"
#include <windows.h>
#include <cstdlib>
#include <cstring>

// Set by the manual mapper before the image entry point runs. It lives in
// .data so it is zero before any CRT initialisation; a plain load tells
// DllMain it was mapped, not loaded, and must not create a thread.
extern "C" void* g_rrHandoff = nullptr;

namespace {

// Byte-for-byte mirror of RR_HANDOFF. It must stay packed: an unpacked copy
// puts hookPresent eight bytes late and the hookResize store lands on top of
// the mapper's state word.
#pragma pack(push, 1)
struct HandoffView {
    unsigned long long magic;
    unsigned long long internalImage;
    unsigned long     internalSize;
    unsigned long long pathAddress;
    unsigned long long initName;
    unsigned long long sleepAddress;
    unsigned char     sleepOriginal[16];
    unsigned long     sleepLength;
    unsigned long     flags;
    unsigned long long mapperBase;
    unsigned long long realPresent;
    unsigned long long vtableSlot;
    unsigned long long hookPresent;
    unsigned long long hookResize;
    unsigned long     state;
    unsigned long     result;
};
#pragma pack(pop)

constexpr unsigned long long kHandoffMagic = 0x524D70314B434B55ULL;

// Status block offsets, matching KernelDelivery/mapper/rr_mapper.h. The mapper
// hands us the block address in `initName`; the stager polls it for progress
// and for the detour pointers, because the handoff page itself does not carry
// post-mapping writes reliably.
constexpr unsigned long kStatusState = 0;
constexpr unsigned long kStatusResult = 4;
constexpr unsigned long kStatusHookPresent = 8;
constexpr unsigned long kStatusHookResize = 16;

// Namespace scope, not function-local: the thread-safe-static guard is CRT
// machinery that a manually mapped image cannot rely on.
HandoffView* g_pendingHandoff = nullptr;
volatile unsigned char* g_statusBlock = nullptr;
std::atomic<bool> g_adopted{false};
std::atomic<bool> g_inTick{false};
// The direct-launch worker and the first Present frames can overlap while the
// renderer hook is coming online. Keep the shared TickWork statics and runtime
// initialization single-entry; a contending caller skips this pass rather than
// blocking the game render thread behind potentially slow initialization.
std::atomic_flag g_tickWorkActive = ATOMIC_FLAG_INIT;
std::atomic<unsigned long long> g_lastTick{0};

inline void PublishStatus(HandoffView* view, unsigned long result) {
    if (!view || !view->initName) return;
    auto* block = reinterpret_cast<volatile unsigned char*>(view->initName);
    *reinterpret_cast<volatile unsigned long*>(block + kStatusResult) = result;
}

// Unity main-thread work chained behind the BuiltInUpdater.Update hook. Both
// features run on the game's own thread, in order with its updaters.
void MainThreadFeatureTick() {
    // (Memory-access epoch is refreshed once per tick in noclip::OnMainThreadTick.)
    rr::tools::OnMainThreadTick();
    rr::world_esp::OnMainThreadTick();
    rr::models::OnMainThreadTick();
    rr::skinchanger::OnMainThreadTick();
}

// 0 = loaded/no profile, 1 = Initialize reported failure, 2 = faulted.
int TryLoadProfile() {
    bool initialized = false;
    if (!rr::il2cpp::RunGuarded([&]() { initialized = rr::settings::Initialize(); })) {
        return 2;
    }
    return initialized ? 0 : 1;
}

// One unit of runtime work. Called from the worker thread on a direct launch
// and from Present on a protected launch; both paths share it so they cannot
// drift apart.
void TickWork(bool allowRendererInit) {
    if (g_tickWorkActive.test_and_set(std::memory_order_acquire)) return;
    struct TickWorkRelease {
        ~TickWorkRelease() { g_tickWorkActive.clear(std::memory_order_release); }
    } release;
    rr::il2cpp::detail::BeginMemoryAccessEpoch();

    // Re-arm the unhandled-exception filter in case the game/anticheat
    // replaced it after our install; throttled internally to every 3 s.
    rr::crash::EnsureFilter();

    const ULONGLONG now = GetTickCount64();
    static bool runtimeStarted = false;
    static ULONGLONG runtimeStart = 0;
    static ULONGLONG lastFeatureAttempt = 0;
    static ULONGLONG lastRendererAttempt = 0;
    static ULONGLONG lastReport = 0;
    static ULONGLONG lastAimReport = 0;
    static ULONGLONG lastFallbackAttempt = 0;

    // Minimal protected runtime: only the BuiltInUpdater.Update vtable slots
    // (class vtable + IUpdater interface) are patched as the main-thread
    // anchor. All world reads, physics raycasts and aim writes run there, in
    // order with the game's own updaters; no other IL2CPP hooks are installed.
    const bool minimalReady = runtimeStarted && rr::g_status.unityUpdateHookActive;
    bool allFeaturesReady = minimalReady;
    bool aimSubsystemReady = true;
    if (!rr::g_cfg.presentOnly && !rr::g_cfg.protectedLaunch) {
        aimSubsystemReady =
            rr::g_status.aimHooksActive &&
            rr::aim_control::GetDiagnostics().hooked &&
            rr::silent_aim::GetDiagnostics().hooked &&
            rr::frame_sync::IsActive();
        allFeaturesReady = minimalReady &&
            aimSubsystemReady &&
            ((!rr::g_cfg.instantLootReveal && !rr::g_cfg.revealShowItemValue) || rr::tools::GetDiagnostics().hooked) &&
            (!rr::g_cfg.guardEosAntiCheatStartup || rr::g_status.eacGuardHooksActive);
    }

    // Stamp the attempt BEFORE Initialize: pre-success retries must obey the
    // same 2 s gate (previously every ~100 ms pass re-ran the full module
    // walk on the Present thread under the render lock).
    const bool featureWindow = now - lastFeatureAttempt >= 2000;
    if (featureWindow) lastFeatureAttempt = now;
    if (!allFeaturesReady && featureWindow &&
        (rr::il2cpp::g_api.initialized || rr::il2cpp::Initialize())) {
        rr::runtime::Mark(0xD1);
        if (!runtimeStarted) {
            runtimeStarted = true;
            runtimeStart = now;
        }
        if (rr::g_cfg.protectedLaunch) {
            // Protected mode installs only BuiltInUpdater.Update on startup;
            // feature hooks and world/aim execution run lazily on the Unity main thread.
            rr::noclip::SetMainThreadExtraCallback(&MainThreadFeatureTick);
            if (!rr::g_cfg.presentOnly && rr::g_cfg.guardEosAntiCheatStartup && !rr::g_status.eacGuardHooksActive) {
                rr::eac_guard::Initialize();
            }
            if (!rr::g_status.unityUpdateHookActive) {
                rr::noclip::Initialize();
            }
            rr::runtime::Mark(0xD5);
        } else if (!rr::g_cfg.presentOnly) {
            // Assemblies and interface tables may become available after the domain.
            // Retry only unhooked features instead of rescanning class vtables forever.
            if (rr::g_cfg.guardEosAntiCheatStartup && !rr::g_status.eacGuardHooksActive) {
                rr::eac_guard::Initialize();
            }
            rr::runtime::Mark(0xD2);

            rr::noclip::SetMainThreadExtraCallback(&MainThreadFeatureTick);

            if (!rr::g_status.unityUpdateHookActive || !rr::g_status.broadPhaseHooksActive) {
                rr::noclip::Initialize();
            }
            if (!aimSubsystemReady) {
                rr::aimbot::Initialize();
            }
            // Inventory reveal patches RevealContainerModel's heap vtable slots;
            // do not leave those pointers in the private image when the feature is
            // off. Enabling it later retries here within the normal 2 s window.
            if ((rr::g_cfg.instantLootReveal || rr::g_cfg.revealShowItemValue) && !rr::tools::GetDiagnostics().hooked) {
                rr::tools::Initialize();
            }
            rr::runtime::Mark(0xD5);
        } else if (!rr::g_status.unityUpdateHookActive) {
            rr::noclip::Initialize();
        }
    }
    const ULONGLONG lastMainTick = rr::g_status.lastMainThreadTickMs.load(std::memory_order_acquire);
    const bool mainThreadActive = lastMainTick != 0 && (now - lastMainTick) < 1000;

    static bool workerDetached = false;
    if (rr::g_cfg.protectedLaunch && allFeaturesReady && mainThreadActive && !workerDetached) {
        rr::il2cpp::DetachWorkerThread();
        workerDetached = true;
    }

    // Protected mode never runs IL2CPP world scans, pointer updates, or camera
    // renders from the DXGI render thread; BuiltInUpdater.Update drives them synchronously.
    if (runtimeStarted && !rr::g_cfg.protectedLaunch && !mainThreadActive && !rr::g_cfg.presentOnly) {
        static ULONGLONG lastWalk = 0;
        if (now - lastWalk >= 500) {
            lastWalk = now;
            if (!rr::il2cpp::RunGuarded([]() { rr::il2cpp::UpdateGamePointersOnMainThread(); })) {
                rr::diagnostics::Log("World walk faulted; skipping this pass.");
            }
        }
    }

    // The menu and diagnostics must remain available even while the game runtime starts.
    // Protected launches receive the Present vtable from the kernel stager; the
    // in-process dummy-device vtable probe must never run in that mode.
    if (allowRendererInit && !rr::g_cfg.protectedLaunch &&
        !rr::g_status.dxgiHookActive && now - lastRendererAttempt >= 2000) {
        lastRendererAttempt = now;
        rr::renderer::Initialize();
    }
    // Unity can cache a native Update pointer before injection. A metadata write
    // alone then reports success while every feature depending on Update is idle.
    // Under a protected launch allowInlineFallbacks is false, so EnsureMainThreadHook
    // never writes into GameAssembly .text.
    if (!rr::g_cfg.preferDataHooksOnly && rr::g_cfg.allowInlineFallbacks &&
        runtimeStarted && !rr::g_status.mainTickCount.load() &&
        now - runtimeStart >= 1500 && now - lastFallbackAttempt >= 3000) {
        lastFallbackAttempt = now;
        rr::noclip::EnsureMainThreadHook();
    }
    if (!rr::g_cfg.presentOnly && !rr::g_cfg.protectedLaunch && !mainThreadActive &&
        rr::g_status.hasLocalPlayer && rr::g_status.battleEntities && rr::g_status.mainCamera &&
        (rr::g_cfg.espEnabled || rr::g_cfg.aimbotEnabled || rr::g_cfg.silentAimEnabled ||
         rr::g_cfg.tracerEnabled)) {
        rr::aimbot::OnCameraRender(rr::g_status.mainCamera);
        if (rr::g_cfg.aimbotEnabled) {
            rr::il2cpp::RunGuarded([]() { rr::aim_control::ApplyPendingOnMainThread(); });
        }
    }

    if (rr::diagnostics::LoggingEnabled()) {
        static ULONGLONG lastBeat = 0;
        if (now - lastBeat >= 1000) {
            lastBeat = now;
            unsigned long marker = 0;
            if (g_statusBlock)
                marker = *reinterpret_cast<volatile unsigned long*>(
                    const_cast<unsigned char*>(g_statusBlock) + 36);
            rr::diagnostics::Log("Beat: present=%llu marker=0x%X", rr::g_status.presentCount.load(), marker);
        }
        if (now - lastReport >= 10000) {
            lastReport = now;
            rr::diagnostics::Log("Status: runtime=%d, update=%llu, present=%llu, local=%d, entities=%d, rendered=%u, skeletons=%u, camera_sync=%d",
                rr::il2cpp::g_api.initialized, rr::g_status.mainTickCount.load(),
                rr::g_status.presentCount.load(), rr::g_status.hasLocalPlayer, rr::g_status.espEntityCount,
                rr::g_status.espRenderedCount.load(), rr::g_status.espSkeletonCount.load(),
                rr::g_status.espCameraSynchronized.load());
        }
    }
#ifndef RR_QUIET_DIAGNOSTICS
    if (rr::g_cfg.aimbotEnabled && now - lastAimReport >= 1000) {
        lastAimReport = now;
        const auto aim = rr::aim_control::GetDiagnostics();
        const auto scan = rr::aimbot::GetAcquisitionDiagnostics();
        rr::diagnostics::Log("Aim: input_hook=%d state=%s targets=%llu callbacks=%llu attempts=%llu setters=%llu mouse=%llu expired=%llu",
            aim.hooked, rr::aim_control::StateName(aim.state), aim.scheduled, aim.callbacks,
            aim.attempts, aim.setters, aim.mouseInputs, aim.expired);
        rr::diagnostics::Log("Aim scan: generation=%llu candidates=%u positioned=%u invalid_model=%u no_position=%u invalid_distance=%u outside_range=%u outside_view=%u no_metadata=%u dead=%u ally=%u civilian=%u no_point=%u outside_fov=%u in_fov=%u blocked=%u visibility_unavailable=%u selected=%u nearest_m=%.2f nearest_px=%.2f max_m=%.2f radius_px=%.2f bone=%d team_filter=%d civilian_filter=%d dead_filter=%d wall_filter=%d trace_required=%d trace_origin=%d",
            scan.generation, scan.candidates, scan.positioned, scan.invalidModel, scan.noPosition,
            scan.invalidDistance, scan.outsideRange, scan.outsideView, scan.noMetadata,
            scan.dead, scan.teammate, scan.civilian, scan.noAimPoint, scan.outsideFov, scan.inFov,
            scan.visibilityBlocked, scan.visibilityUnavailable, scan.selected,
            scan.nearestDistanceM, scan.nearestFovPx, scan.maxDistanceM, scan.radiusPx,
            rr::g_cfg.aimBone, rr::g_cfg.aimTeamCheck, rr::g_cfg.aimIgnoreCivilians, rr::g_cfg.aimIgnoreDead, rr::g_cfg.aimIgnoreBehindWalls,
            scan.traceRequired, scan.traceOriginAvailable);
        const auto visibility = rr::target_visibility::GetDiagnostics();
        rr::diagnostics::Log("Aim visibility: ready=%d result=%s stage=%s detail=%s expected=%lld actual=%lld exception=0x%08X queries=%llu blocked=%llu failures=%llu",
            visibility.ready, rr::target_visibility::StateName(visibility.result),
            rr::target_visibility::StageName(visibility.stage), visibility.detail,
            static_cast<long long>(visibility.expected), static_cast<long long>(visibility.actual),
            static_cast<unsigned int>(visibility.exceptionCode), visibility.queries, visibility.blocked, visibility.failures);
    }
#endif
}

DWORD WINAPI InitThread(LPVOID /*param*/) {
    static std::atomic<bool> started{false};
    if (started.exchange(true)) return 0;
    rr::il2cpp::EnsureFaultGuard();
    if (!rr::settings::Initialize())
        rr::diagnostics::Log("Profile load failed: %s", rr::settings::GetStatus().message.c_str());
    rr::diagnostics::Log("Starting runtime v%s (%s): launch=%s, view-synced visuals, custom-rig joints, input-consumer aim",
        rr::kRuntimeVersion, rr::kRuntimeRevision,
        rr::g_cfg.protectedLaunch ? "protected(start_protected_game.exe)" : "direct");
#ifdef RR_QUIET_DIAGNOSTICS
    // Direct launches still need the one startup marker the isolated smoke
    // harness checks for; protected/silent sessions never write it to disk.
    if (!rr::g_cfg.silentDiagnostics) {
        char startup[160]{};
        std::snprintf(startup, sizeof(startup), "Starting runtime v%s (%s): launch=direct",
            rr::kRuntimeVersion, rr::kRuntimeRevision);
        rr::diagnostics::RecordLogRing(startup);
        rr::diagnostics::WriteLogLine(startup);
    }
#endif
    while (!rr::g_unloadRequested.load()) {
        TickWork(true);
        Sleep(100);
    }

    // Unity setters must finish on the callback thread before its hook is removed.
    const ULONGLONG cleanupStart = GetTickCount64();
    while (rr::g_status.mainTickCount.load() && !rr::g_mainThreadCleanupDone.load() &&
           GetTickCount64() - cleanupStart < 500) {
        Sleep(10);
    }
    if (rr::g_status.mainTickCount.load() && !rr::g_mainThreadCleanupDone.load())
        rr::diagnostics::Log("Main-thread cleanup timed out; Unity callback is not advancing");
    rr::tools::ShutdownOnMainThread();
    rr::world_esp::ShutdownOnMainThread();
    rr::models::ShutdownOnMainThread();
    rr::skinchanger::ShutdownOnMainThread();
    rr::noclip::SetMainThreadExtraCallback(nullptr);
    rr::g_status.running = false;
    rr::renderer::Shutdown();
    rr::skinchanger::ReleasePreviewAtlas();
    // Other game threads may still be returning through an original trampoline.
    // Restore the entry points, but keep their code and this DLL mapped until exit.
    rr::hooks::RemoveAllHooks(false);
    rr::il2cpp::ShutdownFaultGuard();
    rr::il2cpp::DetachWorkerThread();
    rr::diagnostics::Log("Stopped; all hooks restored");
    return 0;
}

} // namespace

namespace rr::runtime {

void Tick() {
    const unsigned long long now = GetTickCount64();
    // Present-only protected mode runs one world/aim pass per rendered frame;
    // the direct-launch path stays throttled to its original 100 ms cadence.
    if (!g_cfg.presentOnly && now - g_lastTick.load(std::memory_order_relaxed) < 100) return;
    if (g_inTick.exchange(true)) return;
    if (g_cfg.presentOnly || now - g_lastTick.load(std::memory_order_relaxed) >= 100) {
        g_lastTick.store(GetTickCount64(), std::memory_order_relaxed);
        TickWork(false);
    }
    g_inTick.store(false);
}

} // namespace rr::runtime

extern "C" DWORD WINAPI RobRunBootstrap(LPVOID param) {
    return InitThread(param);
}

namespace rr::runtime {

void Mark(unsigned long value) {
    // Steady-state per-frame marks stop after adoption: delivery is already
    // confirmed by the loader at that point, and eight volatile stores per
    // frame into a lone RW page are pure observability overhead (and a
    // fingerprintable write rhythm). The terminal adoption marker (24)
    // still lands before the latch suppresses further writes.
    static std::atomic<bool> s_adoptedMarksDone{false};
    if (s_adoptedMarksDone.load(std::memory_order_acquire)) return;
#ifndef RR_QUIET_DIAGNOSTICS
    // Keep an in-memory breadcrumb ring (invisible to scanners) so a crash
    // report can show which phase/thread was running even after adoption.
    rr::diagnostics::RecordMarker(value);
#endif
    if (!g_statusBlock) return;
    *reinterpret_cast<volatile unsigned long*>(g_statusBlock + 36) = value;
    auto* counter = reinterpret_cast<volatile unsigned long*>(g_statusBlock + 40);
    *counter = *counter + 1;
    if (value == 24 && g_adopted.load(std::memory_order_acquire))
        s_adoptedMarksDone.store(true, std::memory_order_release);
}

} // namespace rr::runtime

namespace rr::runtime {

// Everything that used to sit in the mapped entry point. The entry point now
// only publishes the detours and returns, so the stager's poll finishes on the
// first frame; the heavy work happens here, on the render thread, once.
void Adopt() {
    Mark(1);
    if (g_adopted.load(std::memory_order_acquire)) return;
    Mark(2);

    auto* view = g_pendingHandoff;
    // Do not latch on an invalid handoff: a later Present with a valid
    // handoff must still be able to adopt (latching here bricked the hook
    // with oPresent never published, dropping every frame).
    if (!view || view->magic != kHandoffMagic) return;
    Mark(3);

    rr::g_cfg.protectedLaunch = true;
    rr::g_cfg.guardEosAntiCheatStartup = false;
    rr::g_cfg.allowInlineFallbacks = false;
    rr::g_cfg.preferDataHooksOnly = true;
    rr::g_cfg.silentDiagnostics = true;
    // Protected runtime anchors BuiltInUpdater.Update and manages enabled feature
    // vtable hooks lazily on the Unity main thread with zero .text or MethodInfo writes.
    rr::g_cfg.presentOnly = false;
    rr::g_cfg.lazyNoclipHooks = true;
    rr::il2cpp::EnsureFaultGuard();
    Mark(4);
    Mark(20);
    rr::diagnostics::Log("Protected launch initialized");
    Mark(5);
    Mark(21);

    // Profile I/O goes through Win32 file calls (settings.cpp), not the CRT
    // stdio layer a manually mapped image cannot use, so it is safe here.
    // Loading the saved profile is what makes aim FOV/smoothing choices
    // survive protected launches instead of silently reverting to defaults.
    // The SEH guard lives in a helper with no C++ objects (C2712 otherwise).
    const int profileResult = TryLoadProfile();
    if (profileResult == 1) {
        rr::diagnostics::Log("Profile load failed: %s", rr::settings::GetStatus().message.c_str());
    } else if (profileResult == 2) {
        rr::diagnostics::Log("Protected launch: profile load defaulted");
    }
    Mark(22);

    // ResizeBuffers is still untouched in the table, so read it straight from
    // the vtable the stager handed us.
    void* realResize = nullptr;
    if (view->vtableSlot)
        rr::il2cpp::SafeReadPtr(reinterpret_cast<const unsigned char*>(view->vtableSlot) + 13 * 8, &realResize);
    rr::renderer::SetInjectedOriginals(reinterpret_cast<void*>(view->realPresent), realResize);
    Mark(23);
    // Latch only now that the originals are published.
    g_adopted.store(true, std::memory_order_release);

    rr::diagnostics::Log("Starting runtime v%s (%s): mode=protected",
        rr::kRuntimeVersion, rr::kRuntimeRevision);
    Mark(24);
    // The loader frees the staging status/handoff/blob/mapper pages once it
    // observes marker 24. Drop every pointer into them first: after this line
    // nothing in the payload may touch the handoff block or status page.
    g_statusBlock = nullptr;
    g_pendingHandoff = nullptr;
}

} // namespace rr::runtime

// Entry used by the manual mapper. DllMain has already run with the CRT, so
// statics are live. Keep this trivial: it is called from inside Present on the
// render thread, and the stager is polling for the hooks it publishes here.
extern "C" int WINAPI RobRunInternalInit(LPVOID handoff) {
    auto* view = static_cast<HandoffView*>(handoff);
    if (!view || view->magic != kHandoffMagic) return 0;

    g_pendingHandoff = view;
    if (view->initName)
        g_statusBlock = reinterpret_cast<volatile unsigned char*>(view->initName);
    const unsigned long long present =
        reinterpret_cast<unsigned long long>(&rr::renderer::PresentDetour);
    const unsigned long long resize =
        reinterpret_cast<unsigned long long>(&rr::renderer::ResizeDetour);

    // Both copies are written: the handoff for the in-process reader, the
    // status block for the stager, which cannot see late handoff writes.
    view->hookPresent = present;
    view->hookResize = resize;
    if (view->initName) {
        auto* block = reinterpret_cast<volatile unsigned char*>(view->initName);
        *reinterpret_cast<volatile unsigned long long*>(block + kStatusHookPresent) = present;
        *reinterpret_cast<volatile unsigned long long*>(block + kStatusHookResize) = resize;
    }
    PublishStatus(view, 15);
    view->result = 15;
    return 1;
}

BOOL APIENTRY DllMain(HMODULE hModule, DWORD ulReason, LPVOID lpReserved) {
    (void)lpReserved;
    if (ulReason == DLL_PROCESS_ATTACH) {
        rr::g_selfModule = hModule;
        rr::il2cpp::g_manualMapped.store(rr::il2cpp::DetectManualMapped(hModule), std::memory_order_release);
        DisableThreadLibraryCalls(hModule);

        // Manual map: the mapper publishes its handoff before running the
        // image entry point. Nothing may start a thread here, and the config
        // is applied by RobRunInternalInit once the vtable is ours.
        if (g_rrHandoff) {
            rr::g_cfg.protectedLaunch = true;
            rr::g_cfg.guardEosAntiCheatStartup = false;
            rr::g_cfg.allowInlineFallbacks = false;
            rr::g_cfg.preferDataHooksOnly = true;
            rr::g_cfg.silentDiagnostics = true;
            rr::g_cfg.presentOnly = false;
            rr::g_cfg.lazyNoclipHooks = true;
#ifdef RR_QUIET_DIAGNOSTICS
            // Crash reporter is compiled out of the production image.
#else
            rr::crash::BeginSession("protected(manual-map)");
#endif
            return TRUE;
        }

        // AppInit_DLLs loads this into every process that maps user32. In that
        // mode only the game gets a worker thread; everything else leaves
        // DllMain immediately. RR_APPINIT is inherited from the protected
        // launcher, so normal direct launches are unaffected.
        bool appInitActive = false;
        HKEY windowsKey = nullptr;
        if (RegOpenKeyExW(HKEY_LOCAL_MACHINE,
                          RR_WS(L"SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion\\Windows"),
                          0, KEY_READ, &windowsKey) == ERROR_SUCCESS) {
            DWORD enabled = 0;
            DWORD size = sizeof(enabled);
            DWORD type = 0;
            if (RegQueryValueExW(windowsKey, RR_WS(L"LoadAppInit_DLLs"), nullptr, &type,
                                 reinterpret_cast<LPBYTE>(&enabled), &size) == ERROR_SUCCESS &&
                type == REG_DWORD && enabled != 0) {
                appInitActive = true;
            }
            RegCloseKey(windowsKey);
        }
        wchar_t mode[8]{};
        if (appInitActive || GetEnvironmentVariableW(RR_WS(L"SC_APPINIT"), mode, 8) > 0) {
            wchar_t host[MAX_PATH]{};
            const DWORD hostLength = GetModuleFileNameW(nullptr, host, MAX_PATH);
            if (hostLength == 0 || hostLength >= MAX_PATH) return TRUE;
            const wchar_t* hostName = wcsrchr(host, L'\\');
            hostName = hostName ? hostName + 1 : host;
            if (_wcsicmp(hostName, RR_WS(L"ROB RUN.exe")) != 0) return TRUE;
        }

        rr::crash::Install();
        rr::g_cfg.protectedLaunch = rr::DetectProtectedLaunchEnvironment();
        if (rr::g_cfg.protectedLaunch) {
            // A real EOS AntiCheatClient session already exists. Clearing HasAntiCheat
            // tears that session down and the server kicks at roughly sixty seconds.
            rr::g_cfg.guardEosAntiCheatStartup = false;
            rr::g_cfg.allowInlineFallbacks = false; // data/vtable hooks only while EAC is live
            rr::g_cfg.preferDataHooksOnly = true;
            rr::g_cfg.silentDiagnostics = true;
            rr::g_cfg.lazyNoclipHooks = true;
            rr::diagnostics::Log("Protected launch: keeping HasAntiCheat set; data/vtable hooks only");
        } else {
            rr::diagnostics::Log("Direct launch: EOS startup guard active");
        }
        rr::crash::BeginSession(rr::g_cfg.protectedLaunch ? "protected(loaded)" : "direct");

        using FnCreateThread = HANDLE(WINAPI*)(LPSECURITY_ATTRIBUTES, SIZE_T, LPTHREAD_START_ROUTINE, LPVOID, DWORD, LPDWORD);
        HMODULE k32 = GetModuleHandleW(RR_WS(L"kernel32.dll"));
        const auto createThread = k32
            ? reinterpret_cast<FnCreateThread>(GetProcAddress(k32, RR_S("CreateThread")))
            : nullptr;
        HANDLE hThread = createThread ? createThread(nullptr, 0, InitThread, nullptr, 0, nullptr) : nullptr;
        if (hThread) {
            CloseHandle(hThread);
        }
    } else if (ulReason == DLL_PROCESS_DETACH) {
        rr::g_unloadRequested.store(true);
        // Diagnostic marker: reaching detach means the process is exiting
        // through the loader path (clean ExitProcess / normal termination),
        // as opposed to an unhandled fault that never gets here. The crash
        // reporter writes the DETACH line plus state/rings, and stays silent
        // in non-game AppInit hosts where no session was started.
        rr::crash::EndSession(lpReserved);
    }
    return TRUE;
}
