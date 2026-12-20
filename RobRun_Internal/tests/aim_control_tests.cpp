#include "aim_control.h"
#include "hook_engine.h"
#include "il2cpp.h"
#include "target_visibility.h"
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>

namespace {
int checks = 0, setterCalls = 0, originalCalls = 0;
int visibilityCalls = 0;
int32_t visibilityTargetEntityId = 0;
rr::target_visibility::Result visibilityResult = rr::target_visibility::Result::Clear;
rr::Vec3 visibilityOrigin{}, visibilityTarget{};
float observedYaw = 0.0f, observedPitch = 0.0f;
bool exposeConsumer = false, exposeSetter = true, basisValid = true;
rr::Vec3 cameraForward{0, 0, 1}, cameraPosition{};
rr::Vec3 setterForward{0, 0, 1};
int consumerClassToken = 0, modelClassToken = 0, cameraToken = 0, replacementCameraToken = 0;
void* vtableSlot = nullptr;
bool useVtableMode = false;
constexpr float kPi = 3.14159265358979323846f;
constexpr float Radians(float degrees) { return degrees * (kPi / 180.0f); }
constexpr float kRollRadians = Radians(3.0f);
using rr::il2cpp::Il2CppClass;
using rr::il2cpp::MethodInfo;
struct Method { void* pointer = nullptr; const MethodInfo* ptr() { return reinterpret_cast<const MethodInfo*>(this); } };
Method updateMethod, setterMethod;
using Update = void (*)(void*, const void*);
std::array<unsigned char, 0x38> model{}, replacementModel{};
std::array<unsigned char, 0x20> updater{};
template<typename T> void Store(void* object, uint32_t offset, T value) {
    std::memcpy(static_cast<unsigned char*>(object) + offset, &value, sizeof(value));
}
template<typename T> T Load(void* object, uint32_t offset) {
    T value{}; std::memcpy(&value, static_cast<unsigned char*>(object) + offset, sizeof(value)); return value;
}
void Check(bool value, const char* label) {
    ++checks;
    if (!value) { std::fprintf(stderr, "FAIL: %s\n", label); std::exit(1); }
}
bool Near(float first, float second) { return std::fabs(first - second) < 0.001f; }
rr::Vec3 ForwardFromRadians(float yaw, float pitch) {
    // Native quaternion construction is Euler(pitch, yaw, roll), in radians.
    // Its forward axis does not depend on roll under Unity's Z-X-Y order.
    return {std::sin(yaw) * std::cos(pitch), -std::sin(pitch), std::cos(yaw) * std::cos(pitch)};
}
rr::Vec3 TargetFromRadians(float yaw, float pitch = 0.0f) {
    const auto forward = ForwardFromRadians(yaw, pitch);
    return {forward.x * 100.0f, forward.y * 100.0f, forward.z * 100.0f};
}
float Dot(rr::Vec3 first, rr::Vec3 second) {
    return first.x * second.x + first.y * second.y + first.z * second.z;
}
void ResetModel(float yaw = 0.0f, float pitch = 0.0f) {
    Store(model.data(), rr::offsets::field::RotInput_Yaw, yaw);
    Store(model.data(), rr::offsets::field::RotInput_Pitch, pitch);
    Store(model.data(), rr::offsets::field::RotInput_Roll, kRollRadians);
}
void Setter(void* object, float yaw, float pitch, float roll, const void*) {
    ++setterCalls;
    Store(object, rr::offsets::field::RotInput_Yaw, yaw);
    Store(object, rr::offsets::field::RotInput_Pitch, pitch);
    Store(object, rr::offsets::field::RotInput_Roll, roll);
    setterForward = ForwardFromRadians(yaw, pitch);
}
void OriginalConsumer(void* object, const void*) {
    ++originalCalls;
    void* input = Load<void*>(object, 0x10);
    observedYaw = Load<float>(input, rr::offsets::field::RotInput_Yaw);
    observedPitch = Load<float>(input, rr::offsets::field::RotInput_Pitch);
}
}

namespace rr::il2cpp {
bool GuardEnter() { return true; }
void GuardLeave() {}
bool GetCameraFov(void*, float& outFov) { outFov = 90.0f; return true; }
Il2CppClass* FindClass(const char*, const char* ns, const char* name) {
    return exposeConsumer && std::strcmp(ns, "Game.Battle.Inputs.Updaters") == 0 &&
        std::strcmp(name, "LookInputUpdater") == 0 ? reinterpret_cast<Il2CppClass*>(&consumerClassToken) : nullptr;
}
const MethodInfo* FindMethod(Il2CppClass* klass, const char* name, int args) {
    if (klass == reinterpret_cast<Il2CppClass*>(&consumerClassToken) && args == 0 && std::strcmp(name, "Update") == 0)
        return updateMethod.ptr();
    if (klass == reinterpret_cast<Il2CppClass*>(&modelClassToken) && args == 3 && std::strcmp(name, "SetRotation") == 0)
        return setterMethod.ptr();
    return nullptr;
}
void* GetMethodPointer(const MethodInfo* method) {
    if (!method || (method == setterMethod.ptr() && !exposeSetter)) return nullptr;
    return *reinterpret_cast<void* const*>(method);
}
bool SetMethodPointer(const MethodInfo* method, void* replacement, void** original) {
    if (!useVtableMode || !method || !replacement) return false;
    auto* m = const_cast<Method*>(reinterpret_cast<const Method*>(method));
    if (original && !*original) *original = m->pointer;
    m->pointer = replacement;
    return true;
}
bool PatchClassVirtualSlot(Il2CppClass* klass, const MethodInfo* method, void* replacement, void** original) {
    if (!useVtableMode || klass != reinterpret_cast<Il2CppClass*>(&consumerClassToken) ||
        method != updateMethod.ptr() || !vtableSlot) return false;
    return rr::hooks::InstallPointerHook(&vtableSlot, replacement, original);
}
Il2CppClass* FindClassAnyImage(const char*, const char*) { return nullptr; }
bool PatchClassInterfaceSlot(Il2CppClass*, Il2CppClass*, uint32_t, void*, void**, const MethodInfo*) {
    return false;
}
bool GetMainCameraBasis(Vec3& forward, Vec3& right, Vec3& up, Vec3& position) {
    forward = cameraForward; right = {1, 0, 0}; up = {0, 1, 0}; position = cameraPosition;
    return basisValid;
}
}

namespace rr::target_visibility {
Result Check(const Vec3& origin, const Vec3& target, int32_t targetEntityId) {
    ++visibilityCalls;
    visibilityOrigin = origin; visibilityTarget = target; visibilityTargetEntityId = targetEntityId;
    return visibilityResult;
}
}

int main(int argc, char** argv) {
    using namespace rr;
    using namespace rr::aim_control;
    if (argc == 2 && std::strcmp(argv[1], "--vtable") == 0) {
        useVtableMode = true;
        il2cpp::g_api.initialized = true;
        il2cpp::g_api.base = reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
        g_cfg.protectedLaunch = true;
        g_cfg.preferDataHooksOnly = true;
        g_cfg.allowInlineFallbacks = false;
        g_cfg.aimbotEnabled = true;
        g_cfg.aimRequireKey = true;
        g_cfg.aimSmooth = 1.0f;
        g_cfg.aimMaxDistance = 250.0f;
        g_cfg.aimIgnoreBehindWalls = false;
        g_cfg.menuOpen = false;
        g_status.hasLocalPlayer = true;
        g_status.playerRotationInput = model.data();
        g_status.battleEntities = &consumerClassToken;
        g_status.mainCamera = &cameraToken;
        Store(model.data(), 0, reinterpret_cast<Il2CppClass*>(&modelClassToken));
        Store(updater.data(), 0x10, model.data());
        setterMethod.pointer = reinterpret_cast<void*>(&Setter);
        updateMethod.pointer = reinterpret_cast<void*>(&OriginalConsumer);
        vtableSlot = reinterpret_cast<void*>(&OriginalConsumer);
        exposeConsumer = true;
        testing::SetGates(true, true);
        Check(Initialize() && GetDiagnostics().hooked, "connect LookInputUpdater via data vtable with inline fallbacks disabled");
        ResetModel(Radians(10.0f), Radians(20.0f));
        Schedule({10, 10, 10}, 20, -20);
        reinterpret_cast<Update>(vtableSlot)(updater.data(), updateMethod.ptr());
        Check(setterCalls == 1 && originalCalls == 1 && g_status.aimLocked,
            "vtable consumer applies camera rotation once and forwards to original LookInputUpdater");
        hooks::RemoveAllHooks();
        Check(vtableSlot == reinterpret_cast<void*>(&OriginalConsumer), "restore LookInputUpdater vtable slot");
        std::printf("PASS: %d aim vtable checks\n", checks);
        return 0;
    }
    il2cpp::g_api.initialized = true;
    il2cpp::g_api.base = reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
    g_cfg.aimbotEnabled = true;
    g_cfg.aimRequireKey = true;
    g_cfg.aimSmooth = 1.0f;
    g_cfg.aimMaxDistance = 250.0f;
    g_cfg.menuOpen = false;
    g_cfg.allowInlineFallbacks = true;
    g_cfg.preferDataHooksOnly = true;
    g_status.hasLocalPlayer = true;
    g_status.playerRotationInput = model.data();
    g_status.battleEntities = &consumerClassToken;
    g_status.mainCamera = &cameraToken;
    Store(model.data(), 0, reinterpret_cast<Il2CppClass*>(&modelClassToken));
    Store(updater.data(), 0x10, model.data());
    setterMethod.pointer = reinterpret_cast<void*>(&Setter);
    testing::SetGates(true, true);
    Check(!Initialize(), "missing consumer metadata does not use an arbitrary RVA");
    void* code = VirtualAlloc(nullptr, 64, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
    Check(code != nullptr, "allocate isolated native consumer");
    std::array<unsigned char, 64> thunk{};
    thunk.fill(0x90);
    thunk[0] = 0x48; thunk[1] = 0xB8;
    const auto original = reinterpret_cast<uintptr_t>(&OriginalConsumer);
    std::memcpy(thunk.data() + 2, &original, sizeof(original));
    thunk[10] = 0xFF; thunk[11] = 0xE0;
    std::memcpy(code, thunk.data(), thunk.size());
    FlushInstructionCache(GetCurrentProcess(), code, thunk.size());
    updateMethod.pointer = code;
    exposeConsumer = true;
    Check(Initialize() && GetDiagnostics().hooked, "native input hook connects with default data preference");
    Check(Initialize(), "repeat initialization preserves original trampoline");
    const auto update = reinterpret_cast<Update>(code);
    ResetModel(Radians(10.0f), Radians(20.0f));
    Schedule({10, 10, 10}, 20, -20);
    Check(!ApplyPendingOnMainThread() && setterCalls == 0, "update fallback waits for input-consumer hook");
    update(updater.data(), updateMethod.ptr());
    Check(setterCalls == 1 && originalCalls == 1 && g_status.aimLocked, "native hook applies once and preserves original consumer");
    Check(Near(observedYaw, Radians(55.0f)) && Near(observedPitch, Radians(-15.26439f)),
        "original consumes camera-relative corrected angles in native radians");
    Check(Near(Load<float>(model.data(), offsets::field::RotInput_Roll), kRollRadians),
        "rotation setter preserves roll in native radians");
    update(updater.data(), nullptr);
    Check(setterCalls == 1 && originalCalls == 2, "same snapshot cannot apply correction twice");
    Store(updater.data(), 0x10, replacementModel.data());
    update(updater.data(), nullptr);
    Check(setterCalls == 1 && g_status.aimLocked,
        "unrelated or retired input consumers cannot clear the local aim lock");
    Store(updater.data(), 0x10, model.data());

    Clear(); ResetModel();
    Schedule(TargetFromRadians(Radians(20.0f)), 20, 0);
    update(updater.data(), nullptr);
    Check(Near(observedYaw, 0.34906585f) && Near(observedPitch, 0.0f),
        "twenty-degree world target writes 0.349066 radians rather than twenty radians");
    Check(Dot(setterForward, ForwardFromRadians(Radians(20.0f), 0.0f)) > 0.999999f,
        "native-radian setter derives a forward axis aligned with the selected world target");

    Clear(); ResetModel();
    testing::AdvanceTime(110);
    Schedule({10, 0, 10}, 10, 0);
    const int beforeRecovery = setterCalls;
    Check(ApplyPendingOnMainThread() && setterCalls == beforeRecovery + 1,
        "inactive connected consumer recovers through the main-thread setter");
    update(updater.data(), nullptr);
    Check(setterCalls == beforeRecovery + 1,
        "resumed consumer cannot apply the fallback generation twice");
    Clear(); ResetModel(); Schedule({10, 0, 10}, 10, 0);
    const int beforeLive = setterCalls;
    Check(!ApplyPendingOnMainThread() && setterCalls == beforeLive,
        "recovered live consumer resumes correctly ordered input application");
    update(updater.data(), nullptr);
    Check(setterCalls == beforeLive + 1, "live consumer still applies newly scheduled target");
    Clear(); ResetModel(Radians(40.0f), 0.0f);
    cameraForward = {0.5f, 0.0f, 0.8660254f};
    Schedule({10, 0, 10}, 10, 0);
    update(updater.data(), nullptr);
    Check(Near(observedYaw, Radians(55.0f)), "third-person camera yaw offset is retained in radians");
    Clear(); ResetModel(Radians(40.0f), 0.0f);
    Schedule({10, 0, 10}, 10, 0);
    ResetModel(Radians(70.0f), 0.0f);
    update(updater.data(), nullptr);
    Check(Near(observedYaw, Radians(55.0f)),
        "new device delta is not counted twice against the previous rendered camera in radians");
    Clear(); ResetModel(Radians(40.0f), Radians(6.0f));
    cameraForward = ForwardFromRadians(Radians(30.0f), Radians(-12.0f));
    Schedule(TargetFromRadians(Radians(45.0f), Radians(-20.0f)), 10, -10);
    update(updater.data(), nullptr);
    Check(Near(observedYaw, Radians(55.0f)) && Near(observedPitch, Radians(-2.0f)),
        "preserve nonzero yaw and pitch framing offsets in the native-radian domain");
    cameraForward = {0, 0, 1};

    Clear(); ResetModel();
    constexpr float targetYawRadians = Radians(10.0f);
    for (int frame = 0; frame < 12; ++frame) {
        Schedule(TargetFromRadians(targetYawRadians), 10, 0);
        update(updater.data(), nullptr);
        Check(Near(observedYaw, targetYawRadians) && observedYaw <= targetYawRadians + 0.0001f,
            "twenty-percent damped camera cannot wind the command beyond the stationary target");
        const float renderedYaw = std::atan2(cameraForward.x, cameraForward.z);
        cameraForward = ForwardFromRadians(renderedYaw + (observedYaw - renderedYaw) * 0.2f, 0.0f);
        testing::AdvanceTime(16);
    }
    testing::SetGates(true, false);
    Schedule(TargetFromRadians(targetYawRadians), 10, 0);
    Check(GetDiagnostics().state == State::KeyUp, "released activation key clears held camera calibration");
    ResetModel(Radians(40.0f));
    cameraForward = ForwardFromRadians(Radians(30.0f), 0.0f);
    testing::SetGates(true, true);
    Schedule(TargetFromRadians(Radians(45.0f)), 10, 0);
    update(updater.data(), nullptr);
    Check(Near(observedYaw, Radians(55.0f)), "reacquiring after a gate calibrates the current camera framing");
    cameraForward = {0, 0, 1};

    g_cfg.aimSmooth = 4.0f;
    constexpr float smoothYaw = Radians(45.0f);
    constexpr float smoothPitch = Radians(-15.0f);
    const auto smoothSample = [&](float yaw, int32_t entityId) {
        Schedule(TargetFromRadians(yaw, smoothPitch), 0, 0, entityId);
        update(updater.data(), nullptr);
    };
    const auto trackAtInterval = [&](uint32_t intervalMs) {
        Clear();
        ResetModel();
        smoothSample(smoothYaw, 2);
        const float initialYaw = observedYaw;
        Check(initialYaw > 0.0f && initialYaw < smoothYaw * 0.075f,
            "a newly acquired target eases into correction");
        for (uint32_t elapsed = intervalMs; elapsed <= 160; elapsed += intervalMs) {
            const float previousYaw = observedYaw;
            const float previousPitch = observedPitch;
            testing::AdvanceTime(intervalMs);
            smoothSample(smoothYaw, 2);
            Check(previousYaw < observedYaw && observedYaw < smoothYaw &&
                previousPitch > observedPitch && observedPitch > smoothPitch,
                "smoothed yaw and pitch approach the target without overshooting");
            if (elapsed == intervalMs && intervalMs == 16)
                Check(observedYaw - previousYaw > initialYaw, "correction accelerates after the first step");
        }
        return observedYaw;
    };
    const float yawAt32ms = trackAtInterval(32);
    const float yawAt16ms = trackAtInterval(16);
    const float yawAt8ms = trackAtInterval(8);
    Check(yawAt8ms > smoothYaw * 0.85f && Near(yawAt8ms, yawAt16ms) && Near(yawAt8ms, yawAt32ms),
        "equal elapsed time produces equal convergence at different update rates");

    testing::AdvanceTime(16);
    smoothSample(-smoothYaw, 3);
    const float switchFraction = (yawAt8ms - observedYaw) / (yawAt8ms + smoothYaw);
    Check(switchFraction > 0.0f && switchFraction < 0.075f,
        "switching targets restarts the ease-in");
    const float yawBeforeGap = observedYaw;
    testing::AdvanceTime(110);
    smoothSample(-smoothYaw, 3);
    const float resumeFraction = (yawBeforeGap - observedYaw) / (yawBeforeGap + smoothYaw);
    Check(Near(resumeFraction, switchFraction), "a long input gap restarts with a small correction");
    g_cfg.aimSmooth = 1.0f;

    const auto blocked = [&](State expected, const char* label) {
        Clear(); ResetModel(); Schedule({10, 0, 10}, 10, 0);
        Check(GetDiagnostics().state == expected || expected == State::InputRejected,
            "render scheduling preserves the current input gate diagnostic");
        const int before = setterCalls;
        update(updater.data(), nullptr);
        Check(setterCalls == before && !g_status.aimLocked && GetDiagnostics().state == expected, label);
    };
    g_cfg.menuOpen = true; blocked(State::MenuOpen, "menu gate blocks actual rotation"); g_cfg.menuOpen = false;
    const int beforeClosedMenu = setterCalls;
    update(updater.data(), nullptr);
    Check(setterCalls == beforeClosedMenu && !g_status.aimLocked,
        "closing the menu cannot consume a target captured while the menu was open");
    testing::SetGates(false, true); blocked(State::Unfocused, "focus gate blocks actual rotation");
    testing::SetGates(true, false); blocked(State::KeyUp, "released aim key blocks actual rotation");
    testing::SetGates(true, true);
    g_cfg.aimbotEnabled = false; blocked(State::Disabled, "disabled aim blocks rotation"); g_cfg.aimbotEnabled = true;
    g_status.hasLocalPlayer = false;
    blocked(State::WaitingPlayer, "missing local player reports a binding wait and blocks rotation");
    g_status.hasLocalPlayer = true;
    const int beforePlayerRecovery = setterCalls;
    update(updater.data(), nullptr);
    Check(setterCalls == beforePlayerRecovery && !g_status.aimLocked,
        "player recovery cannot consume a correction scheduled without a local player");
    for (const State reason : {State::VisibilityUnavailable, State::Obstructed, State::OutOfRange,
            State::WaitingPlayer, State::WaitingCamera, State::EntitiesUnavailable,
            State::HeadUnavailable, State::NoTarget}) {
        Clear(); ResetModel(); Schedule({10, 0, 10}, 10, 0);
        Check(GetDiagnostics().state == State::WaitingInput,
            "regression setup captures a valid pending correction before acquisition fails");
        const int beforeClear = setterCalls;
        const auto beforeClearDiagnostics = GetDiagnostics();
        Clear(reason);
        Check(!g_status.aimLocked && GetDiagnostics().state == reason,
            "clearing acquisition records its specific failure and releases the lock");
        update(updater.data(), nullptr);
        Check(setterCalls == beforeClear && !g_status.aimLocked && GetDiagnostics().state == reason,
            "native consumer preserves acquisition failure and cannot apply the cleared correction");
        testing::AdvanceTime(110);
        Check(!ApplyPendingOnMainThread() && setterCalls == beforeClear && GetDiagnostics().state == reason &&
            GetDiagnostics().attempts == beforeClearDiagnostics.attempts &&
            GetDiagnostics().mouseInputs == beforeClearDiagnostics.mouseInputs,
            "fallback consumer also preserves acquisition failure without rotation or mouse output");
    }
    Clear(); ResetModel(); Schedule({10, 0, 10}, 10, 0);
    g_status.playerRotationInput = replacementModel.data();
    Store(updater.data(), 0x10, replacementModel.data());
    const int beforeModelChange = setterCalls;
    update(updater.data(), nullptr);
    Check(setterCalls == beforeModelChange && GetDiagnostics().state == State::InvalidModel,
        "changed local model cannot consume a previous character's target");
    g_status.playerRotationInput = model.data();
    Store(updater.data(), 0x10, model.data());
    Clear(); ResetModel(); Schedule({10, 0, 10}, 10, 0);
    g_status.mainCamera = &replacementCameraToken;
    const int beforeCameraChange = setterCalls;
    update(updater.data(), nullptr);
    Check(setterCalls == beforeCameraChange && !g_status.aimLocked && GetDiagnostics().state == State::InvalidModel,
        "camera identity change rejects a target even when world and rotation model are unchanged");
    Schedule({10, 0, 10}, 10, 0);
    update(updater.data(), nullptr);
    Check(setterCalls == beforeCameraChange + 1 && Near(observedYaw, Radians(45.0f)),
        "rescheduling on the new camera acquires a matching current target");
    g_status.mainCamera = &cameraToken;
    exposeSetter = false; blocked(State::InputRejected, "missing setter does not claim a lock or send late mouse input"); exposeSetter = true;
    Clear(); ResetModel(); basisValid = false;
    Schedule({10, 0, 10}, 10, 0);
    basisValid = true;
    const int beforeUncalibrated = setterCalls;
    update(updater.data(), nullptr);
    Check(setterCalls == beforeUncalibrated && !g_status.aimLocked,
        "failed capture cannot create an uncalibrated target even when camera basis recovers before consume");
    Clear(); ResetModel();
    Schedule({std::numeric_limits<float>::quiet_NaN(), 0, 10}, 0, 0);
    const int beforeInvalid = setterCalls;
    update(updater.data(), nullptr);
    Check(setterCalls == beforeInvalid && GetDiagnostics().state == State::NoTarget, "nonfinite target clears pending correction");
    Schedule({10, 0, 10}, 10, 0); testing::AdvanceTime(175);
    update(updater.data(), nullptr);
    Check(setterCalls == beforeInvalid && GetDiagnostics().state == State::Stale && GetDiagnostics().expired > 0,
        "expired target cannot turn toward stale position");
    Clear(); ResetModel(); Schedule({0, 100, 1}, 0, -100);
    update(updater.data(), nullptr);
    Check(Near(observedPitch, -1.48352986f), "eighty-five-degree pitch limit is 1.48353 native radians");
    Clear(); ResetModel(); Schedule({0, -100, 1}, 0, 100);
    update(updater.data(), nullptr);
    Check(Near(observedPitch, 1.48352986f) && setterForward.y < -0.99f,
        "positive native pitch turns downward and obeys the matching radian limit");
    Clear(); ResetModel(0.0f, Radians(350.0f));
    cameraForward = ForwardFromRadians(0.0f, Radians(-10.0f));
    Schedule(TargetFromRadians(0.0f, Radians(-10.0f)), 0, 0);
    update(updater.data(), nullptr);
    Check(Near(observedPitch, Radians(-10.0f)),
        "equivalent wrapped pitch cannot clamp an already aligned target toward eighty-five degrees");
    Clear(); ResetModel(Radians(179.0f), 0.0f);
    cameraForward = {0.0174524f, 0.0f, -0.9998477f};
    Schedule({-0.0174524f, 0, -0.9998477f}, 1, 0);
    update(updater.data(), nullptr);
    Check(Near(std::remainder(observedYaw - Radians(181.0f), 2.0f * kPi), 0.0f) &&
        std::fabs(std::remainder(observedYaw - Radians(179.0f), 2.0f * kPi)) < Radians(3.0f),
        "yaw crosses plus pi along the two-degree shortest arc in radians");
    Clear(); ResetModel(Radians(-179.0f), 0.0f);
    cameraForward = ForwardFromRadians(Radians(-179.0f), 0.0f);
    Schedule(TargetFromRadians(Radians(179.0f)), -1, 0);
    update(updater.data(), nullptr);
    Check(Near(std::remainder(observedYaw - Radians(-181.0f), 2.0f * kPi), 0.0f) &&
        std::fabs(std::remainder(observedYaw - Radians(-179.0f), 2.0f * kPi)) < Radians(3.0f),
        "yaw crosses minus pi along the two-degree shortest arc in radians");
    Clear(); ResetModel(); g_status.playerPos = {}; cameraForward = {0,0,1};
    g_cfg.aimMaxDistance = 50.0f;
    const int beforeRange = setterCalls;
    Schedule({0,0,60},0,0);
    Check(GetDiagnostics().state == State::OutOfRange,"reject distant acquisition independently of ESP distance");
    update(updater.data(),nullptr);
    Check(setterCalls == beforeRange && !g_status.aimLocked,"out-of-range acquisition cannot rotate the camera");
    Schedule({0,0,50},0,0); update(updater.data(),nullptr);
    Check(setterCalls == beforeRange + 1 && g_status.aimLocked,"exact configured distance boundary remains eligible");
    Clear(); Schedule({0,0,40},0,0); g_cfg.aimMaxDistance = 30.0f;
    update(updater.data(),nullptr);
    Check(setterCalls == beforeRange + 1 && !g_status.aimLocked && GetDiagnostics().state == State::OutOfRange,
        "recheck a pending target after reducing the maximum distance");
    g_cfg.aimMaxDistance = 50.0f; Schedule({0,0,40},0,0); g_status.playerPos = {0,0,-30};
    update(updater.data(),nullptr);
    Check(setterCalls == beforeRange + 1 && !g_status.aimLocked && GetDiagnostics().state == State::OutOfRange,
        "moving away before consumption invalidates the old in-range target");
    g_status.playerPos = {}; g_cfg.aimMaxDistance = std::numeric_limits<float>::quiet_NaN();
    Schedule({0,0,10},0,0);
    Check(GetDiagnostics().state == State::OutOfRange,"nonfinite distance limits fail closed before scheduling");
    g_cfg.aimMaxDistance = 250.0f;
    g_cfg.aimIgnoreBehindWalls = true;
    for (const auto obstruction : {target_visibility::Result::Blocked, target_visibility::Result::Unavailable}) {
        Clear(); ResetModel(); visibilityResult = target_visibility::Result::Clear;
        Schedule({10,0,10},10,0,73);
        const int beforeObstruction = setterCalls, queriesAfterSchedule = visibilityCalls;
        visibilityResult = obstruction;
        update(updater.data(),nullptr);
        const State expected = obstruction == target_visibility::Result::Blocked ? State::Obstructed : State::VisibilityUnavailable;
        Check(setterCalls == beforeObstruction && !g_status.aimLocked && GetDiagnostics().state == expected,
            "newly blocked or unavailable visibility rejects pending camera rotation at consumption");
        Check(visibilityCalls > queriesAfterSchedule && visibilityTargetEntityId == 73 &&
            Near(visibilityTarget.x,10) && Near(visibilityTarget.z,10) &&
            Near(visibilityOrigin.x,cameraPosition.x) && Near(visibilityOrigin.y,cameraPosition.y) && Near(visibilityOrigin.z,cameraPosition.z),
            "camera consumer rechecks the pending target identity and current camera-to-target segment");
    }
    Clear(); ResetModel(); visibilityResult = target_visibility::Result::Clear;
    {
        const int beforeShooter = setterCalls;
        const rr::Vec3 shooterOrigin{2.0f, 3.0f, 4.0f};
        Schedule({10,0,10},10,0,76,&shooterOrigin);
        update(updater.data(),nullptr);
        Check(setterCalls == beforeShooter + 1 && g_status.aimLocked &&
            Near(visibilityOrigin.x,2.0f) && Near(visibilityOrigin.y,3.0f) && Near(visibilityOrigin.z,4.0f),
            "consumer rechecks visibility from the shooter-eye origin supplied at scheduling");
    }
    Clear(); ResetModel(); visibilityResult = target_visibility::Result::Clear;
    const int beforeVisible = setterCalls, beforeVisibleQueries = visibilityCalls;
    Schedule({10,0,10},10,0,74); update(updater.data(),nullptr);
    Check(setterCalls == beforeVisible + 1 && g_status.aimLocked && GetDiagnostics().state == State::Applied &&
        visibilityCalls > beforeVisibleQueries && visibilityTargetEntityId == 74,
        "a freshly clear visibility query permits camera correction for the matching entity");
    Clear(); ResetModel(); g_cfg.aimIgnoreBehindWalls = false; visibilityResult = target_visibility::Result::Blocked;
    const int beforeBypass = setterCalls, beforeBypassQueries = visibilityCalls;
    Schedule({10,0,10},10,0,75); update(updater.data(),nullptr);
    Check(setterCalls == beforeBypass + 1 && g_status.aimLocked && visibilityCalls == beforeBypassQueries,
        "disabling camera obstruction filtering bypasses the query without changing ordinary correction");
    g_cfg.aimIgnoreBehindWalls = true; visibilityResult = target_visibility::Result::Clear;
    ShutdownOnMainThread();
    Check(!g_status.aimLocked, "shutdown clears pending aim and lock");
    const int beforeUnload = setterCalls, beforeOriginal = originalCalls;
    Schedule({10, 0, 10}, 10, 0); g_unloadRequested = true;
    update(updater.data(), nullptr);
    Check(setterCalls == beforeUnload && originalCalls == beforeOriginal + 1, "unload preserves consumer without changing rotation");
    hooks::RemoveAllHooks();
    g_unloadRequested = false;
    update(updater.data(), nullptr);
    Check(originalCalls == beforeOriginal + 2, "removal restores native consumer code");
    VirtualFree(code, 0, MEM_RELEASE);
    std::printf("PASS: %d aim input control checks\n", checks);
}
