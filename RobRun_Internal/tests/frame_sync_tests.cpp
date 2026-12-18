#include "frame_sync.h"
#include "aimbot.h"
#include "config.h"
#include "hook_engine.h"
#include "il2cpp.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace {
using Callback = void (*)(uintptr_t, void*, const void*);
int checks = 0;
int nativeAttempts = 0;
int metadataAttempts = 0;
int originalCalls = 0;
int captureCalls = 0;
int sequence = 0;
int originalSequence = 0;
uintptr_t lastContext = 0;
void* lastCamera = nullptr;
const void* lastMethod = nullptr;
Callback installedCallback = nullptr;
bool metadataReady = false;
bool nativeSucceeds = true;
bool metadataSucceeds = true;
bool unloadInOriginal = false;
int cameraStorage = 0;
int replacementCameraStorage = 0;
int unrelatedStorage = 0;
int methodStorage = 0;
int cameraMethodStorage = 0;
void* currentMainCamera = &cameraStorage;
void* expectedCaptureCamera = &cameraStorage;
bool cameraGetterAvailable = true;

void Check(bool value, const char* label) {
    ++checks;
    if (!value) {
        std::fprintf(stderr, "FAIL: %s\n", label);
        std::exit(1);
    }
}

void Original(uintptr_t context, void* camera, const void* method) {
    ++originalCalls;
    originalSequence = ++sequence;
    lastContext = context;
    lastCamera = camera;
    lastMethod = method;
    if (unloadInOriginal) rr::g_unloadRequested.store(true);
}

void* MainCamera(const void*) { return currentMainCamera; }
} // namespace

namespace rr::il2cpp {
Il2CppClass* FindClass(const char* image, const char* namespc, const char* name) {
    if (std::strcmp(namespc, "UnityEngine") == 0 && std::strcmp(name, "Camera") == 0) {
        Check(std::strcmp(image, "UnityEngine.CoreModule.dll") == 0,
            "resolve current main-camera getter from runtime metadata");
        return cameraGetterAvailable ? reinterpret_cast<Il2CppClass*>(&cameraMethodStorage) : nullptr;
    }
    Check(std::strcmp(image, "UnityEngine.CoreModule.dll") == 0 &&
        std::strcmp(namespc, "UnityEngine.Rendering") == 0 &&
        std::strcmp(name, "RenderPipelineManager") == 0, "resolve render-pipeline manager metadata");
    return metadataReady ? reinterpret_cast<Il2CppClass*>(&methodStorage) : nullptr;
}
const MethodInfo* FindMethod(Il2CppClass* klass, const char* name, int count) {
    if (klass == reinterpret_cast<Il2CppClass*>(&cameraMethodStorage)) {
        Check(std::strcmp(name, "get_main") == 0 && count == 0,
            "resolve the zero-parameter current main-camera getter");
        return reinterpret_cast<const MethodInfo*>(&cameraMethodStorage);
    }
    Check(std::strcmp(name, "BeginCameraRendering") == 0 && count == 2,
        "resolve static render-camera event with two managed parameters");
    return reinterpret_cast<const MethodInfo*>(&methodStorage);
}
void* GetMethodPointer(const MethodInfo* method) {
    if (!method) return nullptr;
    if (method == reinterpret_cast<const MethodInfo*>(&cameraMethodStorage))
        return reinterpret_cast<void*>(&MainCamera);
    return reinterpret_cast<void*>(&Original);
}
bool PatchClassVirtualSlot(Il2CppClass*, const MethodInfo*, void*, void**) {
    return false; // absent in the fake runtime: exercise the metadata fallback
}
bool GuardEnter() { return true; }
void GuardLeave() {}
bool SetMethodPointer(const MethodInfo*, void* replacement, void** original) {
    ++metadataAttempts;
    if (!metadataSucceeds) return false;
    installedCallback = reinterpret_cast<Callback>(replacement);
    *original = reinterpret_cast<void*>(&Original);
    return true;
}
} // namespace rr::il2cpp

namespace rr::hooks {
bool InstallInlineHook(uintptr_t target, void* replacement, void** original) {
    ++nativeAttempts;
    Check(target == reinterpret_cast<uintptr_t>(&Original), "use resolved entry point without fixed RVAs");
    if (!nativeSucceeds) return false;
    installedCallback = reinterpret_cast<Callback>(replacement);
    *original = reinterpret_cast<void*>(&Original);
    return true;
}
} // namespace rr::hooks

namespace rr::aimbot {
void OnCameraRender(void* camera) {
    ++captureCalls;
    Check(camera == expectedCaptureCamera, "capture only the current main camera");
    Check(originalSequence == sequence && originalSequence > 0,
        "capture follows original camera-event subscribers");
    ++sequence;
}
} // namespace rr::aimbot

int main(int argc, char** argv) {
    const bool metadataMode = argc > 1 && std::strcmp(argv[1], "metadata") == 0;
    const bool nativeFailureMode = argc > 1 && std::strcmp(argv[1], "fallback") == 0;
    const bool failureMode = argc > 1 && std::strcmp(argv[1], "failure") == 0;
    rr::g_cfg.allowInlineFallbacks = !metadataMode;
    rr::g_cfg.preferDataHooksOnly = true;
    nativeSucceeds = !nativeFailureMode && !failureMode;
    metadataSucceeds = !failureMode;
    Check(!rr::frame_sync::IsActive(), "frame sync starts inactive");
    Check(!rr::frame_sync::Initialize(), "wait for initialized runtime");
    rr::il2cpp::g_api.initialized = true;
    Check(!rr::frame_sync::Initialize() && nativeAttempts == 0 && metadataAttempts == 0,
        "missing camera metadata never selects a fixed-RVA fallback");
    metadataReady = true;
    if (failureMode) {
        Check(!rr::frame_sync::Initialize() && !rr::frame_sync::IsActive(),
            "report inactive when every hook strategy fails");
        Check(nativeAttempts == 1 && metadataAttempts == 1, "try native then metadata strategy on failure");
        std::printf("PASS: %d failed frame-sync checks\n", checks);
        return 0;
    }
    Check(rr::frame_sync::Initialize() && rr::frame_sync::IsActive(), "install resolved camera hook");
    Check(installedCallback != nullptr, "publish captured callback for isolated dispatch");
    Check(nativeAttempts == (metadataMode ? 0 : 1),
        "native strategy remains enabled with default data-hook preference");
    Check(metadataAttempts == ((metadataMode || nativeFailureMode) ? 1 : 0),
        "use metadata only when native hooking is disabled or unavailable");
    const int attempts = nativeAttempts + metadataAttempts;
    Check(rr::frame_sync::Initialize() && nativeAttempts + metadataAttempts == attempts,
        "repeated initialization does not reinstall the hook");

    constexpr uintptr_t context = 0x123456789ABCDEF0ull;
    rr::g_status.mainCamera = &cameraStorage;
    rr::g_status.hasLocalPlayer = true;
    installedCallback(context, &cameraStorage, &methodStorage);
    Check(originalCalls == 1 && captureCalls == 1 && lastContext == context &&
        lastCamera == &cameraStorage && lastMethod == &methodStorage,
        "preserve full eight-byte context, camera and hidden MethodInfo ABI arguments");
    installedCallback(context, &unrelatedStorage, &methodStorage);
    Check(originalCalls == 2 && captureCalls == 1, "forward unrelated cameras without capture");
    installedCallback(context, nullptr, &methodStorage);
    Check(originalCalls == 3 && captureCalls == 1, "forward null cameras without capture");
    rr::g_status.hasLocalPlayer = false;
    installedCallback(context, &cameraStorage, &methodStorage);
    Check(originalCalls == 4 && captureCalls == 1, "skip capture outside a local-player session");
    rr::g_status.hasLocalPlayer = true;
    currentMainCamera = &replacementCameraStorage;
    expectedCaptureCamera = &replacementCameraStorage;
    installedCallback(context, &replacementCameraStorage, &methodStorage);
    Check(originalCalls == 5 && captureCalls == 2 && rr::g_status.mainCamera == currentMainCamera,
        "adopt a main-camera replacement during LateUpdate in the same render frame");
    installedCallback(context, &cameraStorage, &methodStorage);
    Check(originalCalls == 6 && captureCalls == 2,
        "old tagged camera cannot overwrite a replacement-camera snapshot");
    currentMainCamera = nullptr;
    installedCallback(context, &unrelatedStorage, &methodStorage);
    Check(originalCalls == 7 && captureCalls == 2,
        "missing Camera.main never promotes an unrelated rendering camera");
    currentMainCamera = &replacementCameraStorage;
    unloadInOriginal = true;
    installedCallback(context, &replacementCameraStorage, &methodStorage);
    Check(originalCalls == 8 && captureCalls == 2, "honor unload requested by original event subscribers");
    Check(!rr::frame_sync::IsActive() && !rr::frame_sync::Initialize(), "report inactive after unload");
    installedCallback(context, &cameraStorage, &methodStorage);
    Check(originalCalls == 9 && captureCalls == 2, "continue original dispatch without callbacks during shutdown");
    std::printf("PASS: %d frame-sync checks (%s)\n", checks,
        metadataMode ? "metadata" : (nativeFailureMode ? "native failure fallback" : "native"));
}
