#include "frame_sync.h"
#include "aimbot.h"
#include "config.h"
#include "diagnostics.h"
#include "hook_engine.h"
#include "il2cpp.h"
#include "obf_str.h"
#include <atomic>
#include <cstdint>
#include <mutex>

namespace rr::frame_sync {
namespace {

// The dump's boxed ScriptableRenderContext has one instance IntPtr at 0x10.
// Its unboxed x64 payload is therefore eight bytes, passed in RCX by value;
// Camera and MethodInfo occupy RDX and R8 for this static IL2CPP method.
using BeginCameraRendering = void (*)(uintptr_t context, void* camera, const void* method);
using GetMainCamera = void* (*)(const void* method);
static_assert(sizeof(uintptr_t) == 8);

std::mutex g_initializeMutex;
std::atomic<BeginCameraRendering> g_original{nullptr};
std::atomic<bool> g_installing{false};
std::atomic<bool> g_active{false};
std::atomic<uint64_t> g_callbackCount{0};
std::atomic<uint64_t> g_captureCount{0};
GetMainCamera g_getMainCamera = nullptr;
const il2cpp::MethodInfo* g_getMainCameraMethod = nullptr;

bool IsCurrentMainCamera(void* camera) {
    if (!camera) return false;
    if (camera == g_status.mainCamera) return true;
    if (!g_getMainCamera) return false;

    // Camera controllers can replace Camera.main during LateUpdate, after the
    // Update snapshot. Only adopt the actual tagged camera, never reflection,
    // minimap, or other auxiliary cameras seen by the render pipeline.
    void* current = nullptr;
    if (!il2cpp::RunGuarded([&]() { current = g_getMainCamera(g_getMainCameraMethod); })) return false;
    if (current != camera) return false;
    g_status.mainCamera = current;
    return true;
}

void OnBeginCameraRendering(uintptr_t context, void* camera, const void* method) {
    // A native detour may become callable immediately before Initialize returns
    // its trampoline. Publish the trampoline before dispatching that first call.
    while (g_installing.load(std::memory_order_acquire)) SwitchToThread();
    const auto original = g_original.load(std::memory_order_acquire);
    if (original) original(context, camera, method);

    if (g_unloadRequested.load(std::memory_order_acquire) || !g_active.load(std::memory_order_acquire)) return;
    if (g_callbackCount.fetch_add(1, std::memory_order_relaxed) == 0)
        diagnostics::Log("Frame sync: observed BeginCameraRendering callback");
    if (!g_status.hasLocalPlayer || !IsCurrentMainCamera(camera)) return;
    if (g_captureCount.fetch_add(1, std::memory_order_relaxed) == 0)
        diagnostics::Log("Frame sync: observed main-camera callback after render subscribers");
    aimbot::OnCameraRender(camera);
}

} // namespace

bool Initialize() {
    std::lock_guard<std::mutex> lock(g_initializeMutex);
    if (g_unloadRequested.load(std::memory_order_acquire)) return false;
    if (g_active.load(std::memory_order_acquire)) return true;
    if (!il2cpp::g_api.initialized) return false;

    auto* klass = il2cpp::FindClass(RR_S("UnityEngine.CoreModule.dll"), RR_S("UnityEngine.Rendering"), RR_S("RenderPipelineManager"));
    const auto* method = klass ? il2cpp::FindMethod(klass, RR_S("BeginCameraRendering"), 2) : nullptr;
    void* target = method ? il2cpp::GetMethodPointer(method) : nullptr;
    if (!target) return false;

    auto* cameraClass = il2cpp::FindClass(RR_S("UnityEngine.CoreModule.dll"), RR_S("UnityEngine"), RR_S("Camera"));
    g_getMainCameraMethod = cameraClass ? il2cpp::FindMethod(cameraClass, RR_S("get_main"), 0) : nullptr;
    g_getMainCamera = reinterpret_cast<GetMainCamera>(il2cpp::GetMethodPointer(g_getMainCameraMethod));

    void* original = nullptr;
    bool installed = false;
    const char* strategy = "metadata";
    g_installing.store(true, std::memory_order_release);
    if (g_cfg.allowInlineFallbacks && !g_cfg.protectedLaunch) {
        installed = hooks::InstallInlineHook(reinterpret_cast<uintptr_t>(target),
            reinterpret_cast<void*>(&OnBeginCameraRendering), &original);
        if (installed) strategy = "native";
    }
    if (!installed) {
        // Prefer the heap Il2CppClass vtable slot (zero .text/metadata writes
        // beyond the class table) everywhere; MethodInfo rewriting stays the
        // last resort for class tables that expose no scanned slot.
        installed = il2cpp::PatchClassVirtualSlot(klass, method,
            reinterpret_cast<void*>(&OnBeginCameraRendering), &original);
        if (installed) strategy = "vtable";
    }
    // MethodInfo rewriting is a metadata write: last resort on direct
    // launches only, never under a protected EAC session.
    if (!installed && !g_cfg.protectedLaunch) {
        installed = il2cpp::SetMethodPointer(method,
            reinterpret_cast<void*>(&OnBeginCameraRendering), &original);
        if (installed) strategy = "metadata";
    }
    // A successful install with a null original would leave the detour
    // patched but suppressing the game's own subscribers; fail closed
    // instead of activating (retry will re-attempt the patch lanes).
    if (installed && original) {
        g_original.store(reinterpret_cast<BeginCameraRendering>(original), std::memory_order_release);
        g_active.store(true, std::memory_order_release);
    }
    g_installing.store(false, std::memory_order_release);
    if (g_active.load(std::memory_order_acquire))
        diagnostics::Log("Frame sync: installed %s BeginCameraRendering hook", strategy);
    return g_active.load(std::memory_order_acquire);
}

bool IsActive() {
    return g_active.load(std::memory_order_acquire) && !g_unloadRequested.load(std::memory_order_acquire);
}

} // namespace rr::frame_sync
