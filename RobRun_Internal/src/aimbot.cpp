#include "aimbot.h"
#include "config.h"
#include "offsets.h"
#include "il2cpp.h"
#include "hook_engine.h"
#include "renderer.h"
#include "weapon.h"
#include "entity_identity.h"
#include "entity_pose.h"
#include "esp_geometry.h"
#include "frame_sync.h"
#include "aim_control.h"
#include "aim_prediction.h"
#include "silent_aim.h"
#include "weapon_esp.h"
#include "appearance.h"
#include "esp_visuals.h"
#include "target_point.h"
#include "target_visibility.h"
#include "input.h"
#include "obf_str.h"
#include <windows.h>
#include <vector>
#include <mutex>
#include <cmath>
#include <cstdio>
#include <algorithm>
#include <cstdint>
#include <array>
#include <cstring>
#include <limits>
#include <utility>

namespace rr::aimbot {

void Hook_PlayerBulletTrailUpdate(void* updater, const void* method);

namespace {

using fnUpdaterUpdate = void (*)(void*, const void*);
fnUpdaterUpdate oSpriteRecoilUpdate = nullptr;
fnUpdaterUpdate oOpticsRecoilUpdate = nullptr;
fnUpdaterUpdate oCamShotAnimUpdate = nullptr;
fnUpdaterUpdate oFakeSpreadUpdate = nullptr;
fnUpdaterUpdate oPlayerBulletTrailUpdate = nullptr;

uintptr_t g_hookInitBase = 0;
bool g_recoilHooked = false;
bool g_opticsHooked = false;
bool g_camShotHooked = false;
bool g_spreadHooked = false;
bool g_weaponSpreadHooked = false;
bool g_tracerHooked = false;

constexpr double kTargetSwitchWindowSeconds = 0.45;
constexpr float kLockHysteresisScale = 1.15f;
constexpr float kLockStickinessFactor = 0.65f;
constexpr float kDistanceScoreWeight = 0.0025f;
constexpr float kMinTrackableSpeed = 0.15f;
constexpr float kMaxTrackableSpeed = 45.0f;
constexpr float kMaxVerticalLeadSpeed = 12.0f;
constexpr float kPipelineLeadSeconds = 0.025f;
constexpr float kMaxAimLeadSeconds = 0.060f;
constexpr float kMaxAimLeadMeters = 0.65f;
constexpr float kSilentLeadSeconds = 0.0f;
constexpr float kMaxSilentLeadMeters = 0.40f;
constexpr size_t kMaxAimCandidates = 32;

struct TargetSnapshot {
    int32_t entityId = 0;
    int32_t role = -1;
    int32_t health = -1;
    int32_t maxHealth = -1;
    int64_t inventoryValue = -1;
    bool isPlayer = false;
    bool isTeammate = false;
    bool isDead = false;
    bool isCrouching = false;
    bool isHidden = false;
    bool renderAligned = false;
    float distanceM = 0.0f;
    float footX = 0.0f;
    float footY = 0.0f;
    float headX = 0.0f;
    float headY = 0.0f;
    float aimX = 0.0f;
    float aimY = 0.0f;
    float boxLeft = 0.0f;
    float boxTop = 0.0f;
    float boxRight = 0.0f;
    float boxBottom = 0.0f;
    std::array<esp::Point, pose::kJointCount> joints{};
    uint32_t jointMask = 0;
    esp::Point velocity{};
    double sampleTime = 0.0;
    double sampleInterval = 0.0;
    Vec3 root{};
    uintptr_t source = 0;
    weapon_esp::Snapshot weapon{};
};

struct Candidate {
    void* entity = nullptr;
    bool player = false;
};

struct Metadata {
    uintptr_t source = 0;
    int32_t entityId = 0;
    double nextRefresh = 0.0;
    int role = -1;
    int health = -1;
    int maxHealth = -1;
    bool dead = false;      // dead or knocked out (incapacitated)
    bool knocked = false;   // knocked/downed but not necessarily dead
    bool crouching = false;
    bool ally = false;
    bool isPlayer = false;
    int64_t inventoryValue = -1;
    weapon_esp::Snapshot weapon{};
    double nextWeaponRefresh = 0.0;
    // World-space motion tracking for target velocity lead compensation.
    Vec3 lastRoot{};
    Vec3 filteredVelocity{};
    double lastMotionTime = 0.0;
    uint8_t motionSamples = 0;
    // Acceleration-aware estimate derived from filteredVelocity each tick
    // (see UpdateTargetMotion); feeds aim_prediction::PredictPosition for
    // both view tracking and silent aim leads below.
    aim_prediction::MotionState motion{};
};

struct AimPointList {
    std::array<Vec3, 4> points{};
    size_t count = 0;
    void Add(const Vec3& p) {
        if (count < points.size() &&
            std::isfinite(p.x) && std::isfinite(p.y) && std::isfinite(p.z)) {
            points[count++] = p;
        }
    }
};

struct AimCandidate {
    int32_t entityId = 0;
    AimPointList points{};
    aim_prediction::MotionState motion{};
    double sampleTime = 0.0;
    uint64_t passId = 0;
    esp::Point primaryScreen{};
    float distanceM = 0.0f;
    float distanceSq = 0.0f;
    float fovDistPx = 0.0f;
    float score = 0.0f;
    bool isLocked = false;
    bool inStrictFov = false;
};

struct SilentCandidate {
    int32_t entityId = 0;
    AimPointList points{};
    aim_prediction::MotionState motion{};
    double sampleTime = 0.0;
    uint64_t passId = 0;
    float score = 0.0f;
};

std::mutex g_snapMutex;
// Serializes CollectTargets/ClearTargets across main-thread ticks, SRP camera
// callbacks, and Present fallback passes. Recursive because CollectTargets
// calls ClearTargets on early-exit paths while holding it.
std::recursive_mutex g_collectMutex;
std::vector<TargetSnapshot> g_renderTargets;
std::vector<TargetSnapshot> g_workTargets;
std::vector<TargetSnapshot> g_previousTargets;
AcquisitionDiagnostics g_acquisition{};
std::vector<Candidate> g_candidates;
std::vector<Metadata> g_metadata;
struct HideObjectEntry {
    int32_t cabinetId = 0;
    int32_t occupantId = -1;
    Vec3 position{};
    bool hasPosition = false;
};
std::vector<HideObjectEntry> g_hideObjects;
bool g_hideObjectsRefreshed = false;
void* g_candidateEntries = nullptr;
void* g_candidateWorld = nullptr;
int32_t g_candidateCount = 0;
uint32_t g_candidateCapacity = 0;
double g_nextDiscovery = 0.0;
int g_snapshotWidth = 0;
int g_snapshotHeight = 0;
uint64_t g_snapshotGeneration = 0;

std::atomic<float> g_fovCenterX{0.0f};
std::atomic<float> g_fovCenterY{0.0f};
void* g_projectionCamera = nullptr;
esp::Viewport g_projectionViewport{};
esp::Matrix g_projectionLens{};
bool g_projectionHistory = false;
bool g_projectionUsedMatrix = false;
float g_projectionNativeWidth = 0.0f;
float g_projectionNativeHeight = 0.0f;

std::mutex g_fovMutex;
void* g_fovCamera = nullptr;
float g_originalFov = 0.0f;
bool g_fovOverridden = false;
bool g_originalFovCaptured = false;

double g_lastMainCameraCapture = 0.0;
int32_t g_lastAimEntityId = 0;
double g_targetSwitchUntil = 0.0;

bool FiniteVec(const Vec3& v) {
    return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z);
}

aim_control::State AcquisitionState() {
    using State = aim_control::State;
    if (!g_cfg.aimbotEnabled || g_unloadRequested.load()) return State::Disabled;
    if (!il2cpp::g_api.initialized || !g_status.hasLocalPlayer) return State::WaitingPlayer;
    if (!g_status.battleEntities) return State::EntitiesUnavailable;
    if (!g_status.mainCamera) return State::WaitingCamera;
    return State::NoTarget;
}

void ClearTargets(aim_control::State reason) {
    std::lock_guard<std::recursive_mutex> collectLock(g_collectMutex);
    target_visibility::ShutdownOnMainThread();
    g_status.espEntityCount = 0;
    g_status.aimLocked = false;
    aim_control::Clear(reason);
    silent_aim::Clear();
    g_status.espRenderedCount.store(0);
    g_status.espSkeletonCount.store(0);
    g_status.espCameraSynchronized.store(false);
    std::lock_guard<std::mutex> lock(g_snapMutex);
    const auto acquisitionGeneration = g_acquisition.generation + 1;
    g_acquisition = {};
    g_acquisition.generation = acquisitionGeneration;
    g_acquisition.maxDistanceM = g_cfg.aimMaxDistance;
    g_acquisition.radiusPx = g_cfg.aimFovPx;
    g_renderTargets.clear();
    g_previousTargets.clear();
    g_candidates.clear();
    g_metadata.clear();
    g_hideObjects.clear();
    g_hideObjectsRefreshed = false;
    g_candidateEntries = nullptr;
    g_candidateWorld = nullptr;
    g_projectionCamera = nullptr;
    g_projectionHistory = false;
    g_lastAimEntityId = 0;
    g_targetSwitchUntil = 0.0;
    ++g_snapshotGeneration;
}

double NowSeconds() {
    static const double inverseFrequency = [] {
        LARGE_INTEGER frequency{};
        return QueryPerformanceFrequency(&frequency) && frequency.QuadPart > 0
            ? 1.0 / static_cast<double>(frequency.QuadPart) : 0.0;
    }();
    LARGE_INTEGER counter{};
    if (inverseFrequency > 0.0 && QueryPerformanceCounter(&counter))
        return static_cast<double>(counter.QuadPart) * inverseFrequency;
    return static_cast<double>(GetTickCount64()) * 0.001;
}

Metadata& MetadataFor(uintptr_t source, int32_t entityId) {
    constexpr size_t kMetaBuckets = 512; // power of 2
    static std::array<uint16_t, kMetaBuckets> s_metaBuckets{};
    static bool s_bucketsInit = false;
    if (!s_bucketsInit) {
        s_metaBuckets.fill(0xFFFFu);
        s_bucketsInit = true;
    }

    const size_t base = ((source >> 4) ^ (static_cast<size_t>(entityId) * 0x9E3779B9u)) & (kMetaBuckets - 1);
    size_t insertSlot = kMetaBuckets;
    for (size_t probe = 0; probe < 8; ++probe) {
        const size_t slotIndex = (base + probe) & (kMetaBuckets - 1);
        const uint16_t idx = s_metaBuckets[slotIndex];
        if (idx == 0xFFFFu) {
            if (insertSlot == kMetaBuckets) insertSlot = slotIndex;
            break;
        }
        if (idx < g_metadata.size() &&
            g_metadata[idx].source == source &&
            g_metadata[idx].entityId == entityId) {
            return g_metadata[idx];
        }
    }
    if (insertSlot == kMetaBuckets) insertSlot = base;

    for (size_t i = 0; i < g_metadata.size(); ++i) {
        if (g_metadata[i].source == source && g_metadata[i].entityId == entityId) {
            s_metaBuckets[insertSlot] = static_cast<uint16_t>(i);
            return g_metadata[i];
        }
    }
    if (g_metadata.size() < esp::kMaxTargets) {
        const uint16_t newIdx = static_cast<uint16_t>(g_metadata.size());
        g_metadata.push_back({});
        g_metadata.back().source = source;
        g_metadata.back().entityId = entityId;
        s_metaBuckets[insertSlot] = newIdx;
        return g_metadata.back();
    }
    auto oldest = std::min_element(g_metadata.begin(), g_metadata.end(),
        [](const Metadata& a, const Metadata& b) { return a.nextRefresh < b.nextRefresh; });
    *oldest = {};
    oldest->source = source;
    oldest->entityId = entityId;
    s_metaBuckets[insertSlot] = static_cast<uint16_t>(oldest - g_metadata.begin());
    return *oldest;
}

size_t HashLookupName(const char* name) {
    size_t h = 2166136261u;
    for (const unsigned char* p = reinterpret_cast<const unsigned char*>(name); p && *p; ++p) {
        h ^= *p;
        h *= 16777619u;
    }
    return h;
}

const il2cpp::MethodInfo* FindObjectMethod(void* obj, const char* name, int args) {
    il2cpp::Il2CppClass* cls = nullptr;
    if (!name || !il2cpp::SafeReadPtr(obj, reinterpret_cast<void**>(&cls)) || !cls) return nullptr;
    struct CachedMethod {
        il2cpp::Il2CppClass* klass = nullptr;
        char name[48]{};
        int args = 0;
        const il2cpp::MethodInfo* method = nullptr;
        ULONGLONG nextRetry = 0;
    };
    constexpr size_t kMethodBuckets = 512; // power of 2
    static std::array<CachedMethod, kMethodBuckets> cache{};
    static uintptr_t cachedBase = 0;
    if (cachedBase != il2cpp::g_api.base) {
        cachedBase = il2cpp::g_api.base;
        cache.fill({});
    }
    const ULONGLONG now = GetTickCount64();
    const size_t base = ((reinterpret_cast<uintptr_t>(cls) >> 4) ^
                         HashLookupName(name) ^
                         static_cast<size_t>(args * 31)) & (kMethodBuckets - 1);
    size_t insertSlot = base;
    bool haveEmpty = false;
    for (size_t probe = 0; probe < 12; ++probe) {
        auto& item = cache[(base + probe) & (kMethodBuckets - 1)];
        if (!item.klass) {
            if (!haveEmpty) { insertSlot = (base + probe) & (kMethodBuckets - 1); haveEmpty = true; }
            break;
        }
        if (item.klass == cls && item.args == args && std::strcmp(item.name, name) == 0) {
            if (item.method || now < item.nextRetry) return item.method;
            item.method = il2cpp::FindMethod(cls, name, args);
            item.nextRetry = now + 250;
            return item.method;
        }
    }
    const auto* method = il2cpp::FindMethod(cls, name, args);
    auto& dst = cache[insertSlot];
    dst.klass = cls;
    std::snprintf(dst.name, sizeof(dst.name), "%s", name);
    dst.args = args;
    dst.method = method;
    dst.nextRetry = now + 250;
    return method;
}

bool ReadOptionalInstancePointer(void* obj, const char* name, void** outValue) {
    if (outValue) *outValue = nullptr;
    if (!obj || !name || !outValue || !il2cpp::g_api.initialized) return false;
    il2cpp::Il2CppClass* cls = nullptr;
    if (!il2cpp::SafeReadPtr(obj, reinterpret_cast<void**>(&cls)) || !cls) return false;
    struct CachedField {
        il2cpp::Il2CppClass* klass = nullptr;
        char name[48]{};
        uint32_t offset = 0;
        bool found = false;
        ULONGLONG nextRetry = 0;
    };
    constexpr size_t kFieldBuckets = 256; // power of 2
    static std::array<CachedField, kFieldBuckets> cache{};
    static uintptr_t cachedBase = 0;
    if (cachedBase != il2cpp::g_api.base) {
        cachedBase = il2cpp::g_api.base;
        cache.fill({});
    }
    const size_t base = ((reinterpret_cast<uintptr_t>(cls) >> 4) ^
                         HashLookupName(name)) & (kFieldBuckets - 1);
    size_t insertSlot = base;
    for (size_t probe = 0; probe < 8; ++probe) {
        const size_t idx = (base + probe) & (kFieldBuckets - 1);
        const auto& item = cache[idx];
        if (!item.klass) { insertSlot = idx; break; }
        if (item.klass == cls && std::strcmp(item.name, name) == 0) {
            if (item.found) return il2cpp::SafeRead<void*>(obj, item.offset, outValue);
            // A transient metadata failure must not permanently hide an
            // optional field (e.g. StateModel/PrivateModel on plot actors).
            if (GetTickCount64() < item.nextRetry) return false;
            insertSlot = idx;
            break;
        }
    }
    uint32_t offset = 0;
    const bool found = il2cpp::ResolveInstanceFieldOffset(obj, name, &offset);
    auto& dst = cache[insertSlot];
    dst.klass = cls;
    std::snprintf(dst.name, sizeof(dst.name), "%s", name);
    dst.offset = offset;
    dst.found = found;
    dst.nextRetry = found ? 0 : GetTickCount64() + 1000;
    return found && il2cpp::SafeRead<void*>(obj, offset, outValue);
}

bool ReadCharacterVelocity(void* battleChar, Vec3& outVel) {
    outVel = {};
    void* velModel = nullptr;
    if (!ReadOptionalInstancePointer(battleChar, RR_S("<Velocity>k__BackingField"), &velModel) || !velModel) {
        return false;
    }
    Vec3 vel{};
    if (!il2cpp::SafeRead<float>(velModel, offsets::field::CharVelocity_X, &vel.x) ||
        !il2cpp::SafeRead<float>(velModel, offsets::field::CharVelocity_Y, &vel.y) ||
        !il2cpp::SafeRead<float>(velModel, offsets::field::CharVelocity_Z, &vel.z) ||
        !FiniteVec(vel)) {
        return false;
    }
    const float speedSq = vel.x * vel.x + vel.y * vel.y + vel.z * vel.z;
    if (speedSq > kMaxTrackableSpeed * kMaxTrackableSpeed) return false;
    outVel = vel;
    return true;
}

void UpdateTargetMotion(Metadata& metadata, void* character, const Vec3& root, double now) {
    Vec3 measuredVel{};
    bool hasMeasured = false;
    if (metadata.lastMotionTime > 0.0) {
        const double dt = now - metadata.lastMotionTime;
        if (dt >= 0.004 && dt <= esp::kStaleFrameSeconds) {
            const float dx = root.x - metadata.lastRoot.x;
            const float dy = root.y - metadata.lastRoot.y;
            const float dz = root.z - metadata.lastRoot.z;
            const float distSq = dx * dx + dy * dy + dz * dz;
            if (std::isfinite(distSq) && distSq <= esp::kTeleportDistance * esp::kTeleportDistance) {
                const float invDt = static_cast<float>(1.0 / dt);
                measuredVel = {dx * invDt, dy * invDt, dz * invDt};
                const float speedSq = measuredVel.x * measuredVel.x +
                                      measuredVel.y * measuredVel.y +
                                      measuredVel.z * measuredVel.z;
                if (speedSq <= kMaxTrackableSpeed * kMaxTrackableSpeed) {
                    hasMeasured = true;
                    if (metadata.motionSamples < 255) ++metadata.motionSamples;
                }
            } else {
                metadata.filteredVelocity = {};
                metadata.motionSamples = 0;
            }
            metadata.lastRoot = root;
            metadata.lastMotionTime = now;
        } else if (dt > esp::kStaleFrameSeconds) {
            metadata.lastRoot = root;
            metadata.lastMotionTime = now;
            metadata.filteredVelocity = {};
            metadata.motionSamples = 0;
        }
    } else {
        metadata.lastRoot = root;
        metadata.lastMotionTime = now;
        metadata.filteredVelocity = {};
        metadata.motionSamples = 0;
    }

    Vec3 nativeVel{};
    const bool hasNative = ReadCharacterVelocity(character, nativeVel);
    const float nativeSpeedSq = hasNative
        ? (nativeVel.x * nativeVel.x + nativeVel.y * nativeVel.y + nativeVel.z * nativeVel.z)
        : 0.0f;

    if (hasNative && nativeSpeedSq >= kMinTrackableSpeed * kMinTrackableSpeed) {
        if (hasMeasured && metadata.motionSamples >= 2) {
            metadata.filteredVelocity = {
                nativeVel.x * 0.70f + measuredVel.x * 0.30f,
                std::clamp(nativeVel.y * 0.70f + measuredVel.y * 0.30f, -kMaxVerticalLeadSpeed, kMaxVerticalLeadSpeed),
                nativeVel.z * 0.70f + measuredVel.z * 0.30f
            };
        } else {
            metadata.filteredVelocity = {
                nativeVel.x,
                std::clamp(nativeVel.y, -kMaxVerticalLeadSpeed, kMaxVerticalLeadSpeed),
                nativeVel.z
            };
        }
    } else {
        if (hasMeasured && metadata.motionSamples >= 2) {
            metadata.filteredVelocity = {
                metadata.filteredVelocity.x * 0.55f + measuredVel.x * 0.45f,
                std::clamp(metadata.filteredVelocity.y * 0.55f + measuredVel.y * 0.45f,
                           -kMaxVerticalLeadSpeed, kMaxVerticalLeadSpeed),
                metadata.filteredVelocity.z * 0.55f + measuredVel.z * 0.45f
            };
        } else if (hasNative) {
            metadata.filteredVelocity = {};
        }

        const float filteredSq =
            metadata.filteredVelocity.x * metadata.filteredVelocity.x +
            metadata.filteredVelocity.y * metadata.filteredVelocity.y +
            metadata.filteredVelocity.z * metadata.filteredVelocity.z;
        if (filteredSq < kMinTrackableSpeed * kMinTrackableSpeed) {
            metadata.filteredVelocity = {};
        }
    }

    // Every branch above ends here: the motion estimate must follow the blended
    // velocity on every call, or PredictPosition leads along a stale vector (or
    // none at all while a native velocity is available).
    metadata.motion = aim_prediction::UpdateMotion(
        metadata.motion, metadata.filteredVelocity, now, kMaxTrackableSpeed, aim_prediction::kMaxTrackableAccel);
}

bool ReadCharacterIsKnockedOut(void* battleChar) {
    void* knockoutModel = nullptr;
    if (!ReadOptionalInstancePointer(battleChar, RR_S("<KnockoutModel>k__BackingField"), &knockoutModel) || !knockoutModel) {
        const auto* getKo = FindObjectMethod(battleChar, RR_S("get_KnockoutModel"), 0);
        if (void* fn = il2cpp::GetMethodPointer(getKo)) {
            using GetObj = void* (*)(void*, const void*);
            if (!il2cpp::RunGuarded([&]() { knockoutModel = reinterpret_cast<GetObj>(fn)(battleChar, getKo); }))
                knockoutModel = nullptr;
        }
    }
    if (knockoutModel) {
        const auto* isKo = FindObjectMethod(knockoutModel, RR_S("get_IsKnockedOut"), 0);
        if (void* fn = il2cpp::GetMethodPointer(isKo)) {
            using GetBool = bool (*)(void*, const void*);
            bool ko = false;
            if (il2cpp::RunGuarded([&]() { ko = reinterpret_cast<GetBool>(fn)(knockoutModel, isKo); }) && ko)
                return true;
        }
    }

    void* stateModel = nullptr;
    if (!ReadOptionalInstancePointer(battleChar, RR_S("<StateModel>k__BackingField"), &stateModel) || !stateModel) {
        const auto* getState = FindObjectMethod(battleChar, RR_S("get_StateModel"), 0);
        if (void* fn = il2cpp::GetMethodPointer(getState)) {
            using GetObj = void* (*)(void*, const void*);
            if (!il2cpp::RunGuarded([&]() { stateModel = reinterpret_cast<GetObj>(fn)(battleChar, getState); }))
                stateModel = nullptr;
        }
    }
    if (stateModel) {
        const auto* getVal = FindObjectMethod(stateModel, RR_S("get_Value"), 0);
        void* fn = il2cpp::GetMethodPointer(getVal);
        if (!fn) il2cpp::GetInterfaceMethodSlot(stateModel, RR_S("IBattleCharacterStateModel"), 0, &fn, &getVal);
        if (fn) {
            using GetInt = int32_t (*)(void*, const void*);
            int32_t state = 0;
            // BattleCharacterState: 1 = Dead, 4 = ArrestFinished, 5 = KnockedOut
            if (il2cpp::RunGuarded([&]() { state = reinterpret_cast<GetInt>(fn)(stateModel, getVal); }) &&
                (state == 1 || state == 4 || state == 5)) {
                return true;
            }
        }
    }
    return false;
}

void UpdateCameraFov() {
    std::lock_guard<std::mutex> lock(g_fovMutex);
    if (!g_status.mainCamera) return;
    if (g_fovCamera != g_status.mainCamera) {
        if (g_fovOverridden && g_fovCamera) {
            // The old camera may already be destroyed by the scene swap; its
            // managed wrapper throws NullReferenceException once m_CachedPtr is
            // cleared, so only restore projection/FOV while it is still alive.
            if (il2cpp::UnityObjectAlive(g_fovCamera)) {
                il2cpp::ResetCameraProjectionMatrix(g_fovCamera);
                if (g_originalFovCaptured) il2cpp::SetCameraFov(g_fovCamera, g_originalFov);
            }
        }
        g_fovCamera = g_status.mainCamera;
        g_fovOverridden = false;
        g_originalFovCaptured = false;
    }
    if (!g_fovCamera || !il2cpp::g_api.initialized || !il2cpp::UnityObjectAlive(g_fovCamera)) return;
    if (!g_cfg.customFovEnabled && !g_fovOverridden) {
        if (g_originalFovCaptured) return;
        float current = 0.0f;
        if (il2cpp::GetCameraFov(g_fovCamera, current)) {
            g_originalFov = current;
            g_originalFovCaptured = true;
        }
        return;
    }
    if (g_cfg.customFovEnabled) {
        if (!g_originalFovCaptured && il2cpp::GetCameraFov(g_fovCamera, g_originalFov))
            g_originalFovCaptured = true;
        if (!g_originalFovCaptured) return;
        const float desired = std::isfinite(g_cfg.customFov)
            ? std::clamp(g_cfg.customFov, 60.0f, 120.0f) : 90.0f;
        // Camera.fieldOfView alone is overwritten by CinemachineBrain's
        // LateUpdate before the frame renders in protected mode (only the ESP
        // projection saw it, which moved the overlay without zooming the view).
        // A custom Camera.projectionMatrix is not reset by the brain's FOV
        // write, so generate the projection from the desired FOV each tick and
        // pin it as the camera's projection override.
        bool projectionPinned = false;
        if (il2cpp::ResetCameraProjectionMatrix(g_fovCamera) &&
            il2cpp::SetCameraFov(g_fovCamera, desired)) {
            il2cpp::Matrix4x4f projection{};
            if (il2cpp::GetCameraProjectionMatrix(g_fovCamera, projection) &&
                il2cpp::SetCameraProjectionMatrix(g_fovCamera, projection)) {
                projectionPinned = true;
            }
        }
        if (!projectionPinned) il2cpp::SetCameraFov(g_fovCamera, desired);
        g_fovOverridden = true;
    } else if (g_fovOverridden) {
        il2cpp::ResetCameraProjectionMatrix(g_fovCamera);
        if (g_originalFovCaptured && il2cpp::SetCameraFov(g_fovCamera, g_originalFov))
            g_fovOverridden = false;
    } else {
        float current = 0.0f;
        if (il2cpp::GetCameraFov(g_fovCamera, current)) {
            g_originalFov = current;
            g_originalFovCaptured = true;
        }
    }
}

void Hook_SpriteRecoilUpdate(void* thisPtr, const void* method) {
    if (g_cfg.noRecoil && !g_unloadRequested.load(std::memory_order_acquire) && thisPtr) {
        struct Vec2 { float x, y; } zero{0.0f, 0.0f};
        il2cpp::SafeWrite<Vec2>(thisPtr, offsets::field::SpriteRecoil_Target, zero);
        il2cpp::SafeWrite<Vec2>(thisPtr, offsets::field::SpriteRecoil_Current, zero);
        void* recoilModel = nullptr;
        if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(thisPtr) + offsets::field::SpriteRecoil_RecoilModel, &recoilModel) && recoilModel) {
            il2cpp::SafeWrite<Vec2>(recoilModel, offsets::field::RecoilModel_Offset, zero);
        }
        return;
    }
    if (oSpriteRecoilUpdate) oSpriteRecoilUpdate(thisPtr, method);
}

void Hook_OpticsRecoilUpdate(void* thisPtr, const void* method) {
    if (g_cfg.noRecoil && !g_unloadRequested.load(std::memory_order_acquire)) return;
    if (oOpticsRecoilUpdate) oOpticsRecoilUpdate(thisPtr, method);
}

void Hook_CamShotAnimUpdate(void* thisPtr, const void* method) {
    if (g_cfg.noRecoil && !g_unloadRequested.load(std::memory_order_acquire)) return;
    if (oCamShotAnimUpdate) oCamShotAnimUpdate(thisPtr, method);
}

void Hook_FakeSpreadUpdate(void* thisPtr, const void* method) {
    if (g_cfg.noSpread && !g_unloadRequested.load(std::memory_order_acquire) && thisPtr) {
        void* spreadModel = nullptr;
        if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(thisPtr) + offsets::field::FakeSpreadUpdater_Model, &spreadModel) && spreadModel) {
            il2cpp::SafeWrite<float>(spreadModel, offsets::field::FakeSpreadModel_Spread, 0.0f);
            il2cpp::SafeWrite<float>(spreadModel, offsets::field::FakeSpreadModel_Air, 0.0f);
            il2cpp::SafeWrite<float>(spreadModel, offsets::field::FakeSpreadModel_Move, 0.0f);
        }
        return;
    }
    if (oFakeSpreadUpdate) oFakeSpreadUpdate(thisPtr, method);
}

template <typename T>
bool TryInvokePrimitiveGetter(void* obj, T& outVal) {
    if (!obj) return false;
    il2cpp::Il2CppClass* cls = nullptr;
    if (!il2cpp::SafeReadPtr(obj, reinterpret_cast<void**>(&cls)) || !cls) return false;

    const il2cpp::MethodInfo* m = FindObjectMethod(obj, RR_S("get_Value").c_str(), 0);
    void* fn = m ? il2cpp::GetMethodPointer(m) : nullptr;
    if (!fn) {
        il2cpp::GetInterfaceMethodSlot(obj, RR_S("IPrimitiveModel").c_str(), 0, &fn, &m);
    }
    if (!fn) {
        il2cpp::GetInterfaceMethodSlot(obj, RR_S("IPrimitiveData`1").c_str(), 0, &fn, &m);
    }
    if (!fn) return false;

    using fnGetter = T (*)(void*, const void*);
    return il2cpp::RunGuarded([&]() {
        outVal = reinterpret_cast<fnGetter>(fn)(obj, m);
    });
}

bool ReadCharacterIsDead(void* battleChar, bool* outKnocked = nullptr) {
    if (outKnocked) *outKnocked = false;
    const bool knocked = ReadCharacterIsKnockedOut(battleChar);
    if (outKnocked) *outKnocked = knocked;
    void* isDeadObj = nullptr;
    if (il2cpp::ReadInstancePointer(battleChar, RR_S("<IsDead>k__BackingField"), &isDeadObj) && isDeadObj) {
        bool dead = false;
        if (TryInvokePrimitiveGetter<bool>(isDeadObj, dead) && dead) return true;
    }
    if (knocked) return true;
    void* privModel = nullptr;
    if (il2cpp::ReadInstancePointer(battleChar, RR_S("<PrivateModel>k__BackingField"), &privModel) && privModel) {
        void* healthModel = nullptr;
        if (il2cpp::ReadInstancePointer(privModel, RR_S("<Health>k__BackingField"), &healthModel) && healthModel) {
            using fnIsDead = bool (*)(void*, const void*);
            const auto* method = FindObjectMethod(healthModel, RR_S("get_IsDead"), 0);
            auto pIsDead = reinterpret_cast<fnIsDead>(il2cpp::GetMethodPointer(method));
            if (pIsDead) {
                bool dead = false;
                if (il2cpp::RunGuarded([&]() { dead = pIsDead(healthModel, method); }) && dead) return true;
            }
            using fnGetInt = int32_t (*)(void*, const void*);
            const auto* amountMethod = FindObjectMethod(healthModel, RR_S("get_Amount"), 0);
            const auto* maxMethod = FindObjectMethod(healthModel, RR_S("get_MaxAmount"), 0);
            auto pAmt = reinterpret_cast<fnGetInt>(il2cpp::GetMethodPointer(amountMethod));
            auto pMax = reinterpret_cast<fnGetInt>(il2cpp::GetMethodPointer(maxMethod));
            if (pAmt && pMax) {
                int32_t maxHp = 0, hp = 0;
                if (il2cpp::RunGuarded([&]() {
                    maxHp = pMax(healthModel, maxMethod);
                    hp = pAmt(healthModel, amountMethod);
                }) && maxHp > 0 && hp <= 0) return true;
            }
        }
    }
    return false;
}

bool IsEntityInBotSet(void* battleEntities, int32_t entityId) {
    if (!battleEntities || entityId == 0) return false;
    void* worldEntities = nullptr;
    void* botsSetModel = nullptr;
    void* hashSet = nullptr;
    if (!il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(battleEntities) + offsets::field::BattleEntities_WorldEntitiesModel, &worldEntities) ||
        !worldEntities ||
        !il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(worldEntities) + offsets::field::WorldEntities_Bots, &botsSetModel) ||
        !botsSetModel ||
        !il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(botsSetModel) + offsets::field::WorldEntitiesSet_HashSet, &hashSet) ||
        !hashSet) {
        return false;
    }

    void* buckets = nullptr;
    void* slots = nullptr;
    uint32_t bucketLen = 0;
    uint32_t slotLen = 0;
    if (!il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(hashSet) + offsets::field::HashSet_Buckets, &buckets) || !buckets ||
        !il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(hashSet) + offsets::field::HashSet_Slots, &slots) || !slots ||
        !il2cpp::SafeRead<uint32_t>(buckets, offsets::field::Array_Length, &bucketLen) || bucketLen == 0 ||
        !il2cpp::SafeRead<uint32_t>(slots, offsets::field::Array_Length, &slotLen) || slotLen == 0) {
        return false;
    }

    const uint32_t hash = static_cast<uint32_t>(entityId) & 0x7FFFFFFFu;
    int32_t slotIdx = 0;
    if (!il2cpp::SafeRead<int32_t>(buckets, offsets::field::Array_Data + (hash % bucketLen) * 4u, &slotIdx)) {
        return false;
    }
    --slotIdx;
    for (uint32_t step = 0; slotIdx >= 0 && static_cast<uint32_t>(slotIdx) < slotLen && step < 128; ++step) {
        const uint32_t baseOff = offsets::field::Array_Data + static_cast<uint32_t>(slotIdx) * 12u;
        int32_t slotHash = -1;
        int32_t slotNext = -1;
        int32_t slotVal = 0;
        if (!il2cpp::SafeRead<int32_t>(slots, baseOff, &slotHash) ||
            !il2cpp::SafeRead<int32_t>(slots, baseOff + 4u, &slotNext) ||
            !il2cpp::SafeRead<int32_t>(slots, baseOff + 8u, &slotVal)) {
            break;
        }
        if (slotHash == static_cast<int32_t>(hash) && slotVal == entityId) {
            return true;
        }
        if (slotNext == slotIdx) break;
        slotIdx = slotNext;
    }
    return false;
}

int64_t ComputeRemoteInventoryValue(void* character) {
    if (!character) return -1;

    auto readClassName = [](void* obj, char* buf, size_t cap) -> bool {
        if (!buf || cap == 0) return false;
        buf[0] = '\0';
        if (!obj) return false;
        il2cpp::Il2CppClass* cls = nullptr;
        void* nameVoid = nullptr;
        if (!il2cpp::SafeReadPtr(obj, reinterpret_cast<void**>(&cls)) || !cls) return false;
        if (!il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(cls) + 0x10, &nameVoid) || !nameVoid) {
            if (il2cpp::g_api.class_get_name) {
                nameVoid = const_cast<char*>(il2cpp::g_api.class_get_name(cls));
            }
            if (!nameVoid) return false;
        }
        const char* namePtr = static_cast<const char*>(nameVoid);
        size_t i = 0;
        for (; i + 1 < cap; ++i) {
            char ch = '\0';
            if (!il2cpp::SafeRead<char>(namePtr, static_cast<uint32_t>(i), &ch)) break;
            buf[i] = ch;
            if (ch == '\0') return i > 0;
        }
        buf[i] = '\0';
        return i > 0;
    };

    auto safeClassContains = [&](void* obj, const char* substr) -> bool {
        char clsName[128]{};
        return substr && *substr && readClassName(obj, clsName, sizeof(clsName)) &&
               std::strstr(clsName, substr) != nullptr;
    };

    auto readReactivePtr = [&](void* prop) -> void* {
        if (!prop) return nullptr;
        void* val = nullptr;
        if (TryInvokePrimitiveGetter<void*>(prop, val)) {
            il2cpp::Il2CppClass* vk = nullptr;
            return (val && il2cpp::SafeReadPtr(val, reinterpret_cast<void**>(&vk)) && vk) ? val : nullptr;
        }
        // Only unwrap Model._data (+0x10) -> BasePrimitiveData._value (+0x18), or Data._value (+0x18).
        // Never read raw prop + 0x10 blindly: on ReferenceData<T>, +0x10 is _serializer (causing phantom prices).
        if (safeClassContains(prop, RR_S("Data").c_str())) {
            void* cand = nullptr;
            il2cpp::Il2CppClass* k = nullptr;
            if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(prop) + offsets::field::BasePrimitiveData_Value, &cand) &&
                cand && il2cpp::SafeReadPtr(cand, reinterpret_cast<void**>(&k)) && k) {
                return cand;
            }
            return nullptr;
        }
        void* primData = nullptr;
        if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(prop) + offsets::field::PrimitiveModel_Data, &primData) &&
            primData) {
            void* cand = nullptr;
            il2cpp::Il2CppClass* k = nullptr;
            if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(primData) + offsets::field::BasePrimitiveData_Value, &cand) &&
                cand && il2cpp::SafeReadPtr(cand, reinterpret_cast<void**>(&k)) && k) {
                return cand;
            }
        }
        return nullptr;
    };

    auto readReactiveInt = [&](void* prop, int32_t& outVal) -> bool {
        outVal = 0;
        if (!prop) return false;
        if (TryInvokePrimitiveGetter<int32_t>(prop, outVal)) {
            return true;
        }
        if (safeClassContains(prop, RR_S("Data").c_str())) {
            return il2cpp::SafeRead<int32_t>(prop, offsets::field::BasePrimitiveData_Value, &outVal);
        }
        void* primData = nullptr;
        if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(prop) + offsets::field::PrimitiveModel_Data, &primData) &&
            primData && il2cpp::SafeRead<int32_t>(primData, offsets::field::BasePrimitiveData_Value, &outVal)) {
            return true;
        }
        return il2cpp::SafeRead<int32_t>(prop, offsets::field::BasePrimitiveData_Value, &outVal);
    };

    auto canPriceInvDesc = [&](void* invDesc) -> bool {
        if (!invDesc || !safeClassContains(invDesc, RR_S("InventoryItemDescription").c_str())) return false;
        uint8_t hasDur = 0;
        int32_t maxDur = 0;
        if (il2cpp::SafeRead<uint8_t>(invDesc, offsets::field::InventoryItemDesc_HasDurability, &hasDur) && hasDur != 0) {
            if (!il2cpp::SafeRead<int32_t>(invDesc, offsets::field::InventoryItemDesc_Durability, &maxDur) || maxDur <= 0) {
                return false;
            }
        }
        return true;
    };

    auto evalInvItemPrice = [&](void* invDesc, int32_t count = 1, int32_t durability = 0) -> int32_t {
        if (!canPriceInvDesc(invDesc)) return 0;
        static const il2cpp::MethodInfo* s_invItemValMethod = nullptr;
        static const il2cpp::MethodInfo* s_itemValMethod = nullptr;
        static uintptr_t s_invItemValBase = ~uintptr_t{0};
        if (s_invItemValBase != il2cpp::g_api.base) {
            s_invItemValBase = il2cpp::g_api.base;
            s_invItemValMethod = nullptr;
            s_itemValMethod = nullptr;
            if (auto* cls = il2cpp::FindClass(RR_S("Models.dll"), RR_S("Models.Utils.Extensions"), RR_S("RealmAssetsValueExtensions"))) {
                s_invItemValMethod = il2cpp::FindMethod(cls, RR_S("GetInventoryItemAssetsValue"), 4);
                s_itemValMethod = il2cpp::FindMethod(cls, RR_S("GetItemAssetsValue"), 1);
            }
        }
        count = std::clamp(count, 1, 100000);
        durability = std::clamp(durability, 0, 100000);
        using InvValFn = int32_t (*)(void*, int32_t, int32_t, int32_t, const void*);
        void* fnPtr = s_invItemValMethod ? il2cpp::GetMethodPointer(s_invItemValMethod) : nullptr;
        if (!fnPtr && il2cpp::g_api.base) {
            fnPtr = reinterpret_cast<void*>(il2cpp::g_api.base + offsets::rva::RealmAssetsValue_GetInvItemAssetsValue);
        }
        int32_t price = 0;
        if (auto fn = reinterpret_cast<InvValFn>(fnPtr)) {
            if (il2cpp::RunGuarded([&]() { price = fn(invDesc, count, 0, durability, s_invItemValMethod); }) && price > 0) {
                return price;
            }
        }
        using ItemValFn = int32_t (*)(void*, const void*);
        void* itemFnPtr = s_itemValMethod ? il2cpp::GetMethodPointer(s_itemValMethod) : nullptr;
        if (!itemFnPtr && il2cpp::g_api.base) {
            itemFnPtr = reinterpret_cast<void*>(il2cpp::g_api.base + offsets::rva::RealmAssetsValue_GetItemAssetsValue);
        }
        if (auto fn2 = reinterpret_cast<ItemValFn>(itemFnPtr)) {
            if (il2cpp::RunGuarded([&]() { price = fn2(invDesc, s_itemValMethod); }) && price > 0) {
                return price;
            }
        }
        return 0;
    };

    auto invokeFuncPtr = [&](void* hostObj, uint32_t funcFieldOff) -> void* {
        if (!hostObj) return nullptr;
        void* fnObj = nullptr;
        if (!il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(hostObj) + funcFieldOff, &fnObj) || !fnObj) return nullptr;
        il2cpp::Il2CppClass* fnCls = nullptr;
        if (!il2cpp::SafeReadPtr(fnObj, reinterpret_cast<void**>(&fnCls)) || !fnCls) return nullptr;
        const auto* mInvoke = FindObjectMethod(fnObj, RR_S("Invoke").c_str(), 0);
        if (!mInvoke) return nullptr;
        using InvokeFn = void* (*)(void*, const void*);
        auto fn = reinterpret_cast<InvokeFn>(il2cpp::GetMethodPointer(mInvoke));
        if (!fn) return nullptr;
        void* res = nullptr;
        il2cpp::RunGuarded([&]() { res = fn(fnObj, mInvoke); });
        return res;
    };

    auto evalCargoDescCoins = [&](auto& self, void* cargoDesc, int depth) -> int64_t {
        if (!cargoDesc || depth > 3 || !safeClassContains(cargoDesc, RR_S("CargoDescription").c_str())) return 0;
        int32_t coins = 0;
        if (il2cpp::SafeRead<int32_t>(cargoDesc, offsets::field::CargoDesc_ExchangeCoinsReward, &coins) && coins > 0) {
            return coins;
        }
        if (void* impDesc = invokeFuncPtr(cargoDesc, offsets::field::CargoDesc_ImprovedExchangeCargoFunc)) {
            if (impDesc != cargoDesc) {
                const int64_t v = self(self, impDesc, depth + 1);
                if (v > 0) return v;
            }
        }
        if (void* exchDesc = invokeFuncPtr(cargoDesc, offsets::field::CargoDesc_ExchangeCargoFunc)) {
            if (exchDesc != cargoDesc) {
                const int64_t v = self(self, exchDesc, depth + 1);
                if (v > 0) return v;
            }
        }
        if (void* rewardDesc = invokeFuncPtr(cargoDesc, offsets::field::CargoDesc_ChargedCollectRewardFunc)) {
            if (void* rewardItem = invokeFuncPtr(rewardDesc, offsets::field::ChargedReward_RewardItemFunc)) {
                int32_t minItems = 1;
                il2cpp::SafeRead<int32_t>(rewardDesc, offsets::field::ChargedReward_MinItems, &minItems);
                minItems = std::clamp(minItems, 1, 100);
                const int32_t price = evalInvItemPrice(rewardItem, minItems, 0);
                if (price > 0) return price;
            }
        }
        return 0;
    };

    auto weaponDescToInvItem = [&](void* weaponDesc) -> void* {
        if (!weaponDesc || !safeClassContains(weaponDesc, RR_S("WeaponDescription").c_str())) return nullptr;
        static const il2cpp::MethodInfo* s_getItemMethod = nullptr;
        static uintptr_t s_getItemBase = 0;
        if (s_getItemBase != il2cpp::g_api.base) {
            s_getItemBase = il2cpp::g_api.base;
            s_getItemMethod = nullptr;
            if (auto* cls = il2cpp::FindClass(RR_S("Models.dll"), RR_S("Models.Utils.Extensions"), RR_S("WeaponDescriptionExtensions"))) {
                s_getItemMethod = il2cpp::FindMethod(cls, RR_S("GetItem"), 1);
            }
        }
        using GetItemFn = void* (*)(void*, const void*);
        void* fnPtr = s_getItemMethod ? il2cpp::GetMethodPointer(s_getItemMethod) : nullptr;
        if (!fnPtr && il2cpp::g_api.base) {
            fnPtr = reinterpret_cast<void*>(il2cpp::g_api.base + offsets::rva::WeaponDescExt_GetItem);
        }
        if (auto fn = reinterpret_cast<GetItemFn>(fnPtr)) {
            void* invDesc = nullptr;
            if (il2cpp::RunGuarded([&]() { invDesc = fn(weaponDesc, s_getItemMethod); }) && invDesc) {
                return invDesc;
            }
        }
        return nullptr;
    };

    // Moved above evalCargoDescCoins so cargo collect-rewards can price items cleanly.

    auto evalInventoryModelTotal = [&](void* invModel) -> int64_t {
        if (!invModel || !safeClassContains(invModel, RR_S("InventoryModel").c_str())) return 0;
        void* slotsObj = nullptr;
        if (!il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(invModel) + offsets::field::InventoryModel_Slots, &slotsObj) ||
            !slotsObj) {
            return 0;
        }
        static const il2cpp::MethodInfo* s_invTotalMethod = nullptr;
        static uintptr_t s_invTotalBase = 0;
        if (s_invTotalBase != il2cpp::g_api.base) {
            s_invTotalBase = il2cpp::g_api.base;
            s_invTotalMethod = nullptr;
            if (auto* cls = il2cpp::FindClass(RR_S("Models.dll"), RR_S("Models.Utils.Extensions"), RR_S("RealmAssetsValueExtensions"))) {
                s_invTotalMethod = il2cpp::FindMethod(cls, RR_S("GetInventoryAssetsValue"), 1);
            }
        }
        using InvTotalFn = int32_t (*)(void*, const void*);
        void* fnPtr = s_invTotalMethod ? il2cpp::GetMethodPointer(s_invTotalMethod) : nullptr;
        if (!fnPtr && il2cpp::g_api.base) {
            fnPtr = reinterpret_cast<void*>(il2cpp::g_api.base + offsets::rva::RealmAssetsValue_GetInvAssetsValue);
        }
        int32_t totalInv = 0;
        if (auto fn = reinterpret_cast<InvTotalFn>(fnPtr)) {
            if (il2cpp::RunGuarded([&]() { totalInv = fn(invModel, s_invTotalMethod); }) && totalInv > 0) {
                return totalInv;
            }
        }
        return 0;
    };

    // 1. Server-replicated robber cost summary (equipped gear + ammo + pockets + inventory cash + inventory items).
    int64_t replicatedTotal = 0;
    void* costModel = nullptr;
    if (!il2cpp::ReadInstancePointer(character, RR_S("<RobberInventoryCostModel>k__BackingField"), &costModel)) {
        il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(character) + offsets::field::BattleChar_RobberInventoryCostModel, &costModel);
    }
    if (costModel) {
        int32_t eq = 0, cash = 0, items = 0;
        il2cpp::SafeRead<int32_t>(costModel, offsets::field::RobberInvCost_CharacterEquip, &eq);
        il2cpp::SafeRead<int32_t>(costModel, offsets::field::RobberInvCost_CharacterInventoryCash, &cash);
        il2cpp::SafeRead<int32_t>(costModel, offsets::field::RobberInvCost_CharacterInventoryItems, &items);
        replicatedTotal = static_cast<int64_t>((std::max)(0, eq)) +
                          static_cast<int64_t>((std::max)(0, cash)) +
                          static_cast<int64_t>((std::max)(0, items));
    }

    // 2. Carried back cargo (excluded from RobberInventoryCostModel).
    void* cargoDesc = nullptr;
    int64_t cargoTotal = 0;
    void* cargoModel = nullptr;
    if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(character) + offsets::field::BattleChar_CargoModel, &cargoModel) &&
        cargoModel) {
        if (const auto* mCargo = FindObjectMethod(cargoModel, RR_S("get_Cargo").c_str(), 0)) {
            using Fn = void* (*)(void*, const void*);
            if (auto fn = reinterpret_cast<Fn>(il2cpp::GetMethodPointer(mCargo))) {
                il2cpp::RunGuarded([&]() { cargoDesc = fn(cargoModel, mCargo); });
            }
        }
        if (!cargoDesc) {
            void* cData = nullptr;
            void* cProp = nullptr;
            if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(cargoModel) + offsets::field::CharacterCargo_Data, &cData) && cData &&
                il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(cData) + offsets::field::CharacterCargoData_Prop, &cProp) && cProp) {
                cargoDesc = readReactivePtr(cProp);
            }
        }
        cargoTotal = evalCargoDescCoins(evalCargoDescCoins, cargoDesc, 0);
    }

    // 3. When RobberInventoryCostModel is 0 (not replicated by server for remote players), inspect PrivateModel
    //    if present AND always check visible held/usable/throwable items & bribe offer without double-counting.
    int64_t fallbackGear = 0;
    if (replicatedTotal == 0) {
        void* privModel = nullptr;
        if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(character) + offsets::field::BattleChar_PrivateModel, &privModel) &&
            privModel && safeClassContains(privModel, RR_S("BattleCharacterPrivateModel").c_str())) {
            void* privInv = nullptr;
            if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(privModel) + offsets::field::BattleCharPrivate_Inventory, &privInv) &&
                privInv) {
                fallbackGear += evalInventoryModelTotal(privInv);
            }
            void* equipSlots = nullptr;
            if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(privModel) + offsets::field::BattleCharPrivate_EquipSlots, &equipSlots) &&
                equipSlots) {
                void* innerDict = nullptr;
                il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(equipSlots) + 0x10, &innerDict);
                void* dict = safeClassContains(equipSlots, RR_S("Dictionary`2").c_str()) ? equipSlots : innerDict;
                if (dict && safeClassContains(dict, RR_S("Dictionary`2").c_str())) {
                    void* entries = nullptr;
                    int32_t cnt = 0;
                    uint32_t cap = 0;
                    if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(dict) + offsets::field::Dict_Entries, &entries) && entries &&
                        il2cpp::SafeRead<int32_t>(dict, offsets::field::Dict_Count, &cnt) && cnt > 0 && cnt <= 64 &&
                        il2cpp::SafeRead<uint32_t>(entries, offsets::field::Array_Length, &cap) && cap > 0) {
                        const size_t lim = (std::min)(static_cast<size_t>(cnt), static_cast<size_t>(cap));
                        for (size_t i = 0; i < lim; ++i) {
                            const uint8_t* entry = reinterpret_cast<const uint8_t*>(entries) + offsets::field::Array_Data +
                                                   i * offsets::field::DictIntObj_Stride;
                            int32_t hash = -1;
                            void* eqSlot = nullptr;
                            if (!il2cpp::SafeRead<int32_t>(entry, offsets::field::DictIntObj_EntryHash, &hash) || hash < 0 ||
                                !il2cpp::SafeReadPtr(entry + offsets::field::DictIntObj_EntryValue, &eqSlot) || !eqSlot) {
                                continue;
                            }
                            void* itemM = nullptr;
                            if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(eqSlot) + offsets::field::EquipSlotModel_ItemModel, &itemM) &&
                                itemM) {
                                if (void* itemD = readReactivePtr(itemM)) {
                                    int32_t dur = 0;
                                    void* durM = nullptr;
                                    if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(eqSlot) + offsets::field::EquipSlotModel_DurabilityModel, &durM) &&
                                        durM) {
                                        readReactiveInt(durM, dur);
                                    }
                                    fallbackGear += evalInvItemPrice(itemD, 1, dur);
                                }
                            }
                        }
                    }
                }
            }
            void* equipAmmo = nullptr;
            if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(privModel) + offsets::field::BattleCharPrivate_EquipAmmo, &equipAmmo) &&
                equipAmmo) {
                fallbackGear += evalInventoryModelTotal(equipAmmo);
            }
            void* pockets = nullptr;
            if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(privModel) + offsets::field::BattleCharPrivate_Pockets, &pockets) &&
                pockets) {
                void* beltItemM = nullptr;
                if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(pockets) + offsets::field::PocketsModel_BeltItem, &beltItemM) &&
                    beltItemM) {
                    if (void* beltDesc = readReactivePtr(beltItemM)) {
                        fallbackGear += evalInvItemPrice(beltDesc);
                    }
                }
                void* pocketSlots = nullptr;
                if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(pockets) + offsets::field::PocketsModel_Slots, &pocketSlots) &&
                    pocketSlots) {
                    void* itemsArr = nullptr;
                    int32_t sz = 0;
                    uint32_t arrLen = 0;
                    if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(pocketSlots) + 0x10, &itemsArr) && itemsArr &&
                        il2cpp::SafeRead<int32_t>(pocketSlots, 0x18, &sz) && sz > 0 && sz <= 32 &&
                        il2cpp::SafeRead<uint32_t>(itemsArr, offsets::field::Array_Length, &arrLen) && arrLen > 0) {
                        const size_t lim = (std::min)({static_cast<size_t>(sz), static_cast<size_t>(arrLen), size_t{32}});
                        for (size_t i = 0; i < lim; ++i) {
                            void* pSlot = nullptr;
                            void* pItem = nullptr;
                            if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(itemsArr) + offsets::field::Array_Data + i * sizeof(void*), &pSlot) &&
                                pSlot && il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(pSlot) + offsets::field::InventorySlot_ItemModel, &pItem) &&
                                pItem) {
                                if (void* pDesc = readReactivePtr(pItem)) {
                                    fallbackGear += evalInvItemPrice(pDesc);
                                }
                            }
                        }
                    }
                }
            }
        }

        auto evalHeldItemDesc = [&](void* desc, void* skipA, void* skipB, void* skipC) -> int64_t {
            if (!desc || desc == cargoDesc || desc == skipA || desc == skipB || desc == skipC) return 0;
            if (safeClassContains(desc, RR_S("EmptyItem").c_str())) return 0;
            if (safeClassContains(desc, RR_S("CargoDescription").c_str())) {
                return evalCargoDescCoins(evalCargoDescCoins, desc, 0);
            }
            if (safeClassContains(desc, RR_S("WeaponDescription").c_str())) {
                void* invD = weaponDescToInvItem(desc);
                return (invD && invD != skipB && invD != skipC) ? evalInvItemPrice(invD) : 0;
            }
            int32_t price = evalInvItemPrice(desc);
            if (price <= 0) {
                void* invD = weaponDescToInvItem(desc);
                if (invD && invD != skipB && invD != skipC) price = evalInvItemPrice(invD);
            }
            return price;
        };

        auto readHandsModelValue = [&](void* handsModel, bool checkHasValue) -> void* {
            if (!handsModel) return nullptr;
            if (checkHasValue) {
                if (const auto* mHas = FindObjectMethod(handsModel, RR_S("get_HasValue").c_str(), 0)) {
                    using HasFn = bool (*)(void*, const void*);
                    if (auto fn = reinterpret_cast<HasFn>(il2cpp::GetMethodPointer(mHas))) {
                        bool hasVal = false;
                        if (!il2cpp::RunGuarded([&]() { hasVal = fn(handsModel, mHas); }) || !hasVal) {
                            return nullptr;
                        }
                    }
                }
            }
            void* val = nullptr;
            if (const auto* mVal = FindObjectMethod(handsModel, RR_S("get_Value").c_str(), 0)) {
                using ValFn = void* (*)(void*, const void*);
                if (auto fn = reinterpret_cast<ValFn>(il2cpp::GetMethodPointer(mVal))) {
                    il2cpp::RunGuarded([&]() { val = fn(handsModel, mVal); });
                }
            }
            if (val && safeClassContains(val, RR_S("EmptyItem").c_str())) return nullptr;
            return val;
        };

        if (fallbackGear == 0) {
            void* weaponDesc = nullptr;
            void* weaponInvDesc = nullptr;
            void* weaponModel = nullptr;
            if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(character) + offsets::field::BattleChar_Weapon, &weaponModel) &&
                weaponModel) {
                weaponDesc = readHandsModelValue(weaponModel, true);
                if (weaponDesc) {
                    weaponInvDesc = weaponDescToInvItem(weaponDesc);
                    fallbackGear += evalInvItemPrice(weaponInvDesc);
                }
            }

            void* inHands = nullptr;
            void* prop = nullptr;
            void* itemDesc = nullptr;
            if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(character) + offsets::field::BattleChar_ItemInHands, &inHands) && inHands &&
                il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(inHands) + offsets::field::ItemInHands_Current, &prop) && prop) {
                itemDesc = readReactivePtr(prop);
                // Fallback for ItemInHandsData whose _value sits directly inside the IPrimitiveModel<IItem>.
                if (!itemDesc && safeClassContains(prop, RR_S("ItemInHands").c_str())) {
                    itemDesc = readHandsModelValue(prop, false);
                }
            }
            fallbackGear += evalHeldItemDesc(itemDesc, weaponDesc, weaponInvDesc, nullptr);

            void* usableModel = nullptr;
            void* usableDesc = nullptr;
            if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(character) + offsets::field::BattleChar_UsableItem, &usableModel) && usableModel) {
                usableDesc = readHandsModelValue(usableModel, true);
            }
            fallbackGear += evalHeldItemDesc(usableDesc, itemDesc, weaponDesc, weaponInvDesc);

            void* throwModel = nullptr;
            void* throwDesc = nullptr;
            if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(character) + offsets::field::BattleChar_ThrowableItem, &throwModel) && throwModel) {
                throwDesc = readHandsModelValue(throwModel, true);
            }
            fallbackGear += evalHeldItemDesc(throwDesc, usableDesc, itemDesc, weaponInvDesc);
        }
    }

    int64_t bribeTotal = 0;
    void* bribeModel = nullptr;
    if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(character) + offsets::field::BattleChar_BribeModel, &bribeModel) &&
        bribeModel) {
        bool hasOffer = true;
        if (const auto* mHasOffer = FindObjectMethod(bribeModel, RR_S("get_HasOffer").c_str(), 0)) {
            using HasOfferFn = bool (*)(void*, const void*);
            if (auto fn = reinterpret_cast<HasOfferFn>(il2cpp::GetMethodPointer(mHasOffer))) {
                bool v = false;
                if (il2cpp::RunGuarded([&]() { v = fn(bribeModel, mHasOffer); })) {
                    hasOffer = v;
                }
            }
        }
        if (hasOffer) {
            int32_t bribeCoins = 0;
            bool gotCoins = false;
            if (const auto* mCoins = FindObjectMethod(bribeModel, RR_S("get_CoinsAmount").c_str(), 0)) {
                using CoinsFn = int32_t (*)(void*, const void*);
                if (auto fn = reinterpret_cast<CoinsFn>(il2cpp::GetMethodPointer(mCoins))) {
                    gotCoins = il2cpp::RunGuarded([&]() { bribeCoins = fn(bribeModel, mCoins); });
                }
            }
            if (!gotCoins) {
                // BribeModel + 0x10 is IPrimitiveData<int>* (_coinsAmount), NOT raw int32_t.
                void* coinsData = nullptr;
                if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(bribeModel) + offsets::field::BribeModel_CoinsAmountData, &coinsData) &&
                    coinsData) {
                    gotCoins = readReactiveInt(coinsData, bribeCoins);
                }
            }
            if (gotCoins && bribeCoins > 0) {
                bribeTotal = bribeCoins;
            }
        }
    }

    return replicatedTotal + cargoTotal + bribeTotal + fallbackGear;
}

bool ReadHiddenModelFlag(void* owner, const char* propName) {
    if (!owner || !propName) return false;
    il2cpp::Il2CppClass* klass = nullptr;
    if (!il2cpp::SafeReadPtr(owner, reinterpret_cast<void**>(&klass)) || !klass) return false;
    uint64_t propHash = 14695981039346656037ULL;
    for (const char* p = propName; *p; ++p) {
        propHash ^= static_cast<uint8_t>(*p);
        propHash *= 1099511628211ULL;
    }
    struct HiddenOffsetCache { il2cpp::Il2CppClass* klass; uint64_t propHash; uint32_t offset; };
    static std::array<HiddenOffsetCache, 24> cache{};
    static size_t cacheCount = 0;
    static uintptr_t cachedBase = 0;
    if (cachedBase != il2cpp::g_api.base) { cachedBase = il2cpp::g_api.base; cacheCount = 0; }
    uint32_t offset = 0;
    bool known = false;
    for (size_t i = 0; i < cacheCount; ++i) {
        if (cache[i].klass == klass && cache[i].propHash == propHash) { offset = cache[i].offset; known = true; break; }
    }
    if (!known) {
        if (il2cpp::g_api.class_get_field_from_name && il2cpp::g_api.field_get_offset) {
            il2cpp::FieldInfo* field = nullptr;
            il2cpp::RunGuarded([&]() {
                field = il2cpp::g_api.class_get_field_from_name(klass, propName);
            });
            if (field) {
                size_t size = 0;
                if (il2cpp::RunGuarded([&]() { size = il2cpp::g_api.field_get_offset(field); }) &&
                    size > 0x10 && size < 0x2000) {
                    offset = static_cast<uint32_t>(size);
                }
            }
        }
        if (cacheCount < cache.size()) cache[cacheCount++] = {klass, propHash, offset};
    }
    if (offset == 0) return false;
    void* hiddenModel = nullptr;
    if (!il2cpp::SafeReadPtr(static_cast<const uint8_t*>(owner) + offset, &hiddenModel) || !hiddenModel)
        return false;
    il2cpp::Il2CppClass* hmClass = nullptr;
    if (il2cpp::SafeReadPtr(hiddenModel, reinterpret_cast<void**>(&hmClass)) && hmClass &&
        il2cpp::g_api.class_get_field_from_name && il2cpp::g_api.field_get_offset) {
        struct FieldOffsetCache { il2cpp::Il2CppClass* klass; uint32_t offset; bool known; };
        static std::array<FieldOffsetCache, 16> hmCache{};
        static size_t hmCount = 0;
        static uintptr_t hmBase = 0;
        if (hmBase != il2cpp::g_api.base) { hmBase = il2cpp::g_api.base; hmCount = 0; }
        uint32_t hmOffset = 0;
        bool hmKnown = false;
        for (size_t i = 0; i < hmCount; ++i) {
            if (hmCache[i].klass == hmClass) { hmOffset = hmCache[i].offset; hmKnown = true; break; }
        }
        if (!hmKnown) {
            il2cpp::FieldInfo* isHiddenField = nullptr;
            il2cpp::RunGuarded([&]() {
                isHiddenField = il2cpp::g_api.class_get_field_from_name(hmClass, RR_S("IsHidden"));
            });
            if (isHiddenField) {
                size_t sz = 0;
                if (il2cpp::RunGuarded([&]() { sz = il2cpp::g_api.field_get_offset(isHiddenField); }) &&
                    sz >= 0x10 && sz < 0x100) {
                    hmOffset = static_cast<uint32_t>(sz);
                }
            }
            if (hmCount < hmCache.size()) hmCache[hmCount++] = {hmClass, hmOffset, true};
        }
        if (hmOffset >= 0x10) {
            uint8_t hidden = 0;
            return il2cpp::SafeRead<uint8_t>(hiddenModel, hmOffset, &hidden) && hidden != 0;
        }
    }
    bool flag = false;
    const auto* method = FindObjectMethod(hiddenModel, RR_S("get_IsHidden"), 0);
    using Fn = bool (*)(void*, const void*);
    auto function = reinterpret_cast<Fn>(il2cpp::GetMethodPointer(method));
    if (function) {
        return il2cpp::RunGuarded([&]() { flag = function(hiddenModel, method); }) && flag;
    }
    return TryInvokePrimitiveGetter<bool>(hiddenModel, flag) && flag;
}

// Hidden state lives on CharacterClientModel.<IsHiddenModel>k__BackingField (0xb0)
// and on server BattleCharacterPrivateModel.<HideObjectStateModel>k__BackingField (0x270).
// Also check direct <IsHiddenModel> on entity for synthetic runtime doubles.
bool TryInvokeIntGetter(void* object, const char* methodName, const char* ifaceName,
                        uint32_t ifaceSlot, int32_t& outVal) {
    if (!object || !methodName) return false;
    const auto* method = FindObjectMethod(object, methodName, 0);
    void* fn = il2cpp::GetMethodPointer(method);
    if (!fn && ifaceName && *ifaceName) {
        il2cpp::GetInterfaceMethodSlot(object, ifaceName, ifaceSlot, &fn, &method);
    }
    if (!fn) return false;
    using FnInt = int32_t (*)(void*, const void*);
    int32_t value = 0;
    if (!il2cpp::RunGuarded([&]() { value = reinterpret_cast<FnInt>(fn)(object, method); })) {
        return false;
    }
    outVal = value;
    return true;
}

bool TryInvokePointerGetter(void* object, const char* methodName, void*& outPtr) {
    outPtr = nullptr;
    if (!object || !methodName) return false;
    const auto* method = FindObjectMethod(object, methodName, 0);
    void* fn = il2cpp::GetMethodPointer(method);
    if (!fn) return false;
    using FnPtr = void* (*)(void*, const void*);
    void* value = nullptr;
    if (!il2cpp::RunGuarded([&]() { value = reinterpret_cast<FnPtr>(fn)(object, method); })) {
        return false;
    }
    outPtr = value;
    return value != nullptr;
}

void EnsureHideObjectsRefreshed(void* battleEntities) {
    if (g_hideObjectsRefreshed) return;
    g_hideObjectsRefreshed = true;
    g_hideObjects.clear();
    if (!battleEntities || !il2cpp::g_api.initialized) return;

    void* worldEntities = nullptr;
    if (!ReadOptionalInstancePointer(battleEntities, RR_S("<WorldEntitiesModel>k__BackingField"), &worldEntities) ||
        !worldEntities) {
        TryInvokePointerGetter(battleEntities, RR_S("get_WorldEntitiesModel"), worldEntities);
    }
    if (!worldEntities) return;

    void* hideDict = nullptr;
    if (!ReadOptionalInstancePointer(worldEntities, RR_S("<HideObjects>k__BackingField"), &hideDict) || !hideDict) {
        TryInvokePointerGetter(worldEntities, RR_S("get_HideObjects"), hideDict);
    }
    if (!hideDict) return;

    void* entries = nullptr;
    int32_t count = 0;
    if (!il2cpp::SafeReadPtr(static_cast<const uint8_t*>(hideDict) + offsets::field::Dict_Entries, &entries) ||
        !entries ||
        !il2cpp::SafeRead<int32_t>(hideDict, offsets::field::Dict_Count, &count) ||
        count <= 0 || count > 4096) {
        return;
    }

    size_t length = 0;
    if (!il2cpp::SafeRead<size_t>(entries, offsets::field::Array_Length, &length) ||
        length < static_cast<size_t>(count) || length > 8192) {
        return;
    }

    const auto* data = static_cast<const uint8_t*>(entries) + offsets::field::Array_Data;
    for (size_t i = 0; i < length; ++i) {
        const auto* entry = data + i * offsets::field::DictIntObj_Stride;
        int32_t hash = -1;
        int32_t cabinetId = 0;
        void* hideObj = nullptr;
        if (!il2cpp::SafeRead<int32_t>(entry, offsets::field::DictIntObj_EntryHash, &hash) || hash < 0 ||
            !il2cpp::SafeRead<int32_t>(entry, offsets::field::DictIntObj_EntryKey, &cabinetId) ||
            !il2cpp::SafeReadPtr(entry + offsets::field::DictIntObj_EntryValue, &hideObj) || !hideObj) {
            continue;
        }

        int32_t occupantId = -1;
        if (!TryInvokeIntGetter(hideObj, RR_S("get_EntityId"), nullptr, 0, occupantId)) {
            il2cpp::ReadInstanceField<int32_t>(hideObj, RR_S("<EntityId>k__BackingField"), &occupantId);
        }

        void* desc = nullptr;
        if (!ReadOptionalInstancePointer(hideObj, RR_S("<Description>k__BackingField"), &desc) || !desc) {
            TryInvokePointerGetter(hideObj, RR_S("get_Description"), desc);
        }

        Vec3 pos{};
        bool hasPos = false;
        if (desc) {
            if (il2cpp::ReadInstanceField<Vec3>(desc, RR_S("<Position>k__BackingField"), &pos) &&
                FiniteVec(pos)) {
                hasPos = true;
            } else if (il2cpp::ReadInstanceField<Vec3>(desc, RR_S("<InteractPoint>k__BackingField"), &pos) &&
                       FiniteVec(pos)) {
                hasPos = true;
            }
        }

        if (hasPos || occupantId > 0) {
            g_hideObjects.push_back({cabinetId, occupantId, pos, hasPos});
        }
    }
}

void ResetHideObjectsPass() {
    g_hideObjectsRefreshed = false;
}

bool FindOccupiedHideObjectByOccupant(int32_t occupantId, int32_t& outCabinetId, Vec3& outPos, bool& outHasPos) {
    if (occupantId <= 0) return false;
    for (const auto& entry : g_hideObjects) {
        if (entry.occupantId == occupantId) {
            outCabinetId = entry.cabinetId;
            outPos = entry.position;
            outHasPos = entry.hasPosition;
            return true;
        }
    }
    return false;
}

bool FindHideObjectPosByCabinetId(int32_t cabinetId, Vec3& outPos) {
    if (cabinetId <= 0) return false;
    for (const auto& entry : g_hideObjects) {
        if (entry.cabinetId == cabinetId && entry.hasPosition) {
            outPos = entry.position;
            return true;
        }
    }
    return false;
}

bool ReadProlongedHideObject(void* serverChar, int32_t* outHideObjectEntityId) {
    if (!serverChar) return false;
    void* prolonged = nullptr;
    if (!ReadOptionalInstancePointer(serverChar, RR_S("<ProlongedInteractionModel>k__BackingField"), &prolonged) ||
        !prolonged) {
        return false;
    }

    static uintptr_t cachedBase = 0;
    static const il2cpp::MethodInfo* isUseHideMethod = nullptr;
    static const il2cpp::MethodInfo* isAnyHideMethod = nullptr;
    static ULONGLONG lastExtLookupMs = 0;
    if (cachedBase != il2cpp::g_api.base) {
        cachedBase = il2cpp::g_api.base;
        isUseHideMethod = nullptr;
        isAnyHideMethod = nullptr;
        lastExtLookupMs = 0;
    }
    if (!isUseHideMethod && !isAnyHideMethod) {
        const ULONGLONG nowMs = GetTickCount64();
        if (lastExtLookupMs == 0 || nowMs - lastExtLookupMs >= 1000) {
            lastExtLookupMs = nowMs;
            if (auto* extCls = il2cpp::FindClass(RR_S("Models.dll"), RR_S("Models.Utils.Extensions"),
                                                 RR_S("ProlongedInteractionExtensions"))) {
                isUseHideMethod = il2cpp::FindMethod(extCls, RR_S("IsUseHideObjectInProcess"), 1);
                isAnyHideMethod = il2cpp::FindMethod(extCls, RR_S("IsAnyHideObjectInProcess"), 1);
            }
        }
    }

    bool active = false;
    bool checked = false;
    using FnExtBool = bool (*)(void*, const void*);
    if (isUseHideMethod) {
        if (auto fn = reinterpret_cast<FnExtBool>(il2cpp::GetMethodPointer(isUseHideMethod))) {
            checked = il2cpp::RunGuarded([&]() { active = fn(prolonged, isUseHideMethod); });
        }
    } else if (isAnyHideMethod) {
        if (auto fn = reinterpret_cast<FnExtBool>(il2cpp::GetMethodPointer(isAnyHideMethod))) {
            checked = il2cpp::RunGuarded([&]() { active = fn(prolonged, isAnyHideMethod); });
        }
    }

    if (!checked) {
        using FnBool = bool (*)(void*, const void*);
        const auto* mUse = FindObjectMethod(prolonged, RR_S("IsUseHideObjectInProcess"), 0);
        if (!mUse) mUse = FindObjectMethod(prolonged, RR_S("get_IsUseHideObjectInProcess"), 0);
        if (mUse) {
            if (auto fn = reinterpret_cast<FnBool>(il2cpp::GetMethodPointer(mUse))) {
                checked = il2cpp::RunGuarded([&]() { active = fn(prolonged, mUse); });
            }
        }
    }

    if (!checked) {
        uint8_t flag = 0;
        if (il2cpp::ReadInstanceField<uint8_t>(prolonged, RR_S("<IsUseHideObject>k__BackingField"), &flag) &&
            flag != 0) {
            active = true;
        }
    }

    if (!active) return false;
    if (outHideObjectEntityId) {
        int32_t cabId = 0;
        if (!TryInvokeIntGetter(prolonged, RR_S("get_EntityId"), nullptr, 0, cabId)) {
            il2cpp::ReadInstanceField<int32_t>(prolonged, RR_S("<EntityId>k__BackingField"), &cabId);
        }
        if (cabId > 0) *outHideObjectEntityId = cabId;
    }
    return true;
}

bool ReadCharacterHidden(void* entity, void* serverChar, int32_t* outHideObjectEntityId = nullptr) {
    if (!entity && !serverChar) return false;
    void* clientModel = nullptr;
    if (entity && ReadOptionalInstancePointer(entity, RR_S("<ClientModel>k__BackingField"), &clientModel) &&
        clientModel && ReadHiddenModelFlag(clientModel, RR_S("<IsHiddenModel>k__BackingField"))) {
        return true;
    }
    if (entity && ReadHiddenModelFlag(entity, RR_S("<IsHiddenModel>k__BackingField"))) {
        return true;
    }
    void* privModel = nullptr;
    if (serverChar && ReadOptionalInstancePointer(serverChar, RR_S("<PrivateModel>k__BackingField"), &privModel) &&
        privModel) {
        void* hideState = nullptr;
        if (ReadOptionalInstancePointer(privModel, RR_S("<HideObjectStateModel>k__BackingField"), &hideState) && hideState) {
            bool flag = false;
            const auto* mHidden = FindObjectMethod(hideState, RR_S("get_IsHidden"), 0);
            using FnBool = bool (*)(void*, const void*);
            if (auto fn = reinterpret_cast<FnBool>(il2cpp::GetMethodPointer(mHidden))) {
                if (il2cpp::RunGuarded([&]() { flag = fn(hideState, mHidden); }) && flag) {
                    int32_t hideId = 0;
                    if (outHideObjectEntityId &&
                        TryInvokeIntGetter(hideState, RR_S("get_HideObjectEntityId"), nullptr, 0, hideId) &&
                        hideId > 0) {
                        *outHideObjectEntityId = hideId;
                    }
                    return true;
                }
            }
            int32_t hideId = 0;
            if (TryInvokeIntGetter(hideState, RR_S("get_HideObjectEntityId"), nullptr, 0, hideId) && hideId > 0) {
                if (outHideObjectEntityId) *outHideObjectEntityId = hideId;
                return true;
            }
        }
    }
    if (serverChar) {
        void* stateModel = nullptr;
        if (ReadOptionalInstancePointer(serverChar, RR_S("<StateModel>k__BackingField"), &stateModel) && stateModel) {
            int32_t state = 0;
            // BattleCharacterState: 3 = Hidden (matches IsHiddenFromPlayer).
            if (TryInvokeIntGetter(stateModel, RR_S("get_Value"), RR_S("IBattleCharacterStateModel"), 0, state) &&
                state == 3) {
                return true;
            }
        }
        if (ReadProlongedHideObject(serverChar, outHideObjectEntityId)) {
            return true;
        }
    }
    return false;
}

void ReadCharacterHealth(void* battleChar, int32_t& outHealth, int32_t& outMaxHealth) {
    outHealth = -1;
    outMaxHealth = -1;
    void* privModel = nullptr;
    if (!il2cpp::ReadInstancePointer(battleChar, RR_S("<PrivateModel>k__BackingField"), &privModel) || !privModel)
        return;
    void* healthModel = nullptr;
    if (!il2cpp::ReadInstancePointer(privModel, RR_S("<Health>k__BackingField"), &healthModel) || !healthModel || !il2cpp::g_api.base)
        return;
    using fnGetInt = int32_t (*)(void*, const void*);
    const auto* amount = FindObjectMethod(healthModel, RR_S("get_Amount"), 0);
    const auto* maximum = FindObjectMethod(healthModel, RR_S("get_MaxAmount"), 0);
    auto pAmt = reinterpret_cast<fnGetInt>(il2cpp::GetMethodPointer(amount));
    auto pMax = reinterpret_cast<fnGetInt>(il2cpp::GetMethodPointer(maximum));
    if (!pAmt || !pMax) return;
    int32_t hp = -1, maxHp = -1;
    if (il2cpp::RunGuarded([&]() {
        hp = pAmt(healthModel, amount);
        maxHp = pMax(healthModel, maximum);
    })) {
        outHealth = hp;
        outMaxHealth = maxHp;
    }
}

bool ReadCharacterIsCrouching(void* battleChar) {
    void* crouchObj = nullptr;
    if (!il2cpp::ReadInstancePointer(battleChar, RR_S("<CrouchModel>k__BackingField"), &crouchObj) || !crouchObj)
        return false;
    using fnGetBool = bool (*)(void*, const void*);
    const auto* method = FindObjectMethod(crouchObj, RR_S("get_IsCrouching"), 0);
    auto pFn = reinterpret_cast<fnGetBool>(il2cpp::GetMethodPointer(method));
    if (!pFn) return false;
    bool crouching = false;
    return il2cpp::RunGuarded([&]() { crouching = pFn(crouchObj, method); }) && crouching;
}

bool ReadCharacterPos(void* battleChar, Vec3& outPos) {
    void* tr = nullptr;
    if (il2cpp::ReadInstancePointer(battleChar, RR_S("<Transform>k__BackingField"), &tr) && tr &&
        il2cpp::ReadTransformPos(tr, outPos)) {
        return true;
    }
    void* repTr = nullptr;
    if (ReadOptionalInstancePointer(battleChar, RR_S("<ReplicatedTransform>k__BackingField"), &repTr) && repTr) {
        Vec3 pos{};
        if (il2cpp::SafeRead<Vec3>(repTr, offsets::field::ReplicatedTransform_Position, &pos) &&
            std::isfinite(pos.x) && std::isfinite(pos.y) && std::isfinite(pos.z)) {
            outPos = pos;
            return true;
        }
    }
    void* lastPos = nullptr;
    if (ReadOptionalInstancePointer(battleChar, RR_S("<LastPositionModel>k__BackingField"), &lastPos) && lastPos) {
        Vec3 pos{};
        if (il2cpp::SafeRead<Vec3>(lastPos, offsets::field::LastPosition_X, &pos) &&
            std::isfinite(pos.x) && std::isfinite(pos.y) && std::isfinite(pos.z)) {
            outPos = pos;
            return true;
        }
    }
    return false;
}

struct CameraProjection {
    using NativeProject = Vec3 (*)(void*, Vec3, const void*);
    void* camera = nullptr;
    esp::Matrix viewProjection{};
    esp::Matrix lens{};
    esp::Viewport viewport{};
    bool hasMatrix = false;
    bool nativeViewport = false;
    NativeProject native = nullptr;
    const il2cpp::MethodInfo* nativeMethod = nullptr;
    int width = 0;
    int height = 0;
    float nativeWidth = 0.0f;
    float nativeHeight = 0.0f;
};

CameraProjection ReadProjection(void* camera, int width, int height, bool renderAligned) {
    CameraProjection result{};
    result.camera = camera;
    result.width = width;
    result.height = height;
    result.nativeWidth = static_cast<float>(width);
    result.nativeHeight = static_cast<float>(height);
    const auto* viewMethod = FindObjectMethod(camera, RR_S("get_worldToCameraMatrix"), 0);
    auto* view = il2cpp::GetMethodPointer(viewMethod);
    const auto* projectionMethod = FindObjectMethod(camera,
        renderAligned ? RR_S("get_projectionMatrix").c_str() : RR_S("get_nonJitteredProjectionMatrix").c_str(), 0);
    if (!il2cpp::GetMethodPointer(projectionMethod)) projectionMethod = FindObjectMethod(camera,
        renderAligned ? RR_S("get_nonJitteredProjectionMatrix").c_str() : RR_S("get_projectionMatrix").c_str(), 0);
    auto* projection = il2cpp::GetMethodPointer(projectionMethod);
    const auto* rectMethod = FindObjectMethod(camera, RR_S("get_rect"), 0);
    if (void* rect = il2cpp::GetMethodPointer(rectMethod)) {
        using GetRect = esp::Viewport (*)(void*, const void*);
        if (!il2cpp::RunGuarded([&]() { result.viewport = reinterpret_cast<GetRect>(rect)(camera, rectMethod); }))
            result.viewport = {};
    }
    if (!std::isfinite(result.viewport.x) || !std::isfinite(result.viewport.y) ||
        !std::isfinite(result.viewport.width) || !std::isfinite(result.viewport.height) ||
        result.viewport.width <= 0.0f || result.viewport.height <= 0.0f) result.viewport = {};
    if (view && projection) {
        using GetMatrix = esp::Matrix (*)(void*, const void*);
        if (il2cpp::RunGuarded([&]() {
            const auto viewMatrix = reinterpret_cast<GetMatrix>(view)(camera, viewMethod);
            const auto projectionMatrix = reinterpret_cast<GetMatrix>(projection)(camera, projectionMethod);
            result.lens = projectionMatrix;
            result.viewProjection = esp::Multiply(projectionMatrix, viewMatrix);
            result.hasMatrix = esp::Finite(result.viewProjection);
        }) == false) {
            result.hasMatrix = false;
        }
    }
    if (!result.hasMatrix) {
        result.nativeMethod = FindObjectMethod(camera, RR_S("WorldToViewportPoint"), 1);
        result.nativeViewport = il2cpp::GetMethodPointer(result.nativeMethod) != nullptr;
        if (!result.nativeViewport) result.nativeMethod = FindObjectMethod(camera, RR_S("WorldToScreenPoint"), 1);
        result.native = reinterpret_cast<CameraProjection::NativeProject>(il2cpp::GetMethodPointer(result.nativeMethod));
        using GetInt = int (*)(void*, const void*);
        const auto* widthMethod = FindObjectMethod(camera, RR_S("get_pixelWidth"), 0);
        const auto* heightMethod = FindObjectMethod(camera, RR_S("get_pixelHeight"), 0);
        auto getWidth = reinterpret_cast<GetInt>(il2cpp::GetMethodPointer(widthMethod));
        auto getHeight = reinterpret_cast<GetInt>(il2cpp::GetMethodPointer(heightMethod));
        il2cpp::RunGuarded([&]() {
            if (getWidth) result.nativeWidth = static_cast<float>(getWidth(camera, widthMethod)) / result.viewport.width;
            if (getHeight) result.nativeHeight = static_cast<float>(getHeight(camera, heightMethod)) / result.viewport.height;
        });
    }
    return result;
}

bool WorldToScreen(const CameraProjection& camera, const Vec3& world, float& outX, float& outY) {
    esp::Point point{};
    if (camera.hasMatrix) {
        if (!esp::Project(camera.viewProjection, camera.viewport, world, camera.width, camera.height, point)) return false;
    } else {
        if (!camera.native || camera.nativeWidth <= 0.0f || camera.nativeHeight <= 0.0f) return false;
        Vec3 result{};
        if (!il2cpp::RunGuarded([&]() { result = camera.native(camera.camera, world, camera.nativeMethod); }))
            return false;
        if (!std::isfinite(result.x) || !std::isfinite(result.y) || !std::isfinite(result.z) || result.z <= 0.08f) return false;
        if (camera.nativeViewport) {
            point.x = (camera.viewport.x + result.x * camera.viewport.width) * static_cast<float>(camera.width);
            point.y = (1.0f - camera.viewport.y - result.y * camera.viewport.height) * static_cast<float>(camera.height);
        } else {
            point.x = result.x / camera.nativeWidth * static_cast<float>(camera.width);
            point.y = (1.0f - result.y / camera.nativeHeight) * static_cast<float>(camera.height);
        }
    }
    if (!std::isfinite(point.x) || !std::isfinite(point.y) ||
        point.x < -static_cast<float>(camera.width) || point.x > static_cast<float>(camera.width) * 2.0f ||
        point.y < -static_cast<float>(camera.height) || point.y > static_cast<float>(camera.height) * 2.0f) return false;
    outX = point.x;
    outY = point.y;
    return true;
}

bool HasJoint(const pose::Pose& p, pose::Joint joint) {
    return (p.validMask & pose::Bit(joint)) != 0;
}

const Vec3& JointWorld(const pose::Pose& p, pose::Joint joint) {
    return p.joints[static_cast<size_t>(joint)];
}

// Feet reference for synthetic estimates and plausibility validation.
// pose::Read substitutes pelvis for root when MovementView is absent; walk
// back down to feet so pelvis/chest/head heights stay anchored correctly.
float ComputeFeetBaseY(const pose::Pose& p, bool crouching) {
    float baseY = p.root.y;
    if (HasJoint(p, pose::Joint::Pelvis)) {
        const Vec3& pelvis = JointWorld(p, pose::Joint::Pelvis);
        const float pdx = pelvis.x - p.root.x;
        const float pdy = pelvis.y - p.root.y;
        const float pdz = pelvis.z - p.root.z;
        if (pdx * pdx + pdy * pdy + pdz * pdz <= 0.0025f) {
            baseY = pelvis.y - (crouching ? 0.55f : 0.95f);
        }
    }
    return baseY;
}

bool JointPlausible(const pose::Pose& p, float baseY, pose::Joint joint) {
    if (!HasJoint(p, joint)) return false;
    const Vec3& point = JointWorld(p, joint);
    if (!FiniteVec(point)) return false;
    const float dy = point.y - baseY;
    const float dx = point.x - p.root.x;
    const float dz = point.z - p.root.z;
    const float minDy = (joint == pose::Joint::Pelvis) ? -0.15f : 0.10f;
    if (dy < minDy || dy > 3.2f || (dx * dx + dz * dz) > 2.25f) return false;

    const auto segOk = [&](pose::Joint a, pose::Joint b, float maxLen) {
        if (!HasJoint(p, a) || !HasJoint(p, b)) return true;
        const Vec3& pa = JointWorld(p, a);
        const Vec3& pb = JointWorld(p, b);
        const float sx = pa.x - pb.x, sy = pa.y - pb.y, sz = pa.z - pb.z;
        return (sx * sx + sy * sy + sz * sz) <= maxLen * maxLen;
    };
    if (joint == pose::Joint::Head && !segOk(pose::Joint::Head, pose::Joint::Neck, 0.50f)) return false;
    if (joint == pose::Joint::Neck &&
        (!segOk(pose::Joint::Neck, pose::Joint::Chest, 0.50f) ||
         !segOk(pose::Joint::Neck, pose::Joint::Head, 0.50f))) return false;
    if (joint == pose::Joint::Chest && !segOk(pose::Joint::Chest, pose::Joint::Pelvis, 0.90f)) return false;
    return true;
}

// Compute the true skull center from the mhead1jnt pivot at the base of the
// skull: extrapolate along neck->head and shift forward along the character's
// facing vector. In Unity's left-handed coordinate system:
//   Right = RightShoulder - LeftShoulder = (rx, 0, rz)
//   Up    = (0, 1, 0)
//   Forward = Right x Up = (-rz, 0, +rx)
Vec3 ComputeHeadCenter(const pose::Pose& p, const Vec3& pivot, pose::Joint alongFrom) {
    Vec3 out = pivot;
    bool extrapolated = false;
    if (HasJoint(p, alongFrom)) {
        const Vec3& from = JointWorld(p, alongFrom);
        const Vec3 axis{pivot.x - from.x, pivot.y - from.y, pivot.z - from.z};
        const float lenSq = axis.x * axis.x + axis.y * axis.y + axis.z * axis.z;
        if (std::isfinite(lenSq) && lenSq > 0.0001f) {
            const float inv = 1.0f / std::sqrt(lenSq);
            constexpr float kSkullLift = 0.07f;
            out.x += axis.x * inv * kSkullLift;
            out.y += axis.y * inv * kSkullLift;
            out.z += axis.z * inv * kSkullLift;
            extrapolated = true;
        }
    }
    if (!extrapolated) {
        out.y += 0.09f;
    }
    if (HasJoint(p, pose::Joint::LeftShoulder) && HasJoint(p, pose::Joint::RightShoulder)) {
        const Vec3& r = JointWorld(p, pose::Joint::RightShoulder);
        const Vec3& l = JointWorld(p, pose::Joint::LeftShoulder);
        const float rx = r.x - l.x;
        const float rz = r.z - l.z;
        const float len2 = rx * rx + rz * rz;
        if (std::isfinite(len2) && len2 > 0.01f) {
            const float inv = 1.0f / std::sqrt(len2);
            constexpr float kSkullForward = 0.03f;
            out.x += (-rz * inv) * kSkullForward;
            out.z += (rx * inv) * kSkullForward;
        }
    }
    return out;
}

// Build ordered target point list for the requested bone.
// Index 0 is always the primary requested bone; indices 1..N are secondary
// fallback points probed ONLY when the primary point is blocked by cover.
// Every point is a real joint (or the skull centre derived from the real head
// joint) or, for body modes only, an explicit root-anchored estimate. A missing
// head joint is never replaced by a point extrapolated from the neck.
AimPointList ResolveAimPoints(const pose::Pose& p, float baseY, bool crouching, int boneSelection, bool allowSyntheticBody) {
    AimPointList list{};
    const bool headOk = JointPlausible(p, baseY, pose::Joint::Head);
    const bool neckOk = JointPlausible(p, baseY, pose::Joint::Neck);
    const bool chestOk = JointPlausible(p, baseY, pose::Joint::Chest);
    const bool pelvisOk = JointPlausible(p, baseY, pose::Joint::Pelvis);

    const Vec3 syntheticChest{p.root.x, baseY + (crouching ? 0.78f : 1.18f), p.root.z};
    const Vec3 syntheticPelvis{p.root.x, baseY + (crouching ? 0.56f : 0.88f), p.root.z};
    const Vec3 syntheticHead{p.root.x, baseY + (crouching ? 1.06f : 1.56f), p.root.z};

    if (boneSelection == 0) {
        // Head primary. When the head joint is missing, fall back to the real
        // neck joint so head mode still corrects on rigs that omit the head
        // bone. Actors without a readable rig/view (hidden, plot props, LOD
        // swaps) still get a root-anchored head estimate when synthetic body
        // points are permitted, matching chest/pelvis modes.
        if (headOk) {
            list.Add(ComputeHeadCenter(p, JointWorld(p, pose::Joint::Head), pose::Joint::Neck));
            if (neckOk) list.Add(JointWorld(p, pose::Joint::Neck));
        } else if (neckOk) {
            list.Add(JointWorld(p, pose::Joint::Neck));
        } else if (allowSyntheticBody) {
            list.Add(syntheticHead);
        } else {
            return list; // No head or neck joint and synthetic points disallowed
        }
        if (chestOk) list.Add(JointWorld(p, pose::Joint::Chest));
        else if (allowSyntheticBody) list.Add(syntheticChest);
        if (pelvisOk) list.Add(JointWorld(p, pose::Joint::Pelvis));
    } else if (boneSelection == 1) {
        // Chest primary
        if (chestOk) list.Add(JointWorld(p, pose::Joint::Chest));
        else if (allowSyntheticBody) list.Add(syntheticChest);
        else return list;

        if (headOk) list.Add(ComputeHeadCenter(p, JointWorld(p, pose::Joint::Head), pose::Joint::Neck));
        else if (neckOk) list.Add(JointWorld(p, pose::Joint::Neck));
        if (pelvisOk) list.Add(JointWorld(p, pose::Joint::Pelvis));
        else if (allowSyntheticBody) list.Add(syntheticPelvis);
    } else {
        // Pelvis primary
        if (pelvisOk) list.Add(JointWorld(p, pose::Joint::Pelvis));
        else if (allowSyntheticBody) list.Add(syntheticPelvis);
        else return list;

        if (chestOk) list.Add(JointWorld(p, pose::Joint::Chest));
        else if (allowSyntheticBody) list.Add(syntheticChest);
        if (headOk) list.Add(ComputeHeadCenter(p, JointWorld(p, pose::Joint::Head), pose::Joint::Neck));
    }
    return list;
}

bool HookUpdaterClass(
    il2cpp::Il2CppClass* iUpdater,
    const char* ns,
    const char* clsName,
    uintptr_t fallbackRva,
    void* hookFn,
    void** origPtr)
{
    auto* cls = il2cpp::FindClass(RR_S("Battle.dll"), ns, clsName);
    bool hooked = false;
    if (cls) {
        const auto* mUpd = il2cpp::FindMethod(cls, RR_S("Update"), 0);
        if (mUpd && il2cpp::PatchClassVirtualSlot(cls, mUpd, hookFn, origPtr)) {
            hooked = true;
        }
        if (iUpdater && il2cpp::PatchClassInterfaceSlot(cls, iUpdater, 0, hookFn, origPtr, mUpd)) {
            hooked = true;
        }
        if (!g_cfg.protectedLaunch && mUpd && il2cpp::SetMethodPointer(mUpd, hookFn, origPtr)) {
            hooked = true;
        }
    }
    if (!hooked && fallbackRva && il2cpp::g_api.base && g_cfg.allowInlineFallbacks && !g_cfg.preferDataHooksOnly) {
        hooked = hooks::InstallInlineHook(il2cpp::g_api.base + fallbackRva, hookFn, origPtr);
    }
    return hooked;
}

void UnhookProtectedFeatures() {
    if (g_recoilHooked || g_opticsHooked || g_camShotHooked) {
        hooks::RemovePointerHooksForDetour(reinterpret_cast<void*>(&Hook_SpriteRecoilUpdate));
        hooks::RemovePointerHooksForDetour(reinterpret_cast<void*>(&Hook_OpticsRecoilUpdate));
        hooks::RemovePointerHooksForDetour(reinterpret_cast<void*>(&Hook_CamShotAnimUpdate));
        oSpriteRecoilUpdate = nullptr;
        oOpticsRecoilUpdate = nullptr;
        oCamShotAnimUpdate = nullptr;
        g_recoilHooked = false;
        g_opticsHooked = false;
        g_camShotHooked = false;
    }
    if (g_spreadHooked || g_weaponSpreadHooked) {
        hooks::RemovePointerHooksForDetour(reinterpret_cast<void*>(&Hook_FakeSpreadUpdate));
        oFakeSpreadUpdate = nullptr;
        g_spreadHooked = false;
        weapon::ShutdownOnMainThread();
        g_weaponSpreadHooked = false;
    }
    if (g_tracerHooked) {
        hooks::RemovePointerHooksForDetour(reinterpret_cast<void*>(&Hook_PlayerBulletTrailUpdate));
        oPlayerBulletTrailUpdate = nullptr;
        g_tracerHooked = false;
    }
    g_status.aimHooksActive = aim_control::GetDiagnostics().hooked || silent_aim::GetDiagnostics().hooked;
}

void SyncProtectedHooks() {
    if (!g_cfg.protectedLaunch || !il2cpp::g_api.initialized) return;
    const uintptr_t gaBase = il2cpp::g_api.base;
    if (!gaBase) return;
    static ULONGLONG s_lastRetryMs = 0;
    static uint32_t s_lastMask = 0;
    const uint32_t mask =
        (g_cfg.noRecoil ? 1u : 0u) |
        (g_cfg.noSpread ? 2u : 0u) |
        (g_cfg.aimbotEnabled ? 4u : 0u) |
        ((g_cfg.silentAimEnabled || g_cfg.rapidFire) ? 8u : 0u) |
        (g_cfg.tracerEnabled ? 16u : 0u);
    const ULONGLONG nowMs = GetTickCount64();
    const bool newlyEnabled = (mask & ~s_lastMask) != 0;
    s_lastMask = mask;

    if (g_hookInitBase != gaBase) {
        g_hookInitBase = gaBase;
        g_recoilHooked = false;
        g_opticsHooked = false;
        g_camShotHooked = false;
        g_spreadHooked = false;
        g_weaponSpreadHooked = false;
        g_tracerHooked = false;
    }

    if (!g_cfg.noRecoil && (g_recoilHooked || g_opticsHooked || g_camShotHooked)) {
        hooks::RemovePointerHooksForDetour(reinterpret_cast<void*>(&Hook_SpriteRecoilUpdate));
        hooks::RemovePointerHooksForDetour(reinterpret_cast<void*>(&Hook_OpticsRecoilUpdate));
        hooks::RemovePointerHooksForDetour(reinterpret_cast<void*>(&Hook_CamShotAnimUpdate));
        oSpriteRecoilUpdate = nullptr;
        oOpticsRecoilUpdate = nullptr;
        oCamShotAnimUpdate = nullptr;
        g_recoilHooked = false;
        g_opticsHooked = false;
        g_camShotHooked = false;
    }
    if (!g_cfg.noSpread && (g_spreadHooked || g_weaponSpreadHooked)) {
        hooks::RemovePointerHooksForDetour(reinterpret_cast<void*>(&Hook_FakeSpreadUpdate));
        oFakeSpreadUpdate = nullptr;
        g_spreadHooked = false;
        weapon::ShutdownOnMainThread();
        g_weaponSpreadHooked = false;
    }
    if (!g_cfg.tracerEnabled && g_tracerHooked) {
        hooks::RemovePointerHooksForDetour(reinterpret_cast<void*>(&Hook_PlayerBulletTrailUpdate));
        oPlayerBulletTrailUpdate = nullptr;
        g_tracerHooked = false;
    }
    if (!g_cfg.aimbotEnabled && aim_control::GetDiagnostics().hooked) {
        aim_control::Unhook();
    }
    if (!g_cfg.silentAimEnabled && !g_cfg.rapidFire && silent_aim::GetDiagnostics().hooked) {
        silent_aim::Unhook();
    }

    const bool needInstall =
        (g_cfg.noRecoil && (!g_recoilHooked || !g_opticsHooked || !g_camShotHooked)) ||
        (g_cfg.noSpread && (!g_spreadHooked || !g_weaponSpreadHooked)) ||
        (g_cfg.tracerEnabled && !g_tracerHooked) ||
        (g_cfg.aimbotEnabled && !aim_control::GetDiagnostics().hooked) ||
        ((g_cfg.silentAimEnabled || g_cfg.rapidFire) && !silent_aim::GetDiagnostics().hooked);
    if (needInstall && (newlyEnabled || s_lastRetryMs == 0 || nowMs - s_lastRetryMs >= 500)) {
        s_lastRetryMs = nowMs;
        auto* iUpdater = (g_cfg.noRecoil || g_cfg.noSpread || g_cfg.tracerEnabled)
            ? il2cpp::FindClassAnyImage(RR_S("Core.Updater"), RR_S("IUpdater")) : nullptr;
        if (g_cfg.noRecoil) {
            if (!g_recoilHooked) {
                g_recoilHooked = HookUpdaterClass(
                    iUpdater, RR_S("Game.Battle.Entities.Player.Recoil"), RR_S("SpriteRecoilModelUpdater"),
                    offsets::rva::SpriteRecoilModelUpdater_Update, reinterpret_cast<void*>(&Hook_SpriteRecoilUpdate),
                    reinterpret_cast<void**>(&oSpriteRecoilUpdate));
            }
            if (!g_opticsHooked) {
                g_opticsHooked = HookUpdaterClass(
                    iUpdater, RR_S("Game.Battle.EntityModel.Player.Weapon"), RR_S("OpticsShootRecoilAnimationUpdater"),
                    offsets::rva::OpticsShootRecoilUpdater_Update, reinterpret_cast<void*>(&Hook_OpticsRecoilUpdate),
                    reinterpret_cast<void**>(&oOpticsRecoilUpdate));
            }
            if (!g_camShotHooked) {
                g_camShotHooked = HookUpdaterClass(
                    iUpdater, RR_S("Game.Battle.Entities.Player.Shoot.Updaters"), RR_S("PlayerCameraShotAnimationUpdater"),
                    offsets::rva::PlayerCamShotAnimUpdater_Update, reinterpret_cast<void*>(&Hook_CamShotAnimUpdate),
                    reinterpret_cast<void**>(&oCamShotAnimUpdate));
            }
        }
        if (g_cfg.noSpread) {
            if (!g_spreadHooked) {
                g_spreadHooked = HookUpdaterClass(
                    iUpdater, RR_S("Game.Battle.Entities.Player.Spread"), RR_S("PlayerFakeSpreadModelUpdater"),
                    offsets::rva::PlayerFakeSpreadModelUpdater_Update, reinterpret_cast<void*>(&Hook_FakeSpreadUpdate),
                    reinterpret_cast<void**>(&oFakeSpreadUpdate));
            }
            if (!g_weaponSpreadHooked) {
                g_weaponSpreadHooked = weapon::Initialize();
            }
        }
        if (g_cfg.tracerEnabled && !g_tracerHooked) {
            g_tracerHooked = HookUpdaterClass(
                iUpdater, RR_S("Game.Battle.Entities.BattleCharacter.Shoot"), RR_S("PlayerBulletTrailVfxUpdater"),
                0, reinterpret_cast<void*>(&Hook_PlayerBulletTrailUpdate),
                reinterpret_cast<void**>(&oPlayerBulletTrailUpdate));
        }
        if (g_cfg.aimbotEnabled && !aim_control::GetDiagnostics().hooked) {
            aim_control::Initialize();
        }
        if ((g_cfg.silentAimEnabled || g_cfg.rapidFire) && !silent_aim::GetDiagnostics().hooked) {
            silent_aim::Initialize();
        }
    }

    g_status.aimHooksActive = g_recoilHooked || g_opticsHooked || g_camShotHooked ||
                              g_spreadHooked || g_weaponSpreadHooked || g_tracerHooked ||
                              aim_control::GetDiagnostics().hooked ||
                              silent_aim::GetDiagnostics().hooked;
}

} // namespace

bool Initialize() {
    uintptr_t gaBase = il2cpp::g_api.base;
    if (!gaBase) return false;

    if (g_hookInitBase != gaBase) {
        g_hookInitBase = gaBase;
        g_recoilHooked = false;
        g_opticsHooked = false;
        g_camShotHooked = false;
        g_spreadHooked = false;
        g_weaponSpreadHooked = false;
        g_tracerHooked = false;
    }

    auto* iUpdater = il2cpp::FindClassAnyImage(RR_S("Core.Updater"), RR_S("IUpdater"));

    if (!g_recoilHooked) {
        g_recoilHooked = HookUpdaterClass(
            iUpdater, RR_S("Game.Battle.Entities.Player.Recoil"), RR_S("SpriteRecoilModelUpdater"),
            offsets::rva::SpriteRecoilModelUpdater_Update, reinterpret_cast<void*>(&Hook_SpriteRecoilUpdate),
            reinterpret_cast<void**>(&oSpriteRecoilUpdate));
    }
    if (!g_opticsHooked) {
        g_opticsHooked = HookUpdaterClass(
            iUpdater, RR_S("Game.Battle.EntityModel.Player.Weapon"), RR_S("OpticsShootRecoilAnimationUpdater"),
            offsets::rva::OpticsShootRecoilUpdater_Update, reinterpret_cast<void*>(&Hook_OpticsRecoilUpdate),
            reinterpret_cast<void**>(&oOpticsRecoilUpdate));
    }
    if (!g_camShotHooked) {
        g_camShotHooked = HookUpdaterClass(
            iUpdater, RR_S("Game.Battle.Entities.Player.Shoot.Updaters"), RR_S("PlayerCameraShotAnimationUpdater"),
            offsets::rva::PlayerCamShotAnimUpdater_Update, reinterpret_cast<void*>(&Hook_CamShotAnimUpdate),
            reinterpret_cast<void**>(&oCamShotAnimUpdate));
    }
    if (!g_spreadHooked) {
        g_spreadHooked = HookUpdaterClass(
            iUpdater, RR_S("Game.Battle.Entities.Player.Spread"), RR_S("PlayerFakeSpreadModelUpdater"),
            offsets::rva::PlayerFakeSpreadModelUpdater_Update, reinterpret_cast<void*>(&Hook_FakeSpreadUpdate),
            reinterpret_cast<void**>(&oFakeSpreadUpdate));
    }

    if (!g_tracerHooked) {
        g_tracerHooked = HookUpdaterClass(
            iUpdater, RR_S("Game.Battle.Entities.BattleCharacter.Shoot"), RR_S("PlayerBulletTrailVfxUpdater"),
            0, reinterpret_cast<void*>(&Hook_PlayerBulletTrailUpdate),
            reinterpret_cast<void**>(&oPlayerBulletTrailUpdate));
    }

    g_weaponSpreadHooked = weapon::Initialize() || g_weaponSpreadHooked;
    const bool okAim = aim_control::Initialize();
    const bool okSilent = silent_aim::Initialize();
    const bool okFrame = frame_sync::Initialize();
    g_status.aimHooksActive = g_recoilHooked || g_opticsHooked || g_camShotHooked ||
                              g_spreadHooked || g_weaponSpreadHooked || g_tracerHooked ||
                              okAim || okSilent || okFrame;
    return g_status.aimHooksActive;
}

uint64_t g_collectPass = 0;

// ---------------------------------------------------------------------------
// Live bullet traces
//
// Captured both right as PlayerBulletTrailVfxUpdater::Update() runs (before
// ShotResultModel.Clear() can reset HasResult) and via polling in
// ObserveTracers() as fallback. Segments are stored in 3D world space and
// projected every frame with the current camera matrix.
// ---------------------------------------------------------------------------
constexpr size_t kMaxLiveTracers = 96;
struct LiveTracer {
    Vec3 start{};
    Vec3 end{};
    double born = 0.0;
};
std::mutex g_tracerMutex;
std::array<LiveTracer, kMaxLiveTracers> g_liveTracers{};
size_t g_liveTracerCount = 0;
size_t g_liveTracerNext = 0;
int g_tracerScreenWidth = 0;
int g_tracerScreenHeight = 0;
CameraProjection g_tracerProjection{};
bool g_hasTracerProjection = false;

struct TracerActor {
    void* entity = nullptr;
    int64_t tick = 0;
    double seen = 0.0;
    bool hasResult = false;
    bool seeded = false;
};
TracerActor g_localTracerActor{};

void ResetTracerActors() {
    g_localTracerActor = {};
}

void ResetTracerState() {
    std::lock_guard<std::mutex> lock(g_tracerMutex);
    g_liveTracerCount = 0;
    g_liveTracerNext = 0;
    g_hasTracerProjection = false;
}

bool EnsureTracerScreen(int width, int height) {
    if (width <= 0 || height <= 0) return false;
    std::lock_guard<std::mutex> lock(g_tracerMutex);
    if (g_tracerScreenWidth != width || g_tracerScreenHeight != height) {
        g_tracerScreenWidth = width;
        g_tracerScreenHeight = height;
        g_liveTracerCount = 0;
        g_liveTracerNext = 0;
        return false;
    }
    return true;
}

void AddLiveTracer3D(const Vec3& start, const Vec3& end, double born) {
    const float dx = end.x - start.x, dy = end.y - start.y, dz = end.z - start.z;
    const float distSq = dx * dx + dy * dy + dz * dz;
    if (!std::isfinite(distSq) || distSq < 0.25f || distSq > 4'000'000.0f) return;
    std::lock_guard<std::mutex> lock(g_tracerMutex);
    LiveTracer& slot = g_liveTracerNext < kMaxLiveTracers
        ? g_liveTracers[g_liveTracerNext++] : g_liveTracers[(g_liveTracerNext++) % kMaxLiveTracers];
    slot = {start, end, born};
    if (g_liveTracerCount < kMaxLiveTracers) ++g_liveTracerCount;
}

TracerActor* AcquireLocalTracerActor(void* entity, double now) {
    if (!entity) return nullptr;
    if (g_localTracerActor.entity != entity) {
        g_localTracerActor = {};
        g_localTracerActor.entity = entity;
        g_localTracerActor.seen = now;
    }
    return &g_localTracerActor;
}

bool ReadShotArgsPosition(void* shotArgs, Vec3& out) {
    out = {};
    if (!shotArgs) return false;
    static uintptr_t s_base = 0;
    static il2cpp::Il2CppClass* s_class = nullptr;
    static const il2cpp::MethodInfo* s_method = nullptr;
    static void* s_function = nullptr;
    if (s_base != il2cpp::g_api.base) {
        s_base = il2cpp::g_api.base;
        s_class = nullptr; s_method = nullptr; s_function = nullptr;
    }
    if (!s_class) s_class = il2cpp::FindClass(RR_S("Models.dll"), RR_S("Models.Models.ShotArgs"), RR_S("ShotArgsModel"));
    if (s_class && !s_method) s_method = il2cpp::FindMethod(s_class, RR_S("get_Position"), 0);
    if (s_method && !s_function) s_function = il2cpp::GetMethodPointer(s_method);
    if (!s_function) return false;
    using FnVec3Sret = Vec3* (*)(Vec3*, void*, const void*);
    Vec3 value{};
    if (!il2cpp::RunGuarded([&]() {
            reinterpret_cast<FnVec3Sret>(s_function)(&value, shotArgs, s_method);
        })) return false;
    if (!std::isfinite(value.x) || !std::isfinite(value.y) || !std::isfinite(value.z)) return false;
    out = value;
    return true;
}

bool ReadTracerVector(const uint8_t* element, uint32_t offset, Vec3& out) {
    out = {};
    if (!element) return false;
    if (!il2cpp::SafeRead<float>(element, offset, &out.x) ||
        !il2cpp::SafeRead<float>(element, offset + 4, &out.y) ||
        !il2cpp::SafeRead<float>(element, offset + 8, &out.z)) return false;
    return std::isfinite(out.x) && std::isfinite(out.y) && std::isfinite(out.z);
}

float ReadTracerWeaponRange(void* resultModel) {
    void* weapon = nullptr;
    float range = 0.0f;
    if (resultModel &&
        il2cpp::ReadInstancePointer(resultModel, RR_S("<Weapon>k__BackingField"), &weapon) &&
        weapon &&
        il2cpp::ReadInstanceField<float>(weapon, RR_S("<Range>k__BackingField"), &range) &&
        std::isfinite(range) && range >= 1.0f && range <= 2000.0f) {
        return range;
    }
    return 200.0f;
}

bool ClipScreenSegment(float minX, float minY, float maxX, float maxY,
                       float& x1, float& y1, float& x2, float& y2) {
    float t0 = 0.0f;
    float t1 = 1.0f;
    const float dx = x2 - x1;
    const float dy = y2 - y1;
    const auto clipTest = [&](float p, float q) {
        if (std::fabs(p) < 1e-6f) return q >= 0.0f;
        const float r = q / p;
        if (p < 0.0f) {
            if (r > t1) return false;
            if (r > t0) t0 = r;
        } else {
            if (r < t0) return false;
            if (r < t1) t1 = r;
        }
        return true;
    };
    if (!clipTest(-dx, x1 - minX) || !clipTest(dx, maxX - x1) ||
        !clipTest(-dy, y1 - minY) || !clipTest(dy, maxY - y1)) {
        return false;
    }
    const float nx1 = x1 + t0 * dx;
    const float ny1 = y1 + t0 * dy;
    const float nx2 = x1 + t1 * dx;
    const float ny2 = y1 + t1 * dy;
    if (!std::isfinite(nx1) || !std::isfinite(ny1) || !std::isfinite(nx2) || !std::isfinite(ny2)) return false;
    x1 = nx1; y1 = ny1; x2 = nx2; y2 = ny2;
    return true;
}

bool ProjectTracerSegment(const CameraProjection& camera, const Vec3& start, const Vec3& end,
                          float& outX1, float& outY1, float& outX2, float& outY2) {
    if (camera.width <= 0 || camera.height <= 0) return false;
    if (!std::isfinite(start.x) || !std::isfinite(start.y) || !std::isfinite(start.z) ||
        !std::isfinite(end.x) || !std::isfinite(end.y) || !std::isfinite(end.z)) return false;
    const float w = static_cast<float>(camera.width);
    const float h = static_cast<float>(camera.height);
    const auto& vp = camera.viewport;
    if (!std::isfinite(vp.x) || !std::isfinite(vp.y) ||
        !std::isfinite(vp.width) || !std::isfinite(vp.height) ||
        vp.width <= 0.0f || vp.height <= 0.0f) return false;

    float sx1 = 0.0f, sy1 = 0.0f, sx2 = 0.0f, sy2 = 0.0f;
    if (camera.hasMatrix) {
        const auto& m = camera.viewProjection.m;
        float cx0 = m[0] * start.x + m[4] * start.y + m[8] * start.z + m[12];
        float cy0 = m[1] * start.x + m[5] * start.y + m[9] * start.z + m[13];
        float cw0 = m[3] * start.x + m[7] * start.y + m[11] * start.z + m[15];
        float cx1 = m[0] * end.x + m[4] * end.y + m[8] * end.z + m[12];
        float cy1 = m[1] * end.x + m[5] * end.y + m[9] * end.z + m[13];
        float cw1 = m[3] * end.x + m[7] * end.y + m[11] * end.z + m[15];
        if (!std::isfinite(cx0) || !std::isfinite(cy0) || !std::isfinite(cw0) ||
            !std::isfinite(cx1) || !std::isfinite(cy1) || !std::isfinite(cw1)) return false;
        constexpr float kMinClipW = 0.05f;
        if (cw0 < kMinClipW && cw1 < kMinClipW) return false;
        if (cw0 < kMinClipW) {
            const float denom = cw1 - cw0;
            if (std::fabs(denom) < 1e-6f) return false;
            const float t = std::clamp((kMinClipW - cw0) / denom, 0.0f, 1.0f);
            cx0 += (cx1 - cx0) * t;
            cy0 += (cy1 - cy0) * t;
            cw0 = kMinClipW;
        } else if (cw1 < kMinClipW) {
            const float denom = cw0 - cw1;
            if (std::fabs(denom) < 1e-6f) return false;
            const float t = std::clamp((kMinClipW - cw1) / denom, 0.0f, 1.0f);
            cx1 += (cx0 - cx1) * t;
            cy1 += (cy0 - cy1) * t;
            cw1 = kMinClipW;
        }
        const auto toScreen = [&](float cx, float cy, float cw, float& ox, float& oy) {
            const float nx = cx / cw * 0.5f + 0.5f;
            const float ny = cy / cw * 0.5f + 0.5f;
            ox = (vp.x + nx * vp.width) * w;
            oy = (1.0f - vp.y - ny * vp.height) * h;
        };
        toScreen(cx0, cy0, cw0, sx1, sy1);
        toScreen(cx1, cy1, cw1, sx2, sy2);
    } else {
        if (!camera.native || camera.nativeWidth <= 0.0f || camera.nativeHeight <= 0.0f) return false;
        Vec3 v0{}, v1{};
        if (!il2cpp::RunGuarded([&]() {
                v0 = camera.native(camera.camera, start, camera.nativeMethod);
                v1 = camera.native(camera.camera, end, camera.nativeMethod);
            })) return false;
        if (!std::isfinite(v0.x) || !std::isfinite(v0.y) || !std::isfinite(v0.z) ||
            !std::isfinite(v1.x) || !std::isfinite(v1.y) || !std::isfinite(v1.z)) return false;
        if (v0.z <= 0.08f && v1.z <= 0.08f) return false;
        if (v0.z <= 0.08f) {
            const float denom = v1.z - v0.z;
            if (std::fabs(denom) < 1e-5f) return false;
            const float t = std::clamp((0.12f - v0.z) / denom, 0.001f, 0.999f);
            const Vec3 clipped{
                start.x + (end.x - start.x) * t,
                start.y + (end.y - start.y) * t,
                start.z + (end.z - start.z) * t
            };
            if (!il2cpp::RunGuarded([&]() { v0 = camera.native(camera.camera, clipped, camera.nativeMethod); }))
                return false;
            if (!std::isfinite(v0.z) || v0.z <= 0.05f) return false;
        } else if (v1.z <= 0.08f) {
            const float denom = v0.z - v1.z;
            if (std::fabs(denom) < 1e-5f) return false;
            const float t = std::clamp((0.12f - v1.z) / denom, 0.001f, 0.999f);
            const Vec3 clipped{
                end.x + (start.x - end.x) * t,
                end.y + (start.y - end.y) * t,
                end.z + (start.z - end.z) * t
            };
            if (!il2cpp::RunGuarded([&]() { v1 = camera.native(camera.camera, clipped, camera.nativeMethod); }))
                return false;
            if (!std::isfinite(v1.z) || v1.z <= 0.05f) return false;
        }
        const auto nativeToScreen = [&](const Vec3& p, float& ox, float& oy) {
            if (camera.nativeViewport) {
                ox = (vp.x + p.x * vp.width) * w;
                oy = (1.0f - vp.y - p.y * vp.height) * h;
            } else {
                ox = p.x / camera.nativeWidth * w;
                oy = (1.0f - p.y / camera.nativeHeight) * h;
            }
        };
        nativeToScreen(v0, sx1, sy1);
        nativeToScreen(v1, sx2, sy2);
    }

    if (!ClipScreenSegment(-w * 0.25f, -h * 0.25f, w * 1.25f, h * 1.25f, sx1, sy1, sx2, sy2))
        return false;
    outX1 = sx1; outY1 = sy1; outX2 = sx2; outY2 = sy2;
    return true;
}

bool SeedTracerActor(void* characterModel, TracerActor& actor, double now) {
    if (!characterModel || actor.seeded) return actor.seeded;
    void* resultModel = nullptr;
    if (!il2cpp::ReadInstancePointer(characterModel, RR_S("<ShotResultModel>k__BackingField"), &resultModel) ||
        !resultModel) return false;
    bool hasResult = false;
    int64_t tick = 0;
    if (!il2cpp::ReadInstanceField<bool>(resultModel, RR_S("<HasResult>k__BackingField"), &hasResult) ||
        !il2cpp::ReadInstanceField<int64_t>(resultModel, RR_S("<TargetTickIndex>k__BackingField"), &tick)) return false;
    actor.hasResult = hasResult;
    actor.tick = tick;
    actor.seeded = true;
    actor.seen = now;
    return true;
}

void EmitShotResultTracers(void* resultModel, void* argsModel, void* trailUpdaterOpt,
                           TracerActor& actor, double now) {
    if (!resultModel) return;
    bool hasResult = false;
    if (!il2cpp::ReadInstanceField<bool>(resultModel, RR_S("<HasResult>k__BackingField"), &hasResult)) return;
    if (!hasResult) {
        actor.hasResult = false;
        return;
    }
    int64_t tick = 0;
    if (!il2cpp::ReadInstanceField<int64_t>(resultModel, RR_S("<TargetTickIndex>k__BackingField"), &tick)) return;
    if (actor.hasResult && actor.tick == tick) return;
    actor.seeded = true;
    actor.hasResult = true;
    actor.tick = tick;
    actor.seen = now;

    Vec3 origin{};
    bool haveOrigin = argsModel && ReadShotArgsPosition(argsModel, origin);
    if (!haveOrigin && trailUpdaterOpt) {
        if (const auto* mStart = FindObjectMethod(trailUpdaterOpt, RR_S("GetStartPosition"), 0)) {
            if (auto fn = reinterpret_cast<Vec3 (*)(void*, const void*)>(il2cpp::GetMethodPointer(mStart))) {
                Vec3 pos{};
                if (il2cpp::RunGuarded([&]() { pos = fn(trailUpdaterOpt, mStart); }) &&
                    std::isfinite(pos.x) && std::isfinite(pos.y) && std::isfinite(pos.z)) {
                    origin = pos;
                    haveOrigin = true;
                }
            }
        }
    }
    if (!haveOrigin) return;

    void* results = nullptr;
    if (!il2cpp::ReadInstancePointer(resultModel, RR_S("<ShotResult>k__BackingField"), &results) || !results) return;
    int32_t count = 0;
    if (!il2cpp::ReadInstanceField<int32_t>(resultModel, RR_S("<Count>k__BackingField"), &count) || count <= 0) return;
    uint32_t length = 0;
    if (!il2cpp::SafeRead<uint32_t>(results, offsets::field::Array_Length, &length) || length == 0) return;
    const float weaponRange = ReadTracerWeaponRange(resultModel);
    // IL2CPP arrays keep their elements inline at +0x20 (Array_Data); the
    // current PlayerBulletTrailVfxUpdater.GetEndPosition indexes it as
    // array + 0x20 + index * 0x44.
    const auto* data = static_cast<const uint8_t*>(results) + offsets::field::Array_Data;
    const uint32_t limit = (std::min)({static_cast<uint32_t>(count), length, 32u});
    for (uint32_t i = 0; i < limit; ++i) {
        const uint8_t* element = data + static_cast<size_t>(i) * 0x44;
        uint8_t hasContact = 0;
        if (!il2cpp::SafeRead<uint8_t>(element, 0x0, &hasContact)) continue;
        Vec3 end{};
        if (hasContact) {
            if (!ReadTracerVector(element, 0x18, end)) continue;
        } else {
            Vec3 direction{};
            if (!ReadTracerVector(element, 0x30, direction)) continue;
            const float lengthScale = (std::max)(1.0f, std::sqrt(
                direction.x * direction.x + direction.y * direction.y + direction.z * direction.z));
            const float range = weaponRange / lengthScale;
            end = {origin.x + direction.x * range, origin.y + direction.y * range, origin.z + direction.z * range};
        }
        AddLiveTracer3D(origin, end, now);
    }
}

void Hook_PlayerBulletTrailUpdate(void* updater, const void* method) {
    if (g_cfg.tracerEnabled && !g_unloadRequested.load(std::memory_order_acquire) &&
        updater && g_status.hasLocalPlayer && g_status.playerEntity && g_status.battleCharacter) {
        void* resultModel = nullptr;
        void* localResultModel = nullptr;
        if (ReadOptionalInstancePointer(updater, RR_S("_shotResultModel"), &resultModel) && resultModel &&
            ReadOptionalInstancePointer(g_status.battleCharacter, RR_S("<ShotResultModel>k__BackingField"), &localResultModel) &&
            resultModel == localResultModel) {
            void* argsModel = nullptr;
            ReadOptionalInstancePointer(updater, RR_S("_shotArgs"), &argsModel);
            const double now = NowSeconds();
            if (TracerActor* actor = AcquireLocalTracerActor(g_status.playerEntity, now)) {
                EmitShotResultTracers(resultModel, argsModel, updater, *actor, now);
            }
        }
    }
    if (oPlayerBulletTrailUpdate) oPlayerBulletTrailUpdate(updater, method);
}

void ObserveTracerModel(void* characterModel, const CameraProjection&,
                        TracerActor& actor, double now) {
    if (!characterModel) return;
    void* resultModel = nullptr;
    if (!il2cpp::ReadInstancePointer(characterModel, RR_S("<ShotResultModel>k__BackingField"), &resultModel) ||
        !resultModel) return;
    void* argsModel = nullptr;
    if (!il2cpp::ReadInstancePointer(characterModel, RR_S("<ShotArgsModel>k__BackingField"), &argsModel)) {
        argsModel = nullptr;
    }
    EmitShotResultTracers(resultModel, argsModel, nullptr, actor, now);
}

void ObserveTracers(const CameraProjection& projection, void* entity, void* localModel) {
    if (!g_cfg.tracerEnabled || !entity || !localModel) return;
    if (!EnsureTracerScreen(projection.width, projection.height)) {
        ResetTracerActors();
    }
    const double now = NowSeconds();
    TracerActor* actor = AcquireLocalTracerActor(entity, now);
    if (!actor) return;
    // Seed with the current shot state on first sight so an already-populated
    // ShotResultModel is not drawn as a fresh local shot.
    if (!actor->seeded) {
        SeedTracerActor(localModel, *actor, now);
        actor->seen = now;
        return;
    }
    ObserveTracerModel(localModel, projection, *actor, now);
}

float TracerSmooth(float value) {
    value = std::clamp(value, 0.0f, 1.0f);
    return value * value * (3.0f - 2.0f * value);
}

void DrawLiveTracers() {
    if (!g_cfg.tracerEnabled) return;
    const int w = renderer::GetScreenWidth();
    const int h = renderer::GetScreenHeight();
    std::array<LiveTracer, kMaxLiveTracers> snapshot{};
    size_t snapshotCount = 0;
    CameraProjection projection{};
    bool hasProjection = false;
    {
        std::lock_guard<std::mutex> lock(g_tracerMutex);
        if (g_liveTracerCount == 0) return;
        if (w != g_tracerScreenWidth || h != g_tracerScreenHeight) {
            g_tracerScreenWidth = w;
            g_tracerScreenHeight = h;
            g_liveTracerCount = 0;
            g_liveTracerNext = 0;
            return;
        }
        projection = g_tracerProjection;
        hasProjection = g_hasTracerProjection;
        snapshotCount = (std::min)(g_liveTracerCount, kMaxLiveTracers);
        for (size_t i = 0; i < snapshotCount; ++i) snapshot[i] = g_liveTracers[i];
    }
    if (!hasProjection || projection.width != w || projection.height != h) return;
    const double now = NowSeconds();
    const float lifetimeMs = (std::clamp)(g_cfg.tracerLifetimeMs, 150.0f, 2000.0f);
    const float glow = (std::clamp)(g_cfg.tracerGlow, 0.0f, 100.0f) * 0.01f;
    const float width = (std::clamp)(g_cfg.tracerWidth, 1.0f, 8.0f);
    for (size_t i = 0; i < snapshotCount; ++i) {
        const auto& trail = snapshot[i];
        const float ageMs = static_cast<float>((now - trail.born) * 1000.0);
        if (ageMs < 0.0f || ageMs >= lifetimeMs) continue;
        float x1 = 0.0f, y1 = 0.0f, x2 = 0.0f, y2 = 0.0f;
        if (!ProjectTracerSegment(projection, trail.start, trail.end, x1, y1, x2, y2)) continue;
        if (std::fabs(x2 - x1) + std::fabs(y2 - y1) < 1.0f) continue;
        const float phase = ageMs / lifetimeMs;
        const float travelMs = (std::min)(85.0f, lifetimeMs * 0.25f);
        const float head = TracerSmooth(0.2f + ageMs / travelMs);
        const float tail = TracerSmooth((phase - 0.40f) / 0.65f);
        const float fade = 1.0f - TracerSmooth((phase - 0.35f) / 0.65f);
        const float stop = head;
        if (stop <= tail || fade <= 0.0f) continue;
        const float dx = x2 - x1;
        const float dy = y2 - y1;
        const float shift = g_cfg.tracerColorMode == 1 ? 0.0f
            : ageMs * 0.36f * (std::clamp)(g_cfg.tracerColorSpeed, 0.0f, 3.0f);
        const auto tint = [&](float t) {
            const float hue = g_cfg.tracerHue + shift + (g_cfg.tracerColorMode == 0 ? 360.0f * t : 0.0f);
            const float alpha = fade * TracerSmooth((t - tail) * 8.0f);
            return appearance::Hsv(hue, 0.82f, 1.0f, static_cast<int>(255.0f * alpha));
        };
        constexpr int steps = 8;
        float previous = tail;
        uint32_t color = tint(previous);
        for (int s = 1; s <= steps; ++s) {
            const float t = tail + (stop - tail) * (static_cast<float>(s) / steps);
            const uint32_t next = tint(t);
            renderer::DrawGlowLine(x1 + dx * previous, y1 + dy * previous,
                x1 + dx * t, y1 + dy * t, width, color, next, glow);
            previous = t;
            color = next;
        }
        const float hx = x1 + dx * stop, hy = y1 + dy * stop;
        const int alpha = static_cast<int>(color >> 24);
        if (glow > 0.0f) {
            renderer::DrawCircleFilled(hx, hy, width * 1.8f,
                appearance::WithAlpha(color, static_cast<int>(alpha * glow * 0.4f)), 16);
        }
        renderer::DrawCircleFilled(hx, hy, width * 0.72f,
            renderer::PackColor(248, 249, 255, static_cast<uint8_t>(std::clamp(alpha, 0, 255))), 12);
    }
}

static void CollectTargets(bool renderAligned) {
    std::unique_lock<std::recursive_mutex> collectLock(g_collectMutex, std::try_to_lock);
    if (!collectLock.owns_lock()) return;

    if (!il2cpp::g_api.initialized || !g_status.hasLocalPlayer ||
        !g_status.battleEntities || !g_status.mainCamera ||
        (!g_cfg.aimbotEnabled && !g_cfg.espEnabled && !g_cfg.silentAimEnabled &&
         !g_cfg.tracerEnabled)) {
        ClearTargets(AcquisitionState());
        return;
    }

    static uintptr_t s_classBase = 0;
    static il2cpp::Il2CppClass* playerClass = nullptr;
    static il2cpp::Il2CppClass* characterClass = nullptr;
    if (s_classBase != il2cpp::g_api.base) {
        s_classBase = il2cpp::g_api.base;
        playerClass = nullptr;
        characterClass = nullptr;
    }
    if (!playerClass) playerClass = il2cpp::FindClass(RR_S("Battle.dll"), RR_S("Game.Battle.EntityModel.Player"), RR_S("PlayerEntityModel"));
    if (!characterClass) characterClass = il2cpp::FindClass(RR_S("Battle.dll"), RR_S("Game.Battle.EntityModel.BattleCharacter"), RR_S("BattleCharacterEntityModel"));

    const DWORD mainTid = g_status.mainThreadId.load(std::memory_order_acquire);
    const bool allowMainThreadApis = !g_cfg.protectedLaunch || (mainTid != 0 && mainTid == GetCurrentThreadId());

    void* dictionary = nullptr;
    void* entries = nullptr;
    int32_t count = 0;
    uint32_t capacity = 0;
    const bool hasEntities =
        il2cpp::ReadInstancePointer(g_status.battleEntities, RR_S("_models"), &dictionary) && dictionary &&
        il2cpp::SafeReadPtr(static_cast<const uint8_t*>(dictionary) + offsets::field::Dict_Entries, &entries) && entries &&
        il2cpp::SafeRead<int32_t>(dictionary, offsets::field::Dict_Count, &count) && count > 0 &&
        il2cpp::SafeRead<uint32_t>(entries, offsets::field::Array_Length, &capacity) && capacity > 0;

    bool hasOccupiedHideObjects = false;
    if (!hasEntities && allowMainThreadApis && g_cfg.espEnabled) {
        EnsureHideObjectsRefreshed(g_status.battleEntities);
        for (const auto& cab : g_hideObjects) {
            if (cab.occupantId > 0 && cab.occupantId != g_status.playerEntityId &&
                cab.hasPosition && FiniteVec(cab.position)) {
                hasOccupiedHideObjects = true;
                break;
            }
        }
        if (!hasOccupiedHideObjects) ResetHideObjectsPass();
    }

    if (!hasEntities && !hasOccupiedHideObjects) {
        ClearTargets(aim_control::State::EntitiesUnavailable);
        return;
    }

    const double now = NowSeconds();
    const uint64_t passId = ++g_collectPass;
    AcquisitionDiagnostics acquisition{};
    acquisition.maxDistanceM = g_cfg.aimMaxDistance;
    acquisition.radiusPx = g_cfg.aimFovPx;

    const int width = (std::max)(1, renderer::GetScreenWidth());
    const int height = (std::max)(1, renderer::GetScreenHeight());
    const bool resized = width != g_snapshotWidth || height != g_snapshotHeight;
    if (resized || g_projectionCamera != g_status.mainCamera) g_previousTargets.clear();
    g_projectionCamera = g_status.mainCamera;
    if (g_candidateWorld != g_status.battleEntities) {
        g_metadata.clear();
        g_previousTargets.clear();
        g_candidateEntries = nullptr;
        g_candidateWorld = g_status.battleEntities;
    }

    g_candidates.reserve(esp::kMaxTargets);
    g_metadata.reserve(esp::kMaxTargets);
    g_workTargets.reserve(esp::kMaxTargets);
    g_previousTargets.reserve(esp::kMaxTargets);

    if (!hasEntities) {
        g_candidates.clear();
        g_candidateEntries = entries;
        g_candidateCount = count;
        g_candidateCapacity = capacity;
    } else if (entries != g_candidateEntries || count != g_candidateCount ||
        capacity != g_candidateCapacity || now >= g_nextDiscovery) {
        g_candidates.clear();
        g_candidateEntries = entries;
        g_candidateCount = count;
        g_candidateCapacity = capacity;
        g_nextDiscovery = now + esp::kDiscoveryInterval;
        const uint32_t limit = (std::min)({static_cast<uint32_t>(count), capacity, 32768u});
        const auto* data = static_cast<const uint8_t*>(entries) + offsets::field::Array_Data;
        for (uint32_t i = 0; i < limit && g_candidates.size() < esp::kMaxTargets; ++i) {
            const auto* entry = data + static_cast<size_t>(i) * offsets::field::DictIntObj_Stride;
            int32_t hash = -1;
            void* entity = nullptr;
            il2cpp::Il2CppClass* klass = nullptr;
            if (!il2cpp::SafeRead<int32_t>(entry, offsets::field::DictIntObj_EntryHash, &hash) || hash < 0 ||
                !il2cpp::SafeReadPtr(entry + offsets::field::DictIntObj_EntryValue, &entity) ||
                !entity || entity == g_status.playerEntity ||
                !il2cpp::SafeReadPtr(entity, reinterpret_cast<void**>(&klass))) continue;
            const bool isPlayer = playerClass && klass == playerClass;
            if (isPlayer || (characterClass && klass == characterClass)) {
                g_candidates.push_back({entity, isPlayer});
            }
        }
    }

    const auto projection = ReadProjection(g_status.mainCamera, width, height, renderAligned);
    if (projection.hasMatrix) {
        esp::PublishCameraProjection(projection.viewProjection, projection.viewport, projection.width, projection.height);
    }
    acquisition.candidates = static_cast<uint32_t>(g_candidates.size());

    {
        std::lock_guard<std::mutex> lock(g_tracerMutex);
        if (g_tracerScreenWidth != 0 &&
            (g_tracerScreenWidth != projection.width || g_tracerScreenHeight != projection.height)) {
            g_liveTracerCount = 0;
            g_liveTracerNext = 0;
        }
        g_tracerScreenWidth = projection.width;
        g_tracerScreenHeight = projection.height;
        g_tracerProjection = projection;
        g_hasTracerProjection = true;
    }

    const auto changed = [](float first, float second) {
        return std::fabs(first - second) > esp::kProjectionChangeEpsilon;
    };
    bool projectionChanged = !g_projectionHistory ||
        projection.hasMatrix != g_projectionUsedMatrix ||
        changed(projection.viewport.x, g_projectionViewport.x) ||
        changed(projection.viewport.y, g_projectionViewport.y) ||
        changed(projection.viewport.width, g_projectionViewport.width) ||
        changed(projection.viewport.height, g_projectionViewport.height);
    if (projection.hasMatrix) {
        for (size_t i = 0; i < std::size(projection.lens.m); ++i)
            projectionChanged = projectionChanged || changed(projection.lens.m[i], g_projectionLens.m[i]);
    } else {
        projectionChanged = projectionChanged ||
            changed(projection.nativeWidth, g_projectionNativeWidth) ||
            changed(projection.nativeHeight, g_projectionNativeHeight);
    }
    if (projectionChanged) g_previousTargets.clear();
    g_projectionViewport = projection.viewport;
    g_projectionLens = projection.lens;
    g_projectionUsedMatrix = projection.hasMatrix;
    g_projectionNativeWidth = projection.nativeWidth;
    g_projectionNativeHeight = projection.nativeHeight;
    g_projectionHistory = true;

    if (g_cfg.tracerEnabled) {
        if (allowMainThreadApis && g_status.playerEntity && g_status.battleCharacter) {
            ObserveTracers(projection, g_status.playerEntity, g_status.battleCharacter);
        }
    } else if (g_localTracerActor.seeded) {
        ResetTracerActors();
    }

    pose::Frame poseFrame{};
    if (allowMainThreadApis) {
        pose::BeginFrame(poseFrame);
    }

    identity::Context memberships{};
    bool membershipsRead = false;
    g_workTargets.clear();
    uint32_t renderedCount = 0;
    uint32_t skeletonCount = 0;

    const bool aimSessionActive = g_cfg.aimbotEnabled && !g_cfg.menuOpen &&
        (!g_cfg.aimRequireKey || rr::input::IsKeyDown(g_cfg.aimKey, g_cfg.protectedLaunch));
    if (!aimSessionActive && allowMainThreadApis) {
        g_lastAimEntityId = 0;
        g_targetSwitchUntil = 0.0;
    }

    bool previousTargetAlive = false;
    bool previousTargetDowned = false;

    std::array<AimCandidate, kMaxAimCandidates> aimCandidates{};
    size_t aimCandidateCount = 0;
    std::array<SilentCandidate, kMaxAimCandidates> silentCandidates{};
    size_t silentCandidateCount = 0;

    // Nearest living valid enemies for immediate switch when the locked target goes down.
    std::array<AimCandidate, 8> switchCandidates{};
    size_t switchCandidateCount = 0;

    std::array<uintptr_t, esp::kMaxTargets> seenSources{};
    size_t seenCount = 0;

    const esp::Point fovCenter = esp::ViewportCenter(projection.viewport, width, height);
    const float centerX = fovCenter.x;
    const float centerY = fovCenter.y;
    g_fovCenterX.store(centerX, std::memory_order_relaxed);
    g_fovCenterY.store(centerY, std::memory_order_relaxed);

    const float visualDistanceSq = g_cfg.espMaxDistance * g_cfg.espMaxDistance;
    const float aimRangeSq = std::isfinite(g_cfg.aimMaxDistance) && g_cfg.aimMaxDistance > 0.0f
        ? g_cfg.aimMaxDistance * g_cfg.aimMaxDistance : 0.0f;
    const float silentDistanceSq = std::isfinite(g_cfg.silentAimMaxDistance) && g_cfg.silentAimMaxDistance > 0.0f
        ? g_cfg.silentAimMaxDistance * g_cfg.silentAimMaxDistance : 0.0f;
    const float maxDistanceSq = (std::max)({
        g_cfg.espEnabled ? visualDistanceSq : 0.0f,
        g_cfg.aimbotEnabled ? aimRangeSq : 0.0f,
        g_cfg.silentAimEnabled ? silentDistanceSq : 0.0f
    });

    Vec3 traceForward{}, traceRight{}, traceUp{}, traceOrigin{};
    const bool needTrace = (g_cfg.aimbotEnabled && g_cfg.aimIgnoreBehindWalls) ||
        (g_cfg.silentAimEnabled && g_cfg.silentAimIgnoreBehindWalls);
    const bool haveTraceOrigin = !needTrace ||
        il2cpp::GetMainCameraBasis(traceForward, traceRight, traceUp, traceOrigin);
    // Wall visibility traces start at the shooter's eye, not the third-person
    // camera. The camera regularly sits behind or outside plot walls/glass, so
    // a camera-origin segment reported plot actors as obstructed.
    Vec3 shotTraceOrigin = traceOrigin;
    const bool haveShotTraceOrigin = haveTraceOrigin;
    if (needTrace && allowMainThreadApis && haveTraceOrigin &&
        std::isfinite(g_status.playerPos.x) && std::isfinite(g_status.playerPos.y) &&
        std::isfinite(g_status.playerPos.z)) {
        Vec3 estimatedOrigin{};
        if (silent_aim::TryEstimateShotOrigin(estimatedOrigin)) {
            shotTraceOrigin = estimatedOrigin;
        } else {
            float eye = 1.55f;
            if (g_status.battleCharacter && ReadCharacterIsCrouching(g_status.battleCharacter)) {
                eye = 1.08f;
            }
            shotTraceOrigin = {g_status.playerPos.x, g_status.playerPos.y + eye, g_status.playerPos.z};
        }
    }
    Vec3 silentTraceOrigin = shotTraceOrigin;
    const bool haveSilentTraceOrigin = haveShotTraceOrigin;
    acquisition.traceRequired = needTrace;
    acquisition.traceOriginAvailable = haveTraceOrigin;

    // Camera pose used only to validate final points. Reuses the trace sample
    // when one was taken; otherwise one main-thread sample, never off-thread.
    target_point::View cameraView{};
    if (needTrace) {
        if (allowMainThreadApis && haveTraceOrigin) cameraView = {traceOrigin, traceForward, true};
    } else if (allowMainThreadApis && (g_cfg.aimbotEnabled || g_cfg.silentAimEnabled)) {
        Vec3 viewForward{}, viewRight{}, viewUp{}, viewOrigin{};
        if (il2cpp::GetMainCameraBasis(viewForward, viewRight, viewUp, viewOrigin))
            cameraView = {viewOrigin, viewForward, true};
    }

    const float aimLeadSeconds = (std::min)(
        kMaxAimLeadSeconds,
        kPipelineLeadSeconds + (g_cfg.aimSmooth > 1.0f ? (g_cfg.aimSmooth - 1.0f) * 0.005f : 0.0f));
    const float strictFovPx = (std::max)(1.0f, g_cfg.aimFovPx);
    const float hysteresisFovPx = strictFovPx * kLockHysteresisScale;
    const float silentMaxScore = g_cfg.silentAimUseFov
        ? (g_cfg.silentAimFovPx * g_cfg.silentAimFovPx)
        : silentDistanceSq;

    for (const auto& candidate : g_candidates) {
        il2cpp::Il2CppClass* klass = nullptr;
        if (!il2cpp::SafeReadPtr(candidate.entity, reinterpret_cast<void**>(&klass)) ||
            (candidate.player ? klass != playerClass : klass != characterClass)) {
            ++acquisition.invalidModel;
            continue;
        }
        void* character = nullptr;
        if (!il2cpp::ReadInstancePointer(candidate.entity, RR_S("<ServerModel>k__BackingField"), &character) ||
            !character || character == g_status.battleCharacter) {
            ++acquisition.invalidModel;
            continue;
        }
        const uintptr_t sourceKey = reinterpret_cast<uintptr_t>(character);
        bool duplicate = false;
        for (size_t i = 0; i < seenCount; ++i) {
            if (seenSources[i] == sourceKey) { duplicate = true; break; }
        }
        if (duplicate) continue;
        if (seenCount < seenSources.size()) seenSources[seenCount++] = sourceKey;

        if (allowMainThreadApis) EnsureHideObjectsRefreshed(g_status.battleEntities);
        int32_t earlyEntityId = 0;
        const bool hasEarlyEntityId = allowMainThreadApis &&
            il2cpp::ReadInstanceField<int32_t>(character, RR_S("<Id>k__BackingField"), &earlyEntityId) &&
            earlyEntityId > 0;
        int32_t occupiedCabinetId = 0;
        Vec3 occupiedCabinetPos{};
        bool hasOccupiedCabinetPos = false;
        const bool inOccupiedCabinet = hasEarlyEntityId &&
            FindOccupiedHideObjectByOccupant(earlyEntityId, occupiedCabinetId, occupiedCabinetPos, hasOccupiedCabinetPos);
        int32_t prolongedCabinetId = 0;

        pose::Pose characterPose{};
        const bool hiddenActor = allowMainThreadApis &&
            (ReadCharacterHidden(candidate.entity, character, &prolongedCabinetId) || inOccupiedCabinet);
        const bool poseOk = !hiddenActor && allowMainThreadApis &&
            pose::Read(poseFrame, candidate.entity, candidate.player, character, characterPose, false);
        if (!poseOk || hiddenActor) {
            Vec3 serverRoot{};
            bool haveServerRoot = ReadCharacterPos(character, serverRoot);
            if (hiddenActor) {
                const bool serverInvalidOrOrigin = !haveServerRoot || !FiniteVec(serverRoot) ||
                    (serverRoot.x * serverRoot.x + serverRoot.y * serverRoot.y + serverRoot.z * serverRoot.z < 0.01f);
                Vec3 fallbackCabinetPos{};
                bool haveCabinetPos = false;
                if (hasOccupiedCabinetPos && FiniteVec(occupiedCabinetPos)) {
                    fallbackCabinetPos = occupiedCabinetPos;
                    haveCabinetPos = true;
                } else if (prolongedCabinetId > 0 &&
                           FindHideObjectPosByCabinetId(prolongedCabinetId, fallbackCabinetPos) &&
                           FiniteVec(fallbackCabinetPos)) {
                    haveCabinetPos = true;
                }
                if (haveCabinetPos) {
                    const float cdx = serverRoot.x - fallbackCabinetPos.x;
                    const float cdy = serverRoot.y - fallbackCabinetPos.y;
                    const float cdz = serverRoot.z - fallbackCabinetPos.z;
                    if (serverInvalidOrOrigin || (cdx * cdx + cdy * cdy + cdz * cdz > 16.0f)) {
                        serverRoot = fallbackCabinetPos;
                        haveServerRoot = true;
                    }
                }
            }
            if (haveServerRoot) {
                characterPose.root = serverRoot;
                if (hiddenActor) {
                    // View transform is moved/disabled while hidden in a hide
                    // object; use the server transform and anchor the box to the
                    // root instead of stale bone positions.
                    characterPose.validMask = 0;
                    characterPose.rendered = false;
                }
            } else if (!poseOk) {
                ++acquisition.noPosition;
                continue;
            }
        }
        const auto& root = characterPose.root;
        const float dx = root.x - g_status.playerPos.x;
        const float dy = root.y - g_status.playerPos.y;
        const float dz = root.z - g_status.playerPos.z;
        const float distanceSq = dx * dx + dy * dy + dz * dz;
        if (!std::isfinite(distanceSq) || distanceSq < 0.16f) {
            ++acquisition.invalidDistance;
            continue;
        }
        ++acquisition.positioned;
        const float distanceM = std::sqrt(distanceSq);
        if (acquisition.nearestDistanceM < 0.0f || distanceM < acquisition.nearestDistanceM)
            acquisition.nearestDistanceM = distanceM;
        if (g_cfg.aimbotEnabled && distanceSq > aimRangeSq) ++acquisition.outsideRange;
        if (distanceSq > maxDistanceSq) continue;

        esp::Point rootScreen{};
        const bool projectedRoot = WorldToScreen(projection, root, rootScreen.x, rootScreen.y);
        const bool visibleRoot = projectedRoot &&
            rootScreen.x >= -static_cast<float>(width) * 0.25f &&
            rootScreen.x <= static_cast<float>(width) * 1.25f &&
            rootScreen.y >= -static_cast<float>(height) * 0.5f &&
            rootScreen.y <= static_cast<float>(height) * 1.5f;
        if (!visibleRoot) ++acquisition.outsideView;

        const bool visualCandidate = visibleRoot &&
            ((g_cfg.espEnabled && distanceSq <= visualDistanceSq) ||
             (g_cfg.aimbotEnabled && distanceSq <= aimRangeSq));
        const bool aimCandidate = g_cfg.aimbotEnabled && distanceSq <= aimRangeSq;
        const bool silentCandidate = g_cfg.silentAimEnabled && distanceSq <= silentDistanceSq;
        if (!visualCandidate && !aimCandidate && !silentCandidate) continue;

        int32_t entityId = 0;
        if (!il2cpp::ReadInstanceField<int32_t>(character, RR_S("<Id>k__BackingField"), &entityId)) {
            ++acquisition.noMetadata;
            continue;
        }

        auto& metadata = MetadataFor(sourceKey, entityId);
        // PlayerEntityModel is instantiated ONLY for the local player; remote human players and bots use BattleCharacterEntityModel.
        const bool isLocalActor = candidate.player ||
            candidate.entity == g_status.playerEntity ||
            character == g_status.battleCharacter ||
            (g_status.playerEntityId != 0 && entityId == g_status.playerEntityId);
        if (now >= metadata.nextRefresh) {
            metadata.role = identity::ReadRole(character);
            metadata.dead = ReadCharacterIsDead(character, &metadata.knocked);
            metadata.crouching = ReadCharacterIsCrouching(character);
            if (g_cfg.espHealthBar || g_cfg.espHealthNumbers)
                ReadCharacterHealth(character, metadata.health, metadata.maxHealth);
            const bool isBot = !isLocalActor && IsEntityInBotSet(g_status.battleEntities, entityId);
            metadata.isPlayer = !isLocalActor && !isBot;
            if (metadata.isPlayer && g_cfg.espEnabled && g_cfg.espInventoryValue) {
                metadata.inventoryValue = ComputeRemoteInventoryValue(character);
            } else {
                metadata.inventoryValue = -1;
            }
            if (!membershipsRead) {
                memberships = identity::BuildContext();
                membershipsRead = true;
            }
            identity::Identity targetIdentity{};
            metadata.ally = identity::Read(memberships, candidate.entity, character, targetIdentity) &&
                            identity::AreAllies(memberships.local, targetIdentity);
            metadata.nextRefresh = now + esp::kMetadataInterval;
        } else if (aimCandidate || silentCandidate) {
            metadata.dead = ReadCharacterIsDead(character, &metadata.knocked);
        }

        if (allowMainThreadApis && aimSessionActive && g_lastAimEntityId != 0 && entityId == g_lastAimEntityId) {
            if (metadata.dead) previousTargetDowned = true;
            else previousTargetAlive = true;
        }

        if (g_cfg.aimbotEnabled && distanceSq <= aimRangeSq) {
            if (metadata.dead && g_cfg.aimIgnoreDead) ++acquisition.dead;
            else if (metadata.ally && g_cfg.aimTeamCheck) ++acquisition.teammate;
            else if (identity::IsCivilianRole(metadata.role) && g_cfg.aimIgnoreCivilians) ++acquisition.civilian;
        }

        const bool wantAim = aimCandidate &&
            !(metadata.dead && g_cfg.aimIgnoreDead) &&
            !(metadata.ally && g_cfg.aimTeamCheck) &&
            !(identity::IsCivilianRole(metadata.role) && g_cfg.aimIgnoreCivilians);
        // Hide dead characters only hides corpses, not downed/knocked actors.
        const bool reallyDead = metadata.dead && !metadata.knocked;
        const bool wantEsp = visualCandidate && g_cfg.espEnabled && distanceSq <= visualDistanceSq &&
            !(reallyDead && g_cfg.espHideDead) &&
            !(metadata.ally && g_cfg.espHideTeammates);
        const bool wantVisual = (visualCandidate && wantAim) || wantEsp;
        const bool wantSilent = silentCandidate &&
            !(metadata.dead && g_cfg.silentAimIgnoreDead) &&
            !(metadata.ally && g_cfg.silentAimTeamCheck) &&
            !(identity::IsCivilianRole(metadata.role) && g_cfg.silentAimIgnoreCivilians);
        if (!wantVisual && !wantAim && !wantSilent) continue;

        const bool needBones = !hiddenActor && allowMainThreadApis && (wantAim || wantSilent ||
            (wantVisual && (g_cfg.espSkeleton || g_cfg.espBoxes || g_cfg.aimbotEnabled || g_cfg.espHeadDot)));
        if (needBones) {
            pose::Pose detailedPose{};
            if (pose::Read(poseFrame, candidate.entity, candidate.player, character, detailedPose, true)) {
                characterPose = detailedPose;
            }
        }

        const double poseTime = NowSeconds();
        const float baseY = ComputeFeetBaseY(characterPose, metadata.crouching);
        if (allowMainThreadApis && (wantAim || wantSilent)) {
            UpdateTargetMotion(metadata, character, characterPose.root, now);
        }

        // Aim acquisition staging (deferred sorted visibility raycasts below).
        if (wantAim && allowMainThreadApis) {
            const auto aimPoints = ResolveAimPoints(characterPose, baseY, metadata.crouching, g_cfg.aimBone, true);
            if (aimPoints.count == 0) {
                if (g_cfg.aimBone == 0) ++acquisition.missingHead;
            } else {
                const Vec3 primaryWorld = aim_prediction::PredictPosition(
                    aimPoints.points[0], metadata.motion, aimLeadSeconds, kMaxAimLeadMeters,
                    g_cfg.aimPredictionStrength, g_cfg.aimPredictAcceleration);
                esp::Point aimScreen{};
                const bool projectedAim = WorldToScreen(projection, primaryWorld, aimScreen.x, aimScreen.y);
                const bool isLocked = aimSessionActive && g_lastAimEntityId != 0 && entityId == g_lastAimEntityId;

                if (projectedAim) {
                    const float aimDx = aimScreen.x - centerX;
                    const float aimDy = aimScreen.y - centerY;
                    const float fovDistPx = std::hypot(aimDx, aimDy);
                    if (acquisition.nearestFovPx < 0.0f || fovDistPx < acquisition.nearestFovPx)
                        acquisition.nearestFovPx = fovDistPx;

                    const bool inStrictFov = fovDistPx <= strictFovPx;
                    const bool inEffectiveFov = inStrictFov || (isLocked && fovDistPx <= hysteresisFovPx);
                    if (inStrictFov) ++acquisition.inFov;
                    else ++acquisition.outsideFov;

                    if (inEffectiveFov) {
                        float score = fovDistPx * (1.0f + distanceM * kDistanceScoreWeight);
                        if (isLocked) score *= kLockStickinessFactor;

                        AimCandidate item{};
                        item.entityId = entityId;
                        item.points = aimPoints;
                        item.motion = metadata.motion;
                        item.sampleTime = poseTime;
item.passId = passId;
                        item.primaryScreen = aimScreen;
                        item.distanceM = distanceM;
                        item.distanceSq = distanceSq;
                        item.fovDistPx = fovDistPx;
                        item.score = score;
                        item.isLocked = isLocked;
                        item.inStrictFov = inStrictFov;

                        if (aimCandidateCount < aimCandidates.size()) {
                            aimCandidates[aimCandidateCount++] = item;
                        } else {
                            auto worst = std::max_element(aimCandidates.begin(), aimCandidates.end(),
                                [](const AimCandidate& a, const AimCandidate& b) { return a.score < b.score; });
                            if (item.score < worst->score) *worst = item;
                        }
                    }
                } else {
                    ++acquisition.noAimPoint;
                }

                // Stage nearest living valid enemies for immediate switch on target down.
                if (aimSessionActive && (g_lastAimEntityId != 0 || now <= g_targetSwitchUntil) && !metadata.dead) {
                    AimCandidate sw{};
                    sw.entityId = entityId;
                    sw.points = aimPoints;
                    sw.motion = metadata.motion;
                    sw.sampleTime = poseTime;
sw.passId = passId;
                    sw.primaryScreen = projectedAim ? aimScreen : esp::Point{centerX, centerY};
                    sw.distanceM = distanceM;
                    sw.distanceSq = distanceSq;
                    sw.score = distanceSq;
                    if (switchCandidateCount < switchCandidates.size()) {
                        switchCandidates[switchCandidateCount++] = sw;
                    } else {
                        auto worst = std::max_element(switchCandidates.begin(), switchCandidates.end(),
                            [](const AimCandidate& a, const AimCandidate& b) { return a.distanceSq < b.distanceSq; });
                        if (sw.distanceSq < worst->distanceSq) *worst = sw;
                    }
                }
            }
        }

        // Silent aim staging (actual rig coordinates only, no height fabrication).
        if (wantSilent && allowMainThreadApis) {
            const auto silentPoints = ResolveAimPoints(characterPose, baseY, metadata.crouching, g_cfg.silentAimBone, false);
            if (silentPoints.count > 0) {
                const Vec3 leadPrimary = aim_prediction::PredictPosition(
                    silentPoints.points[0], metadata.motion, kSilentLeadSeconds, kMaxSilentLeadMeters,
                    g_cfg.silentAimPredictionStrength, g_cfg.aimPredictAcceleration);
                float score = distanceSq;
                bool accepted = true;
                if (g_cfg.silentAimUseFov) {
                    esp::Point screen{};
                    accepted = WorldToScreen(projection, leadPrimary, screen.x, screen.y);
                    const float sx = screen.x - centerX;
                    const float sy = screen.y - centerY;
                    score = sx * sx + sy * sy;
                }
                if (accepted && score <= silentMaxScore) {
                    SilentCandidate item{};
                    item.entityId = entityId;
                    item.points = silentPoints;
                    item.motion = metadata.motion;
                    item.sampleTime = poseTime;
item.passId = passId;
                    item.score = score;
                    if (silentCandidateCount < silentCandidates.size()) {
                        silentCandidates[silentCandidateCount++] = item;
                    } else {
                        auto worst = std::max_element(silentCandidates.begin(), silentCandidates.end(),
                            [](const SilentCandidate& a, const SilentCandidate& b) { return a.score < b.score; });
                        if (item.score < worst->score) *worst = item;
                    }
                }
            }
        }

        if (!wantVisual) continue;
        if (characterPose.rendered) ++renderedCount;
        if (g_cfg.espEnabled && allowMainThreadApis &&
            (g_cfg.espWeaponName || g_cfg.espWeaponIcon || g_cfg.espWeaponTier) && now >= metadata.nextWeaponRefresh) {
            metadata.weapon = weapon_esp::Read(candidate.entity, candidate.player, character);
            metadata.nextWeaponRefresh = now + esp::kMetadataInterval;
        }

        const float standingHeight = metadata.crouching ? 1.24f : 1.78f;
        Vec3 top{characterPose.root.x, baseY + standingHeight, characterPose.root.z};
        Vec3 head{characterPose.root.x, baseY + (metadata.crouching ? 1.06f : 1.56f), characterPose.root.z};
        if (HasJoint(characterPose, pose::Joint::Head)) {
            head = JointWorld(characterPose, pose::Joint::Head);
            top = head;
            top.y += 0.14f;
        }

        TargetSnapshot snapshot{};
        snapshot.weapon = metadata.weapon;
        snapshot.entityId = entityId;
        snapshot.renderAligned = renderAligned;
        snapshot.source = sourceKey;
        snapshot.root = characterPose.root;
        snapshot.role = metadata.role;
        snapshot.health = metadata.health;
        snapshot.maxHealth = metadata.maxHealth;
        snapshot.inventoryValue = (!metadata.isPlayer || isLocalActor) ? -1 : metadata.inventoryValue;
        snapshot.isPlayer = metadata.isPlayer && !isLocalActor;
        snapshot.isTeammate = metadata.ally;
        snapshot.isDead = metadata.dead && !metadata.knocked;
        snapshot.isCrouching = metadata.crouching;
        snapshot.isHidden = hiddenActor;
        snapshot.distanceM = distanceM;
        snapshot.footX = rootScreen.x;
        snapshot.footY = rootScreen.y;
        if (!WorldToScreen(projection, top, snapshot.headX, snapshot.headY)) continue;
        if (!WorldToScreen(projection, head, snapshot.aimX, snapshot.aimY)) continue;
        snapshot.boxTop = (std::min)(snapshot.headY, snapshot.footY);
        snapshot.boxBottom = (std::max)(snapshot.headY, snapshot.footY);
        const float estimatedWidth = (std::max)(18.0f, snapshot.boxBottom - snapshot.boxTop) * 0.54f;
        snapshot.boxLeft = snapshot.headX - estimatedWidth * 0.5f;
        snapshot.boxRight = snapshot.headX + estimatedWidth * 0.5f;

        float boneLeft = 0.0f, boneTop = 0.0f, boneRight = 0.0f, boneBottom = 0.0f;
        size_t projectedJointCount = 0;
        for (size_t j = 0; j < pose::kJointCount; ++j) {
            if (!(characterPose.validMask & (uint32_t{1} << j))) continue;
            auto& projected = snapshot.joints[j];
            if (!WorldToScreen(projection, characterPose.joints[j], projected.x, projected.y)) continue;
            snapshot.jointMask |= uint32_t{1} << j;
            if (projectedJointCount++ == 0) {
                boneLeft = boneRight = projected.x;
                boneTop = boneBottom = projected.y;
            } else {
                boneLeft = (std::min)(boneLeft, projected.x);
                boneRight = (std::max)(boneRight, projected.x);
                boneTop = (std::min)(boneTop, projected.y);
                boneBottom = (std::max)(boneBottom, projected.y);
            }
        }
        const bool boundsFromBones = projectedJointCount >= esp::kMinBoneBoxJoints &&
            (snapshot.jointMask & pose::Bit(pose::Joint::Head)) &&
            (snapshot.jointMask & (pose::Bit(pose::Joint::Pelvis) | pose::Bit(pose::Joint::Spine) |
                                   pose::Bit(pose::Joint::Chest))) &&
            (snapshot.jointMask & (pose::Bit(pose::Joint::LeftFoot) | pose::Bit(pose::Joint::RightFoot))) &&
            boneBottom - boneTop >= esp::kMinBoneBoxHeightPx;
        if (boundsFromBones) {
            snapshot.boxLeft = boneLeft - 3.0f;
            snapshot.boxRight = boneRight + 3.0f;
            snapshot.boxTop = boneTop - 5.0f;
            snapshot.boxBottom = boneBottom + 3.0f;
        }
        snapshot.sampleTime = now;
        if (projectedJointCount >= 2) ++skeletonCount;
        if (!renderAligned) {
            for (const auto& previous : g_previousTargets) {
                if (previous.source != sourceKey || previous.entityId != entityId) continue;
                const float moveX = characterPose.root.x - previous.root.x;
                const float moveY = characterPose.root.y - previous.root.y;
                const float moveZ = characterPose.root.z - previous.root.z;
                if (moveX * moveX + moveY * moveY + moveZ * moveZ <=
                    esp::kTeleportDistance * esp::kTeleportDistance) {
                    snapshot.sampleInterval = now - previous.sampleTime;
                    snapshot.velocity = esp::Velocity({previous.footX, previous.footY}, rootScreen,
                        snapshot.sampleInterval, width, height);
                }
                break;
            }
        }
        g_workTargets.push_back(snapshot);
    }

    if (allowMainThreadApis) {
        pose::EndFrame(poseFrame);
    }

    // Best-first visibility resolution for camera tracking and silent aim.
    bool haveAimTarget = false;
    auto aimFailure = aim_control::State::NoTarget;
    Vec3 bestWorld{};
    int32_t bestEntityId = 0;
    esp::Point bestScreen{};

    bool haveSilentTarget = false;
    Vec3 silentWorld{};
    int32_t silentEntityId = 0;

    const auto probeVisiblePoint = [&](const AimPointList& list, const aim_prediction::MotionState& motion,
                                       float leadSec, float maxLeadM, float strength, bool useAcceleration,
                                       int32_t entityId, bool requireWallCheck, const Vec3& rayOrigin, bool rayOriginValid,
                                       Vec3& outPoint, target_visibility::Result& outResult, size_t maxBones) -> bool {
        if (list.count == 0) {
            outResult = target_visibility::Result::Blocked;
            return false;
        }
        if (!requireWallCheck) {
            outPoint = aim_prediction::PredictPosition(list.points[0], motion, leadSec, maxLeadM, strength, useAcceleration);
            outResult = target_visibility::Result::Clear;
            return true;
        }
        if (!allowMainThreadApis || !rayOriginValid) {
            outResult = target_visibility::Result::Unavailable;
            return false;
        }
        bool anyUnavailable = false;
        const size_t limit = (std::min)(list.count, maxBones);
        for (size_t i = 0; i < limit; ++i) {
            const Vec3& raw = list.points[i];
            const Vec3 led = aim_prediction::PredictPosition(raw, motion, leadSec, maxLeadM, strength, useAcceleration);
            const auto visLed = target_visibility::Check(rayOrigin, led, entityId);
            if (visLed == target_visibility::Result::Clear) {
                outPoint = led;
                outResult = target_visibility::Result::Clear;
                return true;
            }
            if (visLed == target_visibility::Result::Unavailable) {
                anyUnavailable = true;
                break; // Physics scene unavailable: don't burn retries on fallback joints
            }
            // If velocity lead pushed the aim point into a corner/doorframe,
            // verify the unpredicted joint before falling back to secondary bones.
            const float ldx = led.x - raw.x, ldy = led.y - raw.y, ldz = led.z - raw.z;
            if (ldx * ldx + ldy * ldy + ldz * ldz > 0.0001f) {
                const auto visRaw = target_visibility::Check(rayOrigin, raw, entityId);
                if (visRaw == target_visibility::Result::Clear) {
                    outPoint = raw;
                    outResult = target_visibility::Result::Clear;
                    return true;
                }
                if (visRaw == target_visibility::Result::Unavailable) {
                    anyUnavailable = true;
                    break;
                }
            }
        }
        outResult = anyUnavailable ? target_visibility::Result::Unavailable
                                   : target_visibility::Result::Blocked;
        return false;
    };

    // Shared by camera aim, target switching and silent aim: whatever probe
    // resolved, the point is rechecked for finiteness, age and camera geometry
    // at the moment it would be handed to a consumer.
    const auto acceptPoint = [&](const Vec3& point, double sampleTime, uint64_t candidatePass,
                                 float maxDistance, bool requireInFront) {
        // A pose read during this synchronous pass is the freshest data the game
        // can give us; measuring its age after a long visibility loop falsely
        // rejected every point as stale on slow frames. Cross-pass samples keep
        // the real wall-clock age check.
        const double sampleAge = candidatePass == passId ? 0.0 : NowSeconds() - sampleTime;
        const auto reason = target_point::Validate(point, cameraView, sampleAge,
                                                   {maxDistance, requireInFront});
        if (reason == target_point::Reject::None) return true;
        ++acquisition.pointRejects;
        acquisition.lastPointReject = static_cast<uint8_t>(reason);
        return false;
    };

    if (allowMainThreadApis) {
        if (aimCandidateCount > 1) {
            // Sticky lock: an existing living target always outranks a closer
            // candidate; score only orders candidates that are not locked.
            std::sort(aimCandidates.begin(), aimCandidates.begin() + aimCandidateCount,
                [](const AimCandidate& a, const AimCandidate& b) {
                    if (a.isLocked != b.isLocked) return a.isLocked;
                    return a.score < b.score;
                });
        }
        const size_t aimProbeLimit = (!g_cfg.aimRequireKey || aimSessionActive)
            ? (std::min)(aimCandidateCount, size_t{5})
            : (std::min)(aimCandidateCount, size_t{1});
        for (size_t i = 0; i < aimProbeLimit; ++i) {
            const auto& cand = aimCandidates[i];
            Vec3 chosenWorld{};
            target_visibility::Result vis = target_visibility::Result::Clear;
            const size_t boneLimit = (!g_cfg.aimRequireKey || aimSessionActive)
                ? ((cand.isLocked || i == 0) ? cand.points.count : size_t{2})
                : size_t{1};
            if (probeVisiblePoint(cand.points, cand.motion, aimLeadSeconds, kMaxAimLeadMeters,
                                  g_cfg.aimPredictionStrength, g_cfg.aimPredictAcceleration,
                                  cand.entityId, g_cfg.aimIgnoreBehindWalls, shotTraceOrigin, haveShotTraceOrigin,
                                  chosenWorld, vis, boneLimit)) {
                if (!acceptPoint(chosenWorld, cand.sampleTime, cand.passId, g_cfg.aimMaxDistance, true)) continue;
                esp::Point chosenScreen = cand.primaryScreen;
                if (!WorldToScreen(projection, chosenWorld, chosenScreen.x, chosenScreen.y)) {
                    chosenScreen = cand.primaryScreen;
                }
                haveAimTarget = true;
                bestWorld = chosenWorld;
                bestEntityId = cand.entityId;
                bestScreen = chosenScreen;
                break;
            }
            if (vis == target_visibility::Result::Unavailable) {
                ++acquisition.visibilityUnavailable;
                aimFailure = aim_control::State::VisibilityUnavailable;
            } else {
                ++acquisition.visibilityBlocked;
                if (aimFailure != aim_control::State::VisibilityUnavailable)
                    aimFailure = aim_control::State::Obstructed;
            }
        }

        // Immediate auto-switch only when the locked target was observed this
        // pass and is actually downed or dead. A locked target that merely went
        // unobserved for a pass (occluded, hidden, out of range) must not trigger
        // a forced switch to the nearest other actor.
        if (aimSessionActive && g_lastAimEntityId != 0 && previousTargetDowned) {
            g_targetSwitchUntil = now + kTargetSwitchWindowSeconds;
        }
        const bool switchingAfterDown = aimSessionActive && now <= g_targetSwitchUntil;
        if (switchingAfterDown && switchCandidateCount > 0 &&
            (previousTargetDowned || !haveAimTarget)) {
            if (switchCandidateCount > 1) {
                std::sort(switchCandidates.begin(), switchCandidates.begin() + switchCandidateCount,
                    [](const AimCandidate& a, const AimCandidate& b) { return a.distanceSq < b.distanceSq; });
            }
            for (size_t i = 0; i < switchCandidateCount; ++i) {
                const auto& sw = switchCandidates[i];
                Vec3 chosenWorld{};
                target_visibility::Result vis = target_visibility::Result::Clear;
                if (probeVisiblePoint(sw.points, sw.motion, aimLeadSeconds, kMaxAimLeadMeters,
                                      g_cfg.aimPredictionStrength, g_cfg.aimPredictAcceleration,
                                      sw.entityId, g_cfg.aimIgnoreBehindWalls, shotTraceOrigin, haveShotTraceOrigin,
                                      chosenWorld, vis, size_t{2})) {
                    if (!acceptPoint(chosenWorld, sw.sampleTime, sw.passId, g_cfg.aimMaxDistance, true)) continue;
                    esp::Point chosenScreen = sw.primaryScreen;
                    WorldToScreen(projection, chosenWorld, chosenScreen.x, chosenScreen.y);
                    haveAimTarget = true;
                    bestWorld = chosenWorld;
                    bestEntityId = sw.entityId;
                    bestScreen = chosenScreen;
                    g_lastAimEntityId = bestEntityId;
                    break;
                }
            }
        } else if (haveAimTarget) {
            if (aimSessionActive) g_lastAimEntityId = bestEntityId;
            if (!previousTargetDowned && previousTargetAlive) g_targetSwitchUntil = 0.0;
        } else if (!switchingAfterDown) {
            g_lastAimEntityId = 0;
        }

        // Silent aim best-first resolution.
        if (silentCandidateCount > 1) {
            std::sort(silentCandidates.begin(), silentCandidates.begin() + silentCandidateCount,
                [](const SilentCandidate& a, const SilentCandidate& b) { return a.score < b.score; });
        }
        const size_t silentProbeLimit = (std::min)(silentCandidateCount, size_t{4});
        for (size_t i = 0; i < silentProbeLimit; ++i) {
            const auto& sc = silentCandidates[i];
            Vec3 chosenWorld{};
            target_visibility::Result vis = target_visibility::Result::Clear;
            const size_t boneLimit = (i == 0) ? sc.points.count : size_t{2};
            if (probeVisiblePoint(sc.points, sc.motion, kSilentLeadSeconds, kMaxSilentLeadMeters,
                                  g_cfg.silentAimPredictionStrength, g_cfg.aimPredictAcceleration,
                                  sc.entityId, g_cfg.silentAimIgnoreBehindWalls, silentTraceOrigin,
                                  haveSilentTraceOrigin, chosenWorld, vis, boneLimit)) {
                if (!acceptPoint(chosenWorld, sc.sampleTime, sc.passId, g_cfg.silentAimMaxDistance, g_cfg.silentAimUseFov)) continue;
                haveSilentTarget = true;
                silentWorld = chosenWorld;
                silentEntityId = sc.entityId;
                break;
            }
        }
    }

    acquisition.selected = haveAimTarget ? 1u : 0u;
    if (!haveAimTarget && aimFailure == aim_control::State::NoTarget) {
        if (acquisition.outsideFov) aimFailure = aim_control::State::OutsideFov;
        else if (acquisition.noAimPoint || acquisition.pointRejects) aimFailure = aim_control::State::ProjectionUnavailable;
        else if (acquisition.missingHead) aimFailure = aim_control::State::HeadUnavailable;
        else if (acquisition.teammate) aimFailure = aim_control::State::TeamFiltered;
        else if (acquisition.civilian) aimFailure = aim_control::State::CivilianFiltered;
        else if (acquisition.dead) aimFailure = aim_control::State::DeadFiltered;
        else if (acquisition.outsideRange) aimFailure = aim_control::State::OutOfRange;
    }

    // Any pose-legal pass owns aim scheduling. OnMainThreadTick skips collection
    // whenever OnCameraRender is actively firing on the main thread, so only one
    // pass runs per frame in both direct and protected sessions.
    if (allowMainThreadApis) {
        if (g_cfg.aimbotEnabled && haveAimTarget) {
            aim_control::Schedule(bestWorld, bestScreen.x - centerX, bestScreen.y - centerY, bestEntityId,
                                  (needTrace && haveShotTraceOrigin) ? &shotTraceOrigin : nullptr);
        } else {
            aim_control::Clear(g_cfg.aimbotEnabled ? aimFailure : aim_control::State::Disabled);
        }
        if (haveSilentTarget) silent_aim::Schedule(silentWorld, silentEntityId);
        else silent_aim::Clear();
    }

    if (allowMainThreadApis) {
        if (g_cfg.espEnabled) {
            EnsureHideObjectsRefreshed(g_status.battleEntities);
            for (const auto& cab : g_hideObjects) {
                if (g_workTargets.size() >= esp::kMaxTargets) break;
                if (cab.occupantId <= 0 || cab.occupantId == g_status.playerEntityId ||
                    !cab.hasPosition || !FiniteVec(cab.position)) {
                    continue;
                }
                bool alreadyEmitted = false;
                for (const auto& existing : g_workTargets) {
                    if (existing.entityId == cab.occupantId) { alreadyEmitted = true; break; }
                }
                if (alreadyEmitted) continue;

                const float dx = cab.position.x - g_status.playerPos.x;
                const float dy = cab.position.y - g_status.playerPos.y;
                const float dz = cab.position.z - g_status.playerPos.z;
                const float distanceSq = dx * dx + dy * dy + dz * dz;
                if (!std::isfinite(distanceSq) || distanceSq < 0.16f ||
                    distanceSq > visualDistanceSq || distanceSq > maxDistanceSq) {
                    continue;
                }

                esp::Point rootScreen{};
                if (!WorldToScreen(projection, cab.position, rootScreen.x, rootScreen.y) ||
                    rootScreen.x < -static_cast<float>(width) * 0.25f ||
                    rootScreen.x > static_cast<float>(width) * 1.25f ||
                    rootScreen.y < -static_cast<float>(height) * 0.5f ||
                    rootScreen.y > static_cast<float>(height) * 1.5f) {
                    continue;
                }

                const Vec3 top{cab.position.x, cab.position.y + 1.55f, cab.position.z};
                const Vec3 aim{cab.position.x, cab.position.y + 1.15f, cab.position.z};
                TargetSnapshot snapshot{};
                snapshot.entityId = cab.occupantId;
                snapshot.renderAligned = renderAligned;
                snapshot.source = static_cast<uintptr_t>(cab.cabinetId);
                snapshot.root = cab.position;
                snapshot.isHidden = true;
                snapshot.distanceM = std::sqrt(distanceSq);
                snapshot.footX = rootScreen.x;
                snapshot.footY = rootScreen.y;
                if (!WorldToScreen(projection, top, snapshot.headX, snapshot.headY)) continue;
                if (!WorldToScreen(projection, aim, snapshot.aimX, snapshot.aimY)) continue;
                snapshot.boxTop = (std::min)(snapshot.headY, snapshot.footY);
                snapshot.boxBottom = (std::max)(snapshot.headY, snapshot.footY);
                const float estimatedWidth = (std::max)(18.0f, snapshot.boxBottom - snapshot.boxTop) * 0.54f;
                snapshot.boxLeft = snapshot.headX - estimatedWidth * 0.5f;
                snapshot.boxRight = snapshot.headX + estimatedWidth * 0.5f;
                snapshot.sampleTime = now;
                g_workTargets.push_back(snapshot);
            }
        }
        ResetHideObjectsPass();
    }

    g_status.espEntityCount = static_cast<int>(g_workTargets.size());
    g_status.espRenderedCount.store(renderedCount);
    g_status.espSkeletonCount.store(skeletonCount);
    g_status.espCameraSynchronized.store(renderAligned);
    if (!renderAligned) g_previousTargets.assign(g_workTargets.begin(), g_workTargets.end());
    {
        std::lock_guard<std::mutex> lock(g_snapMutex);
        acquisition.generation = g_acquisition.generation + 1;
        g_acquisition = acquisition;
        g_renderTargets.swap(g_workTargets);
        g_snapshotWidth = width;
        g_snapshotHeight = height;
        ++g_snapshotGeneration;
    }
}

void OnMainThreadTick() {
    SyncProtectedHooks();
    weapon::OnMainThreadTick();
    UpdateCameraFov();
    if (!il2cpp::g_api.initialized || !g_status.hasLocalPlayer ||
        !g_status.battleEntities || !g_status.mainCamera ||
        (!g_cfg.aimbotEnabled && !g_cfg.espEnabled && !g_cfg.silentAimEnabled &&
         !g_cfg.tracerEnabled)) {
        ClearTargets(AcquisitionState());
        return;
    }
    // Defer collection to BeginCameraRendering whenever it is actively firing on
    // the main thread (fresher render-aligned poses and camera matrices, zero
    // redundant double-collection). Fall back automatically if SRP pauses.
    if (!frame_sync::IsActive() ||
        NowSeconds() - g_lastMainCameraCapture > esp::kCameraCallbackTimeout) {
        CollectTargets(false);
    }
    aim_control::ApplyPendingOnMainThread();
}

void OnCameraRender(void* camera) {
    if (g_unloadRequested.load() || !camera || camera != g_status.mainCamera) return;
    const DWORD mainTid = g_status.mainThreadId.load(std::memory_order_acquire);
    const bool onMainThread = !g_cfg.protectedLaunch || (mainTid != 0 && mainTid == GetCurrentThreadId());
    if (onMainThread) {
        g_lastMainCameraCapture = NowSeconds();
    }
    if (g_cfg.customFovEnabled || g_fovOverridden) UpdateCameraFov();
    CollectTargets(true);
}

void ShutdownOnMainThread() {
    {
        std::lock_guard<std::mutex> lock(g_fovMutex);
        if (g_fovOverridden && g_fovCamera && il2cpp::UnityObjectAlive(g_fovCamera)) {
            il2cpp::ResetCameraProjectionMatrix(g_fovCamera);
            il2cpp::SetCameraFov(g_fovCamera, g_originalFov);
        }
        g_fovOverridden = false;
        g_fovCamera = nullptr;
    }
    if (g_cfg.protectedLaunch) {
        UnhookProtectedFeatures();
    }
    aim_control::ShutdownOnMainThread();
    silent_aim::ShutdownOnMainThread();
    weapon_esp::Shutdown();
    ResetTracerState();
    ResetTracerActors();
    ClearTargets(aim_control::State::Disabled);
}

void RenderOverlay() {
    const int w = renderer::GetScreenWidth();
    const int h = renderer::GetScreenHeight();
    const float publishedX = g_fovCenterX.load(std::memory_order_relaxed);
    const float publishedY = g_fovCenterY.load(std::memory_order_relaxed);
    const float cx = publishedX > 0.0f ? publishedX : static_cast<float>(w) * 0.5f;
    const float cy = publishedY > 0.0f ? publishedY : static_cast<float>(h) * 0.5f;

    if (g_cfg.silentAimEnabled && g_cfg.silentAimUseFov && g_cfg.silentAimShowFov)
        renderer::DrawCircleOutline(cx, cy, g_cfg.silentAimFovPx, 1.0f, appearance::Accent(120), 64);

    if (g_cfg.aimbotEnabled && g_cfg.aimShowFov) {
        const uint32_t fovCol = g_status.aimLocked
            ? renderer::PackColor(52, 211, 153, 210)
            : renderer::PackColor(56, 189, 248, 135);
        renderer::DrawCircleOutline(cx, cy, g_cfg.aimFovPx, 1.35f, fovCol, 56);
    }

    if (g_cfg.drawCrosshair && !g_cfg.menuOpen) {
        const uint32_t chCol = g_status.aimLocked
            ? renderer::PackColor(250, 204, 21, 240)
            : renderer::PackColor(45, 212, 191, 230);
        renderer::DrawLine(cx - 8.0f, cy, cx - 3.0f, cy, 1.5f, chCol);
        renderer::DrawLine(cx + 3.0f, cy, cx + 8.0f, cy, 1.5f, chCol);
        renderer::DrawLine(cx, cy - 8.0f, cx, cy - 3.0f, 1.5f, chCol);
        renderer::DrawLine(cx, cy + 3.0f, cx, cy + 8.0f, 1.5f, chCol);
        renderer::DrawCircleFilled(cx, cy, 1.6f, renderer::PackColor(255, 255, 255, 245), 10);
    }

    DrawLiveTracers();

    if (!g_cfg.espEnabled) return;

    static std::vector<TargetSnapshot> targets;
    static uint64_t generation = UINT64_MAX;
    int snapshotWidth = 0;
    int snapshotHeight = 0;
    {
        std::lock_guard<std::mutex> lock(g_snapMutex);
        if (generation != g_snapshotGeneration) {
            // Zero-copy publish: CollectTargets swaps fresh data into
            // g_renderTargets; hand that buffer over and give it our old one.
            targets.swap(g_renderTargets);
            generation = g_snapshotGeneration;
        }
        snapshotWidth = g_snapshotWidth;
        snapshotHeight = g_snapshotHeight;
    }
    if (snapshotWidth != w || snapshotHeight != h) return;

    const double now = NowSeconds();
    static std::array<esp_visuals::Character, esp::kMaxTargets> visuals;
    size_t visualCount = 0;
    for (const auto& target : targets) {
        if (visualCount == visuals.size()) break;
        if (now - target.sampleTime > esp::kStaleFrameSeconds) continue;
        if (target.isDead && g_cfg.espHideDead) continue;
        if (target.isTeammate && g_cfg.espHideTeammates) continue;
        const auto offset = esp::PredictionOffset(
            target.velocity, now - target.sampleTime, target.sampleInterval,
            g_cfg.espSmooth && !target.renderAligned);
        auto& visual = visuals[visualCount++];
        visual = {};
        visual.entityId = target.entityId;
        visual.role = target.role;
        visual.health = target.health;
        visual.maxHealth = target.maxHealth;
        visual.inventoryValue = target.isPlayer ? target.inventoryValue : -1;
        visual.isPlayer = target.isPlayer;
        visual.isTeammate = target.isTeammate;
        visual.isDead = target.isDead;
        visual.isHidden = target.isHidden;
        visual.distanceM = target.distanceM;
        visual.footX = target.footX + offset.x;
        visual.footY = target.footY + offset.y;
        visual.headX = target.aimX + offset.x;
        visual.headY = target.aimY + offset.y;
        visual.boxLeft = target.boxLeft + offset.x;
        visual.boxTop = target.boxTop + offset.y;
        visual.boxRight = target.boxRight + offset.x;
        visual.boxBottom = target.boxBottom + offset.y;
        visual.jointMask = target.jointMask;
        for (size_t joint = 0; joint < visual.joints.size(); ++joint)
            visual.joints[joint] = {target.joints[joint].x + offset.x, target.joints[joint].y + offset.y};
        visual.weapon = target.weapon;
    }
    esp_visuals::DrawFrame(std::span<const esp_visuals::Character>(visuals.data(), visualCount), w, h);
}

AcquisitionDiagnostics GetAcquisitionDiagnostics() {
    std::lock_guard<std::mutex> lock(g_snapMutex);
    return g_acquisition;
}

} // namespace rr::aimbot
