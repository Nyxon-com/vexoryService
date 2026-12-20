#include "aim_control.h"
#include "diagnostics.h"
#include "hook_engine.h"
#include "il2cpp.h"
#include "target_visibility.h"
#include "input.h"
#include "obf_str.h"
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
constexpr float kPitchLimitRadians = 1.48352986419518f; // 85 degrees in native radians
constexpr float kNominalHz = 60.0f;
constexpr float kNominalStepSeconds = 1.0f / kNominalHz;
constexpr float kAimEaseInSeconds = 0.075f;
constexpr float kAimRestartGapSeconds = 0.10f;
constexpr float kMaxMouseStep = 90.0f;
constexpr float kMicroDeadzoneRadians = 0.00025f; // ~0.014 deg: suppresses bone micro-jitter
constexpr float kFovRecalibrateThresholdDeg = 1.5f;
constexpr float kSettledCameraDeltaRad = 0.00025f;
constexpr float kSettledDampingRatio = 0.04f;
constexpr float kSettledResidualMinRad = 0.001f;
constexpr float kSettledInputDriftMaxRad = 0.015f;
constexpr float kCalibrationConvergeGain = 0.75f;

struct Pending {
    Vec3 world{};
    Vec3 visibilityOrigin{};
    float dx = 0.0f;
    float dy = 0.0f;
    void* model = nullptr;
    void* worldModel = nullptr;
    void* camera = nullptr;
    uint64_t generation = 0;
    Clock::time_point sampled{};
    bool valid = false;
    bool hasVisibilityOrigin = false;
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
    float fov = -1.0f;
    float initialCameraYaw = 0.0f;
    float initialCameraPitch = 0.0f;
    float lastCameraYaw = 0.0f;
    float lastCameraPitch = 0.0f;
    float prevCommandYaw = 0.0f;
    float prevCommandPitch = 0.0f;
    float lastCommandYaw = 0.0f;
    float lastCommandPitch = 0.0f;
    uint8_t settledYawFrames = 0;
    uint8_t settledPitchFrames = 0;
    bool cameraYawResponded = false;
    bool cameraPitchResponded = false;
    bool hasLastCommand = false;
    bool hasPrevCommand = false;
    bool valid = false;
};

struct Smoothing {
    Clock::time_point lastApplied{};
    float elapsed = 0.0f;
    int32_t targetEntityId = 0;
};

std::mutex g_pendingMutex;
std::mutex g_initMutex;
Pending g_pending;
Calibration g_calibration;
Smoothing g_smoothing;
uint64_t g_nextGeneration = 0;
uint64_t g_consumedGeneration = 0;
float g_mouseCarryX = 0.0f;
float g_mouseCarryY = 0.0f;

std::atomic<Update> g_originalUpdate{nullptr};
std::atomic<bool> g_hooked{false};
std::atomic<bool> g_installing{false};
std::atomic<int64_t> g_lastMatchingCallback{0};
std::atomic<State> g_state{State::NoTarget};
std::atomic<uint64_t> g_scheduled{0};
std::atomic<uint64_t> g_callbacks{0};
std::atomic<uint64_t> g_attempts{0};
std::atomic<uint64_t> g_setters{0};
std::atomic<uint64_t> g_mouseInputs{0};
std::atomic<uint64_t> g_expired{0};

#ifdef RR_AIM_CONTROL_TESTING
bool g_testFocused = true;
bool g_testHeld = true;
Clock::time_point g_testNow{};
#endif

Clock::time_point Now() {
#ifdef RR_AIM_CONTROL_TESTING
    if (g_testNow != Clock::time_point{}) return g_testNow;
#endif
    return Clock::now();
}

int64_t Timestamp(Clock::time_point value) {
    return std::chrono::duration_cast<std::chrono::nanoseconds>(value.time_since_epoch()).count();
}

bool Finite(const Vec3& value) {
    return std::isfinite(value.x) && std::isfinite(value.y) && std::isfinite(value.z);
}

bool WithinRange(const Vec3& target) {
    if (!Finite(target) || !Finite(g_status.playerPos) ||
        !std::isfinite(g_cfg.aimMaxDistance) || g_cfg.aimMaxDistance <= 0.0f) {
        return false;
    }
    const double dx = static_cast<double>(target.x) - g_status.playerPos.x;
    const double dy = static_cast<double>(target.y) - g_status.playerPos.y;
    const double dz = static_cast<double>(target.z) - g_status.playerPos.z;
    const double maximum = static_cast<double>(g_cfg.aimMaxDistance);
    const double distanceSq = dx * dx + dy * dy + dz * dz;
    return std::isfinite(distanceSq) && distanceSq <= maximum * maximum;
}

float Wrapped(float angle) {
    return std::remainder(angle, kFullTurnRadians);
}

void SetState(State state) {
    g_state.store(state, std::memory_order_relaxed);
    if (state != State::Applied && state != State::WaitingInput) {
        g_status.aimLocked = false;
    }
}

bool Block(State state) {
    {
        std::lock_guard<std::mutex> lock(g_pendingMutex);
        g_calibration = {};
        g_smoothing = {};
    }
    g_mouseCarryX = 0.0f;
    g_mouseCarryY = 0.0f;
    SetState(state);
    return false;
}

bool Gates() {
    if (g_unloadRequested.load(std::memory_order_acquire) || !g_cfg.aimbotEnabled) {
        return Block(State::Disabled);
    }
    if (!g_status.hasLocalPlayer) return Block(State::WaitingPlayer);
    if (g_cfg.menuOpen) return Block(State::MenuOpen);

    DWORD foregroundPid = 0;
    if (HWND window = GetForegroundWindow()) {
        GetWindowThreadProcessId(window, &foregroundPid);
    }
    bool focused = foregroundPid == GetCurrentProcessId();
    bool held = !g_cfg.aimRequireKey || rr::input::IsKeyDown(g_cfg.aimKey, g_cfg.protectedLaunch);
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
        setter = il2cpp::FindMethod(klass, RR_S("SetRotation"), 3);
    }
    return setter;
}

bool IsAxisSettled(float camDelta, float residual, float inputDrift, float cmdStep, bool cameraResponded) {
    if (!cameraResponded) return false;
    if (cmdStep > 0.0005f) return false;
    if (inputDrift > kSettledInputDriftMaxRad) return false;
    const float absRes = std::fabs(residual);
    if (absRes <= kSettledResidualMinRad) return false;
    const float absCam = std::fabs(camDelta);
    // While Cinemachine is still damping toward the commanded rotation, the
    // rendered camera closes a meaningful fraction of the residual each frame.
    // Once both our command and the camera have settled (cam moves < 4% of the
    // residual), any remaining offset discrepancy is static framing error
    // (frame-0 flick lag, ADS settle, shoulder swap, or vehicle turn).
    return absCam <= kSettledCameraDeltaRad || absCam < kSettledDampingRatio * absRes;
}

void UpdateCalibrationLocked(
    const Pending& next,
    float camYaw,
    float camPitch,
    float inputYaw,
    float inputPitch,
    float liveFov)
{
    const float observedYawOffset = Wrapped(camYaw - inputYaw);
    const float observedPitchOffset = Wrapped(camPitch - inputPitch);
    const bool fovShifted = liveFov > 0.0f && g_calibration.fov > 0.0f &&
        std::fabs(liveFov - g_calibration.fov) > kFovRecalibrateThresholdDeg;

    if (!g_calibration.valid || g_calibration.model != next.model ||
        g_calibration.worldModel != next.worldModel || g_calibration.camera != next.camera ||
        fovShifted) {
        g_calibration = {};
        g_calibration.model = next.model;
        g_calibration.worldModel = next.worldModel;
        g_calibration.camera = next.camera;
        g_calibration.yawOffset = observedYawOffset;
        g_calibration.pitchOffset = observedPitchOffset;
        g_calibration.fov = liveFov;
        g_calibration.initialCameraYaw = camYaw;
        g_calibration.initialCameraPitch = camPitch;
        g_calibration.lastCameraYaw = camYaw;
        g_calibration.lastCameraPitch = camPitch;
        g_calibration.valid = true;
        g_smoothing = {};
        return;
    }

    if (liveFov > 0.0f && g_calibration.fov <= 0.0f) {
        g_calibration.fov = liveFov;
    }

    if (std::fabs(Wrapped(camYaw - g_calibration.initialCameraYaw)) > 0.002f) {
        g_calibration.cameraYawResponded = true;
    }
    if (std::fabs(Wrapped(camPitch - g_calibration.initialCameraPitch)) > 0.002f) {
        g_calibration.cameraPitchResponded = true;
    }

    if (g_calibration.hasLastCommand && g_calibration.hasPrevCommand) {
        const float camDeltaYaw = Wrapped(camYaw - g_calibration.lastCameraYaw);
        const float camDeltaPitch = Wrapped(camPitch - g_calibration.lastCameraPitch);
        const float cmdStepYaw = std::fabs(Wrapped(g_calibration.lastCommandYaw - g_calibration.prevCommandYaw));
        const float cmdStepPitch = std::fabs(Wrapped(g_calibration.lastCommandPitch - g_calibration.prevCommandPitch));
        const float inputDriftYaw = std::fabs(Wrapped(inputYaw - g_calibration.lastCommandYaw));
        const float inputDriftPitch = std::fabs(Wrapped(inputPitch - g_calibration.lastCommandPitch));
        const float resYaw = Wrapped(observedYawOffset - g_calibration.yawOffset);
        const float resPitch = Wrapped(observedPitchOffset - g_calibration.pitchOffset);

        if (IsAxisSettled(camDeltaYaw, resYaw, inputDriftYaw, cmdStepYaw, g_calibration.cameraYawResponded)) {
            if (g_calibration.settledYawFrames < 255) ++g_calibration.settledYawFrames;
            if (g_calibration.settledYawFrames >= 2) {
                g_calibration.yawOffset = Wrapped(g_calibration.yawOffset + resYaw * kCalibrationConvergeGain);
            }
        } else {
            g_calibration.settledYawFrames = 0;
        }

        if (IsAxisSettled(camDeltaPitch, resPitch, inputDriftPitch, cmdStepPitch, g_calibration.cameraPitchResponded)) {
            if (g_calibration.settledPitchFrames < 255) ++g_calibration.settledPitchFrames;
            if (g_calibration.settledPitchFrames >= 2) {
                g_calibration.pitchOffset = Wrapped(g_calibration.pitchOffset + resPitch * kCalibrationConvergeGain);
            }
        } else {
            g_calibration.settledPitchFrames = 0;
        }
    }

    g_calibration.lastCameraYaw = camYaw;
    g_calibration.lastCameraPitch = camPitch;
}

bool SetRotation(void* model, const Pending& target, float alpha, float& outYaw, float& outPitch) {
    Vec3 forward{}, right{}, up{}, cameraPosition{};
    if (!il2cpp::GetMainCameraBasis(forward, right, up, cameraPosition) ||
        !Finite(forward) || !Finite(cameraPosition)) {
        return false;
    }

    const float dx = target.world.x - cameraPosition.x;
    const float dy = target.world.y - cameraPosition.y;
    const float dz = target.world.z - cameraPosition.z;
    if (!std::isfinite(dx) || !std::isfinite(dy) || !std::isfinite(dz)) return false;

    const float horizontal = std::hypot(dx, dz);
    const float forwardHorizontal = std::hypot(forward.x, forward.z);
    if (horizontal <= 0.0001f || forwardHorizontal <= 0.0001f) return false;

    float yaw = 0.0f;
    float pitch = 0.0f;
    float roll = 0.0f;
    if (!il2cpp::SafeRead<float>(model, offsets::field::RotInput_Yaw, &yaw) ||
        !il2cpp::SafeRead<float>(model, offsets::field::RotInput_Pitch, &pitch) ||
        !il2cpp::SafeRead<float>(model, offsets::field::RotInput_Roll, &roll) ||
        !std::isfinite(yaw) || !std::isfinite(pitch) || !std::isfinite(roll)) {
        return false;
    }

    // PlayerRotationInputModel and LookInputUpdater exchange native radians.
    const float targetYaw = std::atan2(dx, dz);
    const float targetPitch = -std::atan2(dy, horizontal);
    const float currentPitch = Wrapped(pitch);
    const float yawError = Wrapped(targetYaw - target.cameraYawOffset - yaw);
    const float pitchError = Wrapped(targetPitch - target.cameraPitchOffset - currentPitch);

    // Suppress sub-pixel micro-jitter when smoothing is active and crosshair is
    // already locked squarely onto the target point.
    if (g_cfg.aimSmooth > 1.0f &&
        std::fabs(yawError) < kMicroDeadzoneRadians &&
        std::fabs(pitchError) < kMicroDeadzoneRadians) {
        outYaw = yaw;
        outPitch = currentPitch;
        return true;
    }

    const float nextYaw = yaw + yawError * alpha;
    const float nextPitch = std::clamp(
        Wrapped(currentPitch + pitchError * alpha),
        -kPitchLimitRadians, kPitchLimitRadians);
    if (!std::isfinite(nextYaw) || !std::isfinite(nextPitch)) return false;

    using Setter = void (*)(void*, float, float, float, const void*);
    const auto* method = RotationSetter(model);
    auto function = reinterpret_cast<Setter>(il2cpp::GetMethodPointer(method));
    if (!function) return false;
    if (!il2cpp::RunGuarded([&]() { function(model, nextYaw, nextPitch, roll, method); })) {
        return false;
    }

    outYaw = nextYaw;
    outPitch = nextPitch;
    if (g_setters.fetch_add(1, std::memory_order_relaxed) == 0) {
        diagnostics::Log(
            "Aim correction (radians): input yaw=%.5f pitch=%.5f; output yaw=%.5f pitch=%.5f; offset yaw=%.5f pitch=%.5f",
            yaw, pitch, nextYaw, nextPitch, target.cameraYawOffset, target.cameraPitchOffset);
    }
    return true;
}

bool SendMouse(const Pending& target, float alpha) {
    if (std::fabs(target.dx) < 0.5f && std::fabs(target.dy) < 0.5f) {
        g_mouseCarryX = 0.0f;
        g_mouseCarryY = 0.0f;
        return true;
    }
    // Drop accumulated fractional carry when error reverses sign to avoid oscillation.
    if (target.dx * g_mouseCarryX < 0.0f) g_mouseCarryX = 0.0f;
    if (target.dy * g_mouseCarryY < 0.0f) g_mouseCarryY = 0.0f;

    const float x = std::clamp(target.dx * alpha + g_mouseCarryX, -kMaxMouseStep, kMaxMouseStep);
    const float y = std::clamp(target.dy * alpha + g_mouseCarryY, -kMaxMouseStep, kMaxMouseStep);
    const LONG mx = static_cast<LONG>(std::lround(x));
    const LONG my = static_cast<LONG>(std::lround(y));
    if (mx == 0 && my == 0) {
        g_mouseCarryX = x;
        g_mouseCarryY = y;
        return false;
    }
    if (g_cfg.protectedLaunch) return false;
    INPUT input{};
    input.type = INPUT_MOUSE;
    input.mi.dx = mx;
    input.mi.dy = my;
    input.mi.dwFlags = MOUSEEVENTF_MOVE;
    using SendInputFn = UINT(WINAPI*)(UINT, LPINPUT, int);
    static SendInputFn s_sendInput = []() -> SendInputFn {
        HMODULE u32 = GetModuleHandleW(RR_WS(L"user32.dll"));
        return u32 ? reinterpret_cast<SendInputFn>(GetProcAddress(u32, RR_S("SendInput"))) : nullptr;
    }();
    if (!s_sendInput || s_sendInput(1, &input, sizeof(input)) != 1) return false;
    g_mouseCarryX = x - static_cast<float>(mx);
    g_mouseCarryY = y - static_cast<float>(my);
    ++g_mouseInputs;
    return true;
}

float SmoothingAlpha(Smoothing& smoothing, Clock::time_point now, int32_t entityId) {
    const float gap = std::chrono::duration<float>(now - smoothing.lastApplied).count();
    const bool continuing = smoothing.lastApplied != Clock::time_point{} &&
        smoothing.targetEntityId == entityId && gap <= kAimRestartGapSeconds;
    const float dt = continuing ? std::clamp(gap, 0.0f, 2.0f * kNominalStepSeconds) : kNominalStepSeconds;
    const float rampStart = continuing ? smoothing.elapsed : 0.0f;
    const float rampEnd = (std::min)(rampStart + dt, kAimEaseInSeconds);
    // Integrate linear responsiveness ramp over this step so ease-in stays
    // rate-independent across arbitrary frame intervals.
    const float rampTime = rampEnd - rampStart;
    const float rampGain = (rampStart + rampEnd) / (2.0f * kAimEaseInSeconds);
    const float effectiveDt = dt - rampTime * (1.0f - rampGain);
    smoothing = {now, rampEnd, entityId};

    const float smooth = (std::max)(1.0f, g_cfg.aimSmooth);
    return smooth <= 1.0f ? 1.0f : -std::expm1(-effectiveDt * kNominalHz / smooth);
}

bool Apply(void* model, bool allowMouse) {
    if (!Gates()) return false;
    Pending target;
    Smoothing smoothing;
    {
        std::lock_guard<std::mutex> lock(g_pendingMutex);
        target = g_pending;
        smoothing = g_smoothing;
    }
    if (!target.valid) return false;

    const auto now = Now();
    if (std::chrono::duration<double>(now - target.sampled).count() > kTargetLifetimeSeconds) {
        ++g_expired;
        SetState(State::Stale);
        return false;
    }
    if (!model || target.model != model || model != g_status.playerRotationInput ||
        target.worldModel != g_status.battleEntities || target.camera != g_status.mainCamera) {
        return Block(State::InvalidModel);
    }
    if (!WithinRange(target.world)) return Block(State::OutOfRange);
    if (target.generation == g_consumedGeneration) return g_status.aimLocked;

    if (g_cfg.aimIgnoreBehindWalls) {
        Vec3 origin{};
        bool haveOrigin = target.hasVisibilityOrigin && Finite(target.visibilityOrigin);
        if (haveOrigin) {
            origin = target.visibilityOrigin;
        } else {
            Vec3 forward{}, right{}, up{};
            if (!il2cpp::GetMainCameraBasis(forward, right, up, origin) || !Finite(origin)) {
                return Block(State::VisibilityUnavailable);
            }
        }
        const auto visibility = target_visibility::Check(origin, target.world, target.targetEntityId);
        if (visibility != target_visibility::Result::Clear) {
            return Block(visibility == target_visibility::Result::Blocked
                ? State::Obstructed : State::VisibilityUnavailable);
        }
    }

    ++g_attempts;
    const float alpha = SmoothingAlpha(smoothing, now, target.targetEntityId);
    float appliedYaw = 0.0f;
    float appliedPitch = 0.0f;
    const bool rotated = SetRotation(model, target, alpha, appliedYaw, appliedPitch);
    const bool applied = rotated || (allowMouse && SendMouse(target, alpha));
    if (!applied) {
        SetState(State::InputRejected);
        return false;
    }

    g_consumedGeneration = target.generation;
    {
        std::lock_guard<std::mutex> lock(g_pendingMutex);
        if (g_pending.valid && g_pending.generation == target.generation) {
            g_smoothing = smoothing;
            if (rotated && g_calibration.valid && g_calibration.model == model) {
                if (g_calibration.hasLastCommand) {
                    g_calibration.prevCommandYaw = g_calibration.lastCommandYaw;
                    g_calibration.prevCommandPitch = g_calibration.lastCommandPitch;
                    g_calibration.hasPrevCommand = true;
                }
                g_calibration.lastCommandYaw = appliedYaw;
                g_calibration.lastCommandPitch = appliedPitch;
                g_calibration.hasLastCommand = true;
            }
        }
    }
    g_status.aimLocked = true;
    SetState(State::Applied);
    return true;
}

void HookLookInputUpdate(void* updater, const void* method) {
    while (g_installing.load(std::memory_order_acquire)) SwitchToThread();
    ++g_callbacks;
    if (g_cfg.aimbotEnabled && !g_unloadRequested.load(std::memory_order_acquire)) {
        void* model = nullptr;
        il2cpp::SafeRead<void*>(updater, kConsumerRotationModel, &model);
        if (model && model == g_status.playerRotationInput) {
            g_lastMatchingCallback.store(Timestamp(Now()), std::memory_order_release);
            Apply(model, false);
        }
    }
    if (const auto original = g_originalUpdate.load(std::memory_order_acquire)) {
        original(updater, method);
    }
}

} // namespace

bool Initialize() {
    std::lock_guard<std::mutex> lock(g_initMutex);
    if (g_hooked.load(std::memory_order_acquire)) return true;
    if (!il2cpp::g_api.initialized || g_unloadRequested.load(std::memory_order_acquire)) return false;

    auto* klass = il2cpp::FindClass(RR_S("Battle.dll"), RR_S("Game.Battle.Inputs.Updaters"), RR_S("LookInputUpdater"));
    const auto* method = il2cpp::FindMethod(klass, RR_S("Update"), 0);
    void* target = il2cpp::GetMethodPointer(method);
    if (!target) return false;

    void* original = nullptr;
    bool installed = false;
    const char* mode = "inline";
    g_installing.store(true, std::memory_order_release);
    if (g_cfg.allowInlineFallbacks && !g_cfg.protectedLaunch) {
        installed = hooks::InstallInlineHook(
            reinterpret_cast<uintptr_t>(target),
            reinterpret_cast<void*>(&HookLookInputUpdate),
            &original);
    } else {
        // LookInputUpdater implements Core.Updater.IUpdater (Flags: 0x1e6) and is
        // dispatched through the heap-allocated Il2CppClass vtable with zero .text writes.
        installed = il2cpp::PatchClassVirtualSlot(
            klass, method, reinterpret_cast<void*>(&HookLookInputUpdate), &original);
        if (auto* iUpdater = il2cpp::FindClassAnyImage(RR_S("Core.Updater"), RR_S("IUpdater"))) {
            if (il2cpp::PatchClassInterfaceSlot(
                    klass, iUpdater, 0, reinterpret_cast<void*>(&HookLookInputUpdate), &original, method)) {
                installed = true;
            }
        }
        if (installed) {
            // Avoid MethodInfo metadata writes under a live EAC session.
            if (!g_cfg.protectedLaunch) {
                il2cpp::SetMethodPointer(method, reinterpret_cast<void*>(&HookLookInputUpdate), &original);
            }
            mode = "vtable";
        }
    }
    if (installed && original) {
        g_originalUpdate.store(reinterpret_cast<Update>(original), std::memory_order_release);
        g_lastMatchingCallback.store(Timestamp(Now()), std::memory_order_release);
        g_hooked.store(true, std::memory_order_release);
    }
    g_installing.store(false, std::memory_order_release);
    if (!g_hooked.load(std::memory_order_acquire)) return false;
    diagnostics::Log("Aim input consumer connected (%s): LookInputUpdater.Update", mode);
    return true;
}

void Schedule(const Vec3& worldTarget, float screenDx, float screenDy, int32_t targetEntityId,
              const Vec3* visibilityOrigin) {
    if (!Gates()) {
        std::lock_guard<std::mutex> lock(g_pendingMutex);
        g_pending.valid = false;
        return;
    }
    if (!Finite(worldTarget) || !std::isfinite(screenDx) || !std::isfinite(screenDy)) {
        Clear();
        return;
    }
    if (!WithinRange(worldTarget)) {
        Clear();
        SetState(State::OutOfRange);
        return;
    }

    Pending next{};
    next.world = worldTarget;
    next.dx = screenDx;
    next.dy = screenDy;
    next.model = g_status.playerRotationInput;
    next.worldModel = g_status.battleEntities;
    next.camera = g_status.mainCamera;
    next.targetEntityId = targetEntityId;
    if (visibilityOrigin && Finite(*visibilityOrigin)) {
        next.visibilityOrigin = *visibilityOrigin;
        next.hasVisibilityOrigin = true;
    }
    next.ownerThread = GetCurrentThreadId();
    next.sampled = Now();

    Vec3 forward{}, right{}, up{}, position{};
    float inputYaw = 0.0f;
    float inputPitch = 0.0f;
    if (!next.camera || !il2cpp::GetMainCameraBasis(forward, right, up, position) ||
        !Finite(forward) || !Finite(position) || std::hypot(forward.x, forward.z) <= 0.0001f ||
        !il2cpp::SafeRead<float>(next.model, offsets::field::RotInput_Yaw, &inputYaw) ||
        !il2cpp::SafeRead<float>(next.model, offsets::field::RotInput_Pitch, &inputPitch) ||
        !std::isfinite(inputYaw) || !std::isfinite(inputPitch)) {
        Clear();
        SetState(State::InputRejected);
        return;
    }

    const float camYaw = std::atan2(forward.x, forward.z);
    const float camPitch = -std::atan2(forward.y, std::hypot(forward.x, forward.z));
    float liveFov = -1.0f;
    il2cpp::GetCameraFov(next.camera, liveFov);
    {
        std::lock_guard<std::mutex> lock(g_pendingMutex);
        UpdateCalibrationLocked(next, camYaw, camPitch, inputYaw, inputPitch, liveFov);
        if (g_pending.valid && g_pending.targetEntityId != 0 &&
            next.targetEntityId != g_pending.targetEntityId) {
            g_mouseCarryX = 0.0f;
            g_mouseCarryY = 0.0f;
        }
        next.cameraYawOffset = g_calibration.yawOffset;
        next.cameraPitchOffset = g_calibration.pitchOffset;
        next.valid = true;
        next.generation = ++g_nextGeneration;
        g_pending = next;
    }
    ++g_scheduled;
    if (Gates()) SetState(State::WaitingInput);
}

void Clear(State reason) {
    {
        std::lock_guard<std::mutex> lock(g_pendingMutex);
        g_pending.valid = false;
        g_calibration = {};
        g_smoothing = {};
    }
    g_status.aimLocked = false;
    g_mouseCarryX = 0.0f;
    g_mouseCarryY = 0.0f;
    SetState(reason);
}

bool ApplyPendingOnMainThread() {
    if (!Gates()) return false;
    const auto age = static_cast<double>(Timestamp(Now()) -
        g_lastMatchingCallback.load(std::memory_order_acquire)) * 1.0e-9;
    if (g_hooked.load(std::memory_order_acquire) && age <= kConsumerTimeoutSeconds) {
        return g_status.aimLocked;
    }
    return Apply(g_status.playerRotationInput, !g_cfg.protectedLaunch);
}

void Unhook() {
    std::lock_guard<std::mutex> lock(g_initMutex);
    Clear(State::Disabled);
    if (!g_hooked.load(std::memory_order_acquire)) return;
    hooks::RemovePointerHooksForDetour(reinterpret_cast<void*>(&HookLookInputUpdate));
    g_originalUpdate.store(nullptr, std::memory_order_release);
    g_hooked.store(false, std::memory_order_release);
}

void ShutdownOnMainThread() {
    if (g_cfg.protectedLaunch) {
        Unhook();
    } else {
        Clear();
    }
}

Diagnostics GetDiagnostics() {
    return {
        g_scheduled.load(), g_callbacks.load(), g_attempts.load(), g_setters.load(),
        g_mouseInputs.load(), g_expired.load(), g_hooked.load(), g_state.load()
    };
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
        case State::OutOfRange: return "target outside range limit";
        case State::Obstructed: return "target behind obstruction";
        case State::VisibilityUnavailable: return "obstacle check unavailable";
        case State::WaitingPlayer: return "waiting for local actor";
        case State::WaitingCamera: return "waiting for view";
        case State::EntitiesUnavailable: return "entity list unavailable";
        case State::OutsideFov: return "targets outside aim circle";
        case State::TeamFiltered: return "targets filtered as allies";
        case State::CivilianFiltered: return "targets filtered as civilians";
        case State::DeadFiltered: return "targets filtered as dead";
        case State::ProjectionUnavailable: return "target point outside view";
        case State::HeadUnavailable: return "target head pose unavailable";
    }
    return "unknown";
}

#ifdef RR_AIM_CONTROL_TESTING
namespace testing {
void SetGates(bool focused, bool held) {
    g_testFocused = focused;
    g_testHeld = held;
}
void AdvanceTime(uint32_t milliseconds) {
    g_testNow = Now() + std::chrono::milliseconds(milliseconds);
}
} // namespace testing
#endif

} // namespace rr::aim_control
