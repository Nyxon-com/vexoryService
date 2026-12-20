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
#include <cstring>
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
constexpr uint32_t kIsFirstShotInQueueFallback = 0x35;
constexpr uint32_t kShotLookOffset = 0x38;
constexpr uint32_t kShotPlayerTimeOffsetFallback = 0x3C;
constexpr uint32_t kShotSimulatedTimeOffsetFallback = 0x40;
constexpr uint32_t kValueTypeHeader = 0x10;
constexpr double kTargetLifetimeSeconds = 0.15;
constexpr float kMinimumDistanceSquared = 0.0001f;
constexpr int32_t kDefaultTickPeriodMs = 50;

// PCG32 constants matching Models.MathUtils.RandomUtils::GetNextFloat (0x314cf00).
constexpr uint64_t kPcgMult = 0x5851f42d4c957f2dULL;
constexpr uint64_t kPcgInc = 0x14057b7ef767814fULL;
constexpr float kPcgFloatScale = 5.9604644775390625e-8f; // 2^-24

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
    uint32_t timeModel = 0;
    uint32_t hasNewInputData = 0;
    uint32_t inputData = 0;
    uint32_t isLookDirectionInput = 0;
    uint32_t lx = 0;
    uint32_t ly = 0;
    uint32_t isShotInput = 0;
    uint32_t shotLookOffset = 0;
    bool hasTimeModel = false;
    bool valid = false;
};

struct InputExtraLayout {
    uintptr_t base = 0;
    bool resolved = false;
    uint32_t isFirstShotInQueue = kIsFirstShotInQueueFallback;
    uint32_t shotPlayerTimeOffset = kShotPlayerTimeOffsetFallback;
    uint32_t shotSimulatedTimeOffset = kShotSimulatedTimeOffsetFallback;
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
InputExtraLayout g_inputExtra;
std::atomic<Capture> g_original{nullptr};
std::atomic<UpdaterUpdate> g_originalUpdater{nullptr};
std::atomic<bool> g_installing{false}, g_hooked{false};
std::atomic<State> g_state{State::NoTarget};
std::atomic<uint64_t> g_scheduled{0}, g_callbacks{0}, g_shots{0},
    g_redirected{0}, g_restored{0}, g_expired{0};

// Reentrancy guard for capture/updater callbacks. Plain static: a manually
// mapped image has no TLS directory.
bool g_insideCapture = false;

#ifdef RR_SILENT_AIM_TESTING
bool g_testFocused = true;
int g_testFireKeyOverride = -1; // -1 = use live GetAsyncKeyState, 0/1 = forced state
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

Vec3 NormalizeVec3(const Vec3& v) {
    const float lenSq = v.x * v.x + v.y * v.y + v.z * v.z;
    if (!std::isfinite(lenSq) || lenSq <= 1e-12f) return {0.0f, 0.0f, 1.0f};
    const float inv = 1.0f / std::sqrt(lenSq);
    return {v.x * inv, v.y * inv, v.z * inv};
}

Vec3 DirectionFromYawPitchVec(float yaw, float pitch) {
    const float cy = std::cos(yaw), sy = std::sin(yaw);
    const float cp = std::cos(pitch), sp = std::sin(pitch);
    return {sy * cp, -sp, cy * cp};
}

void YawPitchFromDirectionVec(const Vec3& dir, float& outYaw, float& outPitch) {
    const Vec3 d = NormalizeVec3(dir);
    outYaw = std::atan2(d.x, d.z);
    outPitch = std::clamp(-std::asin(std::clamp(d.y, -1.0f, 1.0f)), -1.55f, 1.55f);
}

// Matches TripodDescription::GetOffset pivot math (0x37fd630) relative to basePos.
Vec3 ComputeTripodPivotInternal(const Vec3& basePos, const TripodData& tripod, float yaw, float pitch) {
    const float cy = std::cos(yaw), sy = std::sin(yaw);
    const float cp = std::cos(pitch), sp = std::sin(pitch);
    const float sx = tripod.isLeftShoulder ? -tripod.shoulder.x : tripod.shoulder.x;
    const float rx = cy * sx + sy * tripod.shoulder.z;
    const float ry = tripod.shoulder.y + tripod.height + cp * tripod.hand;
    const float rz = -sy * sx + cy * tripod.shoulder.z;
    const float hx = sy * sp * tripod.hand;
    const float hz = cy * sp * tripod.hand;
    return {basePos.x + rx + hx, basePos.y + ry, basePos.z + rz + hz};
}

// Matches Models.MathUtils.RandomUtils::GetNextFloat (0x314cf00).
float Pcg32NextFloatInternal(uint64_t& seed) {
    const uint64_t state = seed;
    seed = state * kPcgMult + kPcgInc;
    const uint32_t xorshifted = static_cast<uint32_t>(((state >> 45u) ^ (state >> 27u)) & 0xFFFFFFFFu);
    const uint32_t rot = static_cast<uint32_t>(state >> 59u);
    const uint32_t rotated = (xorshifted >> rot) | (xorshifted << ((-static_cast<int32_t>(rot)) & 31));
    return static_cast<float>(static_cast<double>(rotated >> 8u)) * kPcgFloatScale;
}

// Orthonormal basis matching ShotArgsSystem::ApplySpreadToShotDirection (0x3afef40).
void ComputeSpreadBasisInternal(const Vec3& dir, Vec3& outRight, Vec3& outUpOrtho) {
    // right = normalize(cross(up=(0,1,0), dir)) = normalize(dir.z, 0, -dir.x)
    const float rLenSq = dir.z * dir.z + dir.x * dir.x;
    if (rLenSq > 1e-10f) {
        const float inv = 1.0f / std::sqrt(rLenSq);
        outRight = {dir.z * inv, 0.0f, -dir.x * inv};
    } else {
        outRight = {1.0f, 0.0f, 0.0f};
    }
    // upOrtho = cross(dir, right)
    outUpOrtho = NormalizeVec3({
        dir.y * outRight.z - dir.z * outRight.y,
        dir.z * outRight.x - dir.x * outRight.z,
        dir.x * outRight.y - dir.y * outRight.x
    });
}

Vec3 ApplyGameSpreadInternal(const Vec3& dir, uint64_t& seed, float spread, float* outU, float* outV) {
    const float u = (Pcg32NextFloatInternal(seed) * 2.0f - 1.0f) * spread;
    const float v = (Pcg32NextFloatInternal(seed) * 2.0f - 1.0f) * spread;
    if (outU) *outU = u;
    if (outV) *outV = v;
    Vec3 right{}, upOrtho{};
    ComputeSpreadBasisInternal(dir, right, upOrtho);
    return NormalizeVec3({
        dir.x + right.x * u + upOrtho.x * v,
        dir.y + right.y * u + upOrtho.y * v,
        dir.z + right.z * u + upOrtho.z * v
    });
}

Vec3 CompensateSpreadPcg32Internal(const Vec3& targetDir, uint64_t seed, float spread) {
    const Vec3 goal = NormalizeVec3(targetDir);
    if (!std::isfinite(spread) || spread <= 1e-5f || spread >= 0.35f) return goal;
    const float u = (Pcg32NextFloatInternal(seed) * 2.0f - 1.0f) * spread;
    const float v = (Pcg32NextFloatInternal(seed) * 2.0f - 1.0f) * spread;
    const float scale = std::sqrt(1.0f + u * u + v * v);
    Vec3 candidate = goal;
    for (int iter = 0; iter < 6; ++iter) {
        Vec3 right{}, upOrtho{};
        ComputeSpreadBasisInternal(candidate, right, upOrtho);
        candidate = NormalizeVec3({
            goal.x * scale - right.x * u - upOrtho.x * v,
            goal.y * scale - right.y * u - upOrtho.y * v,
            goal.z * scale - right.z * u - upOrtho.z * v
        });
    }
    return candidate;
}

bool IsWindowFocused() {
    DWORD pid = 0;
    if (HWND foreground = GetForegroundWindow()) GetWindowThreadProcessId(foreground, &pid);
    bool focused = pid == GetCurrentProcessId();
#ifdef RR_SILENT_AIM_TESTING
    focused = g_testFocused;
#endif
    return focused;
}

bool IsFireHeld() {
#ifdef RR_SILENT_AIM_TESTING
    if (g_testFireKeyOverride >= 0) return g_testFireKeyOverride != 0;
#endif
    return (GetAsyncKeyState(VK_LBUTTON) & 0x8000) != 0;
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
    if (!IsWindowFocused()) { Invalidate(State::Unfocused); return false; }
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
        {RR_TBL("_lookDirection"), kLookDirection},
        {RR_TBL("<IsLookDirectionChanged>k__BackingField"), kLookChanged},
        {RR_TBL("<IsShot>k__BackingField"), kIsShot},
        {RR_TBL("<ShotLookOffset>k__BackingField"), kShotLookOffset}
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

bool ResolveRawFieldOffset(il2cpp::Il2CppClass* klass, const char* name, uint32_t& outOffset) {
    if (!klass || !name || !il2cpp::g_api.class_get_field_from_name || !il2cpp::g_api.field_get_offset) return false;
    bool ok = false;
    uint32_t resolved = 0;
    if (!il2cpp::RunGuarded([&]() {
        auto* field = il2cpp::g_api.class_get_field_from_name(klass, name);
        if (!field) return;
        const size_t value = il2cpp::g_api.field_get_offset(field);
        if (value > 0x1000) return;
        resolved = static_cast<uint32_t>(value);
        ok = true;
    })) return false;
    if (ok) outOffset = resolved;
    return ok;
}

const InputExtraLayout& GetInputExtraLayout(il2cpp::Il2CppClass* inputClass) {
    if (g_inputExtra.base != il2cpp::g_api.base) {
        g_inputExtra = {};
        g_inputExtra.base = il2cpp::g_api.base;
    }
    if (!g_inputExtra.resolved && inputClass) {
        g_inputExtra.resolved = true;
        uint32_t off = 0;
        if (ResolveRawFieldOffset(inputClass, RR_S("<IsFirstShotInQueue>k__BackingField"), off))
            g_inputExtra.isFirstShotInQueue = off;
        if (ResolveRawFieldOffset(inputClass, RR_S("<ShotPlayerTimeOffset>k__BackingField"), off))
            g_inputExtra.shotPlayerTimeOffset = off;
        if (ResolveRawFieldOffset(inputClass, RR_S("<ShotSimulatedTimeOffset>k__BackingField"), off))
            g_inputExtra.shotSimulatedTimeOffset = off;
    }
    return g_inputExtra;
}

// Cached live IL2CPP bindings for time, crouch lerp, transforms, fire/weapon,
// and random spread models. Every member is optional and degrades gracefully
// in isolated unit tests or partial runtime states.
struct RuntimeModelCache {
    uintptr_t base = 0;
    bool resolved = false;

    const il2cpp::MethodInfo* timePlayerTickIdx = nullptr;
    void* timePlayerTickIdxFn = nullptr;
    const il2cpp::MethodInfo* timeSimTickIdx = nullptr;
    void* timeSimTickIdxFn = nullptr;
    const il2cpp::MethodInfo* timeTickStartTs = nullptr;
    void* timeTickStartTsFn = nullptr;
    uint32_t offTimeTickPeriod = 0;

    const il2cpp::MethodInfo* crouchIsCrouching = nullptr;
    void* crouchIsCrouchingFn = nullptr;
    const il2cpp::MethodInfo* crouchGetValue = nullptr;
    void* crouchGetValueFn = nullptr;

    const il2cpp::MethodInfo* charTransform = nullptr;
    void* charTransformFn = nullptr;
    const il2cpp::MethodInfo* charShotInterp = nullptr;
    void* charShotInterpFn = nullptr;
    const il2cpp::MethodInfo* charFireModel = nullptr;
    void* charFireModelFn = nullptr;
    const il2cpp::MethodInfo* charWeapon = nullptr;
    void* charWeaponFn = nullptr;
    const il2cpp::MethodInfo* charReload = nullptr;
    void* charReloadFn = nullptr;

    const il2cpp::MethodInfo* privRandom = nullptr;
    void* privRandomFn = nullptr;
    const il2cpp::MethodInfo* privWeaponSpread = nullptr;
    void* privWeaponSpreadFn = nullptr;
    const il2cpp::MethodInfo* privMagazine = nullptr;
    void* privMagazineFn = nullptr;

    const il2cpp::MethodInfo* fireIsInProcess = nullptr;
    void* fireIsInProcessFn = nullptr;
    const il2cpp::MethodInfo* fireShotEndTs = nullptr;
    void* fireShotEndTsFn = nullptr;

    const il2cpp::MethodInfo* magIsEmpty = nullptr;
    void* magIsEmptyFn = nullptr;
    const il2cpp::MethodInfo* reloadIsInProcess = nullptr;
    void* reloadIsInProcessFn = nullptr;

    const il2cpp::MethodInfo* descIsAuto = nullptr;
    void* descIsAutoFn = nullptr;
    const il2cpp::MethodInfo* descCooldown = nullptr;
    void* descCooldownFn = nullptr;
    const il2cpp::MethodInfo* descRange = nullptr;
    void* descRangeFn = nullptr;
    const il2cpp::MethodInfo* descSpread = nullptr;
    void* descSpreadFn = nullptr;

    uint32_t offRandomSeed = 0;
    const il2cpp::MethodInfo* cursorLockState = nullptr;
    void* cursorLockStateFn = nullptr;
};

RuntimeModelCache g_rtCache;

void EnsureRuntimeCache() {
    if (g_rtCache.base != il2cpp::g_api.base) {
        g_rtCache = {};
        g_rtCache.base = il2cpp::g_api.base;
    }
    if (g_rtCache.resolved || !il2cpp::g_api.initialized) return;
    g_rtCache.resolved = true;

    auto bind = [](il2cpp::Il2CppClass* klass, const char* name, int args,
                   const il2cpp::MethodInfo*& outMethod, void*& outFn) {
        if (!klass) return;
        outMethod = il2cpp::FindMethod(klass, name, args);
        outFn = outMethod ? il2cpp::GetMethodPointer(outMethod) : nullptr;
    };

    if (auto* timeCls = il2cpp::FindClass(RR_S("Client.dll"), RR_S("ClientCore.Time"), RR_S("TimeModel"))) {
        bind(timeCls, RR_S("get_PlayerTickIndex"), 0, g_rtCache.timePlayerTickIdx, g_rtCache.timePlayerTickIdxFn);
        bind(timeCls, RR_S("get_SimulatedTickIndex"), 0, g_rtCache.timeSimTickIdx, g_rtCache.timeSimTickIdxFn);
        bind(timeCls, RR_S("GetTickStartTs"), 1, g_rtCache.timeTickStartTs, g_rtCache.timeTickStartTsFn);
        uint32_t periodOff = 0;
        if (ResolveRawFieldOffset(timeCls, RR_S("_serverTickPeriod"), periodOff) ||
            ResolveRawFieldOffset(timeCls, RR_S("<ServerTickPeriod>k__BackingField"), periodOff)) {
            g_rtCache.offTimeTickPeriod = periodOff;
        } else {
            g_rtCache.offTimeTickPeriod = 0x10;
        }
    }
    if (auto* crouchCls = il2cpp::FindClass(RR_S("Models.dll"), RR_S("Models.Models.Crouch"), RR_S("CrouchModel"))) {
        bind(crouchCls, RR_S("get_IsCrouching"), 0, g_rtCache.crouchIsCrouching, g_rtCache.crouchIsCrouchingFn);
        bind(crouchCls, RR_S("GetValue"), 1, g_rtCache.crouchGetValue, g_rtCache.crouchGetValueFn);
    }
    if (auto* charCls = il2cpp::FindClass(RR_S("Models.dll"), RR_S("Models.Models.BattleCharacter"), RR_S("BattleCharacterModel"))) {
        bind(charCls, RR_S("get_Transform"), 0, g_rtCache.charTransform, g_rtCache.charTransformFn);
        bind(charCls, RR_S("get_ShotInterpolationModel"), 0, g_rtCache.charShotInterp, g_rtCache.charShotInterpFn);
        bind(charCls, RR_S("get_FireModel"), 0, g_rtCache.charFireModel, g_rtCache.charFireModelFn);
        bind(charCls, RR_S("get_Weapon"), 0, g_rtCache.charWeapon, g_rtCache.charWeaponFn);
        bind(charCls, RR_S("get_WeaponReload"), 0, g_rtCache.charReload, g_rtCache.charReloadFn);
    }
    if (auto* privCls = il2cpp::FindClass(RR_S("Models.dll"), RR_S("Models.Models.BattleCharacterPrivate"), RR_S("BattleCharacterPrivateModel"))) {
        bind(privCls, RR_S("get_Random"), 0, g_rtCache.privRandom, g_rtCache.privRandomFn);
        bind(privCls, RR_S("get_WeaponSpread"), 0, g_rtCache.privWeaponSpread, g_rtCache.privWeaponSpreadFn);
        bind(privCls, RR_S("get_Magazine"), 0, g_rtCache.privMagazine, g_rtCache.privMagazineFn);
    }
    if (auto* fireCls = il2cpp::FindClass(RR_S("Models.dll"), RR_S("Models.Models.Fire"), RR_S("FireModel"))) {
        bind(fireCls, RR_S("get_IsInProcess"), 0, g_rtCache.fireIsInProcess, g_rtCache.fireIsInProcessFn);
        bind(fireCls, RR_S("get_ShotEndTs"), 0, g_rtCache.fireShotEndTs, g_rtCache.fireShotEndTsFn);
    }
    if (auto* magCls = il2cpp::FindClass(RR_S("Models.dll"), RR_S("Models.Models.WeaponMagazine"), RR_S("WeaponMagazineModel"))) {
        bind(magCls, RR_S("IsEmpty"), 0, g_rtCache.magIsEmpty, g_rtCache.magIsEmptyFn);
    }
    if (auto* relCls = il2cpp::FindClass(RR_S("Models.dll"), RR_S("Models.Models.WeaponReload"), RR_S("WeaponReloadModel"))) {
        bind(relCls, RR_S("get_IsInProcess"), 0, g_rtCache.reloadIsInProcess, g_rtCache.reloadIsInProcessFn);
    }
    if (auto* wdescCls = il2cpp::FindClass(RR_S("Models.dll"), RR_S("Models.References.Weapon"), RR_S("WeaponDescription"))) {
        bind(wdescCls, RR_S("get_IsAutomatic"), 0, g_rtCache.descIsAuto, g_rtCache.descIsAutoFn);
        bind(wdescCls, RR_S("get_ShotCooldown"), 0, g_rtCache.descCooldown, g_rtCache.descCooldownFn);
        bind(wdescCls, RR_S("get_Range"), 0, g_rtCache.descRange, g_rtCache.descRangeFn);
        bind(wdescCls, RR_S("get_Spread"), 0, g_rtCache.descSpread, g_rtCache.descSpreadFn);
    }
    if (auto* rndCls = il2cpp::FindClass(RR_S("Models.dll"), RR_S("Models.Models.Random"), RR_S("RandomModel"))) {
        uint32_t off = 0;
        g_rtCache.offRandomSeed = ResolveRawFieldOffset(rndCls, RR_S("_seed"), off) ? off : 0x10;
    }
    if (auto* curCls = il2cpp::FindClass(RR_S("UnityEngine.CoreModule.dll"), RR_S("UnityEngine"), RR_S("Cursor"))) {
        bind(curCls, RR_S("get_lockState"), 0, g_rtCache.cursorLockState, g_rtCache.cursorLockStateFn);
    }
}

void* ResolveTimeModel(void* updater) {
    void* tm = nullptr;
    if (updater && g_updaterLayout.hasTimeModel && g_updaterLayout.timeModel != 0 &&
        il2cpp::SafeRead<void*>(updater, g_updaterLayout.timeModel, &tm) && tm) {
        return tm;
    }
    if (g_status.battleModel &&
        il2cpp::SafeRead<void*>(g_status.battleModel, offsets::field::BattleModel_Time, &tm) && tm) {
        return tm;
    }
    return nullptr;
}

bool ReadTimeTickInfo(void* timeModel, int64_t& outPlayerStartTs, int64_t& outSimStartTs, int32_t& outPeriod) {
    outPlayerStartTs = outSimStartTs = 0;
    outPeriod = kDefaultTickPeriodMs;
    EnsureRuntimeCache();
    if (!timeModel || !g_rtCache.timePlayerTickIdxFn || !g_rtCache.timeTickStartTsFn) return false;

    int32_t period = kDefaultTickPeriodMs;
    if (g_rtCache.offTimeTickPeriod != 0) {
        int32_t rawPeriod = 0;
        if (il2cpp::SafeRead<int32_t>(timeModel, g_rtCache.offTimeTickPeriod, &rawPeriod) &&
            rawPeriod >= 5 && rawPeriod <= 250) {
            period = rawPeriod;
        }
    }
    outPeriod = period;

    using FnGetI64 = int64_t (*)(void*, const void*);
    using FnGetTs = int64_t (*)(void*, int64_t, const void*);
    int64_t playerIdx = 0, playerStart = 0, simIdx = 0, simStart = 0;
    const bool ok = il2cpp::RunGuarded([&]() {
        playerIdx = reinterpret_cast<FnGetI64>(g_rtCache.timePlayerTickIdxFn)(timeModel, g_rtCache.timePlayerTickIdx);
        playerStart = reinterpret_cast<FnGetTs>(g_rtCache.timeTickStartTsFn)(timeModel, playerIdx, g_rtCache.timeTickStartTs);
        if (g_rtCache.timeSimTickIdxFn) {
            simIdx = reinterpret_cast<FnGetI64>(g_rtCache.timeSimTickIdxFn)(timeModel, g_rtCache.timeSimTickIdx);
            simStart = reinterpret_cast<FnGetTs>(g_rtCache.timeTickStartTsFn)(timeModel, simIdx, g_rtCache.timeTickStartTs);
        } else {
            simStart = playerStart;
        }
    });
    if (!ok) return false;
    outPlayerStartTs = playerStart;
    outSimStartTs = simStart;
    return true;
}

float ReadCrouchBlend(void* timeModel) {
    EnsureRuntimeCache();
    if (!g_status.battleCharacter) return 0.0f;
    void* crouchModel = nullptr;
    if (!il2cpp::SafeRead<void*>(g_status.battleCharacter, offsets::field::BattleChar_CrouchModel, &crouchModel) ||
        !crouchModel) {
        return 0.0f;
    }

    if (g_rtCache.crouchGetValueFn && timeModel) {
        int64_t pTs = 0, sTs = 0;
        int32_t period = kDefaultTickPeriodMs;
        if (ReadTimeTickInfo(timeModel, pTs, sTs, period) && sTs > 0) {
            using FnCrouchVal = float (*)(void*, int64_t, const void*);
            float val = 0.0f;
            if (il2cpp::RunGuarded([&]() {
                    val = reinterpret_cast<FnCrouchVal>(g_rtCache.crouchGetValueFn)(
                        crouchModel, sTs + period / 2, g_rtCache.crouchGetValue);
                }) && std::isfinite(val)) {
                return std::clamp(val, 0.0f, 1.0f);
            }
        }
    }

    if (g_rtCache.crouchIsCrouchingFn) {
        using FnGetBool = bool (*)(void*, const void*);
        bool crouching = false;
        if (il2cpp::RunGuarded([&]() {
                crouching = reinterpret_cast<FnGetBool>(g_rtCache.crouchIsCrouchingFn)(
                    crouchModel, g_rtCache.crouchIsCrouching);
            })) {
            return crouching ? 1.0f : 0.0f;
        }
    }
    return 0.0f;
}

bool TryReadTripodSlot(void* owner, uint32_t baseOffset, uint32_t offHeight, uint32_t offShoulder,
                       uint32_t offHand, uint32_t offDistance, bool hasDistance,
                       bool isLeft, TripodData& outTripod) {
    float height = 0.0f, hand = 0.0f, distance = 0.0f;
    Vec3 shoulder{};
    if (!owner || !baseOffset ||
        !il2cpp::SafeRead<float>(owner, baseOffset + offHeight, &height) ||
        !il2cpp::SafeRead<Vec3>(owner, baseOffset + offShoulder, &shoulder) ||
        !il2cpp::SafeRead<float>(owner, baseOffset + offHand, &hand) ||
        !std::isfinite(height) || !Finite(shoulder) || !std::isfinite(hand) ||
        std::fabs(height) > 10.0f || std::fabs(hand) > 10.0f ||
        std::fabs(shoulder.x) > 10.0f || std::fabs(shoulder.y) > 10.0f || std::fabs(shoulder.z) > 10.0f) {
        return false;
    }
    if (hasDistance &&
        (!il2cpp::SafeRead<float>(owner, baseOffset + offDistance, &distance) ||
         !std::isfinite(distance) || std::fabs(distance) > 20.0f)) {
        distance = 0.0f;
    }
    if (std::fabs(shoulder.x) + std::fabs(shoulder.y) + std::fabs(shoulder.z) < 1e-4f && height < 0.1f) {
        return false;
    }
    outTripod = {height, shoulder, hand, distance, isLeft};
    return true;
}

TripodData LerpTripod(const TripodData& stand, const TripodData& crouch, float t) {
    const float clamped = std::clamp(t, 0.0f, 1.0f);
    const auto lerpF = [clamped](float a, float b) { return a + (b - a) * clamped; };
    return {
        lerpF(stand.height, crouch.height),
        {lerpF(stand.shoulder.x, crouch.shoulder.x),
         lerpF(stand.shoulder.y, crouch.shoulder.y),
         lerpF(stand.shoulder.z, crouch.shoulder.z)},
        lerpF(stand.hand, crouch.hand),
        lerpF(stand.distance, crouch.distance),
        stand.isLeftShoulder
    };
}

bool TryReadShotTripods(float crouchBlend, TripodData& outCamTripod,
                        bool& outHasHandTripod, TripodData& outHandTripod) {
    outCamTripod = {};
    outHasHandTripod = false;
    outHandTripod = {};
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
    static const il2cpp::MethodInfo* s_getShotPosRange = nullptr;
    static void* s_getShotPosRangeFn = nullptr;
    static const il2cpp::MethodInfo* s_getWeaponHasValue = nullptr;
    static void* s_getWeaponHasValueFn = nullptr;
    static const il2cpp::MethodInfo* s_getWeaponValue = nullptr;
    static void* s_getWeaponValueFn = nullptr;
    static uint32_t s_offAimModeCameraFunc = 0;
    static uint32_t s_offShotPosStand = 0;
    static uint32_t s_offShotPosCrouch = 0;
    static bool s_handLayoutResolved = false;

    if (s_layoutBase != il2cpp::g_api.base) {
        s_layoutBase = il2cpp::g_api.base;
        s_layoutResolved = false;
        s_layoutOk = false;
        s_offCameraModel = s_offConfig = s_offAimingModel = 0;
        s_offWeaponModel = s_offAimModeModel = 0;
        s_offCameraStand = s_offCameraCrouch = 0;
        s_offAimCamStand = s_offAimCamCrouch = 0;
        s_offAimModeCameraFunc = 0;
        s_offShotPosStand = s_offShotPosCrouch = 0;
        s_handLayoutResolved = false;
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
        s_getShotPosRange = nullptr;
        s_getShotPosRangeFn = nullptr;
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
                s_getShotPosRange = il2cpp::FindMethod(aimModeDescClass, RR_S("get_ShotPosition"), 0);
                s_getShotPosRangeFn = il2cpp::GetMethodPointer(s_getShotPosRange);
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

    void* aimModeDesc = nullptr;
    if (s_adsLayoutOk) {
        void* aimModeModel = nullptr;
        void* weaponModel = nullptr;
        if (il2cpp::SafeRead<void*>(cameraModel, s_offAimModeModel, &aimModeModel) && aimModeModel &&
            il2cpp::SafeRead<void*>(cameraModel, s_offWeaponModel, &weaponModel) && weaponModel) {
            const il2cpp::MethodInfo* hasValMethod = s_getWeaponHasValue;
            void* hasValFnPtr = s_getWeaponHasValueFn;
            const il2cpp::MethodInfo* getValMethod = s_getWeaponValue;
            void* getValFnPtr = s_getWeaponValueFn;
            il2cpp::Il2CppClass* weaponClass = nullptr;
            if (il2cpp::SafeReadPtr(weaponModel, reinterpret_cast<void**>(&weaponClass)) && weaponClass) {
                if (const auto* m = il2cpp::FindMethod(weaponClass, RR_S("get_HasValue"), 0)) {
                    if (void* p = il2cpp::GetMethodPointer(m)) { hasValMethod = m; hasValFnPtr = p; }
                }
                if (const auto* m = il2cpp::FindMethod(weaponClass, RR_S("get_Value"), 0)) {
                    if (void* p = il2cpp::GetMethodPointer(m)) { getValMethod = m; getValFnPtr = p; }
                }
            }
            bool hasWeapon = false;
            void* weaponDesc = nullptr;
            if (hasValFnPtr && getValFnPtr && il2cpp::RunGuarded([&]() {
                    hasWeapon = reinterpret_cast<fnGetBool>(hasValFnPtr)(weaponModel, hasValMethod);
                    if (hasWeapon) {
                        using fnGetPtr = void* (*)(void*, const void*);
                        weaponDesc = reinterpret_cast<fnGetPtr>(getValFnPtr)(weaponModel, getValMethod);
                    }
                }) && weaponDesc) {
                using fnGetMode = void* (*)(void*, void*, const void*);
                il2cpp::RunGuarded([&]() {
                    aimModeDesc = reinterpret_cast<fnGetMode>(s_getAimModeFn)(aimModeModel, weaponDesc, s_getAimMode);
                });
            }
        }
    }

    // Also resolve hand/muzzle tripod (WeaponAimModeDescription.get_ShotPosition)
    // so obstruction checking can validate both camera and gun-hand lines of sight.
    if (aimModeDesc && s_getShotPosRangeFn) {
        using fnGetObj = void* (*)(void*, const void*);
        void* shotPosRange = nullptr;
        if (il2cpp::RunGuarded([&]() {
                shotPosRange = reinterpret_cast<fnGetObj>(s_getShotPosRangeFn)(aimModeDesc, s_getShotPosRange);
            }) && shotPosRange) {
            if (!s_handLayoutResolved) {
                il2cpp::Il2CppClass* rangeCls = nullptr;
                if (il2cpp::SafeReadPtr(shotPosRange, reinterpret_cast<void**>(&rangeCls)) && rangeCls) {
                    s_handLayoutResolved = true;
                    (void)ResolveFieldOffset(rangeCls, RR_S("<Stand>k__BackingField"), s_offShotPosStand);
                    (void)ResolveFieldOffset(rangeCls, RR_S("<Crouch>k__BackingField"), s_offShotPosCrouch);
                }
            }
            if (s_offShotPosStand && s_offShotPosCrouch) {
                TripodData hStand{}, hCrouch{};
                if (TryReadTripodSlot(shotPosRange, s_offShotPosStand, s_offHeight, s_offShoulder, s_offHand, s_offDistance, s_hasDistance, isLeft, hStand) &&
                    TryReadTripodSlot(shotPosRange, s_offShotPosCrouch, s_offHeight, s_offShoulder, s_offHand, s_offDistance, s_hasDistance, isLeft, hCrouch)) {
                    outHandTripod = LerpTripod(hStand, hCrouch, crouchBlend);
                    outHasHandTripod = true;
                }
            }
        }
    }

    void* camOwner = charConfig;
    uint32_t camStandOff = s_offCameraStand;
    uint32_t camCrouchOff = s_offCameraCrouch;
    if (isAimed) {
        if (!s_adsLayoutOk) return false;
        void* aimCamDesc = nullptr;
        if (aimModeDesc) {
            bool camFuncReady = true;
            if (s_offAimModeCameraFunc != 0) {
                void* camFunc = nullptr;
                if (!il2cpp::SafeReadPtr(static_cast<const uint8_t*>(aimModeDesc) + s_offAimModeCameraFunc, &camFunc) || !camFunc) {
                    camFuncReady = false;
                }
            }
            if (camFuncReady) {
                using fnGetCam = void* (*)(void*, const void*);
                il2cpp::RunGuarded([&]() {
                    aimCamDesc = reinterpret_cast<fnGetCam>(s_getAimCameraFn)(aimModeDesc, s_getAimCamera);
                });
            }
        }
        if (aimCamDesc) {
            camOwner = aimCamDesc;
            camStandOff = s_offAimCamStand;
            camCrouchOff = s_offAimCamCrouch;
        }
    }

    TripodData standTripod{}, crouchTripod{};
    if (!TryReadTripodSlot(camOwner, camStandOff, s_offHeight, s_offShoulder, s_offHand, s_offDistance, s_hasDistance, isLeft, standTripod)) {
        return false;
    }
    if (!TryReadTripodSlot(camOwner, camCrouchOff, s_offHeight, s_offShoulder, s_offHand, s_offDistance, s_hasDistance, isLeft, crouchTripod)) {
        outCamTripod = standTripod;
        return true;
    }
    outCamTripod = LerpTripod(standTripod, crouchTripod, crouchBlend);
    return true;
}

Vec3 ReadBaseShooterPosition(void* input, void* timeModel) {
    EnsureRuntimeCache();
    Vec3 basePos = g_status.playerPos;
    if (!g_status.battleCharacter) return basePos;

    // 1. Re-read live CharacterTransformModel so rapid movement / strafing after
    //    BuiltInUpdater does not add a frame of parallax error.
    if (g_rtCache.charTransformFn) {
        using FnGetPtr = void* (*)(void*, const void*);
        void* trModel = nullptr;
        if (il2cpp::RunGuarded([&]() {
                trModel = reinterpret_cast<FnGetPtr>(g_rtCache.charTransformFn)(
                    g_status.battleCharacter, g_rtCache.charTransform);
            }) && trModel) {
            Vec3 fresh{};
            if (il2cpp::SafeRead<Vec3>(trModel, offsets::field::CharTransform_X, &fresh) && Finite(fresh)) {
                basePos = fresh;
            }
        }
    }

    // 2. Apply ShotInterpolationModel sub-tick position blend matching
    //    ShotArgsSystem::Tick (0x4137990): lerp(prevPos, currPos, 1 - offset / period).
    if (input && g_rtCache.charShotInterpFn) {
        using FnGetPtr = void* (*)(void*, const void*);
        void* interp = nullptr;
        if (il2cpp::RunGuarded([&]() {
                interp = reinterpret_cast<FnGetPtr>(g_rtCache.charShotInterpFn)(
                    g_status.battleCharacter, g_rtCache.charShotInterp);
            }) && interp) {
            Vec3 currPos{}, prevPos{};
            if (il2cpp::SafeRead<Vec3>(interp, 0x10, &currPos) &&
                il2cpp::SafeRead<Vec3>(interp, 0x28, &prevPos) &&
                Finite(currPos) && Finite(prevPos)) {
                const float deltaSq = (currPos.x - prevPos.x) * (currPos.x - prevPos.x) +
                                      (currPos.y - prevPos.y) * (currPos.y - prevPos.y) +
                                      (currPos.z - prevPos.z) * (currPos.z - prevPos.z);
                const float alignSq = (currPos.x - basePos.x) * (currPos.x - basePos.x) +
                                      (currPos.y - basePos.y) * (currPos.y - basePos.y) +
                                      (currPos.z - basePos.z) * (currPos.z - basePos.z);
                if (deltaSq < 25.0f && alignSq < 1.0f) {
                    int64_t pTs = 0, sTs = 0;
                    int32_t period = kDefaultTickPeriodMs;
                    (void)ReadTimeTickInfo(timeModel, pTs, sTs, period);
                    il2cpp::Il2CppClass* inputClass = nullptr;
                    il2cpp::SafeReadPtr(input, reinterpret_cast<void**>(&inputClass));
                    const auto& extra = GetInputExtraLayout(inputClass);
                    int32_t shotTimeOff = 0;
                    if (il2cpp::SafeRead<int32_t>(input, extra.shotPlayerTimeOffset, &shotTimeOff) &&
                        shotTimeOff >= 0 && shotTimeOff < period && period > 0) {
                        const float t = std::clamp(1.0f - static_cast<float>(shotTimeOff) / static_cast<float>(period), 0.0f, 1.0f);
                        basePos = {
                            prevPos.x + (currPos.x - prevPos.x) * t,
                            prevPos.y + (currPos.y - prevPos.y) * t,
                            prevPos.z + (currPos.z - prevPos.z) * t
                        };
                    }
                }
            }
        }
    }
    return basePos;
}

bool TryReadSpreadCompensationParams(uint64_t& outSeed, float& outSpread) {
    outSeed = 0;
    outSpread = 0.0f;
    EnsureRuntimeCache();
    if (!g_status.battleCharacter || !g_rtCache.privRandomFn || g_rtCache.offRandomSeed == 0) return false;

    void* privateModel = nullptr;
    if (!il2cpp::SafeRead<void*>(g_status.battleCharacter, offsets::field::BattleChar_PrivateModel, &privateModel) ||
        !privateModel) {
        return false;
    }

    using FnGetPtr = void* (*)(void*, const void*);
    void* randomModel = nullptr;
    if (!il2cpp::RunGuarded([&]() {
            randomModel = reinterpret_cast<FnGetPtr>(g_rtCache.privRandomFn)(privateModel, g_rtCache.privRandom);
        }) || !randomModel) {
        return false;
    }

    void* seedObj = nullptr;
    if (!il2cpp::SafeRead<void*>(randomModel, g_rtCache.offRandomSeed, &seedObj) || !seedObj) return false;

    il2cpp::Il2CppClass* seedClass = nullptr;
    if (!il2cpp::SafeReadPtr(seedObj, reinterpret_cast<void**>(&seedClass)) || !seedClass) return false;
    const il2cpp::MethodInfo* seedGetter = il2cpp::FindMethod(seedClass, RR_S("get_Value"), 0);
    if (!seedGetter) seedGetter = il2cpp::FindMethod(seedClass, RR_S("get_Seed"), 0);
    void* seedGetterFn = seedGetter ? il2cpp::GetMethodPointer(seedGetter) : nullptr;
    if (!seedGetterFn) return false;

    uint64_t seedVal = 0;
    if (!il2cpp::RunGuarded([&]() {
            using FnGetU64 = uint64_t (*)(void*, const void*);
            seedVal = reinterpret_cast<FnGetU64>(seedGetterFn)(seedObj, seedGetter);
        }) || seedVal == 0) {
        return false;
    }

    float spread = 0.0f;
    if (g_cfg.noSpread) {
        spread = g_status.lastLocalSpread.load(std::memory_order_relaxed);
    }
    if (spread <= 1e-5f) {
        void* spreadArgs = nullptr;
        uint8_t hasSpread = 0;
        float argSpread = 0.0f;
        if (il2cpp::SafeReadPtr(static_cast<const uint8_t*>(privateModel) + offsets::field::PrivateChar_WeaponSpreadArgs, &spreadArgs) &&
            spreadArgs &&
            il2cpp::SafeRead<uint8_t>(spreadArgs, offsets::field::WeaponSpreadArgs_HasSpread, &hasSpread) &&
            hasSpread &&
            il2cpp::SafeRead<float>(spreadArgs, offsets::field::WeaponSpreadArgs_Spread, &argSpread) &&
            std::isfinite(argSpread) && argSpread > 0.0f && argSpread < 0.35f) {
            spread = argSpread;
        }
    }
    if (spread <= 1e-5f && g_rtCache.privWeaponSpreadFn) {
        void* spreadModel = nullptr;
        if (il2cpp::RunGuarded([&]() {
                spreadModel = reinterpret_cast<FnGetPtr>(g_rtCache.privWeaponSpreadFn)(
                    privateModel, g_rtCache.privWeaponSpread);
            }) && spreadModel) {
            il2cpp::Il2CppClass* smCls = nullptr;
            if (il2cpp::SafeReadPtr(spreadModel, reinterpret_cast<void**>(&smCls)) && smCls) {
                if (const auto* gm = il2cpp::FindMethod(smCls, RR_S("get_Value"), 0)) {
                    if (void* gfn = il2cpp::GetMethodPointer(gm)) {
                        float val = 0.0f;
                        if (il2cpp::RunGuarded([&]() {
                                using FnGetF = float (*)(void*, const void*);
                                val = reinterpret_cast<FnGetF>(gfn)(spreadModel, gm);
                            }) && std::isfinite(val) && val > 1e-5f && val < 0.35f) {
                            spread = val;
                        }
                    }
                }
            }
        }
    }

    if (!std::isfinite(spread) || spread <= 1e-5f || spread >= 0.35f) return false;
    outSeed = seedVal;
    outSpread = spread;
    return true;
}

void MaybeApplyRapidFire(void* updater, void* input) {
    if (!g_cfg.rapidFire || g_unloadRequested.load(std::memory_order_acquire) ||
        g_cfg.menuOpen || !IsWindowFocused() || !IsFireHeld()) {
        return;
    }
    if (!g_status.hasLocalPlayer || !g_status.battleCharacter) return;

    EnsureRuntimeCache();
    // Never inject shots while a menu, inventory, map, or loot UI holds an unlocked cursor.
    if (g_rtCache.cursorLockStateFn) {
        int lockState = 0;
        if (!il2cpp::RunGuarded([&]() {
                using FnGetInt = int (*)(const void*);
                lockState = reinterpret_cast<FnGetInt>(g_rtCache.cursorLockStateFn)(g_rtCache.cursorLockState);
            }) || lockState != 1) {
            return;
        }
    }

    if (!g_rtCache.charWeaponFn || !g_rtCache.charFireModelFn || !g_rtCache.descIsAutoFn ||
        !g_rtCache.fireShotEndTsFn) {
        return;
    }

    using FnGetPtr = void* (*)(void*, const void*);
    using FnGetBool = bool (*)(void*, const void*);
    using FnGetI64 = int64_t (*)(void*, const void*);
    using FnGetF32 = float (*)(void*, const void*);

    void* weaponModel = nullptr;
    void* fireModel = nullptr;
    void* reloadModel = nullptr;
    void* privateModel = nullptr;
    (void)il2cpp::SafeRead<void*>(g_status.battleCharacter, offsets::field::BattleChar_PrivateModel, &privateModel);
    if (!il2cpp::RunGuarded([&]() {
            weaponModel = reinterpret_cast<FnGetPtr>(g_rtCache.charWeaponFn)(g_status.battleCharacter, g_rtCache.charWeapon);
            fireModel = reinterpret_cast<FnGetPtr>(g_rtCache.charFireModelFn)(g_status.battleCharacter, g_rtCache.charFireModel);
            if (g_rtCache.charReloadFn) {
                reloadModel = reinterpret_cast<FnGetPtr>(g_rtCache.charReloadFn)(g_status.battleCharacter, g_rtCache.charReload);
            }
        }) || !weaponModel || !fireModel) {
        return;
    }

    // Read WeaponDescription via runtime WeaponModel methods.
    il2cpp::Il2CppClass* wmCls = nullptr;
    if (!il2cpp::SafeReadPtr(weaponModel, reinterpret_cast<void**>(&wmCls)) || !wmCls) return;
    const auto* hasM = il2cpp::FindMethod(wmCls, RR_S("get_HasValue"), 0);
    const auto* valM = il2cpp::FindMethod(wmCls, RR_S("get_Value"), 0);
    void* hasFn = il2cpp::GetMethodPointer(hasM);
    void* valFn = il2cpp::GetMethodPointer(valM);
    if (!hasFn || !valFn) return;

    bool hasWeapon = false;
    void* weaponDesc = nullptr;
    if (!il2cpp::RunGuarded([&]() {
            hasWeapon = reinterpret_cast<FnGetBool>(hasFn)(weaponModel, hasM);
            if (hasWeapon) weaponDesc = reinterpret_cast<FnGetPtr>(valFn)(weaponModel, valM);
        }) || !hasWeapon || !weaponDesc) {
        return;
    }

    bool isAutomatic = true;
    int64_t shotCooldown = 0;
    float weaponRange = 0.0f;
    if (!il2cpp::RunGuarded([&]() {
            isAutomatic = reinterpret_cast<FnGetBool>(g_rtCache.descIsAutoFn)(weaponDesc, g_rtCache.descIsAuto);
            if (g_rtCache.descCooldownFn)
                shotCooldown = reinterpret_cast<FnGetI64>(g_rtCache.descCooldownFn)(weaponDesc, g_rtCache.descCooldown);
            if (g_rtCache.descRangeFn)
                weaponRange = reinterpret_cast<FnGetF32>(g_rtCache.descRangeFn)(weaponDesc, g_rtCache.descRange);
        })) {
        return;
    }
    if (isAutomatic || shotCooldown <= 0 || weaponRange <= 1.0f) return;

    // Check reload and magazine state if resolved cleanly.
    if (reloadModel && g_rtCache.reloadIsInProcessFn) {
        bool reloading = false;
        if (!il2cpp::RunGuarded([&]() {
                reloading = reinterpret_cast<FnGetBool>(g_rtCache.reloadIsInProcessFn)(reloadModel, g_rtCache.reloadIsInProcess);
            }) || reloading) {
            return;
        }
    }
    if (privateModel && g_rtCache.privMagazineFn && g_rtCache.magIsEmptyFn) {
        void* mag = nullptr;
        bool empty = false;
        if (!il2cpp::RunGuarded([&]() {
                mag = reinterpret_cast<FnGetPtr>(g_rtCache.privMagazineFn)(privateModel, g_rtCache.privMagazine);
                if (mag) empty = reinterpret_cast<FnGetBool>(g_rtCache.magIsEmptyFn)(mag, g_rtCache.magIsEmpty);
            }) || (mag && empty)) {
            return;
        }
    }

    bool fireBusy = false;
    int64_t shotEndTs = 0;
    if (!il2cpp::RunGuarded([&]() {
            if (g_rtCache.fireIsInProcessFn)
                fireBusy = reinterpret_cast<FnGetBool>(g_rtCache.fireIsInProcessFn)(fireModel, g_rtCache.fireIsInProcess);
            shotEndTs = reinterpret_cast<FnGetI64>(g_rtCache.fireShotEndTsFn)(fireModel, g_rtCache.fireShotEndTs);
        }) || fireBusy) {
        return;
    }

    void* timeModel = ResolveTimeModel(updater);
    int64_t playerStartTs = 0, simStartTs = 0;
    int32_t tickPeriod = kDefaultTickPeriodMs;
    if (!ReadTimeTickInfo(timeModel, playerStartTs, simStartTs, tickPeriod) || tickPeriod <= 1) return;
    if (playerStartTs < shotEndTs) return;

    const int32_t optimalOffset = static_cast<int32_t>(
        std::clamp<int64_t>(playerStartTs - shotEndTs, 0, tickPeriod - 1));

    uint8_t currentShot = 0;
    if (!il2cpp::SafeRead<uint8_t>(input, kIsShot, &currentShot)) return;

    il2cpp::Il2CppClass* inputClass = nullptr;
    il2cpp::SafeReadPtr(input, reinterpret_cast<void**>(&inputClass));
    const auto& extra = GetInputExtraLayout(inputClass);

    if (currentShot == 0) {
        (void)il2cpp::SafeWrite<uint8_t>(input, kIsShot, 1);
        (void)il2cpp::SafeWrite<uint8_t>(input, extra.isFirstShotInQueue, 1);
        (void)il2cpp::SafeWrite<int32_t>(input, kShotLookOffset, 0);
        (void)il2cpp::SafeWrite<int32_t>(input, extra.shotPlayerTimeOffset, optimalOffset);
        (void)il2cpp::SafeWrite<int32_t>(input, extra.shotSimulatedTimeOffset, 0);
    } else {
        uint8_t firstInQueue = 0;
        int32_t existingOffset = 0;
        if (il2cpp::SafeRead<uint8_t>(input, extra.isFirstShotInQueue, &firstInQueue) && firstInQueue != 0 &&
            il2cpp::SafeRead<int32_t>(input, extra.shotPlayerTimeOffset, &existingOffset) &&
            optimalOffset > existingOffset) {
            (void)il2cpp::SafeWrite<int32_t>(input, extra.shotPlayerTimeOffset, optimalOffset);
        }
    }
}

bool Prepare(void* updater, void* input, Angles& desired) {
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
    if (!il2cpp::GetMainCameraBasis(forward, right, up, cameraPosition) || !Finite(cameraPosition)) {
        SetState(State::InvalidDirection); return false;
    }

    void* timeModel = ResolveTimeModel(updater);
    const float crouchBlend = ReadCrouchBlend(timeModel);
    const Vec3 baseCharPos = ReadBaseShooterPosition(input, timeModel);
    const float eyeHeight = 1.55f + (1.08f - 1.55f) * crouchBlend;

    Vec3 position{baseCharPos.x, baseCharPos.y + eyeHeight, baseCharPos.z};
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

    TripodData camTripod{}, handTripod{};
    bool hasHandTripod = false;
    const bool hasCamTripod = TryReadShotTripods(crouchBlend, camTripod, hasHandTripod, handTripod);
    if (hasCamTripod) {
        for (int iter = 0; iter < 4; ++iter) {
            const Vec3 candidate = ComputeTripodPivotInternal(baseCharPos, camTripod, solvedYaw, solvedPitch);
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
        if (hasHandTripod) {
            const Vec3 handPos = ComputeTripodPivotInternal(baseCharPos, handTripod, solvedYaw, solvedPitch);
            const float diffSq = (handPos.x - position.x) * (handPos.x - position.x) +
                                 (handPos.y - position.y) * (handPos.y - position.y) +
                                 (handPos.z - position.z) * (handPos.z - position.z);
            if (diffSq > 0.01f) {
                const auto handVis = target_visibility::Check(handPos, target.point, target.targetEntityId);
                if (handVis == target_visibility::Result::Blocked) {
                    SetState(State::Obstructed);
                    return false;
                }
            }
        }
    }

    uint64_t seed = 0;
    float spread = 0.0f;
    if (TryReadSpreadCompensationParams(seed, spread)) {
        const Vec3 targetDir = DirectionFromYawPitchVec(solvedYaw, solvedPitch);
        const Vec3 compensated = CompensateSpreadPcg32Internal(targetDir, seed, spread);
        YawPitchFromDirectionVec(compensated, solvedYaw, solvedPitch);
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
    auto* dataModelClass = il2cpp::FindClass(RR_S("Client.dll"), RR_S("ClientCore.Prediction.BattleInputDataModel"), RR_S("BattleInputDataModel"));
    auto* dataStructClass = il2cpp::FindClass(RR_S("Models.dll"), RR_S("Models.Prediction"), RR_S("BattleInputData"));
    if (!updaterClass || !dataModelClass || !dataStructClass) return false;
    uint32_t isLookBoxed = 0, lxBoxed = 0, lyBoxed = 0, isShotBoxed = 0, offsetBoxed = 0;
    if (!ResolveFieldOffset(updaterClass, RR_S("_battleInputModel"), out.battleInputModel) ||
        !ResolveFieldOffset(updaterClass, RR_S("_battleInputDataModel"), out.battleInputDataModel) ||
        !ResolveFieldOffset(dataModelClass, RR_S("<HasNewInputData>k__BackingField"), out.hasNewInputData) ||
        !ResolveFieldOffset(dataModelClass, RR_S("<InputData>k__BackingField"), out.inputData) ||
        !ResolveFieldOffset(dataStructClass, RR_S("<IsLookDirectionInput>k__BackingField"), isLookBoxed) ||
        !ResolveFieldOffset(dataStructClass, RR_S("<Lx>k__BackingField"), lxBoxed) ||
        !ResolveFieldOffset(dataStructClass, RR_S("<Ly>k__BackingField"), lyBoxed) ||
        !ResolveFieldOffset(dataStructClass, RR_S("<IsShotInput>k__BackingField"), isShotBoxed) ||
        !ResolveFieldOffset(dataStructClass, RR_S("<ShotLookOffset>k__BackingField"), offsetBoxed)) {
        return false;
    }
    out.hasTimeModel = ResolveFieldOffset(updaterClass, RR_S("_timeModel"), out.timeModel);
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
    if ((!g_cfg.silentAimEnabled && !g_cfg.rapidFire) || g_unloadRequested.load(std::memory_order_acquire)) {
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

    // Inject rapid-fire semi-auto input first so silent aim redirects it too.
    MaybeApplyRapidFire(updater, input);

    if (!g_cfg.silentAimEnabled) {
        SetState(State::Disabled);
        g_insideCapture = true;
        il2cpp::RunGuarded([&]() { original(updater, method); });
        g_insideCapture = false;
        return;
    }

    // Evaluate shot gates before original Update consumes and resets BattleInputModel.
    Angles desired{};
    const bool shouldRedirect = dataModel && Prepare(updater, input, desired);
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
    if (g_insideCapture || !output) {
        return original(input, timestamp, output, method);
    }
    // Other prediction worlds may use the same native method.
    if (!input || input != LocalInput()) return original(input, timestamp, output, method);

    MaybeApplyRapidFire(nullptr, input);
    if (!g_cfg.silentAimEnabled || g_unloadRequested.load(std::memory_order_acquire)) {
        Invalidate(State::Disabled);
        return original(input, timestamp, output, method);
    }
    Angles desired{};
    return Prepare(nullptr, input, desired)
        ? CaptureRedirected(original, input, timestamp, output, method, desired)
        : original(input, timestamp, output, method);
}
} // namespace

bool Initialize() {
    std::lock_guard<std::mutex> lock(g_initializeMutex);
    if (g_hooked.load(std::memory_order_acquire)) return true;
    if (!il2cpp::g_api.initialized || g_unloadRequested.load(std::memory_order_acquire)) return false;
    auto* klass = il2cpp::FindClass(RR_S("Models.dll"), RR_S("Models.Prediction.BattleInput"), RR_S("BattleInputModel"));
    if (!LayoutMatches(klass)) return false;
    if (g_cfg.allowInlineFallbacks && !g_cfg.protectedLaunch) {
        if (g_original.load(std::memory_order_acquire) != nullptr) {
            g_hooked.store(true, std::memory_order_release);
            return true;
        }
        const auto* method = il2cpp::FindMethod(klass, RR_S("TryGetInputData"), 2);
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
            diagnostics::Log(RR_S("Silent aim: connected shot-only BattleInputModel.TryGetInputData consumer"));
        return g_hooked.load(std::memory_order_acquire);
    }

    // Data-hook-only mode (protected launch): hook BattleInputUpdater::Update
    // through both its own class/IBattleInputUpdater slots AND Core.Updater.IUpdater
    // (which CompositeUpdater / BattleUpdater uses to tick it) with zero .text writes.
    auto* updaterClass = il2cpp::FindClass(RR_S("Client.dll"), RR_S("ClientCore.Prediction.BattleInputUpdater"), RR_S("BattleInputUpdater"));
    const auto* updateMethod = il2cpp::FindMethod(updaterClass, RR_S("Update"), 0);
    if (!updaterClass || !updateMethod || !il2cpp::GetMethodPointer(updateMethod)) return false;
    UpdaterLayout layout{};
    if (!ResolveUpdaterLayout(updaterClass, layout)) return false;
    g_updaterLayout = layout;
    auto* iBattleUpdater = il2cpp::FindClass(RR_S("Client.dll"), RR_S("ClientCore.Prediction.BattleInputUpdater"), RR_S("IBattleInputUpdater"));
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
        diagnostics::Log(RR_S("Silent aim: connected shot-only BattleInputUpdater.Update consumer (vtable)"));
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

bool TryEstimateShotOrigin(Vec3& outOrigin) {
    if (!g_status.hasLocalPlayer || !Finite(g_status.playerPos)) return false;
    Vec3 forward{}, right{}, up{}, camPos{};
    if (!il2cpp::GetMainCameraBasis(forward, right, up, camPos)) return false;
    float curYaw = 0.0f, curPitch = 0.0f;
    YawPitchFromDirectionVec(forward, curYaw, curPitch);

    void* timeModel = ResolveTimeModel(nullptr);
    const float crouchBlend = ReadCrouchBlend(timeModel);
    TripodData camTripod{}, handTripod{};
    bool hasHand = false;
    if (TryReadShotTripods(crouchBlend, camTripod, hasHand, handTripod)) {
        outOrigin = ComputeTripodPivotInternal(g_status.playerPos, camTripod, curYaw, curPitch);
        return Finite(outOrigin);
    }
    const float eyeHeight = 1.55f + (1.08f - 1.55f) * crouchBlend;
    outOrigin = {g_status.playerPos.x, g_status.playerPos.y + eyeHeight, g_status.playerPos.z};
    return true;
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
void SetFireKeyDown(bool held) { g_testFireKeyOverride = held ? 1 : 0; }
void ClearFireKeyOverride() { g_testFireKeyOverride = -1; }
void AdvanceTime(uint32_t milliseconds) { g_testElapsed += std::chrono::milliseconds(milliseconds); }
Vec3 ComputeTripodPivot(const Vec3& basePos, float height, const Vec3& shoulder,
                        float hand, bool isLeft, float yaw, float pitch) {
    return ComputeTripodPivotInternal(basePos, {height, shoulder, hand, 0.0f, isLeft}, yaw, pitch);
}
float Pcg32NextFloat(uint64_t& seed) { return Pcg32NextFloatInternal(seed); }
Vec3 ApplyGameSpread(const Vec3& dir, uint64_t& seed, float spread, float* outU, float* outV) {
    return ApplyGameSpreadInternal(NormalizeVec3(dir), seed, spread, outU, outV);
}
Vec3 CompensateSpreadPcg32(const Vec3& targetDir, uint64_t seed, float spread) {
    return CompensateSpreadPcg32Internal(targetDir, seed, spread);
}
}
#endif
} // namespace rr::silent_aim
