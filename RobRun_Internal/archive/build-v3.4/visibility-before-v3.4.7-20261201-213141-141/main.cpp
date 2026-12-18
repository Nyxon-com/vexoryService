#include "config.h"
#include "il2cpp.h"
#include "hook_engine.h"
#include "eac_guard.h"
#include "noclip.h"
#include "aimbot.h"
#include "aim_control.h"
#include "renderer.h"
#include "diagnostics.h"
#include "settings.h"
#include "tools.h"
#include <windows.h>

namespace {

DWORD WINAPI InitThread(LPVOID /*param*/) {
    static std::atomic<bool> started{false};
    if (started.exchange(true)) return 0;
    if (!rr::settings::Initialize())
        rr::diagnostics::Log("Profile load failed: %s", rr::settings::GetStatus().message.c_str());
    rr::diagnostics::Log("Starting runtime v%s (%s): camera-synchronized ESP, custom-rig skeletons, input-consumer aim",
        rr::kRuntimeVersion, rr::kRuntimeRevision);
    bool runtimeStarted = false;
    ULONGLONG runtimeStart = 0;
    ULONGLONG lastFeatureAttempt = 0;
    ULONGLONG lastRendererAttempt = 0;
    ULONGLONG lastReport = 0;
    ULONGLONG lastAimReport = 0;
    ULONGLONG lastFallbackAttempt = 0;
    while (!rr::g_unloadRequested.load()) {
        const ULONGLONG now = GetTickCount64();
        if ((!runtimeStarted || now - lastFeatureAttempt >= 2000) && rr::il2cpp::Initialize()) {
            lastFeatureAttempt = now;
            if (!runtimeStarted) {
                runtimeStarted = true;
                runtimeStart = now;
            }
            // Assemblies and interface tables may become available after the domain.
            // Retry each feature independently instead of stopping at the first Update hook.
            rr::eac_guard::Initialize();
            rr::noclip::Initialize();
            rr::aimbot::Initialize();
            rr::tools::Initialize();
        }
        // The menu and diagnostics must remain available even while the game runtime starts.
        if (!rr::g_status.dxgiHookActive && now - lastRendererAttempt >= 2000) {
            lastRendererAttempt = now;
            rr::renderer::Initialize();
        }
        // Unity can cache a native Update pointer before injection. A metadata write
        // alone then reports success while every feature depending on Update is idle.
        if (runtimeStarted && !rr::g_status.mainTickCount.load() && now - runtimeStart >= 1500 &&
            now - lastFallbackAttempt >= 3000) {
            lastFallbackAttempt = now;
            rr::noclip::EnsureMainThreadHook();
        }
        if (now - lastReport >= 10000) {
            lastReport = now;
            rr::diagnostics::Log("Status: runtime=%d, update=%llu, present=%llu, local=%d, entities=%d, rendered=%u, skeletons=%u, camera_sync=%d",
                rr::il2cpp::g_api.initialized, rr::g_status.mainTickCount.load(),
                rr::g_status.presentCount.load(), rr::g_status.hasLocalPlayer, rr::g_status.espEntityCount,
                rr::g_status.espRenderedCount.load(), rr::g_status.espSkeletonCount.load(),
                rr::g_status.espCameraSynchronized.load());
        }
        if (rr::g_cfg.aimbotEnabled && now - lastAimReport >= 1000) {
            lastAimReport = now;
            const auto aim = rr::aim_control::GetDiagnostics();
            const auto scan = rr::aimbot::GetAcquisitionDiagnostics();
            rr::diagnostics::Log("Aim: input_hook=%d state=%s targets=%llu callbacks=%llu attempts=%llu setters=%llu mouse=%llu expired=%llu",
                aim.hooked, rr::aim_control::StateName(aim.state), aim.scheduled, aim.callbacks,
                aim.attempts, aim.setters, aim.mouseInputs, aim.expired);
            rr::diagnostics::Log("Aim scan: generation=%llu candidates=%u positioned=%u invalid_model=%u no_position=%u invalid_distance=%u outside_range=%u outside_view=%u no_metadata=%u dead=%u ally=%u no_point=%u outside_fov=%u in_fov=%u blocked=%u visibility_unavailable=%u selected=%u nearest_m=%.2f nearest_px=%.2f max_m=%.2f radius_px=%.2f bone=%d team_filter=%d dead_filter=%d wall_filter=%d",
                scan.generation, scan.candidates, scan.positioned, scan.invalidModel, scan.noPosition,
                scan.invalidDistance, scan.outsideRange, scan.outsideView, scan.noMetadata,
                scan.dead, scan.teammate, scan.noAimPoint, scan.outsideFov, scan.inFov,
                scan.visibilityBlocked, scan.visibilityUnavailable, scan.selected,
                scan.nearestDistanceM, scan.nearestFovPx, scan.maxDistanceM, scan.radiusPx,
                rr::g_cfg.aimBone, rr::g_cfg.aimTeamCheck, rr::g_cfg.aimIgnoreDead, rr::g_cfg.aimIgnoreBehindWalls);
        }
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
    rr::g_status.running = false;
    rr::renderer::Shutdown();
    // Other game threads may still be returning through an original trampoline.
    // Restore the entry points, but keep their code and this DLL mapped until exit.
    rr::hooks::RemoveAllHooks(false);
    rr::il2cpp::DetachWorkerThread();
    rr::diagnostics::Log("Stopped; all hooks restored");
    return 0;
}

} // namespace

extern "C" __declspec(dllexport) DWORD WINAPI RobRunBootstrap(LPVOID param) {
    return InitThread(param);
}

BOOL APIENTRY DllMain(HMODULE hModule, DWORD ulReason, LPVOID /*lpReserved*/) {
    if (ulReason == DLL_PROCESS_ATTACH) {
        rr::g_selfModule = hModule;
        DisableThreadLibraryCalls(hModule);
        HANDLE hThread = CreateThread(nullptr, 0, InitThread, nullptr, 0, nullptr);
        if (hThread) {
            CloseHandle(hThread);
        }
    } else if (ulReason == DLL_PROCESS_DETACH) {
        rr::g_unloadRequested.store(true);
    }
    return TRUE;
}
