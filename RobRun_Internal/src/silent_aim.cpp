#include "silent_aim.h"
#include "diagnostics.h"
#include "hook_engine.h"
#include "il2cpp.h"
#include "target_visibility.h"
#include "obf_str.h"
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <mutex>

namespace rr::silent_aim {
namespace {
using Clock = std::chrono::steady_clock;
using Capture = bool (*)(void*, int64_t, void*, const void*);
using UpdaterUpdate = void (*)(void*, const void*);
// Verified against BattleInputModel and TryGetInputData in the installed build.
// This input record feeds both local prediction and transmitted battle input.
constexpr uint32_t kLookDirection = 0x18;
constexpr uint32_t kLookChanged = 0x32;
constexpr uint32_t kIsShot = 0x34;
constexpr uint32_t kShotLookOffset = 0x38;
constexpr uint32_t kValueTypeHeader = 0x10;
constexpr double kTargetLifetimeSeconds = 0.15;
constexpr float kMinimumDistanceSquared = 0.0001f;
struct Angles { float yaw = 0.0f, pitch = 0.0f; };
struct TripodData {
    float height = 0.0f;
    Vec3 shoulder{};
    float hand = 0.0f;
    float distance = 0.0f;
    bool isLeftShoulder = false;
};
struct UpdaterLayout {
    uint32_t battleInputModel = 0;
    uint32_t battleInputDataModel = 0;
    uint32_t hasNewInputData = 0;
    uint32_t inputData = 0;
    uint32_t isLookDirectionInput = 0;
    uint32_t lx = 0;
    uint32_t ly = 0;
    uint32_t isShotInput = 0;
    uint32_t shotLookOffset = 0;
    bool valid = false;
};
struct Pending {
    Vec3 point{};
    void* world = nullptr;
    void* player = nullptr;
    void* rotation = nullptr;
    void* camera = nullptr;
    void* input = nullptr;
    DWORD ownerThread = 0;
    Clock::time_point sampled{};
    bool valid = false;
    int32_t targetEntityId = 0;
};
std::mutex g_pendingMutex, g_initializeMutex;
Pending g_pending;
UpdaterLayout g_updaterLayout;
std::atomic<Capture> g_original{nullptr};
std::atomic<UpdaterUpdate> g_originalUpdater{nullptr};
std::atomic<bool> g_installing{false}, g_hooked{false};
std::atomic<State> g_state{State::NoTarget};
std::atomic<uint64_t> g_scheduled{0}, g_callbacks{0}, g_shots{0},
    g_redirected{0}, g_restored{0}, g_expired{0};
// Reentrancy guard for the capture callback. Plain static: a manually mapped
// image has no TLS directory, so thread_local here reads a foreign TLS block.
bool g_insideCapture = false;
#ifdef RR_SILENT_AIM_TESTING
bool g_testFocused = true;
Clock::duration g_testElapsed{};
#endif

Clock::time_point Now() {
    auto value = Clock::now();
#ifdef RR_SILENT_AIM_TESTING
    value += g_testElapsed;
#endif
    return value;
}
bool Finite(const Vec3& point) {
    return std::isfinite(point.x) && std::isfinite(point.y) && std::isfinite(point.z);
}
void SetState(State state) { g_state.store(state, std::memory_order_relaxed); }
void Invalidate(State state) {
    { std::lock_guard<std::mutex> lock(g_pendingMutex); g_pending.valid = false; }
    SetState(state);
}
bool Gates() {
    if (g_unloadRequested.load(std::memory_order_acquire) || !g_cfg.silentAimEnabled ||
        !g_status.hasLocalPlayer) { Invalidate(State::Disabled); return false; }
    if (g_cfg.menuOpen) { Invalidate(State::MenuOpen); return false; }
    DWORD pid = 0;
    if (HWND foreground = GetForegroundWindow()) GetWindowThreadProcessId(foreground, &pid);
    bool focused = pid == GetCurrentProcessId();
#ifdef RR_SILENT_AIM_TESTING
    focused = g_testFocused;
#endif
    if (!focused) { Invalidate(State::Unfocused); return false; }
    return true;
}
void* LocalInput() {
    void* input = nullptr;
    return g_status.battleModel && il2cpp::SafeRead<void*>(g_status.battleModel,
        offsets::field::BattleModel_BattleInputModel, &input) ? input : nullptr;
}
bool LayoutMatches(il2cpp::Il2CppClass* klass) {
    if (!klass || !il2cpp::g_api.class_get_field_from_name || !il2cpp::g_api.field_get_offset) return false;
    static constexpr struct { rr::obf::FixedBlob<char, 64> name; uint32_t offset; } fields[]{
        {RR_TBL("_lookDirection"), kLookDirection}, {RR_TBL("<IsLookDirectionChanged>k__BackingField"), kLookChanged},
        {RR_TBL("<IsShot>k__BackingField"), kIsShot}, {RR_TBL("<ShotLookOffset>k__BackingField"), kShotLookOffset}
    };
    bool matched = true;
    if (!il2cpp::RunGuarded([&]() {
        for (const auto& expected : fields) {
            const auto dec = expected.name.Dec();
            const auto* field = il2cpp::g_api.class_get_field_from_name(klass, dec.c_str());
            if (!field || il2cpp::g_api.field_get_offset(const_cast<il2cpp::FieldInfo*>(field)) != expected.offset) {
                matched = false;
                return;
            }
        }
    })) return false;
    return matched;
}

bool ResolveFieldOffset(il2cpp::Il2CppClass* klass, const char* name, uint32_t& outOffset);

bool TryReadTripodData(bool crouching, TripodData& outTripod) {
    outTripod = {};
    if (!g_status.battleCharacter) return false;
    void* privateModel = nullptr;
    if (!il2cpp::SafeRead<void*>(g_status.battleCharacter, offsets::field::BattleChar_PrivateModel, &privateModel) ||
        !privateModel) {
        return false;
    }

    static uintptr_t s_layoutBase = 0;
    static bool s_layoutResolved = false;
    static bool s_layoutOk = false;
    static uint32_t s_offCameraModel = 0;
    static uint32_t s_offConfig = 0;
    static uint32_t s_offAimingModel = 0;
    static uint32_t s_offWeaponModel = 0;
    static uint32_t s_offAimModeModel = 0;
    static uint32_t s_offCameraStand = 0;
    static uint32_t s_offCameraCrouch = 0;
    static uint32_t s_offAimCamStand = 0;
    static uint32_t s_offAimCamCrouch = 0;
    static uint32_t s_offHeight = 0;
    static uint32_t s_offShoulder = 0;
    static uint32_t s_offHand = 0;
    static uint32_t s_offDistance = 0;
    static bool s_hasDistance = false;
    static bool s_adsLayoutOk = false;
    static const il2cpp::MethodInfo* s_getIsLeftShoulder = nullptr;
    static void* s_getIsLeftShoulderFn = nullptr;
    static const il2cpp::MethodInfo* s_getIsAimed = nullptr;
    static void* s_getIsAimedFn = nullptr;
    static const il2cpp::MethodInfo* s_getAimMode = nullptr;
    static void* s_getAimModeFn = nullptr;
    static const il2cpp::MethodInfo* s_getAimCamera = nullptr;
    static void* s_getAimCameraFn = nullptr;
    static const il2cpp::MethodInfo* s_getWeaponHasValue = nullptr;
    static void* s_getWeaponHasValueFn = nullptr;
    static const il2cpp::MethodInfo* s_getWeaponValue = nullptr;
    static void* s_getWeaponValueFn = nullptr;
    static uint32_t s_offAimModeCameraFunc = 0;

    if (s_layoutBase != il2cpp::g_api.base) {
        s_layoutBase = il2cpp::g_api.base;
        s_layoutResolved = false;
        s_layoutOk = false;
        s_offCameraModel = s_offConfig = s_offAimingModel = 0;
        s_offWeaponModel = s_offAimModeModel = 0;
        s_offCameraStand = s_offCameraCrouch = 0;
        s_offAimCamStand = s_offAimCamCrouch = 0;
        s_offAimModeCameraFunc = 0;
        s_offHeight = s_offShoulder = s_offHand = s_offDistance = 0;
        s_hasDistance = false;
        s_adsLayoutOk = false;
        s_getIsLeftShoulder = nullptr;
        s_getIsLeftShoulderFn = nullptr;
        s_getIsAimed = nullptr;
        s_getIsAimedFn = nullptr;
        s_getAimMode = nullptr;
        s_getAimModeFn = nullptr;
        s_getAimCamera = nullptr;
        s_getAimCameraFn = nullptr;
        s_getWeaponHasValue = nullptr;
        s_getWeaponHasValueFn = nullptr;
        s_getWeaponValue = nullptr;
        s_getWeaponValueFn = nullptr;
    }
    if (!s_layoutResolved) {
        s_layoutResolved = true;
        il2cpp::Il2CppClass* privateClass = nullptr;
        il2cpp::SafeReadPtr(privateModel, reinterpret_cast<void**>(&privateClass));
        auto* camClass = il2cpp::FindClass(RR_S("Models.dll"), RR_S("Models.Models.BattleCharacterCamera"), RR_S("BattleCharacterCameraModel"));
        auto* aimingClass = il2cpp::FindClass(RR_S("Models.dll"), RR_S("Models.Models.Aiming"), RR_S("AimingModel"));
        auto* cfgClass = il2cpp::FindClass(RR_S("Models.dll"), RR_S("Models.References.Character"), RR_S("BattleCharacterConfig"));
        auto* tripodClass = il2cpp::FindClass(RR_S("Models.dll"), RR_S("Models.References"), RR_S("TripodDescription"));
        uint32_t heightBoxed = 0, shoulderBoxed = 0, handBoxed = 0, distBoxed = 0;
        if (privateClass && camClass && cfgClass && tripodClass &&
            ResolveFieldOffset(privateClass, RR_S("<CameraModel>k__BackingField"), s_offCameraModel) &&
            ResolveFieldOffset(camClass, RR_S("_battleCharacterConfig"), s_offConfig) &&
            ResolveFieldOffset(camClass, RR_S("_aimingModel"), s_offAimingModel) &&
            ResolveFieldOffset(cfgClass, RR_S("<CameraStand>k__BackingField"), s_offCameraStand) &&
            ResolveFieldOffset(cfgClass, RR_S("<CameraCrouch>k__BackingField"), s_offCameraCrouch) &&
            ResolveFieldOffset(tripodClass, RR_S("<Height>k__BackingField"), heightBoxed) &&
            ResolveFieldOffset(tripodClass, RR_S("<ShoulderOffset>k__BackingField"), shoulderBoxed) &&
            ResolveFieldOffset(tripodClass, RR_S("<Hand>k__BackingField"), handBoxed)) {
            s_offHeight = heightBoxed - kValueTypeHeader;
            s_offShoulder = shoulderBoxed - kValueTypeHeader;
            s_offHand = handBoxed - kValueTypeHeader;
            if (ResolveFieldOffset(tripodClass, RR_S("<Distance>k__BackingField"), distBoxed)) {
                s_offDistance = distBoxed - kValueTypeHeader;
                s_hasDistance = true;
            }
            s_getIsLeftShoulder = il2cpp::FindMethod(camClass, RR_S("get_IsLeftShoulder"), 0);
            s_getIsLeftShoulderFn = il2cpp::GetMethodPointer(s_getIsLeftShoulder);
            if (aimingClass) {
                s_getIsAimed = il2cpp::FindMethod(aimingClass, RR_S("get_IsAimed"), 0);
                s_getIsAimedFn = il2cpp::GetMethodPointer(s_getIsAimed);
            }
            auto* aimModeModelClass = il2cpp::FindClass(RR_S("Models.dll"), RR_S("Models.Models.WeaponAimModeModel"), RR_S("WeaponAimModeModel"));
            auto* aimModeDescClass = il2cpp::FindClass(RR_S("Models.dll"), RR_S("Models.References.Weapon"), RR_S("WeaponAimModeDescription"));
            auto* aimCamDescClass = il2cpp::FindClass(RR_S("Models.dll"), RR_S("Models.References.Weapon"), RR_S("WeaponAimCameraDescription"));
            auto* weaponModelClass = il2cpp::FindClass(RR_S("Models.dll"), RR_S("Models.Models.WeaponModel"), RR_S("WeaponModel"));
            if (aimModeModelClass && aimModeDescClass && aimCamDescClass && weaponModelClass &&
                ResolveFieldOffset(camClass, RR_S("_weaponModel"), s_offWeaponModel) &&
                ResolveFieldOffset(camClass, RR_S("_aimModeModel"), s_offAimModeModel) &&
                ResolveFieldOffset(aimCamDescClass, RR_S("<Stand>k__BackingField"), s_offAimCamStand) &&
                ResolveFieldOffset(aimCamDescClass, RR_S("<Crouch>k__BackingField"), s_offAimCamCrouch)) {
                (void)ResolveFieldOffset(aimModeDescClass, RR_S("<CameraFunc>k__BackingField"), s_offAimModeCameraFunc);
                s_getAimMode = il2cpp::FindMethod(aimModeModelClass, RR_S("GetMode"), 2);
                s_getAimModeFn = il2cpp::GetMethodPointer(s_getAimMode);
                s_getAimCamera = il2cpp::FindMethod(aimModeDescClass, RR_S("get_Camera"), 0);
                s_getAimCameraFn = il2cpp::GetMethodPointer(s_getAimCamera);
                s_getWeaponHasValue = il2cpp::FindMethod(weaponModelClass, RR_S("get_HasValue"), 0);
                s_getWeaponHasValueFn = il2cpp::GetMethodPointer(s_getWeaponHasValue);
                s_getWeaponValue = il2cpp::FindMethod(weaponModelClass, RR_S("get_Value"), 0);
                s_getWeaponValueFn = il2cpp::GetMethodPointer(s_getWeaponValue);
                s_adsLayoutOk = (s_getAimModeFn != nullptr && s_getAimCameraFn != nullptr &&
                                 s_getWeaponHasValueFn != nullptr && s_getWeaponValueFn != nullptr);
            }
            s_layoutOk = (s_getIsLeftShoulderFn != nullptr);
        }
    }
    if (!s_layoutOk) return false;

    void* cameraModel = nullptr;
    void* charConfig = nullptr;
    if (!il2cpp::SafeRead<void*>(privateModel, s_offCameraModel, &cameraModel) || !cameraModel ||
        !il2cpp::SafeRead<void*>(cameraModel, s_offConfig, &charConfig) || !charConfig) {
        return false;
    }

    using fnGetBool = bool (*)(void*, const void*);
    bool isAimed = false;
    void* aimingModel = nullptr;
    if (s_getIsAimedFn &&
        il2cpp::SafeRead<void*>(cameraModel, s_offAimingModel, &aimingModel) && aimingModel) {
        il2cpp::RunGuarded([&]() {
            isAimed = reinterpret_cast<fnGetBool>(s_getIsAimedFn)(aimingModel, s_getIsAimed);
        });
    }

    bool isLeft = false;
    if (!il2cpp::RunGuarded([&]() {
            isLeft = reinterpret_cast<fnGetBool>(s_getIsLeftShoulderFn)(cameraModel, s_getIsLeftShoulder);
        })) {
        return false;
    }

    void* tripodOwner = charConfig;
    uint32_t tripodBase = crouching ? s_offCameraCrouch : s_offCameraStand;
    if (isAimed) {
        if (!s_adsLayoutOk) return false;
        void* aimModeModel = nullptr;
        void* weaponModel = nullptr;
        if (!il2cpp::SafeRead<void*>(cameraModel, s_offAimModeModel, &aimModeModel) || !aimModeModel ||
            !il2cpp::SafeRead<void*>(cameraModel, s_offWeaponModel, &weaponModel) || !weaponModel) {
            return false;
        }
        // WeaponModel might be a runtime wrapper or different IWeaponModel impl;
        // prefer methods on its actual runtime class when resolvable.
        const il2cpp::MethodInfo* hasValMethod = s_getWeaponHasValue;
        void* hasValFnPtr = s_getWeaponHasValueFn;
        const il2cpp::MethodInfo* getValMethod = s_getWeaponValue;
        void* getValFnPtr = s_getWeaponValueFn;
        il2cpp::Il2CppClass* weaponClass = nullptr;
        if (il2cpp::SafeReadPtr(weaponModel, reinterpret_cast<void**>(&weaponClass)) && weaponClass) {
            if (const auto* mHas = il2cpp::FindMethod(weaponClass, RR_S("get_HasValue"), 0)) {
                if (void* p = il2cpp::GetMethodPointer(mHas)) { hasValMethod = mHas; hasValFnPtr = p; }
            }
            if (const auto* mVal = il2cpp::FindMethod(weaponClass, RR_S("get_Value"), 0)) {
                if (void* p = il2cpp::GetMethodPointer(mVal)) { getValMethod = mVal; getValFnPtr = p; }
            }
        }
        if (!hasValFnPtr || !getValFnPtr) return false;

        using fnGetHasWeapon = bool (*)(void*, const void*);
        using fnGetWeapon = void* (*)(void*, const void*);
        using fnGetMode = void* (*)(void*, void*, const void*);
        using fnGetCam = void* (*)(void*, const void*);
        bool hasWeapon = false;
        void* weaponDesc = nullptr;
        void* aimModeDesc = nullptr;
        void* aimCamDesc = nullptr;
        if (!il2cpp::RunGuarded([&]() {
                hasWeapon = reinterpret_cast<fnGetHasWeapon>(hasValFnPtr)(weaponModel, hasValMethod);
                if (!hasWeapon) return;
                weaponDesc = reinterpret_cast<fnGetWeapon>(getValFnPtr)(weaponModel, getValMethod);
                if (!weaponDesc) return;
                aimModeDesc = reinterpret_cast<fnGetMode>(s_getAimModeFn)(aimModeModel, weaponDesc, s_getAimMode);
                if (!aimModeDesc) return;
                if (s_offAimModeCameraFunc != 0) {
                    void* camFunc = nullptr;
                    if (!il2cpp::SafeReadPtr(static_cast<const uint8_t*>(aimModeDesc) + s_offAimModeCameraFunc, &camFunc) || !camFunc) {
                        return;
                    }
                }
                aimCamDesc = reinterpret_cast<fnGetCam>(s_getAimCameraFn)(aimModeDesc, s_getAimCamera);
            }) || !hasWeapon || !weaponDesc || !aimCamDesc) {
            return false;
        }
        tripodOwner = aimCamDesc;
        tripodBase = crouching ? s_offAimCamCrouch : s_offAimCamStand;
    }

    float height = 0.0f, hand = 0.0f, distance = 0.0f;
    Vec3 shoulder{};
    if (!il2cpp::SafeRead<float>(tripodOwner, tripodBase + s_offHeight, &height) ||
        !il2cpp::SafeRead<Vec3>(tripodOwner, tripodBase + s_offShoulder, &shoulder) ||
        !il2cpp::SafeRead<float>(tripodOwner, tripodBase + s_offHand, &hand) ||
        !std::isfinite(height) || !Finite(shoulder) || !std::isfinite(hand) ||
        std::fabs(height) > 10.0f || std::fabs(hand) > 10.0f ||
        std::fabs(shoulder.x) > 10.0f || std::fabs(shoulder.y) > 10.0f || std::fabs(shoulder.z) > 10.0f) {
        return false;
    }
    if (s_hasDistance &&
        (!il2cpp::SafeRead<float>(tripodOwner, tripodBase + s_offDistance, &distance) ||
         !std::isfinite(distance) || std::fabs(distance) > 20.0f)) {
        distance = 0.0f;
    }
    if (std::fabs(shoulder.x) + std::fabs(shoulder.y) + std::fabs(shoulder.z) < 1e-4f && height < 0.1f) {
        return false;
    }
    outTripod = {height, shoulder, hand, distance, isLeft};
    return true;
}

bool Prepare(void* input, Angles& desired) {
    if (!Gates()) return false;
    Pending target;
    { std::lock_guard<std::mutex> lock(g_pendingMutex); target = g_pending; }
    if (!target.valid) { SetState(State::NoTarget); return false; }
    // No owner-thread check (see aim_control): Schedule and Prepare may run
    // on different passes; pointer identity + lifetime are the guarantees.
    if (target.input != input || input != LocalInput() ||
        target.world != g_status.battleEntities || target.player != g_status.playerEntity ||
        target.rotation != g_status.playerRotationInput || target.camera != g_status.mainCamera) {
        SetState(State::InvalidModel); return false;
    }
    if (std::chrono::duration<double>(Now() - target.sampled).count() > kTargetLifetimeSeconds) {
        ++g_expired; Invalidate(State::Stale); return false;
    }
    uint8_t firing = 0;
    if (!il2cpp::SafeRead<uint8_t>(input, kIsShot, &firing)) { SetState(State::InvalidModel); return false; }
    if (!firing) { SetState(State::WaitingShot); return false; }
    ++g_shots;
    Vec3 forward{}, right{}, up{}, cameraPosition{};
    if (!il2cpp::GetMainCameraBasis(forward, right, up, cameraPosition) || !Finite(cameraPosition) ||
        !Finite(g_status.playerPos)) {
        SetState(State::InvalidDirection); return false;
    }
    // Shot direction originates at the shooter eye/tripod, not the chase camera:
    // camera->target angles compress toward the view axis and drift at side
    // angles / close range / in vehicles. Adjust eye height when crouched.
    float eyeHeight = 1.55f;
    bool crouching = false;
    if (g_status.battleCharacter) {
        void* crouchObj = nullptr;
        il2cpp::Il2CppClass* crouchClass = nullptr;
        if (il2cpp::SafeRead<void*>(g_status.battleCharacter, offsets::field::BattleChar_CrouchModel, &crouchObj) &&
            crouchObj &&
            il2cpp::SafeReadPtr(crouchObj, reinterpret_cast<void**>(&crouchClass)) &&
            crouchClass) {
            const auto* mCrouch = il2cpp::FindMethod(crouchClass, RR_S("get_IsCrouching"), 0);
            using fnGetBool = bool (*)(void*, const void*);
            if (auto fn = reinterpret_cast<fnGetBool>(il2cpp::GetMethodPointer(mCrouch))) {
                if (il2cpp::RunGuarded([&]() { crouching = fn(crouchObj, mCrouch); }) && crouching) {
                    eyeHeight = 1.08f;
                }
            }
        }
    }
    Vec3 position{g_status.playerPos.x, g_status.playerPos.y + eyeHeight, g_status.playerPos.z};
    double dx = static_cast<double>(target.point.x) - position.x;
    double dy = static_cast<double>(target.point.y) - position.y;
    double dz = static_cast<double>(target.point.z) - position.z;
    double distanceSquared = dx * dx + dy * dy + dz * dz;
    const double maximum = static_cast<double>(g_cfg.silentAimMaxDistance);
    if (!std::isfinite(maximum) || maximum <= 0.0 || !std::isfinite(distanceSquared) ||
        distanceSquared < kMinimumDistanceSquared || distanceSquared > maximum * maximum) {
        SetState(State::InvalidDirection); return false;
    }

    float solvedYaw = static_cast<float>(std::atan2(dx, dz));
    float solvedPitch = std::clamp(static_cast<float>(-std::atan2(dy, std::hypot(dx, dz))), -1.55f, 1.55f);

    TripodData tripod{};
    if (TryReadTripodData(crouching, tripod)) {
        const auto pivotAt = [&](float yaw, float pitch) -> Vec3 {
            const float cy = std::cos(yaw), sy = std::sin(yaw);
            const float cp = std::cos(pitch), sp = std::sin(pitch);
            const float sx = tripod.isLeftShoulder ? -tripod.shoulder.x : tripod.shoulder.x;
            const float rx = cy * sx + sy * tripod.shoulder.z;
            const float ry = tripod.shoulder.y + tripod.height + cp * tripod.hand;
            const float rz = -sy * sx + cy * tripod.shoulder.z;
            const float hx = sy * sp * tripod.hand;
            const float hz = cy * sp * tripod.hand;
            return {
                g_status.playerPos.x + rx + hx,
                g_status.playerPos.y + ry,
                g_status.playerPos.z + rz + hz
            };
        };
        for (int iter = 0; iter < 4; ++iter) {
            const Vec3 candidate = pivotAt(solvedYaw, solvedPitch);
            const double cdx = static_cast<double>(target.point.x) - candidate.x;
            const double cdy = static_cast<double>(target.point.y) - candidate.y;
            const double cdz = static_cast<double>(target.point.z) - candidate.z;
            const double cDistSq = cdx * cdx + cdy * cdy + cdz * cdz;
            if (!std::isfinite(cDistSq) || cDistSq < kMinimumDistanceSquared) break;
            position = candidate;
            dx = cdx;
            dy = cdy;
            dz = cdz;
            distanceSquared = cDistSq;
            solvedYaw = static_cast<float>(std::atan2(dx, dz));
            solvedPitch = std::clamp(static_cast<float>(-std::atan2(dy, std::hypot(dx, dz))), -1.55f, 1.55f);
        }
    }

    if (g_cfg.silentAimIgnoreBehindWalls) {
        const auto visibility = target_visibility::Check(position, target.point, target.targetEntityId);
        if (visibility != target_visibility::Result::Clear) {
            SetState(visibility == target_visibility::Result::Blocked ? State::Obstructed : State::VisibilityUnavailable);
            return false;
        }
    }
    desired.yaw = solvedYaw;
    desired.pitch = solvedPitch;
    if (!std::isfinite(desired.yaw) || !std::isfinite(desired.pitch)) {
        SetState(State::InvalidDirection); return false;
    }
    return true;
}

bool CaptureRedirected(Capture original, void* input, int64_t timestamp, void* output,
                       const void* method, Angles desired) {
    Angles previous{};
    uint8_t previousChanged = 0;
    int32_t previousOffset = 0;
    if (!il2cpp::SafeRead<Angles>(input, kLookDirection, &previous) ||
        !il2cpp::SafeRead<uint8_t>(input, kLookChanged, &previousChanged) ||
        !il2cpp::SafeRead<int32_t>(input, kShotLookOffset, &previousOffset) ||
        !std::isfinite(previous.yaw) || !std::isfinite(previous.pitch)) {
        SetState(State::InvalidModel);
        return original(input, timestamp, output, method);
    }
    const bool wroteAngles = il2cpp::SafeWrite<Angles>(input, kLookDirection, desired);
    const bool wroteChanged = wroteAngles && il2cpp::SafeWrite<uint8_t>(input, kLookChanged, 1);
    const bool wroteOffset = wroteChanged && il2cpp::SafeWrite<int32_t>(input, kShotLookOffset, 0);
    if (!wroteOffset) {
        // Roll back earlier successful fields before the untouched native path.
        bool restored = true;
        if (wroteAngles) restored = il2cpp::SafeWrite<Angles>(input, kLookDirection, previous) && restored;
        if (wroteChanged) restored = il2cpp::SafeWrite<uint8_t>(input, kLookChanged, previousChanged) && restored;
        SetState(restored ? State::InvalidModel : State::RestoreFailed);
        return original(input, timestamp, output, method);
    }
    bool captured = false;
    g_insideCapture = true;
    __try {
        captured = original(input, timestamp, output, method);
        if (captured) ++g_redirected;
    } __finally {
        // TryGetInputData only reads these fields. Restore before its caller
        // caches/sends the copied record and resets the live input model.
        const bool anglesRestored = il2cpp::SafeWrite<Angles>(input, kLookDirection, previous);
        const bool changedRestored = il2cpp::SafeWrite<uint8_t>(input, kLookChanged, previousChanged);
        const bool offsetRestored = il2cpp::SafeWrite<int32_t>(input, kShotLookOffset, previousOffset);
        if (anglesRestored && changedRestored && offsetRestored) {
            ++g_restored;
            SetState(captured ? State::Applied : State::WaitingShot);
        } else SetState(State::RestoreFailed);
        g_insideCapture = false;
    }
    return captured;
}

bool ResolveFieldOffset(il2cpp::Il2CppClass* klass, const char* name, uint32_t& outOffset) {
    if (!klass || !name || !il2cpp::g_api.class_get_field_from_name || !il2cpp::g_api.field_get_offset) return false;
    bool ok = false;
    uint32_t resolved = 0;
    if (!il2cpp::RunGuarded([&]() {
        auto* field = il2cpp::g_api.class_get_field_from_name(klass, name);
        if (!field) return;
        const size_t value = il2cpp::g_api.field_get_offset(field);
        if (value < kValueTypeHeader || value > 0x400) return;
        resolved = static_cast<uint32_t>(value);
        ok = true;
    })) return false;
    if (ok) outOffset = resolved;
    return ok;
}

bool ResolveUpdaterLayout(il2cpp::Il2CppClass* updaterClass, UpdaterLayout& out) {
    out = {};
    auto* dataModelClass = il2cpp::FindClass("Client.dll", "ClientCore.Prediction.BattleInputDataModel", "BattleInputDataModel");
    auto* dataStructClass = il2cpp::FindClass("Models.dll", "Models.Prediction", "BattleInputData");
    if (!updaterClass || !dataModelClass || !dataStructClass) return false;
    uint32_t isLookBoxed = 0, lxBoxed = 0, lyBoxed = 0, isShotBoxed = 0, offsetBoxed = 0;
    if (!ResolveFieldOffset(updaterClass, "_battleInputModel", out.battleInputModel) ||
        !ResolveFieldOffset(updaterClass, "_battleInputDataModel", out.battleInputDataModel) ||
        !ResolveFieldOffset(dataModelClass, RR_S("<HasNewInputData>k__BackingField"), out.hasNewInputData) ||
        !ResolveFieldOffset(dataModelClass, RR_S("<InputData>k__BackingField"), out.inputData) ||
        !ResolveFieldOffset(dataStructClass, RR_S("<IsLookDirectionInput>k__BackingField"), isLookBoxed) ||
        !ResolveFieldOffset(dataStructClass, RR_S("<Lx>k__BackingField"), lxBoxed) ||
        !ResolveFieldOffset(dataStructClass, RR_S("<Ly>k__BackingField"), lyBoxed) ||
        !ResolveFieldOffset(dataStructClass, RR_S("<IsShotInput>k__BackingField"), isShotBoxed) ||
        !ResolveFieldOffset(dataStructClass, RR_S("<ShotLookOffset>k__BackingField"), offsetBoxed)) {
        return false;
    }
    // ValueType field offsets reported by IL2CPP include the boxed object header.
    out.isLookDirectionInput = isLookBoxed - kValueTypeHeader;
    out.lx = lxBoxed - kValueTypeHeader;
    out.ly = lyBoxed - kValueTypeHeader;
    out.isShotInput = isShotBoxed - kValueTypeHeader;
    out.shotLookOffset = offsetBoxed - kValueTypeHeader;
    out.valid = true;
    return true;
}

void HookUpdaterUpdate(void* updater, const void* method) {
    while (g_installing.load(std::memory_order_acquire)) SwitchToThread();
    const auto original = g_originalUpdater.load(std::memory_order_acquire);
    if (!original) return;
    ++g_callbacks;
    if (!g_cfg.silentAimEnabled || g_unloadRequested.load(std::memory_order_acquire)) {
        Invalidate(State::Disabled);
        original(updater, method);
        return;
    }
    if (g_insideCapture || !updater || !g_updaterLayout.valid) {
        original(updater, method);
        return;
    }
    void* input = nullptr;
    void* dataModel = nullptr;
    if (!il2cpp::SafeRead<void*>(updater, g_updaterLayout.battleInputModel, &input) ||
        !input || input != LocalInput()) {
        original(updater, method);
        return;
    }
    il2cpp::SafeRead<void*>(updater, g_updaterLayout.battleInputDataModel, &dataModel);

    // Evaluate shot gates before original Update consumes and resets BattleInputModel.
    Angles desired{};
    const bool shouldRedirect = dataModel && Prepare(input, desired);
    g_insideCapture = true;
    const bool originalOk = il2cpp::RunGuarded([&]() { original(updater, method); });
    g_insideCapture = false;
    if (!originalOk || !shouldRedirect) return;

    // BattleInputUpdater wrote the captured BattleInputData record into
    // BattleInputDataModel before SendBattleInputUpdater and SimulateNewTickUpdater run.
    // Redirect only the captured shot record; live BattleInputModel stays untouched.
    uint8_t hasNew = 0;
    uint8_t isShot = 0;
    const uint32_t dataBase = g_updaterLayout.inputData;
    if (!il2cpp::SafeRead<uint8_t>(dataModel, g_updaterLayout.hasNewInputData, &hasNew) ||
        !il2cpp::SafeRead<uint8_t>(dataModel, dataBase + g_updaterLayout.isShotInput, &isShot)) {
        SetState(State::InvalidModel);
        return;
    }
    if (!hasNew || !isShot) {
        SetState(State::WaitingShot);
        return;
    }
    // Snapshot prior values first so a partial write can roll back instead
    // of leaving a torn record (look-flag set, half-redirected direction)
    // for the send/simulate consumers.
    uint8_t prevLook = 0;
    float prevLx = 0.0f, prevLy = 0.0f;
    int32_t prevOffset = 0;
    const bool readable =
        il2cpp::SafeRead<uint8_t>(dataModel, dataBase + g_updaterLayout.isLookDirectionInput, &prevLook) &&
        il2cpp::SafeRead<float>(dataModel, dataBase + g_updaterLayout.lx, &prevLx) &&
        il2cpp::SafeRead<float>(dataModel, dataBase + g_updaterLayout.ly, &prevLy) &&
        il2cpp::SafeRead<int32_t>(dataModel, dataBase + g_updaterLayout.shotLookOffset, &prevOffset);
    if (!readable) {
        SetState(State::RestoreFailed);
        return;
    }
    const bool wroteFlag =
        il2cpp::SafeWrite<uint8_t>(dataModel, dataBase + g_updaterLayout.isLookDirectionInput, 1);
    const bool wroteLx = wroteFlag &&
        il2cpp::SafeWrite<float>(dataModel, dataBase + g_updaterLayout.lx, desired.yaw);
    const bool wroteLy = wroteLx &&
        il2cpp::SafeWrite<float>(dataModel, dataBase + g_updaterLayout.ly, desired.pitch);
    const bool ok = wroteLy &&
        il2cpp::SafeWrite<int32_t>(dataModel, dataBase + g_updaterLayout.shotLookOffset, 0);
    if (ok) {
        ++g_redirected;
        ++g_restored;
        SetState(State::Applied);
    } else {
        bool restored = true;
        if (wroteLy) restored = il2cpp::SafeWrite<float>(dataModel, dataBase + g_updaterLayout.ly, prevLy) && restored;
        if (wroteLx) restored = il2cpp::SafeWrite<float>(dataModel, dataBase + g_updaterLayout.lx, prevLx) && restored;
        if (wroteFlag) restored = il2cpp::SafeWrite<uint8_t>(dataModel, dataBase + g_updaterLayout.isLookDirectionInput, prevLook) && restored;
        SetState(restored ? State::InvalidModel : State::RestoreFailed);
    }
}

bool HookCapture(void* input, int64_t timestamp, void* output, const void* method) {
    while (g_installing.load(std::memory_order_acquire)) SwitchToThread();
    const auto original = g_original.load(std::memory_order_acquire);
    if (!original) return false;
    ++g_callbacks;
    if (!g_cfg.silentAimEnabled || g_unloadRequested.load(std::memory_order_acquire)) {
        Invalidate(State::Disabled);
        return original(input, timestamp, output, method);
    }
    if (g_insideCapture || !output) {
        return original(input, timestamp, output, method);
    }
    // Other prediction worlds may use the same native method.
    if (!input || input != LocalInput()) return original(input, timestamp, output, method);
    Angles desired{};
    return Prepare(input, desired) ? CaptureRedirected(original, input, timestamp, output, method, desired)
                                   : original(input, timestamp, output, method);
}
} // namespace

bool Initialize() {
    std::lock_guard<std::mutex> lock(g_initializeMutex);
    if (g_hooked.load(std::memory_order_acquire)) return true;
    if (!il2cpp::g_api.initialized || g_unloadRequested.load(std::memory_order_acquire)) return false;
    auto* klass = il2cpp::FindClass("Models.dll", "Models.Prediction.BattleInput", "BattleInputModel");
    if (!LayoutMatches(klass)) return false;
    if (g_cfg.allowInlineFallbacks && !g_cfg.protectedLaunch) {
        if (g_original.load(std::memory_order_acquire) != nullptr) {
            g_hooked.store(true, std::memory_order_release);
            return true;
        }
        const auto* method = il2cpp::FindMethod(klass, "TryGetInputData", 2);
        void* target = il2cpp::GetMethodPointer(method);
        if (!target) return false;
        void* original = nullptr;
        g_installing.store(true, std::memory_order_release);
        const bool installed = hooks::InstallInlineHook(reinterpret_cast<uintptr_t>(target),
            reinterpret_cast<void*>(&HookCapture), &original);
        if (installed && original) {
            g_original.store(reinterpret_cast<Capture>(original), std::memory_order_release);
            g_hooked.store(true, std::memory_order_release);
        }
        g_installing.store(false, std::memory_order_release);
        if (g_hooked.load(std::memory_order_acquire))
            diagnostics::Log("Silent aim: connected shot-only BattleInputModel.TryGetInputData consumer");
        return g_hooked.load(std::memory_order_acquire);
    }

    // Data-hook-only mode (protected launch): hook BattleInputUpdater::Update
    // through both its own class/IBattleInputUpdater slots AND Core.Updater.IUpdater
    // (which CompositeUpdater / BattleUpdater uses to tick it) with zero .text writes.
    auto* updaterClass = il2cpp::FindClass("Client.dll", "ClientCore.Prediction.BattleInputUpdater", "BattleInputUpdater");
    const auto* updateMethod = il2cpp::FindMethod(updaterClass, "Update", 0);
    if (!updaterClass || !updateMethod || !il2cpp::GetMethodPointer(updateMethod)) return false;
    UpdaterLayout layout{};
    if (!ResolveUpdaterLayout(updaterClass, layout)) return false;
    g_updaterLayout = layout;
    auto* iBattleUpdater = il2cpp::FindClass("Client.dll", "ClientCore.Prediction.BattleInputUpdater", "IBattleInputUpdater");
    auto* iCoreUpdater = il2cpp::FindClass(RR_S("Core.dll"), RR_S("Core.Updater"), RR_S("IUpdater"));
    void* original = nullptr;
    auto tryPatchIface = [&](il2cpp::Il2CppClass* iface) -> bool {
        if (!iface) return false;
        void* orig = nullptr;
        if (!il2cpp::PatchClassInterfaceSlot(updaterClass, iface, 0,
            reinterpret_cast<void*>(&HookUpdaterUpdate), &orig, updateMethod)) {
            return false;
        }
        if (orig && !original) original = orig;
        return true;
    };
    g_installing.store(true, std::memory_order_release);
    bool installed = il2cpp::PatchClassVirtualSlot(updaterClass, updateMethod,
        reinterpret_cast<void*>(&HookUpdaterUpdate), &original);
    if (tryPatchIface(iBattleUpdater)) installed = true;
    if (tryPatchIface(iCoreUpdater)) installed = true;
    if (installed && original) {
        if (!g_cfg.protectedLaunch)
            il2cpp::SetMethodPointer(updateMethod, reinterpret_cast<void*>(&HookUpdaterUpdate), &original);
        g_originalUpdater.store(reinterpret_cast<UpdaterUpdate>(original), std::memory_order_release);
        g_hooked.store(true, std::memory_order_release);
    }
    g_installing.store(false, std::memory_order_release);
    if (g_hooked.load(std::memory_order_acquire))
        diagnostics::Log("Silent aim: connected shot-only BattleInputUpdater.Update consumer (vtable)");
    return g_hooked.load(std::memory_order_acquire);
}
void Schedule(const Vec3& worldTarget, int32_t targetEntityId) {
    if (!Gates()) return;
    void* input = LocalInput();
    if (!Finite(worldTarget) || !input || !g_status.battleEntities || !g_status.playerEntity ||
        !g_status.playerRotationInput || !g_status.mainCamera) { Invalidate(State::InvalidModel); return; }
    Pending next{worldTarget, g_status.battleEntities, g_status.playerEntity, g_status.playerRotationInput,
        g_status.mainCamera, input, GetCurrentThreadId(), Now(), true};
    next.targetEntityId = targetEntityId;
    { std::lock_guard<std::mutex> lock(g_pendingMutex); g_pending = next; }
    ++g_scheduled;
    SetState(State::WaitingShot);
}
void Clear() { Invalidate(State::NoTarget); }
void Unhook() {
    std::lock_guard<std::mutex> lock(g_initializeMutex);
    Clear();
    if (!g_hooked.load(std::memory_order_acquire)) return;
    hooks::RemovePointerHooksForDetour(reinterpret_cast<void*>(&HookUpdaterUpdate));
    g_originalUpdater.store(nullptr, std::memory_order_release);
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
    return {g_scheduled.load(), g_callbacks.load(), g_shots.load(), g_redirected.load(),
        g_restored.load(), g_expired.load(), g_hooked.load(), g_state.load()};
}
const char* StateName(State state) {
    switch (state) {
        case State::Disabled: return "disabled";
        case State::NoTarget: return "no target";
        case State::WaitingShot: return "waiting for shot";
        case State::MenuOpen: return "menu open";
        case State::Unfocused: return "game unfocused";
        case State::Stale: return "target expired";
        case State::InvalidModel: return "input model changed";
        case State::InvalidDirection: return "shot direction unavailable";
        case State::Applied: return "shot input redirected";
        case State::RestoreFailed: return "input restore failed";
        case State::Obstructed: return "target behind obstruction";
        case State::VisibilityUnavailable: return "obstacle check unavailable";
    }
    return "unknown";
}
#ifdef RR_SILENT_AIM_TESTING
namespace testing {
void SetFocused(bool focused) { g_testFocused = focused; }
void AdvanceTime(uint32_t milliseconds) { g_testElapsed += std::chrono::milliseconds(milliseconds); }
}
#endif
} // namespace rr::silent_aim
