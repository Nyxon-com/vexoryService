#include "aim_control.h"
#include "diagnostics.h"
#include "hook_engine.h"
#include "il2cpp.h"
#include "target_visibility.h"
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <mutex>

namespace rr::aim_control {
namespace {
using Clock = std::chrono::steady_clock;
using Update = void (*)(void*, const void*);
constexpr uint32_t kConsumerRotationModel = 0x10;
constexpr double kTargetLifetimeSeconds = 0.15;
constexpr double kConsumerTimeoutSeconds = 0.10;
constexpr float kFullTurnRadians = 6.283185307179586f;
constexpr float kPitchLimitRadians = 1.48352986419518f; // 85 degrees in the native model's units.
constexpr float kNominalHz = 60.0f;
constexpr float kMaxMouseStep = 90.0f;
struct Pending {
    Vec3 world{};
    float dx = 0.0f, dy = 0.0f;
    void* model = nullptr;
    void* worldModel = nullptr;
    void* camera = nullptr;
    uint64_t generation = 0;
    Clock::time_point sampled{};
    bool valid = false;
    int32_t targetEntityId = 0;
    DWORD ownerThread = 0;
    float cameraYawOffset = 0.0f;
    float cameraPitchOffset = 0.0f;
};
struct Calibration {
    void* model = nullptr;
    void* worldModel = nullptr;
    void* camera = nullptr;
    float yawOffset = 0.0f;
    float pitchOffset = 0.0f;
    bool valid = false;
};
std::mutex g_pendingMutex, g_initMutex;
Pending g_pending;
Calibration g_calibration;
uint64_t g_nextGeneration = 0, g_consumedGeneration = 0;
Clock::time_point g_lastApplied{};
float g_mouseCarryX = 0.0f, g_mouseCarryY = 0.0f;
std::atomic<Update> g_originalUpdate{nullptr};
std::atomic<bool> g_hooked{false};
std::atomic<bool> g_installing{false};
std::atomic<int64_t> g_lastMatchingCallback{0};
std::atomic<State> g_state{State::NoTarget};
std::atomic<uint64_t> g_scheduled{0}, g_callbacks{0}, g_attempts{0},
    g_setters{0}, g_mouseInputs{0}, g_expired{0};
#ifdef RR_AIM_CONTROL_TESTING
bool g_testFocused = true, g_testHeld = true;
Clock::duration g_testElapsed{};
#endif

Clock::time_point Now() {
    auto value = Clock::now();
#ifdef RR_AIM_CONTROL_TESTING
    value += g_testElapsed;
#endif
    return value;
}
int64_t Timestamp(Clock::time_point value) {
    return std::chrono::duration_cast<std::chrono::nanoseconds>(value.time_since_epoch()).count();
}

bool Finite(const Vec3& value) {
    return std::isfinite(value.x) && std::isfinite(value.y) && std::isfinite(value.z);
}
bool WithinRange(const Vec3& target) {
    if (!Finite(target) || !Finite(g_status.playerPos) ||
        !std::isfinite(g_cfg.aimMaxDistance) || g_cfg.aimMaxDistance <= 0.0f) return false;
    const double dx = static_cast<double>(target.x) - g_status.playerPos.x;
    const double dy = static_cast<double>(target.y) - g_status.playerPos.y;
    const double dz = static_cast<double>(target.z) - g_status.playerPos.z;
    const double maximum = static_cast<double>(g_cfg.aimMaxDistance);
    const double distanceSq = dx * dx + dy * dy + dz * dz;
    return std::isfinite(distanceSq) && distanceSq <= maximum * maximum;
}
float Wrapped(float angle) { return std::remainder(angle, kFullTurnRadians); }
void SetState(State state) {
    g_state.store(state, std::memory_order_relaxed);
    if (state != State::Applied && state != State::WaitingInput) g_status.aimLocked = false;
}
bool Block(State state) {
    { std::lock_guard<std::mutex> lock(g_pendingMutex); g_calibration = {}; }
    g_mouseCarryX = g_mouseCarryY = 0.0f;
    g_lastApplied = {};
    SetState(state);
    return false;
}
bool Gates() {
    if (g_unloadRequested.load() || !g_cfg.aimbotEnabled) {
        return Block(State::Disabled);
    }
    if (!g_status.hasLocalPlayer) return Block(State::WaitingPlayer);
    if (g_cfg.menuOpen) return Block(State::MenuOpen);
    DWORD foregroundPid = 0;
    if (HWND window = GetForegroundWindow()) GetWindowThreadProcessId(window, &foregroundPid);
    bool focused = foregroundPid == GetCurrentProcessId();
    bool held = !g_cfg.aimRequireKey || (GetAsyncKeyState(g_cfg.aimKey) & 0x8000) != 0;
#ifdef RR_AIM_CONTROL_TESTING
    focused = g_testFocused;
    held = !g_cfg.aimRequireKey || g_testHeld;
#endif
    if (!focused) return Block(State::Unfocused);
    if (!held) return Block(State::KeyUp);
    return true;
}

const il2cpp::MethodInfo* RotationSetter(void* model) {
    il2cpp::Il2CppClass* klass = nullptr;
    if (!il2cpp::SafeReadPtr(model, reinterpret_cast<void**>(&klass)) || !klass) return nullptr;
    static il2cpp::Il2CppClass* previousClass = nullptr;
    static const il2cpp::MethodInfo* setter = nullptr;
    if (klass != previousClass || !setter) {
        previousClass = klass;
        setter = il2cpp::FindMethod(klass, "SetRotation", 3);
    }
    return setter;
}

bool SetRotation(void* model, const Pending& target, float alpha) {
    Vec3 forward{}, right{}, up{}, cameraPosition{};
    if (!il2cpp::GetMainCameraBasis(forward, right, up, cameraPosition) ||
        !Finite(forward) || !Finite(cameraPosition)) return false;
    const float dx = target.world.x - cameraPosition.x;
    const float dy = target.world.y - cameraPosition.y;
    const float dz = target.world.z - cameraPosition.z;
    if (!std::isfinite(dx) || !std::isfinite(dy) || !std::isfinite(dz)) return false;
    const float horizontal = std::hypot(dx, dz);
    const float forwardHorizontal = std::hypot(forward.x, forward.z);
    if (horizontal <= 0.0001f || forwardHorizontal <= 0.0001f) return false;
    float yaw = 0.0f, pitch = 0.0f, roll = 0.0f;
    if (!il2cpp::SafeRead<float>(model, offsets::field::RotInput_Yaw, &yaw) ||
        !il2cpp::SafeRead<float>(model, offsets::field::RotInput_Pitch, &pitch) ||
        !il2cpp::SafeRead<float>(model, offsets::field::RotInput_Roll, &roll) ||
        !std::isfinite(yaw) || !std::isfinite(pitch) || !std::isfinite(roll)) return false;
    // PlayerRotationInputModel and LookInputUpdater exchange radians. Its
    // native setter converts those radians only when building Unity rotation.
    const float targetYaw = std::atan2(dx, dz);
    const float targetPitch = -std::atan2(dy, horizontal);
    const float currentPitch = Wrapped(pitch);
    const float nextYaw = yaw + Wrapped(targetYaw - target.cameraYawOffset - yaw) * alpha;
    const float nextPitch = std::clamp(Wrapped(currentPitch +
        Wrapped(targetPitch - target.cameraPitchOffset - currentPitch) * alpha),
        -kPitchLimitRadians, kPitchLimitRadians);
    if (!std::isfinite(nextYaw) || !std::isfinite(nextPitch)) return false;
    using Setter = void (*)(void*, float, float, float, const void*);
    const auto* method = RotationSetter(model);
    auto function = reinterpret_cast<Setter>(il2cpp::GetMethodPointer(method));
    if (!function) return false;
    __try { function(model, nextYaw, nextPitch, roll, method); }
    __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
    if (g_setters.fetch_add(1, std::memory_order_relaxed) == 0)
        diagnostics::Log("Aim correction (radians): input yaw=%.5f pitch=%.5f; output yaw=%.5f pitch=%.5f; offset yaw=%.5f pitch=%.5f",
            yaw, pitch, nextYaw, nextPitch, target.cameraYawOffset, target.cameraPitchOffset);
    return true;
}

bool SendMouse(const Pending& target, float alpha) {
    const float x = std::clamp(target.dx * alpha + g_mouseCarryX, -kMaxMouseStep, kMaxMouseStep);
    const float y = std::clamp(target.dy * alpha + g_mouseCarryY, -kMaxMouseStep, kMaxMouseStep);
    const LONG mx = static_cast<LONG>(std::lround(x)), my = static_cast<LONG>(std::lround(y));
    if (mx == 0 && my == 0) {
        g_mouseCarryX = x; g_mouseCarryY = y;
        return false;
    }
    INPUT input{};
    input.type = INPUT_MOUSE;
    input.mi.dx = mx; input.mi.dy = my;
    input.mi.dwFlags = MOUSEEVENTF_MOVE;
    if (SendInput(1, &input, sizeof(input)) != 1) return false;
    g_mouseCarryX = x - static_cast<float>(mx);
    g_mouseCarryY = y - static_cast<float>(my);
    ++g_mouseInputs;
    return true;
}

bool Apply(void* model, bool allowMouse) {
    if (!Gates()) return false;
    Pending target;
    {
        std::lock_guard<std::mutex> lock(g_pendingMutex);
        target = g_pending;
    }
    if (!target.valid) return false;
    const auto now = Now();
    if (std::chrono::duration<double>(now - target.sampled).count() > kTargetLifetimeSeconds) {
        ++g_expired; SetState(State::Stale); return false;
    }
    if (!model || target.model != model || model != g_status.playerRotationInput ||
        target.worldModel != g_status.battleEntities || target.camera != g_status.mainCamera ||
        target.ownerThread != GetCurrentThreadId()) {
        return Block(State::InvalidModel);
    }
    if (!WithinRange(target.world)) return Block(State::OutOfRange);
    if (g_cfg.aimIgnoreBehindWalls) {
        Vec3 forward{}, right{}, up{}, origin{};
        if (!il2cpp::GetMainCameraBasis(forward,right,up,origin)) return Block(State::VisibilityUnavailable);
        const auto visibility = target_visibility::Check(origin,target.world,target.targetEntityId);
        if (visibility != target_visibility::Result::Clear)
            return Block(visibility == target_visibility::Result::Blocked ? State::Obstructed : State::VisibilityUnavailable);
    }
    if (target.generation == g_consumedGeneration) return g_status.aimLocked;
    ++g_attempts;
    const float smooth = (std::max)(1.0f, g_cfg.aimSmooth);
    const float dt = g_lastApplied.time_since_epoch().count()
        ? std::clamp(std::chrono::duration<float>(now - g_lastApplied).count(), 0.001f, 0.05f)
        : 1.0f / kNominalHz;
    const float alpha = smooth <= 1.0f ? 1.0f : 1.0f - std::exp(-dt * kNominalHz / smooth);
    const bool applied = SetRotation(model, target, alpha) || (allowMouse && SendMouse(target, alpha));
    if (!applied) { SetState(State::InputRejected); return false; }
    g_consumedGeneration = target.generation;
    g_lastApplied = now;
    g_status.aimLocked = true;
    SetState(State::Applied);
    return true;
}

void HookLookInputUpdate(void* updater, const void* method) {
    while (g_installing.load(std::memory_order_acquire)) SwitchToThread();
    ++g_callbacks;
    void* model = nullptr;
    il2cpp::SafeRead<void*>(updater, kConsumerRotationModel, &model);
    if (!g_unloadRequested.load() && model && model == g_status.playerRotationInput) {
        g_lastMatchingCallback.store(Timestamp(Now()), std::memory_order_release);
        Apply(model, false);
    }
    // Native LookInputUpdater consumes yaw/pitch into BattleInput here. Apply
    // after device input collection and before that consumption, preserving it.
    if (const auto original = g_originalUpdate.load(std::memory_order_acquire)) original(updater, method);
}
}

bool Initialize() {
    std::lock_guard<std::mutex> lock(g_initMutex);
    if (g_hooked.load()) return true;
    if (!il2cpp::g_api.initialized || g_unloadRequested.load()) return false;
    auto* klass = il2cpp::FindClass("Battle.dll", "Game.Battle.Inputs.Updaters", "LookInputUpdater");
    const auto* method = il2cpp::FindMethod(klass, "Update", 0);
    void* target = il2cpp::GetMethodPointer(method);
    if (!target || !g_cfg.allowInlineFallbacks) return false;
    // Unity may cache the native call before metadata replacement. Connecting
    // the verified native consumer also covers those already-created updaters.
    void* original = nullptr;
    g_installing.store(true, std::memory_order_release);
    const bool installed = hooks::InstallInlineHook(reinterpret_cast<uintptr_t>(target),
        reinterpret_cast<void*>(&HookLookInputUpdate), &original);
    if (installed && original) {
        g_originalUpdate.store(reinterpret_cast<Update>(original), std::memory_order_release);
        g_lastMatchingCallback.store(Timestamp(Now()), std::memory_order_release);
        g_hooked.store(true, std::memory_order_release);
    }
    g_installing.store(false, std::memory_order_release);
    if (!g_hooked.load(std::memory_order_acquire)) return false;
    diagnostics::Log("Aim input consumer connected: LookInputUpdater.Update");
    return true;
}

void Schedule(const Vec3& worldTarget, float screenDx, float screenDy, int32_t targetEntityId) {
    if (!Gates()) {
        std::lock_guard<std::mutex> lock(g_pendingMutex);
        g_pending.valid = false;
        return;
    }
    if (!Finite(worldTarget) || !std::isfinite(screenDx) || !std::isfinite(screenDy)) { Clear(); return; }
    if (!WithinRange(worldTarget)) { Clear(); SetState(State::OutOfRange); return; }
    Pending next{};
    next.world = worldTarget;
    next.dx = screenDx;
    next.dy = screenDy;
    next.model = g_status.playerRotationInput;
    next.worldModel = g_status.battleEntities;
    next.camera = g_status.mainCamera;
    next.targetEntityId = targetEntityId;
    next.ownerThread = GetCurrentThreadId();
    next.sampled = Now();
    Vec3 forward{}, right{}, up{}, position{};
    float inputYaw = 0.0f, inputPitch = 0.0f;
    if (!next.camera || !il2cpp::GetMainCameraBasis(forward, right, up, position) ||
        !Finite(forward) || !Finite(position) || std::hypot(forward.x, forward.z) <= 0.0001f ||
        !il2cpp::SafeRead<float>(next.model, offsets::field::RotInput_Yaw, &inputYaw) ||
        !il2cpp::SafeRead<float>(next.model, offsets::field::RotInput_Pitch, &inputPitch) ||
        !std::isfinite(inputYaw) || !std::isfinite(inputPitch)) {
        Clear();
        SetState(State::InputRejected);
        return;
    }
    {
        std::lock_guard<std::mutex> lock(g_pendingMutex);
        // Cinemachine damping is transient camera lag, not a new framing
        // offset. Keep one matched calibration for this held aim session.
        if (!g_calibration.valid || g_calibration.model != next.model ||
            g_calibration.worldModel != next.worldModel || g_calibration.camera != next.camera) {
            g_calibration = {next.model, next.worldModel, next.camera,
                Wrapped(std::atan2(forward.x, forward.z) - inputYaw),
                Wrapped(-std::atan2(forward.y, std::hypot(forward.x, forward.z)) - inputPitch), true};
        }
        next.cameraYawOffset = g_calibration.yawOffset;
        next.cameraPitchOffset = g_calibration.pitchOffset;
        next.valid = true;
        next.generation = ++g_nextGeneration;
        g_pending = next;
    }
    ++g_scheduled;
    // Do not hide the actual blocker with a render-frame "waiting" status.
    if (Gates()) SetState(State::WaitingInput);
}
void Clear(State reason) {
    {
        std::lock_guard<std::mutex> lock(g_pendingMutex);
        g_pending.valid = false;
        g_calibration = {};
    }
    g_status.aimLocked = false;
    g_mouseCarryX = g_mouseCarryY = 0.0f;
    g_lastApplied = {};
    SetState(reason);
}
bool ApplyPendingOnMainThread() {
    if (!Gates()) return false;
    const auto age = static_cast<double>(Timestamp(Now()) -
        g_lastMatchingCallback.load(std::memory_order_acquire)) * 1.0e-9;
    if (g_hooked.load(std::memory_order_acquire) && age <= kConsumerTimeoutSeconds)
        return g_status.aimLocked;
    // A connected method can belong to an inactive updater after a mode switch.
    // Generation consumption prevents a resumed callback applying this twice.
    return Apply(g_status.playerRotationInput, true);
}
void ShutdownOnMainThread() { Clear(); }
Diagnostics GetDiagnostics() {
    return {g_scheduled.load(), g_callbacks.load(), g_attempts.load(), g_setters.load(),
        g_mouseInputs.load(), g_expired.load(), g_hooked.load(), g_state.load()};
}
const char* StateName(State state) {
    switch (state) {
        case State::Disabled: return "disabled";
        case State::NoTarget: return "no target";
        case State::WaitingInput: return "waiting for input tick";
        case State::MenuOpen: return "menu open";
        case State::Unfocused: return "game unfocused";
        case State::KeyUp: return "aim key released";
        case State::Stale: return "target expired";
        case State::InvalidModel: return "rotation model changed";
        case State::Applied: return "rotation applied";
        case State::InputRejected: return "rotation unavailable";
        case State::OutOfRange: return "target outside distance limit";
        case State::Obstructed: return "target behind obstruction";
        case State::VisibilityUnavailable: return "obstacle check unavailable";
        case State::WaitingPlayer: return "waiting for local player";
        case State::WaitingCamera: return "waiting for main camera";
        case State::EntitiesUnavailable: return "entity list unavailable";
    }
    return "unknown";
}
#ifdef RR_AIM_CONTROL_TESTING
namespace testing {
void SetGates(bool focused, bool held) { g_testFocused = focused; g_testHeld = held; }
void AdvanceTime(uint32_t milliseconds) { g_testElapsed += std::chrono::milliseconds(milliseconds); }
}
#endif
}
