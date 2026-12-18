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
#include "silent_aim.h"
#include "weapon_esp.h"
#include "appearance.h"
#include "esp_visuals.h"
#include "target_visibility.h"
#include <windows.h>
#include <vector>
#include <mutex>
#include <cmath>
#include <cstdio>
#include <algorithm>
#include <cstdint>
#include <array>
#include <cstring>
#include <utility>

namespace rr::aimbot {

namespace {

using fnUpdaterUpdate = void (*)(void*, const void*);
fnUpdaterUpdate oSpriteRecoilUpdate = nullptr;
fnUpdaterUpdate oOpticsRecoilUpdate = nullptr;
fnUpdaterUpdate oCamShotAnimUpdate = nullptr;
fnUpdaterUpdate oFakeSpreadUpdate = nullptr;

struct TargetSnapshot {
    int32_t entityId = 0;
    int32_t role = -1;
    int32_t health = -1;
    int32_t maxHealth = -1;
    bool isPlayer = false;
    bool isTeammate = false;
    bool isDead = false;
    bool isCrouching = false;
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

std::mutex g_snapMutex;
std::vector<TargetSnapshot> g_renderTargets;
std::vector<TargetSnapshot> g_workTargets;
std::vector<TargetSnapshot> g_previousTargets;
AcquisitionDiagnostics g_acquisition{};
struct Candidate { void* entity = nullptr; bool player = false; };
struct Metadata {
    uintptr_t source = 0;
    int32_t entityId = 0;
    double nextRefresh = 0.0;
    int role = -1;
    int health = -1;
    int maxHealth = -1;
    bool dead = false;
    bool crouching = false;
    bool ally = false;
    weapon_esp::Snapshot weapon{};
    double nextWeaponRefresh = 0.0;
};
std::vector<Candidate> g_candidates;
std::vector<Metadata> g_metadata;
void* g_candidateEntries = nullptr;
void* g_candidateWorld = nullptr;
int32_t g_candidateCount = 0;
uint32_t g_candidateCapacity = 0;
double g_nextDiscovery = 0.0;
int g_snapshotWidth = 0;
int g_snapshotHeight = 0;
uint64_t g_snapshotGeneration = 0;
void* g_projectionCamera = nullptr;
esp::Viewport g_projectionViewport{};
esp::Matrix g_projectionLens{};
bool g_projectionHistory = false;
bool g_projectionUsedMatrix = false;
float g_projectionNativeWidth = 0.0f;
float g_projectionNativeHeight = 0.0f;
void* g_fovCamera = nullptr;
float g_originalFov = 0.0f;
bool g_fovOverridden = false;
double g_lastCameraCapture = 0.0;

aim_control::State AcquisitionState() {
    using State = aim_control::State;
    if (!g_cfg.aimbotEnabled || g_unloadRequested.load()) return State::Disabled;
    if (!il2cpp::g_api.initialized || !g_status.hasLocalPlayer) return State::WaitingPlayer;
    if (!g_status.battleEntities) return State::EntitiesUnavailable;
    if (!g_status.mainCamera) return State::WaitingCamera;
    return State::NoTarget;
}

void ClearTargets(aim_control::State reason) {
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
    g_candidateEntries = nullptr;
    g_candidateWorld = nullptr;
    g_projectionCamera = nullptr;
    g_projectionHistory = false;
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
    for (auto& value : g_metadata)
        if (value.source == source && value.entityId == entityId) return value;
    if (g_metadata.size() < esp::kMaxTargets) {
        g_metadata.push_back({});
        g_metadata.back().source = source;
        g_metadata.back().entityId = entityId;
        return g_metadata.back();
    }
    auto oldest = std::min_element(g_metadata.begin(), g_metadata.end(),
        [](const Metadata& a, const Metadata& b) { return a.nextRefresh < b.nextRefresh; });
    *oldest = {};
    oldest->source = source;
    oldest->entityId = entityId;
    return *oldest;
}

const il2cpp::MethodInfo* FindObjectMethod(void* obj, const char* name, int args) {
    il2cpp::Il2CppClass* cls = nullptr;
    if (!il2cpp::SafeReadPtr(obj, reinterpret_cast<void**>(&cls)) || !cls) return nullptr;
    struct CachedMethod {
        il2cpp::Il2CppClass* klass = nullptr;
        const char* name = nullptr;
        int args = 0;
        const il2cpp::MethodInfo* method = nullptr;
        ULONGLONG nextRetry = 0;
    };
    static std::array<CachedMethod, 192> cache{};
    static size_t used = 0;
    const ULONGLONG now = GetTickCount64();
    for (size_t i = 0; i < used; ++i) {
        auto& item = cache[i];
        if (item.klass == cls && item.args == args && std::strcmp(item.name, name) == 0) {
            if (item.method || now < item.nextRetry) return item.method;
            item.method = il2cpp::FindMethod(cls, name, args);
            item.nextRetry = now + 250;
            return item.method;
        }
    }
    const auto* method = il2cpp::FindMethod(cls, name, args);
    if (used < cache.size()) cache[used++] = {cls, name, args, method, now + 250};
    return method;
}

void UpdateCameraFov() {
    if (g_fovCamera != g_status.mainCamera) {
        g_fovCamera = g_status.mainCamera;
        g_fovOverridden = false;
    }
    if (!g_fovCamera || !il2cpp::g_api.initialized) return;
    if (g_cfg.customFovEnabled) {
        if (!g_fovOverridden && !il2cpp::GetMainCameraFov(g_originalFov)) return;
        if (il2cpp::SetMainCameraFov(g_cfg.customFov)) g_fovOverridden = true;
    } else if (g_fovOverridden && il2cpp::SetMainCameraFov(g_originalFov)) {
        g_fovOverridden = false;
    }
}

void Hook_SpriteRecoilUpdate(void* thisPtr, const void* method) {
    if (g_cfg.noRecoil && thisPtr) {
        struct Vec2 { float x, y; } zero{ 0.0f, 0.0f };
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
    if (g_cfg.noRecoil) return;
    if (oOpticsRecoilUpdate) oOpticsRecoilUpdate(thisPtr, method);
}

void Hook_CamShotAnimUpdate(void* thisPtr, const void* method) {
    if (g_cfg.noRecoil) return;
    if (oCamShotAnimUpdate) oCamShotAnimUpdate(thisPtr, method);
}

void Hook_FakeSpreadUpdate(void* thisPtr, const void* method) {
    if (g_cfg.noSpread && thisPtr) {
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

    const il2cpp::MethodInfo* m = FindObjectMethod(obj, "get_Value", 0);
    void* fn = m ? il2cpp::GetMethodPointer(m) : nullptr;
    if (!fn) {
        il2cpp::GetInterfaceMethodSlot(obj, "IPrimitiveModel", 0, &fn, &m);
    }
    if (!fn) return false;

    using fnGetter = T (*)(void*, const void*);
    __try {
        outVal = reinterpret_cast<fnGetter>(fn)(obj, m);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

bool ReadCharacterIsDead(void* battleChar) {
    void* isDeadObj = nullptr;
    if (il2cpp::ReadInstancePointer(battleChar, "<IsDead>k__BackingField", &isDeadObj) && isDeadObj) {
        bool dead = false;
        if (TryInvokePrimitiveGetter<bool>(isDeadObj, dead)) return dead;
    }
    void* privModel = nullptr;
    if (il2cpp::ReadInstancePointer(battleChar, "<PrivateModel>k__BackingField", &privModel) && privModel) {
        void* healthModel = nullptr;
        if (il2cpp::ReadInstancePointer(privModel, "<Health>k__BackingField", &healthModel) && healthModel) {
            using fnIsDead = bool (*)(void*, const void*);
            const auto* method = FindObjectMethod(healthModel, "get_IsDead", 0);
            auto pIsDead = reinterpret_cast<fnIsDead>(il2cpp::GetMethodPointer(method));
            if (!pIsDead) return false;
            __try {
                return pIsDead(healthModel, method);
            } __except (EXCEPTION_EXECUTE_HANDLER) {}
        }
    }
    return false;
}

void ReadCharacterHealth(void* battleChar, int32_t& outHealth, int32_t& outMaxHealth) {
    outHealth = -1;
    outMaxHealth = -1;
    void* privModel = nullptr;
    if (!il2cpp::ReadInstancePointer(battleChar, "<PrivateModel>k__BackingField", &privModel) || !privModel)
        return;
    void* healthModel = nullptr;
    if (!il2cpp::ReadInstancePointer(privModel, "<Health>k__BackingField", &healthModel) || !healthModel || !il2cpp::g_api.base)
        return;
    using fnGetInt = int32_t (*)(void*, const void*);
    const auto* amount = FindObjectMethod(healthModel, "get_Amount", 0);
    const auto* maximum = FindObjectMethod(healthModel, "get_MaxAmount", 0);
    auto pAmt = reinterpret_cast<fnGetInt>(il2cpp::GetMethodPointer(amount));
    auto pMax = reinterpret_cast<fnGetInt>(il2cpp::GetMethodPointer(maximum));
    if (!pAmt || !pMax) return;
    __try {
        outHealth = pAmt(healthModel, amount);
        outMaxHealth = pMax(healthModel, maximum);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        outHealth = -1;
        outMaxHealth = -1;
    }
}

bool ReadCharacterIsCrouching(void* battleChar) {
    void* crouchObj = nullptr;
    if (!il2cpp::ReadInstancePointer(battleChar, "<CrouchModel>k__BackingField", &crouchObj) || !crouchObj)
        return false;
    using fnGetBool = bool (*)(void*, const void*);
    const auto* method = FindObjectMethod(crouchObj, "get_IsCrouching", 0);
    auto pFn = reinterpret_cast<fnGetBool>(il2cpp::GetMethodPointer(method));
    if (!pFn) return false;
    __try {
        return pFn(crouchObj, method);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

bool ReadCharacterPos(void* battleChar, Vec3& outPos) {
    void* tr = nullptr;
    if (!il2cpp::ReadInstancePointer(battleChar, "<Transform>k__BackingField", &tr) || !tr)
        return false;
    return il2cpp::ReadTransformPos(tr, outPos);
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
    const auto* viewMethod = FindObjectMethod(camera, "get_worldToCameraMatrix", 0);
    auto* view = il2cpp::GetMethodPointer(viewMethod);
    const auto* projectionMethod = FindObjectMethod(camera,
        renderAligned ? "get_projectionMatrix" : "get_nonJitteredProjectionMatrix", 0);
    if (!il2cpp::GetMethodPointer(projectionMethod)) projectionMethod = FindObjectMethod(camera,
        renderAligned ? "get_nonJitteredProjectionMatrix" : "get_projectionMatrix", 0);
    auto* projection = il2cpp::GetMethodPointer(projectionMethod);
    const auto* rectMethod = FindObjectMethod(camera, "get_rect", 0);
    if (void* rect = il2cpp::GetMethodPointer(rectMethod)) {
        using GetRect = esp::Viewport (*)(void*, const void*);
        __try { result.viewport = reinterpret_cast<GetRect>(rect)(camera, rectMethod); }
        __except (EXCEPTION_EXECUTE_HANDLER) { result.viewport = {}; }
    }
    if (!std::isfinite(result.viewport.x) || !std::isfinite(result.viewport.y) ||
        !std::isfinite(result.viewport.width) || !std::isfinite(result.viewport.height) ||
        result.viewport.width <= 0.0f || result.viewport.height <= 0.0f) result.viewport = {};
    if (view && projection) {
        using GetMatrix = esp::Matrix (*)(void*, const void*);
        __try {
            const auto viewMatrix = reinterpret_cast<GetMatrix>(view)(camera, viewMethod);
            const auto projectionMatrix = reinterpret_cast<GetMatrix>(projection)(camera, projectionMethod);
            result.lens = projectionMatrix;
            result.viewProjection = esp::Multiply(projectionMatrix, viewMatrix);
            result.hasMatrix = esp::Finite(result.viewProjection);
        } __except (EXCEPTION_EXECUTE_HANDLER) { result.hasMatrix = false; }
    }
    if (!result.hasMatrix) {
        result.nativeMethod = FindObjectMethod(camera, "WorldToViewportPoint", 1);
        result.nativeViewport = il2cpp::GetMethodPointer(result.nativeMethod) != nullptr;
        if (!result.nativeViewport) result.nativeMethod = FindObjectMethod(camera, "WorldToScreenPoint", 1);
        result.native = reinterpret_cast<CameraProjection::NativeProject>(il2cpp::GetMethodPointer(result.nativeMethod));
        using GetInt = int (*)(void*, const void*);
        const auto* widthMethod = FindObjectMethod(camera, "get_pixelWidth", 0);
        const auto* heightMethod = FindObjectMethod(camera, "get_pixelHeight", 0);
        auto getWidth = reinterpret_cast<GetInt>(il2cpp::GetMethodPointer(widthMethod));
        auto getHeight = reinterpret_cast<GetInt>(il2cpp::GetMethodPointer(heightMethod));
        __try {
            if (getWidth) result.nativeWidth = static_cast<float>(getWidth(camera, widthMethod)) / result.viewport.width;
            if (getHeight) result.nativeHeight = static_cast<float>(getHeight(camera, heightMethod)) / result.viewport.height;
        } __except (EXCEPTION_EXECUTE_HANDLER) {}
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
        __try { result = camera.native(camera.camera, world, camera.nativeMethod); }
        __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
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

bool HookUpdaterClass(il2cpp::Il2CppClass* iUpdater, const char* ns, const char* clsName, uintptr_t fallbackRva, void* hookFn, void** origPtr) {
    auto* cls = il2cpp::FindClass("Battle.dll", ns, clsName);
    bool hooked = false;
    if (cls) {
        const auto* mUpd = il2cpp::FindMethod(cls, "Update", 0);
        if (mUpd && il2cpp::SetMethodPointer(mUpd, hookFn, origPtr)) {
            hooked = true;
        }
        if (iUpdater && il2cpp::PatchClassInterfaceSlot(cls, iUpdater, 0, hookFn, origPtr, mUpd)) {
            hooked = true;
        }
    }
    if (!hooked && fallbackRva && il2cpp::g_api.base && g_cfg.allowInlineFallbacks && !g_cfg.preferDataHooksOnly) {
        hooked = hooks::InstallInlineHook(il2cpp::g_api.base + fallbackRva, hookFn, origPtr);
    }
    return hooked;
}

} // namespace

bool Initialize() {
    uintptr_t gaBase = il2cpp::g_api.base;
    if (!gaBase) return false;

    auto* iUpdater = il2cpp::FindClassAnyImage("Core.Updater", "IUpdater");

    bool okRecoil = HookUpdaterClass(
        iUpdater, "Game.Battle.Entities.Player.Recoil", "SpriteRecoilModelUpdater",
        offsets::rva::SpriteRecoilModelUpdater_Update, reinterpret_cast<void*>(&Hook_SpriteRecoilUpdate),
        reinterpret_cast<void**>(&oSpriteRecoilUpdate));

    bool okOptics = HookUpdaterClass(
        iUpdater, "Game.Battle.EntityModel.Player.Weapon", "OpticsShootRecoilAnimationUpdater",
        offsets::rva::OpticsShootRecoilUpdater_Update, reinterpret_cast<void*>(&Hook_OpticsRecoilUpdate),
        reinterpret_cast<void**>(&oOpticsRecoilUpdate));

    bool okCamShot = HookUpdaterClass(
        iUpdater, "Game.Battle.Entities.Player.Shoot.Updaters", "PlayerCameraShotAnimationUpdater",
        offsets::rva::PlayerCamShotAnimUpdater_Update, reinterpret_cast<void*>(&Hook_CamShotAnimUpdate),
        reinterpret_cast<void**>(&oCamShotAnimUpdate));

    bool okSpread = HookUpdaterClass(
        iUpdater, "Game.Battle.Entities.Player.Spread", "PlayerFakeSpreadModelUpdater",
        offsets::rva::PlayerFakeSpreadModelUpdater_Update, reinterpret_cast<void*>(&Hook_FakeSpreadUpdate),
        reinterpret_cast<void**>(&oFakeSpreadUpdate));

    const bool okModelSpread = weapon::Initialize();
    const bool okAim = aim_control::Initialize();
    const bool okSilent = silent_aim::Initialize();
    frame_sync::Initialize();
    g_status.aimHooksActive = okRecoil || okOptics || okCamShot || okSpread || okModelSpread || okAim || okSilent;
    return g_status.aimHooksActive;
}

static void CollectTargets(bool renderAligned) {
    if (!il2cpp::g_api.initialized || !g_status.hasLocalPlayer ||
        !g_status.battleEntities || !g_status.mainCamera ||
        (!g_cfg.aimbotEnabled && !g_cfg.espEnabled && !g_cfg.silentAimEnabled)) {
        ClearTargets(AcquisitionState());
        return;
    }

    static il2cpp::Il2CppClass* playerClass = nullptr;
    static il2cpp::Il2CppClass* characterClass = nullptr;
    if (!playerClass) playerClass = il2cpp::FindClass("Battle.dll", "Game.Battle.EntityModel.Player", "PlayerEntityModel");
    if (!characterClass) characterClass = il2cpp::FindClass("Battle.dll", "Game.Battle.EntityModel.BattleCharacter", "BattleCharacterEntityModel");
    void* dictionary = nullptr;
    void* entries = nullptr;
    int32_t count = 0;
    uint32_t capacity = 0;
    if (!il2cpp::ReadInstancePointer(g_status.battleEntities, "_models", &dictionary) || !dictionary ||
        !il2cpp::SafeReadPtr(static_cast<const uint8_t*>(dictionary) +
            offsets::field::Dict_Entries, &entries) || !entries ||
        !il2cpp::SafeRead<int32_t>(dictionary, offsets::field::Dict_Count, &count) || count <= 0 ||
        !il2cpp::SafeRead<uint32_t>(entries, offsets::field::Array_Length, &capacity) || capacity == 0) {
        ClearTargets(aim_control::State::EntitiesUnavailable);
        return;
    }

    const double now = NowSeconds();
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
    if (entries != g_candidateEntries || count != g_candidateCount ||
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
            if (isPlayer || (characterClass && klass == characterClass))
                g_candidates.push_back({entity, isPlayer});
        }
    }

    const auto projection = ReadProjection(g_status.mainCamera, width, height, renderAligned);
    acquisition.candidates = static_cast<uint32_t>(g_candidates.size());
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
        projectionChanged = projectionChanged || changed(projection.nativeWidth, g_projectionNativeWidth) ||
            changed(projection.nativeHeight, g_projectionNativeHeight);
    }
    if (projectionChanged) g_previousTargets.clear();
    g_projectionViewport = projection.viewport;
    g_projectionLens = projection.lens;
    g_projectionUsedMatrix = projection.hasMatrix;
    g_projectionNativeWidth = projection.nativeWidth;
    g_projectionNativeHeight = projection.nativeHeight;
    g_projectionHistory = true;
    pose::Frame poseFrame{};
    pose::BeginFrame(poseFrame);
    identity::Context memberships{};
    bool membershipsRead = false;
    g_workTargets.clear();
    uint32_t renderedCount = 0;
    uint32_t skeletonCount = 0;
    bool haveAimTarget = false;
    auto aimFailure = aim_control::State::NoTarget;
    float bestDistanceSq = g_cfg.aimFovPx * g_cfg.aimFovPx;
    Vec3 bestWorld{};
    int32_t bestEntityId = 0, silentEntityId = 0;
    esp::Point bestScreen{};
    bool haveSilentTarget = false;
    Vec3 silentWorld{};
    float silentBestScore = g_cfg.silentAimUseFov ? g_cfg.silentAimFovPx * g_cfg.silentAimFovPx :
        g_cfg.silentAimMaxDistance * g_cfg.silentAimMaxDistance;
    std::array<uintptr_t, esp::kMaxTargets> seenSources{};
    size_t seenCount = 0;
    const float centerX = static_cast<float>(width) * 0.5f;
    const float centerY = static_cast<float>(height) * 0.5f;
    const float visualDistanceSq = g_cfg.espMaxDistance * g_cfg.espMaxDistance;
    const float aimRangeSq = std::isfinite(g_cfg.aimMaxDistance) && g_cfg.aimMaxDistance > 0.0f
        ? g_cfg.aimMaxDistance * g_cfg.aimMaxDistance : 0.0f;
    const float silentDistanceSq = g_cfg.silentAimMaxDistance * g_cfg.silentAimMaxDistance;
    const float maxDistanceSq = (std::max)({g_cfg.espEnabled ? visualDistanceSq : 0.0f,
        g_cfg.aimbotEnabled ? aimRangeSq : 0.0f,g_cfg.silentAimEnabled ? silentDistanceSq : 0.0f});
    Vec3 traceForward{}, traceRight{}, traceUp{}, traceOrigin{};
    const bool needTrace = (g_cfg.aimbotEnabled && g_cfg.aimIgnoreBehindWalls) ||
        (g_cfg.silentAimEnabled && g_cfg.silentAimIgnoreBehindWalls);
    const bool haveTraceOrigin = !needTrace || il2cpp::GetMainCameraBasis(traceForward,traceRight,traceUp,traceOrigin);

    for (const auto& candidate : g_candidates) {
        il2cpp::Il2CppClass* klass = nullptr;
        if (!il2cpp::SafeReadPtr(candidate.entity, reinterpret_cast<void**>(&klass)) ||
            (candidate.player ? klass != playerClass : klass != characterClass)) {
            ++acquisition.invalidModel;
            continue;
        }
        void* character = nullptr;
        if (!il2cpp::ReadInstancePointer(candidate.entity, "<ServerModel>k__BackingField", &character) ||
            !character || character == g_status.battleCharacter) {
            ++acquisition.invalidModel;
            continue;
        }
        const uintptr_t sourceKey = reinterpret_cast<uintptr_t>(character);
        bool duplicate = false;
        for (size_t i = 0; i < seenCount; ++i)
            if (seenSources[i] == sourceKey) { duplicate = true; break; }
        if (duplicate) continue;
        if (seenCount < seenSources.size()) seenSources[seenCount++] = sourceKey;

        pose::Pose characterPose{};
        if (!pose::Read(poseFrame, candidate.entity, candidate.player, character, characterPose, false)) {
            if (!ReadCharacterPos(character, characterPose.root)) {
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
        const bool visibleRoot = projectedRoot && rootScreen.x >= -static_cast<float>(width) * 0.25f &&
            rootScreen.x <= static_cast<float>(width) * 1.25f && rootScreen.y >= -static_cast<float>(height) * 0.5f &&
            rootScreen.y <= static_cast<float>(height) * 1.5f;
        if (!visibleRoot) ++acquisition.outsideView;
        const bool visualCandidate = visibleRoot && ((g_cfg.espEnabled && distanceSq <= visualDistanceSq) ||
            (g_cfg.aimbotEnabled && distanceSq <= aimRangeSq));
        const bool aimCandidate = g_cfg.aimbotEnabled && distanceSq <= aimRangeSq;
        const bool silentCandidate = g_cfg.silentAimEnabled && distanceSq <= silentDistanceSq;
        if (!visualCandidate && !aimCandidate && !silentCandidate) continue;

        int32_t entityId = 0;
        if (!il2cpp::ReadInstanceField<int32_t>(character, "<Id>k__BackingField", &entityId)) {
            ++acquisition.noMetadata;
            continue;
        }
        auto& metadata = MetadataFor(sourceKey, entityId);
        if (now >= metadata.nextRefresh) {
            metadata.role = identity::ReadRole(character);
            metadata.dead = ReadCharacterIsDead(character);
            metadata.crouching = ReadCharacterIsCrouching(character);
            if (g_cfg.espHealthBar || g_cfg.espHealthNumbers)
                ReadCharacterHealth(character, metadata.health, metadata.maxHealth);
            if (!membershipsRead) {
                memberships = identity::BuildContext();
                membershipsRead = true;
            }
            identity::Identity targetIdentity{};
            metadata.ally = identity::Read(memberships, candidate.entity, character, targetIdentity) &&
                            identity::AreAllies(memberships.local, targetIdentity);
            metadata.nextRefresh = now + esp::kMetadataInterval;
        }
        if (g_cfg.aimbotEnabled && distanceSq <= aimRangeSq) {
            if (metadata.dead && g_cfg.aimIgnoreDead) ++acquisition.dead;
            else if (metadata.ally && g_cfg.aimTeamCheck) ++acquisition.teammate;
        }
        const bool wantAim = aimCandidate && !(metadata.dead && g_cfg.aimIgnoreDead) &&
            !(metadata.ally && g_cfg.aimTeamCheck);
        const bool wantEsp = visualCandidate && g_cfg.espEnabled && distanceSq <= visualDistanceSq && !(metadata.dead && g_cfg.espHideDead) &&
            !(metadata.ally && g_cfg.espHideTeammates);
        const bool wantVisual = (visualCandidate && wantAim) || wantEsp;
        const bool wantSilent = silentCandidate && !(metadata.dead && g_cfg.silentAimIgnoreDead) &&
            !(metadata.ally && g_cfg.silentAimTeamCheck);
        if (!wantVisual && !wantAim && !wantSilent) continue;

        const bool needBones = wantAim || wantSilent || (wantVisual && (g_cfg.espSkeleton || g_cfg.espBoxes || g_cfg.aimbotEnabled || g_cfg.espHeadDot));
        if (needBones) {
            pose::Pose detailedPose{};
            if (pose::Read(poseFrame, candidate.entity, candidate.player, character, detailedPose, true))
                characterPose = detailedPose;
        }
        const float standingHeight = metadata.crouching ? 1.24f : 1.78f;
        Vec3 top{root.x, root.y + standingHeight, root.z};
        Vec3 head{root.x, root.y + (metadata.crouching ? 1.06f : 1.56f), root.z};
        Vec3 aim = head;
        if (g_cfg.aimBone == 1) aim.y = root.y + (metadata.crouching ? 0.78f : 1.18f);
        else if (g_cfg.aimBone == 2) aim.y = root.y + (metadata.crouching ? 0.56f : 0.88f);

        const auto has = [&](pose::Joint joint) { return (characterPose.validMask & pose::Bit(joint)) != 0; };
        const auto jointWorld = [&](pose::Joint joint) { return characterPose.joints[static_cast<size_t>(joint)]; };
        if (has(pose::Joint::Head)) {
            head = jointWorld(pose::Joint::Head);
            top = head;
            top.y += 0.14f;
        }
        const auto aimJoint = g_cfg.aimBone == 0 ? pose::Joint::Head :
                              (g_cfg.aimBone == 1 ? pose::Joint::Chest : pose::Joint::Pelvis);
        if (has(aimJoint)) aim = jointWorld(aimJoint);

        // Acquisition depends on the selected joint. Feet and box endpoints can
        // leave the camera view while that joint remains inside the aim circle.
        if (wantAim) {
            esp::Point aimScreen{};
            if (WorldToScreen(projection, aim, aimScreen.x, aimScreen.y)) {
                const float aimX = aimScreen.x - centerX;
                const float aimY = aimScreen.y - centerY;
                const float aimDistanceSq = aimX * aimX + aimY * aimY;
                const float radius = std::sqrt(aimDistanceSq);
                if (acquisition.nearestFovPx < 0.0f || radius < acquisition.nearestFovPx)
                    acquisition.nearestFovPx = radius;
                if (aimDistanceSq <= g_cfg.aimFovPx * g_cfg.aimFovPx) ++acquisition.inFov;
                else ++acquisition.outsideFov;
                if (aimDistanceSq <= bestDistanceSq) {
                    auto visibility = target_visibility::Result::Clear;
                    if (g_cfg.aimIgnoreBehindWalls) {
                        visibility = haveTraceOrigin
                            ? target_visibility::Check(traceOrigin, aim, entityId)
                            : target_visibility::Result::Unavailable;
                    }
                    if (visibility == target_visibility::Result::Clear) {
                        haveAimTarget = true;
                        bestDistanceSq = aimDistanceSq;
                        bestWorld = aim;
                        bestEntityId = entityId;
                        bestScreen = aimScreen;
                    } else if (visibility == target_visibility::Result::Unavailable) {
                        ++acquisition.visibilityUnavailable;
                        aimFailure = aim_control::State::VisibilityUnavailable;
                    } else {
                        ++acquisition.visibilityBlocked;
                        if (aimFailure != aim_control::State::VisibilityUnavailable)
                            aimFailure = aim_control::State::Obstructed;
                    }
                }
            } else ++acquisition.noAimPoint;
        }

        if (wantSilent) {
            const auto shotJoint = g_cfg.silentAimBone == 0 ? pose::Joint::Head :
                (g_cfg.silentAimBone == 1 ? pose::Joint::Chest : pose::Joint::Pelvis);
            // Off-screen acquisition uses actual copied rig coordinates, never
            // a projected screen point or a fabricated standing-height hitbox.
            if (has(shotJoint)) {
                const Vec3 point = jointWorld(shotJoint);
                float score = distanceSq;
                bool accepted = true;
                if (g_cfg.silentAimUseFov) {
                    esp::Point screen{};
                    accepted = WorldToScreen(projection, point, screen.x, screen.y);
                    const float sx = screen.x - centerX, sy = screen.y - centerY;
                    score = sx * sx + sy * sy;
                }
                if (accepted && score <= silentBestScore && (!g_cfg.silentAimIgnoreBehindWalls ||
                    (haveTraceOrigin && target_visibility::Check(traceOrigin,point,entityId) == target_visibility::Result::Clear))) {
                    haveSilentTarget = true; silentBestScore = score; silentWorld = point; silentEntityId = entityId;
                }
            }
        }
        if (!wantVisual) continue;
        if (characterPose.rendered) ++renderedCount;
        if (g_cfg.espEnabled && (g_cfg.espWeaponName || g_cfg.espWeaponIcon || g_cfg.espWeaponTier) && now >= metadata.nextWeaponRefresh) {
            metadata.weapon = weapon_esp::Read(candidate.entity, candidate.player, character);
            metadata.nextWeaponRefresh = now + esp::kMetadataInterval;
        }

        TargetSnapshot snapshot{};
        snapshot.weapon = metadata.weapon;
        snapshot.entityId = entityId;
        snapshot.renderAligned = renderAligned;
        snapshot.source = sourceKey;
        snapshot.root = root;
        snapshot.role = metadata.role;
        snapshot.health = metadata.health;
        snapshot.maxHealth = metadata.maxHealth;
        snapshot.isPlayer = candidate.player;
        snapshot.isTeammate = metadata.ally;
        snapshot.isDead = metadata.dead;
        snapshot.isCrouching = metadata.crouching;
        snapshot.distanceM = std::sqrt(distanceSq);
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
        if (!renderAligned) for (const auto& previous : g_previousTargets) {
            if (previous.source != sourceKey || previous.entityId != entityId) continue;
            const float moveX = root.x - previous.root.x;
            const float moveY = root.y - previous.root.y;
            const float moveZ = root.z - previous.root.z;
            if (moveX * moveX + moveY * moveY + moveZ * moveZ <=
                esp::kTeleportDistance * esp::kTeleportDistance) {
                snapshot.sampleInterval = now - previous.sampleTime;
                snapshot.velocity = esp::Velocity({previous.footX, previous.footY}, rootScreen,
                    snapshot.sampleInterval, width, height);
            }
            break;
        }

        g_workTargets.push_back(snapshot);
    }
    pose::EndFrame(poseFrame);

    acquisition.selected = haveAimTarget ? 1u : 0u;
    if (!haveAimTarget && aimFailure == aim_control::State::NoTarget) {
        if (acquisition.outsideFov) aimFailure = aim_control::State::OutsideFov;
        else if (acquisition.noAimPoint)
            aimFailure = aim_control::State::ProjectionUnavailable;
        else if (acquisition.teammate) aimFailure = aim_control::State::TeamFiltered;
        else if (acquisition.dead) aimFailure = aim_control::State::DeadFiltered;
        else if (acquisition.outsideRange) aimFailure = aim_control::State::OutOfRange;
    }
    if (g_cfg.aimbotEnabled && haveAimTarget)
        aim_control::Schedule(bestWorld, bestScreen.x - centerX, bestScreen.y - centerY,bestEntityId);
    else aim_control::Clear(g_cfg.aimbotEnabled ? aimFailure : aim_control::State::Disabled);
    if (haveSilentTarget) silent_aim::Schedule(silentWorld,silentEntityId);
    else silent_aim::Clear();
    g_status.espEntityCount = static_cast<int>(g_workTargets.size());
    g_status.espRenderedCount.store(renderedCount);
    g_status.espSkeletonCount.store(skeletonCount);
    g_status.espCameraSynchronized.store(renderAligned);
    if (renderAligned) g_previousTargets.clear();
    else g_previousTargets.assign(g_workTargets.begin(), g_workTargets.end());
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
    weapon::OnMainThreadTick();
    UpdateCameraFov();
    if (!il2cpp::g_api.initialized || !g_status.hasLocalPlayer ||
        !g_status.battleEntities || !g_status.mainCamera ||
        (!g_cfg.aimbotEnabled && !g_cfg.espEnabled && !g_cfg.silentAimEnabled)) {
        ClearTargets(AcquisitionState());
        return;
    }
    if (!frame_sync::IsActive() || NowSeconds() - g_lastCameraCapture > esp::kCameraCallbackTimeout)
        CollectTargets(false);
    aim_control::ApplyPendingOnMainThread();
}

void OnCameraRender(void* camera) {
    if (g_unloadRequested.load() || !camera || camera != g_status.mainCamera) return;
    g_lastCameraCapture = NowSeconds();
    CollectTargets(true);
}

void ShutdownOnMainThread() {
    if (g_fovOverridden && g_fovCamera == g_status.mainCamera)
        il2cpp::SetMainCameraFov(g_originalFov);
    g_fovOverridden = false;
    g_fovCamera = nullptr;
    aim_control::ShutdownOnMainThread();
    silent_aim::ShutdownOnMainThread();
    weapon_esp::Shutdown();
    ClearTargets(aim_control::State::Disabled);
}

void RenderOverlay() {
    const int w = renderer::GetScreenWidth();
    const int h = renderer::GetScreenHeight();
    const float cx = static_cast<float>(w) * 0.5f;
    const float cy = static_cast<float>(h) * 0.5f;
    if (g_cfg.silentAimEnabled && g_cfg.silentAimUseFov && g_cfg.silentAimShowFov)
        renderer::DrawCircleOutline(cx, cy, g_cfg.silentAimFovPx, 1.0f, appearance::Accent(120), 64);

    if (g_cfg.aimbotEnabled && g_cfg.aimShowFov) {
        uint32_t fovCol = g_status.aimLocked
            ? renderer::PackColor(52, 211, 153, 210)
            : renderer::PackColor(56, 189, 248, 135);
        renderer::DrawCircleOutline(cx, cy, g_cfg.aimFovPx, 1.35f, fovCol, 56);
    }

    if (g_cfg.drawCrosshair && !g_cfg.menuOpen) {
        uint32_t chCol = g_status.aimLocked
            ? renderer::PackColor(250, 204, 21, 240)
            : renderer::PackColor(45, 212, 191, 230);
        renderer::DrawLine(cx - 8.0f, cy, cx - 3.0f, cy, 1.5f, chCol);
        renderer::DrawLine(cx + 3.0f, cy, cx + 8.0f, cy, 1.5f, chCol);
        renderer::DrawLine(cx, cy - 8.0f, cx, cy - 3.0f, 1.5f, chCol);
        renderer::DrawLine(cx, cy + 3.0f, cx, cy + 8.0f, 1.5f, chCol);
        renderer::DrawCircleFilled(cx, cy, 1.6f, renderer::PackColor(255, 255, 255, 245), 10);
    }

    if (!g_cfg.espEnabled) return;

    static thread_local std::vector<TargetSnapshot> targets;
    static thread_local uint64_t generation = UINT64_MAX;
    int snapshotWidth = 0;
    int snapshotHeight = 0;
    {
        std::lock_guard<std::mutex> lock(g_snapMutex);
        if (generation != g_snapshotGeneration) {
            targets.assign(g_renderTargets.begin(), g_renderTargets.end());
            generation = g_snapshotGeneration;
        }
        snapshotWidth = g_snapshotWidth;
        snapshotHeight = g_snapshotHeight;
    }
    if (snapshotWidth != w || snapshotHeight != h) return;
    const double now = NowSeconds();
    static thread_local std::array<esp_visuals::Character, esp::kMaxTargets> visuals;
    size_t visualCount = 0;
    for (const auto& target : targets) {
        if (visualCount == visuals.size()) break;
        if (now - target.sampleTime > esp::kStaleFrameSeconds) continue;
        if (target.isDead && g_cfg.espHideDead) continue;
        if (target.isTeammate && g_cfg.espHideTeammates) continue;
        const auto offset = esp::PredictionOffset(target.velocity, now - target.sampleTime,
            target.sampleInterval, g_cfg.espSmooth && !target.renderAligned);
        auto& visual = visuals[visualCount++];
        visual = {};
        visual.entityId = target.entityId;
        visual.role = target.role;
        visual.health = target.health;
        visual.maxHealth = target.maxHealth;
        visual.isPlayer = target.isPlayer;
        visual.isTeammate = target.isTeammate;
        visual.isDead = target.isDead;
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
