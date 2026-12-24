#include "noclip.h"
#include "offsets.h"
#include "il2cpp.h"
#include "hook_engine.h"
#include "eac_guard.h"
#include "aimbot.h"
#include "diagnostics.h"
#include "input.h"
#include "obf_str.h"
#include <windows.h>
#include <atomic>
#include <cmath>
#include <cstring>
#include <mutex>

namespace rr::noclip {

namespace {

using fnUnityUpdate = void (*)(void*, const void*);
using fnHandleContact = void (*)(void*, uint64_t, int32_t, uint64_t, int32_t, void*, const void*);
using fnUpdater = void (*)(void*, const void*);
using fnSystemTick = void (*)(void*, void*, const void*);
using fnNeedUpdateChar = bool (*)(void*, void*, void*, int64_t, const void*);
using fnIsNeedRecon = bool (*)(void*, const void*);

fnUnityUpdate oUnityEntryUpdate = nullptr;
fnUpdater oBuiltInUpdaterUpdate = nullptr;
fnUpdater oUpdateCharsUpdaterUpdate = nullptr;
uintptr_t g_unityUpdateTarget = 0;
uintptr_t g_cursorUpdateTarget = 0;
bool g_cursorInlineInstalled = false;
std::atomic<bool> g_builtInUpdaterHooked{false};
std::atomic<ULONGLONG> g_lastUnityEntryTickMs{0};
std::atomic<void (*)()> g_mainThreadExtraCallback{nullptr};
fnHandleContact oBroadPhase[6]{};
fnUpdater oSimPrevTicksUpdate = nullptr;
fnUpdater oSimNewTickUpdate = nullptr;
fnUpdater oMovementInterpUpdate = nullptr;
fnUpdater oPlayerMovementInterpUpdate = nullptr;
fnUpdater oPredPosUpdaterUpdate = nullptr;
fnUpdater oJumpInputUpdate = nullptr;
fnUpdater oCrouchInputUpdate = nullptr;
fnUpdater oMoveShooterInputUpdate = nullptr;
fnSystemTick oGroundSphereCastTick = nullptr;
fnSystemTick oStateByGroundTick = nullptr;
fnSystemTick oStateInAirTick = nullptr;
fnSystemTick oStuckInFallingTick = nullptr;
fnSystemTick oInterruptByControllerTick = nullptr;
fnSystemTick oStopActionsOnMoveTick = nullptr;
fnNeedUpdateChar oNeedUpdateCharacter = nullptr;
fnIsNeedRecon oIsNeedReconciliation = nullptr;
fnUpdater oUpdateCursorLockMode = nullptr;
std::atomic<bool> g_noclipFeatureHooksInstalled{false};

LARGE_INTEGER g_qpcFreq{};
LARGE_INTEGER g_lastQpc{};
bool g_qpcReady = false;
Vec3 g_noclipPos{};
bool g_hasNoclipPos = false;
bool g_noclipMoving = false;
bool g_inGroundSphereCast = false;
bool g_prevNoclipEnabled = false;
Vec3 g_lastServerProgressPos{};
ULONGLONG g_lastServerProgressMs = 0;
bool g_hasServerProgressSample = false;
bool g_steeringAppliedLastTick = false;
std::mutex g_actionMutex;
bool g_teleportPending = false;
bool g_syncToServerPending = false;
Vec3 g_requestedPosition{};
int g_requestedDoorState = -1;
constexpr uint64_t kInvalidBody = 0x00000000FFFFFFFFULL;
constexpr uint64_t kBodyKeyMask = 0x000000FFFFFFFFFFULL;
constexpr uint32_t kPredictionCharacterOffset = 0x18;
std::atomic<uint64_t> g_activeNoclipBody{kInvalidBody};

struct Vec2 {
    float x = 0.0f;
    float y = 0.0f;
};

struct PhysicsMovement {
    using Warp = void (*)(void*, uint64_t, const Vec3*, const Quat*, const void*);
    using SetVelocity = void (*)(void*, uint64_t, const Vec3*, const void*);
    using Awake = void (*)(void*, uint64_t, const void*);
    void* scene = nullptr;
    uint64_t body = kInvalidBody;
    const il2cpp::MethodInfo* warpMethod = nullptr;
    const il2cpp::MethodInfo* velocityMethod = nullptr;
    const il2cpp::MethodInfo* awakeMethod = nullptr;
    Warp warp = nullptr;
    SetVelocity setVelocity = nullptr;
    Awake awake = nullptr;
};

const il2cpp::MethodInfo* FindObjectMethod(void* obj, const char* name, int args) {
    il2cpp::Il2CppClass* cls = nullptr;
    if (!il2cpp::SafeReadPtr(obj, reinterpret_cast<void**>(&cls)) || !cls) return nullptr;
    const il2cpp::MethodInfo* result = nullptr;
    if (!il2cpp::RunGuarded([&]() { result = il2cpp::FindMethod(cls, name, args); })) return nullptr;
    return result;
}

bool WasKeyJustPressed(int vk, bool& prevState) {
    bool down = rr::input::IsKeyDown(vk, g_cfg.protectedLaunch);
    bool pressed = down && !prevState;
    prevState = down;
    return pressed;
}

bool IsLocalPlayerBodyId(uint64_t packedBodyId) {
    const uint64_t active = g_activeNoclipBody.load(std::memory_order_acquire);
    return !g_unloadRequested.load() && active != kInvalidBody &&
        static_cast<int32_t>(packedBodyId) >= 0 && (packedBodyId & kBodyKeyMask) == active;
}

uint64_t MakePackedBodyId(int32_t val, uint8_t type) {
    return static_cast<uint64_t>(static_cast<uint32_t>(val)) |
           (static_cast<uint64_t>(type) << 32);
}

void PauseNoclip(const char* reason) {
    g_activeNoclipBody.store(kInvalidBody,std::memory_order_release);
    g_hasNoclipPos = false;
    g_noclipMoving = false;
    if (g_cfg.noclipEnabled) {
        g_cfg.noclipEnabled = false;
        diagnostics::Log("Noclip disabled: %s",reason);
    }
}

bool PreparePhysicsMovement(PhysicsMovement& movement, const char*& reason) {
    reason = "local physics context is unavailable";
    void* character = g_status.battleCharacter;
    void* scene = g_status.physicsSceneModel;
    if (!il2cpp::g_api.initialized || !character || !scene || !g_status.hasLocalPlayer || g_unloadRequested.load()) return false;
    void* bodyModel = nullptr;
    int32_t value = -1;
    uint8_t type = 0;
    if (!il2cpp::SafeRead<void*>(character,offsets::field::BattleChar_BodyIdModel,&bodyModel) ||
        !il2cpp::SafeRead<int32_t>(bodyModel,offsets::field::BodyIdModel_Value,&value) ||
        !il2cpp::SafeRead<uint8_t>(bodyModel,offsets::field::BodyIdModel_Value + 4,&type)) return false;
    // PhysicsBodyId.Null uses Value=-1; zero is a valid body index (installed native cctor 0x45C4070).
    if (value < 0 || type > 2) { reason = "local physics body is invalid or detached"; return false; }
    if (value != g_status.playerBodyValue || type != g_status.playerBodyType) {
        reason = "local physics body changed during the frame"; return false;
    }
    void* data = nullptr;
    void* implementation = nullptr;
    if (!il2cpp::SafeRead<void*>(scene,offsets::field::PhysicsSceneModel_Data,&data) || !data ||
        !il2cpp::SafeRead<void*>(scene,offsets::field::PhysicsSceneModel_Scene,&implementation) || !implementation) {
        reason = "physics scene is not initialized"; return false;
    }
    const auto* vehicleMethod = FindObjectMethod(character,RR_S("get_InVehicleModel").c_str(),0);
    const auto* containsMethod = FindObjectMethod(scene,RR_S("ContainsBody").c_str(),1);
    const auto* enabledMethod = FindObjectMethod(scene,RR_S("IsEnabled").c_str(),1);
    using GetObject = void* (*)(void*,const void*);
    using GetBool = bool (*)(void*,const void*);
    using BodyPredicate = bool (*)(void*,uint64_t,const void*);
    auto vehicleGetter = reinterpret_cast<GetObject>(il2cpp::GetMethodPointer(vehicleMethod));
    auto contains = reinterpret_cast<BodyPredicate>(il2cpp::GetMethodPointer(containsMethod));
    auto enabled = reinterpret_cast<BodyPredicate>(il2cpp::GetMethodPointer(enabledMethod));
    if (!vehicleGetter || !contains || !enabled) { reason = "physics safety methods are unavailable"; return false; }
    const uint64_t body = MakePackedBodyId(value,type);
    const char* validationFailure = nullptr;
    const bool validationCompleted = il2cpp::RunGuarded([&]() {
        void* vehicle = vehicleGetter(character,vehicleMethod);
        const auto* insideMethod = FindObjectMethod(vehicle, RR_S("get_IsInsideVehicle"), 0);
        auto inside = reinterpret_cast<GetBool>(il2cpp::GetMethodPointer(insideMethod));
        if (!vehicle || !inside) { validationFailure = "vehicle state is unavailable"; return; }
        static constexpr auto kExitVeh = RR_TBL("exit the vehicle before using noclip");
        static char exitVehBuf[64]{};
        if (inside(vehicle,insideMethod)) {
            const auto dec = kExitVeh.Dec();
            std::snprintf(exitVehBuf, sizeof(exitVehBuf), "%s", dec.c_str());
            validationFailure = exitVehBuf;
            return;
        }
        // ContainsBody bounds-checks the current scene before IsEnabled/Warp can index a body.
        if (!contains(scene,body,containsMethod)) { validationFailure = "local physics body no longer exists"; return; }
        if (!enabled(scene,body,enabledMethod)) { validationFailure = "local physics body is disabled"; return; }
    });
    if (!validationCompleted) {
        reason = "physics state validation raised an exception"; return false;
    }
    if (validationFailure) {
        reason = validationFailure; return false;
    }
    movement.scene = scene;
    movement.body = body;
    movement.warpMethod = FindObjectMethod(scene, RR_S("Warp"), 3);
    movement.velocityMethod = FindObjectMethod(scene, RR_S("SetLinearVelocity"), 2);
    movement.awakeMethod = FindObjectMethod(scene, RR_S("Awake"), 1);
    movement.warp = reinterpret_cast<PhysicsMovement::Warp>(il2cpp::GetMethodPointer(movement.warpMethod));
    movement.setVelocity = reinterpret_cast<PhysicsMovement::SetVelocity>(il2cpp::GetMethodPointer(movement.velocityMethod));
    movement.awake = reinterpret_cast<PhysicsMovement::Awake>(il2cpp::GetMethodPointer(movement.awakeMethod));
    if (!movement.warp || !movement.setVelocity || !movement.awake) {
        reason = "physics movement methods are unavailable"; return false;
    }
    return true;
}

bool LocalNoclipActive() {
    return g_cfg.noclipEnabled && !g_unloadRequested.load() &&
        g_activeNoclipBody.load(std::memory_order_acquire) != kInvalidBody;
}

void* GetGroundedStateDescription() {
    static uintptr_t cachedBase = 0;
    static void* cachedGrounded = nullptr;
    static ULONGLONG lastAttemptMs = 0;
    if (cachedBase != il2cpp::g_api.base) {
        cachedBase = il2cpp::g_api.base;
        cachedGrounded = nullptr;
        lastAttemptMs = 0;
    }
    if (cachedGrounded) return cachedGrounded;
    const ULONGLONG now = GetTickCount64();
    if (lastAttemptMs != 0 && now - lastAttemptMs < 500) return nullptr;
    lastAttemptMs = now;
    auto* cls = il2cpp::FindClass(RR_S("Models.dll"), RR_S("Models.References.Character"), RR_S("CharacterControllerStateDescription"));
    const auto* method = cls ? il2cpp::FindMethod(cls, RR_S("get_Grounded"), 0) : nullptr;
    void* fn = il2cpp::GetMethodPointer(method);
    if (!fn) return nullptr;
    using GetDescFn = void* (*)(const void*);
    if (!il2cpp::RunGuarded([&]() { cachedGrounded = reinterpret_cast<GetDescFn>(fn)(method); })) {
        cachedGrounded = nullptr;
    }
    return cachedGrounded;
}

void SetPrimitiveObjectValue(void* model, void* value) {
    if (!model) return;
    const il2cpp::MethodInfo* setMethod = FindObjectMethod(model, RR_S("set_Value"), 1);
    void* setFn = setMethod ? il2cpp::GetMethodPointer(setMethod) : nullptr;
    if (!setFn) {
        il2cpp::GetInterfaceMethodSlot(model, RR_S("IPrimitiveModel").c_str(), 1, &setFn, &setMethod);
    }
    if (!setFn) return;
    using SetObjFn = void (*)(void*, void*, const void*);
    il2cpp::RunGuarded([&]() { reinterpret_cast<SetObjFn>(setFn)(model, value, setMethod); });
}

void SetPrimitiveFloatValue(void* model, float value) {
    if (!model) return;
    const il2cpp::MethodInfo* setMethod = FindObjectMethod(model, RR_S("set_Value"), 1);
    void* setFn = setMethod ? il2cpp::GetMethodPointer(setMethod) : nullptr;
    if (!setFn) {
        il2cpp::GetInterfaceMethodSlot(model, RR_S("IPrimitiveModel").c_str(), 1, &setFn, &setMethod);
    }
    if (!setFn) return;
    using SetFloatFn = void (*)(void*, float, const void*);
    il2cpp::RunGuarded([&]() { reinterpret_cast<SetFloatFn>(setFn)(model, value, setMethod); });
}

void SetPrimitiveBoolValue(void* model, bool value) {
    if (!model) return;
    const il2cpp::MethodInfo* setMethod = FindObjectMethod(model, RR_S("set_Value"), 1);
    void* setFn = setMethod ? il2cpp::GetMethodPointer(setMethod) : nullptr;
    if (!setFn) {
        il2cpp::GetInterfaceMethodSlot(model, RR_S("IPrimitiveModel").c_str(), 1, &setFn, &setMethod);
    }
    if (!setFn) return;
    using SetBoolFn = void (*)(void*, bool, const void*);
    il2cpp::RunGuarded([&]() { reinterpret_cast<SetBoolFn>(setFn)(model, value, setMethod); });
}

void* InvokeZeroArgGetter(void* object, const char* methodName) {
    if (!object) return nullptr;
    const auto* method = FindObjectMethod(object, methodName, 0);
    void* fn = il2cpp::GetMethodPointer(method);
    if (!fn) return nullptr;
    using GetObjFn = void* (*)(void*, const void*);
    void* result = nullptr;
    if (!il2cpp::RunGuarded([&]() { result = reinterpret_cast<GetObjFn>(fn)(object, method); })) return nullptr;
    return result;
}

bool g_replicatedPosFaulted = false;
bool g_prolongedQueryFaulted = false;

bool ReadReplicatedServerPosition(void* battleChar, Vec3& outPos) {
    outPos = {};
    if (g_replicatedPosFaulted || !battleChar || !il2cpp::g_api.initialized) return false;
    void* repTr = nullptr;
    if (!il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(battleChar) +
            offsets::field::BattleChar_ReplicatedTransform, &repTr) || !repTr) {
        return false;
    }
    const auto* mGetPos = FindObjectMethod(repTr, RR_S("get_Position").c_str(), 0);
    void* fn = il2cpp::GetMethodPointer(mGetPos);
    if (!fn) return false;
    // System.Numerics.Vector3 (12 bytes) uses x64 sret pointer in rcx.
    using GetVec3Sret = Vec3* (*)(Vec3*, void*, const void*);
    Vec3 value{};
    if (!il2cpp::RunGuarded([&]() { reinterpret_cast<GetVec3Sret>(fn)(&value, repTr, mGetPos); })) {
        g_replicatedPosFaulted = true;
        return false;
    }
    if (!std::isfinite(value.x) || !std::isfinite(value.y) || !std::isfinite(value.z)) {
        return false;
    }
    outPos = value;
    return true;
}

bool QueryProlongedInteractionState(void* battleChar, bool& outActive, int32_t& outEntityId) {
    outActive = false;
    outEntityId = 0;
    if (g_prolongedQueryFaulted || !battleChar || !il2cpp::g_api.initialized) return false;
    void* prolonged = nullptr;
    if (!il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(battleChar) +
            offsets::field::BattleChar_ProlongedInteraction, &prolonged) || !prolonged) {
        return false;
    }
    const auto* mInAny = FindObjectMethod(prolonged, RR_S("get_IsInAnyProcess").c_str(), 0);
    void* fnInAny = il2cpp::GetMethodPointer(mInAny);
    if (!fnInAny) return false;
    using GetBoolFn = bool (*)(void*, const void*);
    using GetIntFn = int32_t (*)(void*, const void*);
    if (!il2cpp::RunGuarded([&]() {
        outActive = reinterpret_cast<GetBoolFn>(fnInAny)(prolonged, mInAny);
        if (outActive) {
            const auto* mEnt = FindObjectMethod(prolonged, RR_S("get_EntityId").c_str(), 0);
            void* fnEnt = il2cpp::GetMethodPointer(mEnt);
            if (fnEnt) outEntityId = reinterpret_cast<GetIntFn>(fnEnt)(prolonged, mEnt);
        }
    })) {
        g_prolongedQueryFaulted = true;
        outActive = false;
        outEntityId = 0;
        return false;
    }
    return true;
}

void* GetSprintDescription(bool enable) {
    static uintptr_t cachedBase = 0;
    static void* cachedEnable = nullptr;
    static void* cachedDisable = nullptr;
    static ULONGLONG lastAttemptMs = 0;
    if (cachedBase != il2cpp::g_api.base) {
        cachedBase = il2cpp::g_api.base;
        cachedEnable = nullptr;
        cachedDisable = nullptr;
        lastAttemptMs = 0;
    }
    if (enable && cachedEnable) return cachedEnable;
    if (!enable && cachedDisable) return cachedDisable;
    const ULONGLONG now = GetTickCount64();
    if (lastAttemptMs != 0 && now - lastAttemptMs < 500) return nullptr;
    lastAttemptMs = now;
    auto* cls = il2cpp::FindClass(RR_S("Models.dll"), RR_S("Models.References.Input"), RR_S("SprintInputDescription"));
    if (!cls) return nullptr;
    using GetDescFn = void* (*)(const void*);
    if (const auto* mEn = il2cpp::FindMethod(cls, RR_S("get_Enable"), 0)) {
        if (void* fn = il2cpp::GetMethodPointer(mEn)) {
            if (!il2cpp::RunGuarded([&]() { cachedEnable = reinterpret_cast<GetDescFn>(fn)(mEn); }))
                cachedEnable = nullptr;
        }
    }
    if (const auto* mDis = il2cpp::FindMethod(cls, RR_S("get_Disable"), 0)) {
        if (void* fn = il2cpp::GetMethodPointer(mDis)) {
            if (!il2cpp::RunGuarded([&]() { cachedDisable = reinterpret_cast<GetDescFn>(fn)(mDis); }))
                cachedDisable = nullptr;
        }
    }
    return enable ? cachedEnable : cachedDisable;
}

bool GetHorizontalLookBasis(float& fwdX, float& fwdZ, float& rightX, float& rightZ) {
    Vec3 fwd{}, right{}, up{}, camPos{};
    if (il2cpp::GetMainCameraBasis(fwd, right, up, camPos)) {
        const float fl = std::hypot(fwd.x, fwd.z);
        const float rl = std::hypot(right.x, right.z);
        if (fl > 0.001f && rl > 0.001f) {
            fwdX = fwd.x / fl;
            fwdZ = fwd.z / fl;
            rightX = right.x / rl;
            rightZ = right.z / rl;
            return true;
        }
    }
    if (g_status.playerRotationInput) {
        float yaw = 0.0f;
        if (il2cpp::SafeRead<float>(g_status.playerRotationInput, offsets::field::RotInput_Yaw, &yaw) &&
            std::isfinite(yaw)) {
            fwdX = std::sin(yaw);
            fwdZ = std::cos(yaw);
            rightX = std::cos(yaw);
            rightZ = -std::sin(yaw);
            return true;
        }
    }
    fwdX = 0.0f; fwdZ = 1.0f;
    rightX = 1.0f; rightZ = 0.0f;
    return false;
}

void UpdateServerSyncTelemetry() {
    g_status.hasServerPos = false;
    g_status.serverPos = {};
    g_status.serverDesyncDist = 0.0f;
    g_status.serverBlocked = false;
    g_status.interactionActive = false;
    g_status.interactionEntityId = 0;

    if (!g_status.hasLocalPlayer || !g_status.battleCharacter) {
        g_hasServerProgressSample = false;
        return;
    }

    bool active = false;
    int32_t entityId = 0;
    if (QueryProlongedInteractionState(g_status.battleCharacter, active, entityId)) {
        g_status.interactionActive = active;
        g_status.interactionEntityId = entityId;
    }

    Vec3 srvPos{};
    if (!ReadReplicatedServerPosition(g_status.battleCharacter, srvPos)) {
        g_hasServerProgressSample = false;
        return;
    }
    g_status.serverPos = srvPos;
    g_status.hasServerPos = true;

    const Vec3 refPos = g_hasNoclipPos ? g_noclipPos : g_status.playerPos;
    const float dx = refPos.x - srvPos.x;
    const float dy = refPos.y - srvPos.y;
    const float dz = refPos.z - srvPos.z;
    g_status.serverDesyncDist = std::sqrt(dx * dx + dy * dy + dz * dz);

    const float horizDist = std::hypot(dx, dz);
    const ULONGLONG now = GetTickCount64();
    if (!g_cfg.noclipEnabled || horizDist <= 1.25f || g_status.interactionActive) {
        g_lastServerProgressPos = srvPos;
        g_lastServerProgressMs = now;
        g_hasServerProgressSample = true;
        g_status.serverBlocked = false;
        return;
    }
    if (!g_hasServerProgressSample) {
        g_lastServerProgressPos = srvPos;
        g_lastServerProgressMs = now;
        g_hasServerProgressSample = true;
        return;
    }
    const float moved = std::hypot(srvPos.x - g_lastServerProgressPos.x, srvPos.z - g_lastServerProgressPos.z);
    if (moved >= 0.08f) {
        g_lastServerProgressPos = srvPos;
        g_lastServerProgressMs = now;
        g_status.serverBlocked = false;
    } else if (now - g_lastServerProgressMs >= 450) {
        g_status.serverBlocked = true;
    }
}

void WriteBattleInputSteering(void* battleInputModel, void* playerMoveInputModel) {
    if (!battleInputModel) return;
    if (!LocalNoclipActive() || !g_cfg.noclipServerSync) return;

    Vec2 move{0.0f, 0.0f};
    bool wantSprint = false;

    // Hold server character completely stationary while breaching a cabinet or taking cash,
    // or once horizontally aligned, so server StopActionsOnMoveSystem never cancels it.
    if (!g_status.interactionActive && g_status.hasServerPos && g_hasNoclipPos) {
        const float dx = g_noclipPos.x - g_status.serverPos.x;
        const float dz = g_noclipPos.z - g_status.serverPos.z;
        const float horizDist = std::hypot(dx, dz);
        if (horizDist > 0.12f) {
            float fwdX = 0.0f, fwdZ = 1.0f, rightX = 1.0f, rightZ = 0.0f;
            GetHorizontalLookBasis(fwdX, fwdZ, rightX, rightZ);
            const float localRight = dx * rightX + dz * rightZ;
            const float localFwd = dx * fwdX + dz * fwdZ;
            const float len = std::hypot(localRight, localFwd);
            if (len > 0.0001f) {
                const float scale = horizDist < 0.6f ? (horizDist / 0.6f) : 1.0f;
                move.x = (localRight / len) * scale;
                move.y = (localFwd / len) * scale;
                wantSprint = (horizDist > 1.25f) && ((localFwd / len) > 0.55f);
            }
        }
    }

    il2cpp::SafeWrite<Vec2>(battleInputModel, offsets::field::BattleInput_MoveDirection, move);
    if (playerMoveInputModel) {
        il2cpp::SafeWrite<Vec2>(playerMoveInputModel, offsets::field::PlayerMovementInput_Move, move);
    }
    if (void* sprintDesc = GetSprintDescription(wantSprint)) {
        il2cpp::SafeWrite<void*>(battleInputModel, offsets::field::BattleInput_SprintInput, sprintDesc);
    }
    g_steeringAppliedLastTick = true;
}

void ClearBattleInputSteeringIfNeeded() {
    if (!g_steeringAppliedLastTick) return;
    g_steeringAppliedLastTick = false;
    if (!g_status.battleModel) return;
    void* battleInput = nullptr;
    if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(g_status.battleModel) +
            offsets::field::BattleModel_BattleInputModel, &battleInput) && battleInput) {
        const Vec2 zero{0.0f, 0.0f};
        il2cpp::SafeWrite<Vec2>(battleInput, offsets::field::BattleInput_MoveDirection, zero);
    }
    void* playerMove = nullptr;
    if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(g_status.battleModel) +
            offsets::field::BattleModel_PlayerMovementInput, &playerMove) && playerMove) {
        const Vec2 zero{0.0f, 0.0f};
        il2cpp::SafeWrite<Vec2>(playerMove, offsets::field::PlayerMovementInput_Move, zero);
    }
}

void SyncLocalLastPosition(const Vec3& pos) {
    void* battleChar = g_status.battleCharacter;
    if (!battleChar || !g_status.hasLocalPlayer) return;
    void* lastPos = nullptr;
    if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(battleChar) + offsets::field::BattleChar_LastPosition, &lastPos) &&
        lastPos && FindObjectMethod(lastPos, RR_S("get_X").c_str(), 0)) {
        il2cpp::SafeWrite<Vec3>(lastPos, offsets::field::LastPosition_X, pos);
    }
}

void StabilizeLocalGroundedState(const Vec3& pos) {
    void* battleChar = g_status.battleCharacter;
    if (!battleChar || !g_status.hasLocalPlayer || !il2cpp::g_api.initialized) return;

    if (g_cfg.zeroGravityInNoclip) {
        void* velModel = nullptr;
        if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(battleChar) + offsets::field::BattleChar_Velocity, &velModel) && velModel) {
            il2cpp::SafeWrite<float>(velModel, offsets::field::CharVelocity_X, 0.0f);
            il2cpp::SafeWrite<float>(velModel, offsets::field::CharVelocity_Y, 0.0f);
            il2cpp::SafeWrite<float>(velModel, offsets::field::CharVelocity_Z, 0.0f);
        }
    }

    // Keep CharacterControllerGroundModel and CharacterControllerState grounded while
    // noclipping so BattleCharacterInterruptionsByCharacterControllerSystem, breach/unlock
    // handlers, and target providers never treat the player as falling/airborne.
    void* groundModel = nullptr;
    if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(battleChar) + offsets::field::BattleChar_GroundModel, &groundModel) &&
        groundModel && FindObjectMethod(groundModel, RR_S("get_GroundFound").c_str(), 0)) {
        uint8_t found = 0;
        if (!il2cpp::SafeRead<uint8_t>(groundModel, offsets::field::CharGround_Found, &found) || found == 0) {
            const Vec3 up{0.0f, 1.0f, 0.0f};
            il2cpp::SafeWrite<uint8_t>(groundModel, offsets::field::CharGround_Found, 1);
            il2cpp::SafeWrite<Vec3>(groundModel, offsets::field::CharGround_Point, pos);
            il2cpp::SafeWrite<Vec3>(groundModel, offsets::field::CharGround_Normal, up);
        }
    }

    if (void* groundedDesc = GetGroundedStateDescription()) {
        void* stateModel = nullptr;
        if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(battleChar) + offsets::field::BattleChar_ControllerState, &stateModel) && stateModel) {
            SetPrimitiveObjectValue(stateModel, groundedDesc);
        }
    }

    if (void* timeFallingModel = InvokeZeroArgGetter(battleChar, RR_S("get_TimeFalling").c_str())) {
        SetPrimitiveFloatValue(timeFallingModel, 0.0f);
    }
}

void WriteClientSetMovement(void* setMov, const Vec3& pos) {
    if (!setMov) return;
    il2cpp::SafeWrite<float>(setMov, offsets::field::SetMovementModel_X, pos.x);
    il2cpp::SafeWrite<float>(setMov, offsets::field::SetMovementModel_Y, pos.y);
    il2cpp::SafeWrite<float>(setMov, offsets::field::SetMovementModel_Z, pos.z);
    il2cpp::SafeWrite<float>(setMov, offsets::field::SetMovementModel_Vx, 0.0f);
    il2cpp::SafeWrite<float>(setMov, offsets::field::SetMovementModel_Vz, 0.0f);
}

void RestoreLocalNoclipPositionIfDrifted(const Vec3& desired) {
    if (!LocalNoclipActive() || !g_status.hasLocalPlayer || !g_status.battleCharacter) return;
    // During an active prolonged interaction (breach / cash pickup), if the server body is already
    // within close range and the player is not actively flying away, keep the server's exact
    // reconciled position so client and server stay locked together until completion.
    if (g_status.interactionActive && !g_noclipMoving && g_status.hasServerPos) {
        const float dx = g_status.serverPos.x - desired.x;
        const float dy = g_status.serverPos.y - desired.y;
        const float dz = g_status.serverPos.z - desired.z;
        if (dx * dx + dy * dy + dz * dz <= 0.45f * 0.45f) {
            g_noclipPos = g_status.serverPos;
            StabilizeLocalGroundedState(g_noclipPos);
            SyncLocalLastPosition(g_noclipPos);
            return;
        }
    }
    StabilizeLocalGroundedState(desired);
    SyncLocalLastPosition(desired);
    Vec3 current{};
    void* serverTransform = nullptr;
    if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(g_status.battleCharacter) +
            offsets::field::BattleChar_Transform, &serverTransform) &&
        serverTransform && il2cpp::ReadTransformPos(serverTransform, current)) {
        const float dx = current.x - desired.x;
        const float dy = current.y - desired.y;
        const float dz = current.z - desired.z;
        if (dx * dx + dy * dy + dz * dz > 0.000001f) {
            TeleportTo(desired);
            return;
        }
    }
    if (g_status.clientCharacter) {
        void* setMov = nullptr;
        if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(g_status.clientCharacter) +
                offsets::field::ClientChar_SetMovement, &setMov) && setMov) {
            WriteClientSetMovement(setMov, desired);
        }
    }
}

__declspec(noinline) bool ApplyPhysicsMovement(const PhysicsMovement& movement,const Vec3& position) {
    const Quat orientation{0,0,0,1};
    const Vec3 zero{};
    return il2cpp::RunGuarded([&]() {
        movement.awake(movement.scene,movement.body,movement.awakeMethod);
        movement.setVelocity(movement.scene,movement.body,&zero,movement.velocityMethod);
        movement.warp(movement.scene,movement.body,&position,&orientation,movement.warpMethod);
    });
}

void HandleContactImpl(
    size_t idx,
    void* thisPtr,
    uint64_t bodyId1,
    int32_t bodyType1,
    uint64_t bodyId2,
    int32_t bodyType2,
    void* result,
    const void* method)
{
    if (!g_inGroundSphereCast && LocalNoclipActive() && result &&
        (IsLocalPlayerBodyId(bodyId1) || IsLocalPlayerBodyId(bodyId2))) {
        if (g_cfg.noclipThroughWalls || g_cfg.noclipThroughDoors) {
            if (!g_cfg.disableTriggerContacts && idx < 6 && oBroadPhase[idx]) {
                oBroadPhase[idx](thisPtr, bodyId1, bodyType1, bodyId2, bodyType2, result, method);
            }
            il2cpp::SafeWrite<uint8_t>(result, offsets::field::ContactInfo_IsShouldContact, 0);
            if (g_cfg.disableTriggerContacts) {
                il2cpp::SafeWrite<uint8_t>(result, offsets::field::ContactInfo_IsTriggerContact, 0);
            }
            g_status.broadPhaseFilteredCount++;
            return;
        }
    }

    if (idx < 6 && oBroadPhase[idx]) {
        oBroadPhase[idx](thisPtr, bodyId1, bodyType1, bodyId2, bodyType2, result, method);
    }
}

template <size_t Idx>
void Hook_HandleContact(
    void* thisPtr,
    uint64_t bodyId1,
    int32_t bodyType1,
    uint64_t bodyId2,
    int32_t bodyType2,
    void* result,
    const void* method)
{
    // Fast pass-through when noclip is inactive: zero fault-guard overhead.
    if (!LocalNoclipActive()) {
        if (Idx < 6 && oBroadPhase[Idx]) oBroadPhase[Idx](thisPtr, bodyId1, bodyType1, bodyId2, bodyType2, result, method);
        return;
    }
    HandleContactImpl(Idx, thisPtr, bodyId1, bodyType1, bodyId2, bodyType2, result, method);
}

void Hook_SimPrevTicksUpdate(void* thisPtr, const void* method) {
    const bool keepLocalPos = LocalNoclipActive() && g_cfg.suppressReconciliation && g_hasNoclipPos;
    const Vec3 desired = g_noclipPos;
    if (oSimPrevTicksUpdate) oSimPrevTicksUpdate(thisPtr, method);
    if (keepLocalPos) il2cpp::RunGuarded([&]() { RestoreLocalNoclipPositionIfDrifted(desired); });
}

void Hook_SimNewTickUpdate(void* thisPtr, const void* method) {
    const bool active = LocalNoclipActive();
    const bool keepLocalPos = active && g_cfg.suppressReconciliation && g_hasNoclipPos;
    const Vec3 desired = g_noclipPos;
    if (oSimNewTickUpdate) oSimNewTickUpdate(thisPtr, method);
    if (keepLocalPos) {
        il2cpp::RunGuarded([&]() { RestoreLocalNoclipPositionIfDrifted(desired); });
    } else if (active) {
        il2cpp::RunGuarded([]() { StabilizeLocalGroundedState(g_status.playerPos); });
    }
}

void Hook_MovementInterpUpdate(void* thisPtr, const void* method) {
    if (LocalNoclipActive() && g_cfg.suppressPositionOffsetLerp && g_hasNoclipPos &&
        thisPtr && g_status.clientCharacter) {
        void* interpSetMov = nullptr;
        void* localSetMov = nullptr;
        if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(thisPtr) +
                offsets::field::MovementInterp_SetMovement, &interpSetMov) &&
            interpSetMov &&
            il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(g_status.clientCharacter) +
                offsets::field::ClientChar_SetMovement, &localSetMov) &&
            interpSetMov == localSetMov) {
            WriteClientSetMovement(localSetMov, g_noclipPos);
            return;
        }
    }
    if (oMovementInterpUpdate) oMovementInterpUpdate(thisPtr, method);
}

void Hook_PlayerMovementInterpUpdate(void* thisPtr, const void* method) {
    if (LocalNoclipActive() && g_cfg.suppressPositionOffsetLerp && g_hasNoclipPos && thisPtr) {
        void* setMov = nullptr;
        if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(thisPtr) +
                offsets::field::PlayerMovementInterp_SetMovement, &setMov) && setMov) {
            WriteClientSetMovement(setMov, g_noclipPos);
            return;
        }
    }
    if (oPlayerMovementInterpUpdate) oPlayerMovementInterpUpdate(thisPtr, method);
}

void Hook_JumpInputUpdate(void* thisPtr, const void* method) {
    if (LocalNoclipActive() && g_cfg.noclipFlyMode) return;
    if (oJumpInputUpdate) oJumpInputUpdate(thisPtr, method);
}

void Hook_CrouchInputUpdate(void* thisPtr, const void* method) {
    if (LocalNoclipActive() && g_cfg.noclipFlyMode) return;
    if (oCrouchInputUpdate) oCrouchInputUpdate(thisPtr, method);
}

void Hook_MoveShooterInputUpdate(void* thisPtr, const void* method) {
    if (LocalNoclipActive() && g_cfg.noclipServerSync && thisPtr) {
        void* battleInput = nullptr;
        void* playerMove = nullptr;
        il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(thisPtr) +
            offsets::field::MoveShooterInput_BattleInput, &battleInput);
        il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(thisPtr) +
            offsets::field::MoveShooterInput_PlayerMovement, &playerMove);
        if (battleInput) {
            il2cpp::RunGuarded([&]() { WriteBattleInputSteering(battleInput, playerMove); });
            return;
        }
    }
    if (oMoveShooterInputUpdate) oMoveShooterInputUpdate(thisPtr, method);
}

void Hook_GroundSphereCastTick(void* thisPtr, void* tick, const void* method) {
    const bool active = LocalNoclipActive();
    if (!active) {
        if (oGroundSphereCastTick) oGroundSphereCastTick(thisPtr, tick, method);
        return;
    }
    const bool prevGuard = g_inGroundSphereCast;
    g_inGroundSphereCast = true;
    if (oGroundSphereCastTick) oGroundSphereCastTick(thisPtr, tick, method);
    g_inGroundSphereCast = prevGuard;
    il2cpp::RunGuarded([]() {
        StabilizeLocalGroundedState(g_hasNoclipPos ? g_noclipPos : g_status.playerPos);
    });
}

void Hook_StateByGroundTick(void* thisPtr, void* tick, const void* method) {
    if (oStateByGroundTick) oStateByGroundTick(thisPtr, tick, method);
    if (LocalNoclipActive()) {
        il2cpp::RunGuarded([]() {
            StabilizeLocalGroundedState(g_hasNoclipPos ? g_noclipPos : g_status.playerPos);
        });
    }
}

void Hook_StateInAirTick(void* thisPtr, void* tick, const void* method) {
    if (oStateInAirTick) oStateInAirTick(thisPtr, tick, method);
    if (LocalNoclipActive()) {
        il2cpp::RunGuarded([]() {
            StabilizeLocalGroundedState(g_hasNoclipPos ? g_noclipPos : g_status.playerPos);
        });
    }
}

void Hook_StuckInFallingTick(void* thisPtr, void* tick, const void* method) {
    if (oStuckInFallingTick) oStuckInFallingTick(thisPtr, tick, method);
    if (LocalNoclipActive()) {
        il2cpp::RunGuarded([]() {
            StabilizeLocalGroundedState(g_hasNoclipPos ? g_noclipPos : g_status.playerPos);
        });
    }
}

void Hook_InterruptByControllerTick(void* thisPtr, void* tick, const void* method) {
    if (LocalNoclipActive()) {
        il2cpp::RunGuarded([]() {
            StabilizeLocalGroundedState(g_hasNoclipPos ? g_noclipPos : g_status.playerPos);
        });
    }
    if (oInterruptByControllerTick) oInterruptByControllerTick(thisPtr, tick, method);
}

void Hook_StopActionsOnMoveTick(void* thisPtr, void* tick, const void* method) {
    if (LocalNoclipActive() && !g_noclipMoving && g_status.hasLocalPlayer && g_status.battleCharacter) {
        il2cpp::RunGuarded([]() {
            const Vec3 pos = g_hasNoclipPos ? g_noclipPos : g_status.playerPos;
            SyncLocalLastPosition(pos);
            StabilizeLocalGroundedState(pos);
            if (void* movIntent = InvokeZeroArgGetter(g_status.battleCharacter, RR_S("get_HasMovementIntention").c_str())) {
                SetPrimitiveBoolValue(movIntent, false);
            }
            if (g_status.interactionActive && g_cfg.noclipServerSync && g_status.battleModel) {
                void* battleInput = nullptr;
                if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(g_status.battleModel) +
                        offsets::field::BattleModel_BattleInputModel, &battleInput) && battleInput) {
                    const Vec2 zero{0.0f, 0.0f};
                    il2cpp::SafeWrite<Vec2>(battleInput, offsets::field::BattleInput_MoveDirection, zero);
                }
            }
        });
    }
    if (oStopActionsOnMoveTick) oStopActionsOnMoveTick(thisPtr, tick, method);
}

void Hook_PredPosUpdaterUpdate(void* thisPtr, const void* method) {
    if (LocalNoclipActive() && g_cfg.suppressPositionOffsetLerp && thisPtr) {
        void* character = nullptr;
        int32_t id = 0;
        if (il2cpp::SafeRead<void*>(thisPtr,kPredictionCharacterOffset,&character) &&
            il2cpp::SafeRead<int32_t>(character,offsets::field::BattleChar_Id,&id) && id == g_status.playerEntityId) {
            Vec3 zero{};
            if (il2cpp::SafeWrite<Vec3>(thisPtr, offsets::field::PredPosUpdater_OffsetVec, zero)) return;
        }
    }
    if (oPredPosUpdaterUpdate) oPredPosUpdaterUpdate(thisPtr, method);
}

bool Hook_NeedUpdateCharacter(void* thisPtr, void* charModel, void* dataModel, int64_t tickIndex, const void* method) {
    if (LocalNoclipActive() && g_cfg.suppressReconciliation && charModel && g_status.hasLocalPlayer) {
        int32_t cid = 0;
        if (il2cpp::SafeRead<int32_t>(charModel, offsets::field::BattleChar_Id, &cid) && cid == g_status.playerEntityId) {
            return false;
        }
    }
    return oNeedUpdateCharacter ? oNeedUpdateCharacter(thisPtr, charModel, dataModel, tickIndex, method) : true;
}

bool Hook_IsNeedReconciliation(void* thisPtr, const void* method) {
    return oIsNeedReconciliation ? oIsNeedReconciliation(thisPtr, method) : false;
}

void Hook_UpdateCharsUpdaterUpdate(void* thisPtr, const void* method) {
    const bool keepLocalPos = LocalNoclipActive() && g_cfg.suppressReconciliation && g_hasNoclipPos;
    const Vec3 desired = g_noclipPos;
    if (oUpdateCharsUpdaterUpdate) oUpdateCharsUpdaterUpdate(thisPtr, method);
    if (keepLocalPos) il2cpp::RunGuarded([&]() { RestoreLocalNoclipPositionIfDrifted(desired); });
}

void ApplyNoclipMovement(float dt) {
    if (!g_cfg.noclipEnabled || !g_cfg.noclipFlyMode || !g_status.hasLocalPlayer || !g_status.battleCharacter) {
        g_hasNoclipPos = false;
        g_noclipMoving = false;
        return;
    }

    if (!std::isfinite(dt) || !std::isfinite(g_cfg.flySpeed) || !std::isfinite(g_cfg.fastMultiplier) ||
        g_cfg.flySpeed <= 0 || g_cfg.fastMultiplier <= 0) {
        PauseNoclip("movement timing or speed is invalid"); return;
    }

    if (!g_hasNoclipPos) {
        g_noclipPos = g_status.playerPos;
        g_hasNoclipPos = true;
    }

    // Keep velocity cleared and grounded state stable while floating so
    // gravity ticks never jitter the character or interrupt cabinet opening.
    StabilizeLocalGroundedState(g_noclipPos);

    // Do not read flight movement keys while menu or another app holds focus
    HWND fg = GetForegroundWindow();
    DWORD fgPid = 0;
    if (fg) GetWindowThreadProcessId(fg, &fgPid);
    bool focused = (fgPid == GetCurrentProcessId());

    Vec3 move{};
    if (focused && !g_cfg.menuOpen) {
        Vec3 fwd{ 0.0f, 0.0f, 1.0f }, right{ 1.0f, 0.0f, 0.0f }, up{ 0.0f, 1.0f, 0.0f }, camPos{};
        if (!il2cpp::GetMainCameraBasis(fwd, right, up, camPos)) {
            fwd = Vec3{ 0.0f, 0.0f, 1.0f };
            right = Vec3{ 1.0f, 0.0f, 0.0f };
        }

        if (rr::input::IsKeyDown('W', g_cfg.protectedLaunch)) { move.x += fwd.x; move.y += fwd.y; move.z += fwd.z; }
        if (rr::input::IsKeyDown('S', g_cfg.protectedLaunch)) { move.x -= fwd.x; move.y -= fwd.y; move.z -= fwd.z; }
        if (rr::input::IsKeyDown('D', g_cfg.protectedLaunch)) { move.x += right.x; move.y += right.y; move.z += right.z; }
        if (rr::input::IsKeyDown('A', g_cfg.protectedLaunch)) { move.x -= right.x; move.y -= right.y; move.z -= right.z; }
        if (rr::input::IsKeyDown(VK_SPACE, g_cfg.protectedLaunch)) { move.y += 1.0f; }
        if (rr::input::IsKeyDown(VK_LCONTROL, g_cfg.protectedLaunch) || rr::input::IsKeyDown('C', g_cfg.protectedLaunch)) { move.y -= 1.0f; }

        float lenSq = move.x * move.x + move.y * move.y + move.z * move.z;
        g_noclipMoving = lenSq > 0.0001f;
        if (g_noclipMoving) {
            float invLen = 1.0f / std::sqrt(lenSq);
            float spd = g_cfg.flySpeed * (rr::input::IsKeyDown(VK_LSHIFT, g_cfg.protectedLaunch) ? g_cfg.fastMultiplier : 1.0f);
            move.x = move.x * invLen * spd * dt;
            move.y = move.y * invLen * spd * dt;
            move.z = move.z * invLen * spd * dt;
        }
    } else {
        g_noclipMoving = false;
    }

    const Vec3 destination{g_noclipPos.x + move.x,g_noclipPos.y + move.y,g_noclipPos.z + move.z};
    const float dx = destination.x - g_status.playerPos.x, dy = destination.y - g_status.playerPos.y,
        dz = destination.z - g_status.playerPos.z;
    if (dx * dx + dy * dy + dz * dz <= 0.000001f) return;
    if (!TeleportTo(destination)) PauseNoclip("local position could not be updated safely");
}

void Hook_UpdateCursorLockMode(void* thisPtr, const void* method) {
    if (g_cfg.menuOpen && !g_unloadRequested.load(std::memory_order_acquire)) {
        il2cpp::ForceCursorMenuState(true);
        if (thisPtr) {
            il2cpp::SafeWrite<int32_t>(thisPtr, offsets::field::BuiltInUpdater_LastCursorLockMode, -1);
        }
        return;
    }
    if (oUpdateCursorLockMode) oUpdateCursorLockMode(thisPtr, method);
}

void Hook_UnityEntryUpdate(void* thisPtr, const void* method) {
    if (oUnityEntryUpdate) oUnityEntryUpdate(thisPtr, method);
    rr::input::PollWindowThread(nullptr);
    g_lastUnityEntryTickMs.store(GetTickCount64(), std::memory_order_relaxed);
    OnMainThreadTick(thisPtr);
}

void Hook_BuiltInUpdaterUpdate(void* thisPtr, const void* method) {
    if (oBuiltInUpdaterUpdate) oBuiltInUpdaterUpdate(thisPtr, method);
    if (g_unloadRequested.load(std::memory_order_acquire)) {
        OnMainThreadTick(nullptr);
        return;
    }
    if (g_cfg.menuOpen) {
        il2cpp::ForceCursorMenuState(true);
        if (thisPtr) {
            il2cpp::SafeWrite<int32_t>(thisPtr, offsets::field::BuiltInUpdater_LastCursorLockMode, -1);
        }
    }
    const ULONGLONG now = GetTickCount64();
    const ULONGLONG lastEntry = g_lastUnityEntryTickMs.load(std::memory_order_relaxed);
    if (lastEntry == 0 || now - lastEntry > 250) {
        OnMainThreadTick(nullptr);
    }
}

void PatchClassSlotMinimal(
    il2cpp::Il2CppClass* cls,
    il2cpp::Il2CppClass* ifaceA,
    il2cpp::Il2CppClass* ifaceB,
    const il2cpp::MethodInfo* method,
    void* detour,
    void** origOut)
{
    if (!cls || !method) return;
    il2cpp::PatchClassVirtualSlot(cls, method, detour, origOut);
    if (ifaceA) il2cpp::PatchClassInterfaceSlot(cls, ifaceA, 0, detour, origOut, method);
    if (ifaceB) il2cpp::PatchClassInterfaceSlot(cls, ifaceB, 0, detour, origOut, method);
    if (!g_cfg.protectedLaunch) il2cpp::SetMethodPointer(method, detour, origOut);
}

void InstallNoclipFeatureHooks() {
    uintptr_t gaBase = il2cpp::g_api.base;
    if (!gaBase) return;
    auto* iUpdater = il2cpp::FindClassAnyImage(RR_S("Core.Updater"), RR_S("IUpdater"));

    auto* iBroadPhase = il2cpp::FindClass(RR_S("Models.dll"), RR_S("Models.Physics.BroadPhase.BroadPhaseCallbacks"), RR_S("IBroadPhaseCallback"));
    bool bpOk = g_status.broadPhaseHooksActive;
    auto patchBroadPhase = [&](const char* img, const char* ns, const char* name, void* hookFn, size_t slotIdx) {
        auto* cls = il2cpp::FindClass(img, ns, name);
        if (!cls) return;
        const auto* m = il2cpp::FindMethod(cls, RR_S("HandleContact"), 5);
        if (!m) return;
        bool patched = il2cpp::PatchClassVirtualSlot(cls, m, hookFn, reinterpret_cast<void**>(&oBroadPhase[slotIdx]));
        if (iBroadPhase && il2cpp::PatchClassInterfaceSlot(cls, iBroadPhase, 0, hookFn, reinterpret_cast<void**>(&oBroadPhase[slotIdx]), m)) {
            patched = true;
        }
        if (!g_cfg.protectedLaunch &&
            il2cpp::SetMethodPointer(m, hookFn, reinterpret_cast<void**>(&oBroadPhase[slotIdx]))) patched = true;
        if (patched) bpOk = true;
    };
    patchBroadPhase(RR_S("Client.dll"), RR_S("ClientCore.Physics.BroadPhase.BroadPhaseCallbacks"), RR_S("ClientShooterBroadPhaseCallback"), reinterpret_cast<void*>(&Hook_HandleContact<0>), 0);
    patchBroadPhase(RR_S("Models.dll"), RR_S("Models.Physics.BroadPhase.BroadPhaseCallbacks"),     RR_S("ShooterBroadPhaseCallback"),       reinterpret_cast<void*>(&Hook_HandleContact<1>), 1);
    patchBroadPhase(RR_S("Models.dll"), RR_S("Models.Physics.BroadPhase.BroadPhaseCallbacks"),     RR_S("HubBroadPhaseCallback"),           reinterpret_cast<void*>(&Hook_HandleContact<2>), 2);
    patchBroadPhase(RR_S("Models.dll"), RR_S("Models.Physics.BroadPhase.BroadPhaseCallbacks"),     RR_S("PrisonBroadPhaseCallback"),        reinterpret_cast<void*>(&Hook_HandleContact<3>), 3);
    patchBroadPhase(RR_S("Models.dll"), RR_S("Models.Physics.BroadPhase.BroadPhaseCallbacks"),     RR_S("DefaultBroadPhaseCallback"),       reinterpret_cast<void*>(&Hook_HandleContact<4>), 4);
    patchBroadPhase(RR_S("Models.dll"), RR_S("Models.Physics.BroadPhase.BroadPhaseCallbacks"),     RR_S("DefaultPCMBroadPhaseCallback"),    reinterpret_cast<void*>(&Hook_HandleContact<5>), 5);
    g_status.broadPhaseHooksActive = bpOk;

    auto* iSimPrev = il2cpp::FindClass(RR_S("Client.dll"), RR_S("ClientCore.Prediction.SimulatePreviousTicksUpdater"), RR_S("ISimulatePreviousTicksUpdater"));
    if (auto* simPrevCls = il2cpp::FindClass(RR_S("Client.dll"), RR_S("ClientCore.Prediction.SimulatePreviousTicksUpdater"), RR_S("SimulatePreviousTicksUpdater"))) {
        PatchClassSlotMinimal(simPrevCls, iUpdater, iSimPrev, il2cpp::FindMethod(simPrevCls, RR_S("Update"), 0),
            reinterpret_cast<void*>(&Hook_SimPrevTicksUpdate), reinterpret_cast<void**>(&oSimPrevTicksUpdate));
    }

    auto* iSimNew = il2cpp::FindClass(RR_S("Client.dll"), RR_S("ClientCore.Prediction.SimulateNewTickUpdater"), RR_S("ISimulateNewTickUpdater"));
    if (auto* simNewCls = il2cpp::FindClass(RR_S("Client.dll"), RR_S("ClientCore.Prediction.SimulateNewTickUpdater"), RR_S("SimulateNewTickUpdater"))) {
        PatchClassSlotMinimal(simNewCls, iUpdater, iSimNew, il2cpp::FindMethod(simNewCls, RR_S("Update"), 0),
            reinterpret_cast<void*>(&Hook_SimNewTickUpdate), reinterpret_cast<void**>(&oSimNewTickUpdate));
    }

    if (auto* movInterpCls = il2cpp::FindClass(RR_S("Battle.dll"), RR_S("Game.Battle.EntityModel.BattleCharacter.Movement"), RR_S("MovementInterpolationUpdater"))) {
        PatchClassSlotMinimal(movInterpCls, nullptr, nullptr, il2cpp::FindMethod(movInterpCls, RR_S("OnUpdate"), 0),
            reinterpret_cast<void*>(&Hook_MovementInterpUpdate), reinterpret_cast<void**>(&oMovementInterpUpdate));
    }

    if (auto* playerMovInterpCls = il2cpp::FindClass(RR_S("Battle.dll"), RR_S("Game.Battle.EntityModel.Player.Movement"), RR_S("PlayerMovementInterpolationUpdater"))) {
        PatchClassSlotMinimal(playerMovInterpCls, iUpdater, nullptr, il2cpp::FindMethod(playerMovInterpCls, RR_S("Update"), 0),
            reinterpret_cast<void*>(&Hook_PlayerMovementInterpUpdate), reinterpret_cast<void**>(&oPlayerMovementInterpUpdate));
    }

    if (auto* moveShooterCls = il2cpp::FindClass(RR_S("Battle.dll"), RR_S("Game.Battle.Inputs.Keyboard"), RR_S("MoveShooterKeyboardInputUpdater"))) {
        PatchClassSlotMinimal(moveShooterCls, iUpdater, nullptr, il2cpp::FindMethod(moveShooterCls, RR_S("Update"), 0),
            reinterpret_cast<void*>(&Hook_MoveShooterInputUpdate), reinterpret_cast<void**>(&oMoveShooterInputUpdate));
    }

    if (auto* jumpInputCls = il2cpp::FindClass(RR_S("Battle.dll"), RR_S("Game.Battle.Inputs"), RR_S("JumpInputUpdater"))) {
        PatchClassSlotMinimal(jumpInputCls, iUpdater, nullptr, il2cpp::FindMethod(jumpInputCls, RR_S("Update"), 0),
            reinterpret_cast<void*>(&Hook_JumpInputUpdate), reinterpret_cast<void**>(&oJumpInputUpdate));
    }

    if (auto* crouchInputCls = il2cpp::FindClass(RR_S("Battle.dll"), RR_S("Game.Battle.Inputs"), RR_S("CrouchInputUpdater"))) {
        PatchClassSlotMinimal(crouchInputCls, iUpdater, nullptr, il2cpp::FindMethod(crouchInputCls, RR_S("Update"), 0),
            reinterpret_cast<void*>(&Hook_CrouchInputUpdate), reinterpret_cast<void**>(&oCrouchInputUpdate));
    }

    auto patchEcsSystem = [](const char* sysName, void* hookFn, fnSystemTick* origOut) {
        auto* cls = il2cpp::FindClass(RR_S("Models.dll"), RR_S("Models.Systems"), sysName);
        if (!cls) return;
        PatchClassSlotMinimal(cls, nullptr, nullptr, il2cpp::FindMethod(cls, RR_S("Tick"), 1),
            hookFn, reinterpret_cast<void**>(origOut));
    };
    patchEcsSystem(RR_S("CharacterControllerGroundAndWaterCheckBySphereCastSystem"), reinterpret_cast<void*>(&Hook_GroundSphereCastTick), &oGroundSphereCastTick);
    patchEcsSystem(RR_S("CharacterControllerStateByGroundAndWaterSystem"),           reinterpret_cast<void*>(&Hook_StateByGroundTick),    &oStateByGroundTick);
    patchEcsSystem(RR_S("CharacterControllerStateInAirSystem"),                      reinterpret_cast<void*>(&Hook_StateInAirTick),       &oStateInAirTick);
    patchEcsSystem(RR_S("CharacterControllerStuckInFallingSystem"),                  reinterpret_cast<void*>(&Hook_StuckInFallingTick),   &oStuckInFallingTick);
    patchEcsSystem(RR_S("BattleCharacterInterruptionsByCharacterControllerSystem"),  reinterpret_cast<void*>(&Hook_InterruptByControllerTick), &oInterruptByControllerTick);
    patchEcsSystem(RR_S("StopActionsOnMoveSystem"),                                  reinterpret_cast<void*>(&Hook_StopActionsOnMoveTick), &oStopActionsOnMoveTick);

    if (auto* predPosCls = il2cpp::FindClass(RR_S("Battle.dll"), RR_S("Game.Battle.EntityModel.BattleCharacter.Movement"), RR_S("BattleCharacterPhysicsPredictionPositionUpdater"))) {
        PatchClassSlotMinimal(predPosCls, iUpdater, nullptr, il2cpp::FindMethod(predPosCls, RR_S("Update"), 0),
            reinterpret_cast<void*>(&Hook_PredPosUpdaterUpdate), reinterpret_cast<void**>(&oPredPosUpdaterUpdate));
    }

    auto* updCharsCls = il2cpp::FindClass(RR_S("Client.dll"), RR_S("ClientCore.Updaters"), RR_S("UpdateCharactersRuntimeModelsUpdater"));
    if (updCharsCls) {
        PatchClassSlotMinimal(updCharsCls, iUpdater, nullptr, il2cpp::FindMethod(updCharsCls, RR_S("Update"), 0),
            reinterpret_cast<void*>(&Hook_UpdateCharsUpdaterUpdate), reinterpret_cast<void**>(&oUpdateCharsUpdaterUpdate));
    }

    if (g_cfg.allowInlineFallbacks && !g_cfg.preferDataHooksOnly && !g_cfg.protectedLaunch) {
        const auto* mNeedUpd = updCharsCls ? il2cpp::FindMethod(updCharsCls, RR_S("NeedUpdateCharacter"), 3) : nullptr;
        uintptr_t needUpdTarget = mNeedUpd && il2cpp::GetMethodPointer(mNeedUpd)
            ? reinterpret_cast<uintptr_t>(il2cpp::GetMethodPointer(mNeedUpd))
            : (gaBase + offsets::rva::UpdateCharsRuntimeModelsUpdater_NeedUpdate);
        if (!oNeedUpdateCharacter) {
            hooks::InstallInlineHook(
                needUpdTarget,
                reinterpret_cast<void*>(&Hook_NeedUpdateCharacter),
                reinterpret_cast<void**>(&oNeedUpdateCharacter));
        }

        auto* predSimCls = il2cpp::FindClass(RR_S("Client.dll"), RR_S("ClientCore.Prediction"), RR_S("PredictionSimulationModel"));
        const auto* mIsRecon = predSimCls ? il2cpp::FindMethod(predSimCls, RR_S("IsNeedReconciliation"), 0) : nullptr;
        uintptr_t isReconTarget = mIsRecon && il2cpp::GetMethodPointer(mIsRecon)
            ? reinterpret_cast<uintptr_t>(il2cpp::GetMethodPointer(mIsRecon))
            : (gaBase + offsets::rva::PredictionSimulationModel_IsNeedRecon);
        if (!oIsNeedReconciliation) {
            hooks::InstallInlineHook(
                isReconTarget,
                reinterpret_cast<void*>(&Hook_IsNeedReconciliation),
                reinterpret_cast<void**>(&oIsNeedReconciliation));
        }
    }

    g_status.reconcilHooksActive = (oSimPrevTicksUpdate != nullptr) || (oSimNewTickUpdate != nullptr) ||
        (oMovementInterpUpdate != nullptr) || (oPlayerMovementInterpUpdate != nullptr) ||
        (oPredPosUpdaterUpdate != nullptr) || (oUpdateCharsUpdaterUpdate != nullptr) ||
        (oNeedUpdateCharacter != nullptr);
    if (g_status.broadPhaseHooksActive || g_status.reconcilHooksActive) {
        g_noclipFeatureHooksInstalled.store(true, std::memory_order_release);
    }
}

void UnhookFeatureHooks() {
    hooks::RemovePointerHooksForDetour(reinterpret_cast<void*>(&Hook_HandleContact<0>));
    hooks::RemovePointerHooksForDetour(reinterpret_cast<void*>(&Hook_HandleContact<1>));
    hooks::RemovePointerHooksForDetour(reinterpret_cast<void*>(&Hook_HandleContact<2>));
    hooks::RemovePointerHooksForDetour(reinterpret_cast<void*>(&Hook_HandleContact<3>));
    hooks::RemovePointerHooksForDetour(reinterpret_cast<void*>(&Hook_HandleContact<4>));
    hooks::RemovePointerHooksForDetour(reinterpret_cast<void*>(&Hook_HandleContact<5>));
    for (auto& fn : oBroadPhase) fn = nullptr;
    g_status.broadPhaseHooksActive = false;

    void* const detours[] = {
        reinterpret_cast<void*>(&Hook_SimPrevTicksUpdate),
        reinterpret_cast<void*>(&Hook_SimNewTickUpdate),
        reinterpret_cast<void*>(&Hook_MovementInterpUpdate),
        reinterpret_cast<void*>(&Hook_PlayerMovementInterpUpdate),
        reinterpret_cast<void*>(&Hook_MoveShooterInputUpdate),
        reinterpret_cast<void*>(&Hook_JumpInputUpdate),
        reinterpret_cast<void*>(&Hook_CrouchInputUpdate),
        reinterpret_cast<void*>(&Hook_GroundSphereCastTick),
        reinterpret_cast<void*>(&Hook_StateByGroundTick),
        reinterpret_cast<void*>(&Hook_StateInAirTick),
        reinterpret_cast<void*>(&Hook_StuckInFallingTick),
        reinterpret_cast<void*>(&Hook_InterruptByControllerTick),
        reinterpret_cast<void*>(&Hook_StopActionsOnMoveTick),
        reinterpret_cast<void*>(&Hook_PredPosUpdaterUpdate),
        reinterpret_cast<void*>(&Hook_UpdateCharsUpdaterUpdate),
    };
    for (void* detour : detours) {
        hooks::RemovePointerHooksForDetour(detour);
    }
    oSimPrevTicksUpdate = nullptr;
    oSimNewTickUpdate = nullptr;
    oMovementInterpUpdate = nullptr;
    oPlayerMovementInterpUpdate = nullptr;
    oPredPosUpdaterUpdate = nullptr;
    oJumpInputUpdate = nullptr;
    oCrouchInputUpdate = nullptr;
    oMoveShooterInputUpdate = nullptr;
    oGroundSphereCastTick = nullptr;
    oStateByGroundTick = nullptr;
    oStateInAirTick = nullptr;
    oStuckInFallingTick = nullptr;
    oInterruptByControllerTick = nullptr;
    oStopActionsOnMoveTick = nullptr;
    oUpdateCharsUpdaterUpdate = nullptr;
    g_status.reconcilHooksActive = false;
    g_noclipFeatureHooksInstalled.store(false, std::memory_order_release);
}

} // namespace

void SaveAnchor() {
    if (g_status.hasLocalPlayer) {
        g_status.anchorPos = g_status.playerPos;
        g_status.hasSavedAnchor = true;
    }
}

void RequestTeleport(const Vec3& pos) {
    std::lock_guard<std::mutex> lock(g_actionMutex);
    g_requestedPosition = pos;
    g_teleportPending = true;
}

void RequestSyncToServer() {
    std::lock_guard<std::mutex> lock(g_actionMutex);
    g_syncToServerPending = true;
}

void RequestSafeDoorState(bool unlocked) {
    std::lock_guard<std::mutex> lock(g_actionMutex);
    g_requestedDoorState = unlocked ? 1 : 0;
}

bool SyncToServerPosition() {
    if (!g_status.hasLocalPlayer || !g_status.battleCharacter) return false;
    Vec3 srvPos{};
    if (!ReadReplicatedServerPosition(g_status.battleCharacter, srvPos)) {
        if (!g_status.hasServerPos) return false;
        srvPos = g_status.serverPos;
    }
    g_status.serverPos = srvPos;
    g_status.hasServerPos = true;
    const bool ok = TeleportTo(srvPos);
    if (ok) {
        g_status.serverDesyncDist = 0.0f;
        g_status.serverBlocked = false;
        g_lastServerProgressPos = srvPos;
        g_lastServerProgressMs = GetTickCount64();
        g_hasServerProgressSample = true;
    }
    return ok;
}

void SetMainThreadExtraCallback(void (*callback)()) {
    g_mainThreadExtraCallback.store(callback, std::memory_order_release);
}

bool TeleportTo(const Vec3& pos) {
    if (!std::isfinite(pos.x) || !std::isfinite(pos.y) || !std::isfinite(pos.z)) return false;
    if (!il2cpp::g_api.base || !g_status.hasLocalPlayer || !g_status.battleCharacter)
        return false;

    PhysicsMovement physics{};
    if (g_status.physicsSceneModel) {
        const char* reason = nullptr;
        if (!PreparePhysicsMovement(physics,reason)) {
            if (g_cfg.noclipEnabled) PauseNoclip(reason);
            return false;
        }
    } else if (g_cfg.noclipEnabled) {
        PauseNoclip("physics scene is unavailable"); return false;
    }

    void* battleChar = g_status.battleCharacter;
    void* serverTransform = nullptr;
    bool applied = false;

    if (physics.scene) {
        if (!ApplyPhysicsMovement(physics,pos)) {
            PauseNoclip("physics movement raised an exception"); return false;
        }
        applied = true;
    }

    if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(battleChar) + offsets::field::BattleChar_Transform, &serverTransform) && serverTransform) {
        applied = il2cpp::WriteTransformPos(serverTransform, pos) || applied;
    }
    if (applied) {
        SyncLocalLastPosition(pos);
    }

    if (g_status.clientCharacter) {
        void* clientMovement = nullptr;
        if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(g_status.clientCharacter) + offsets::field::ClientChar_Movement, &clientMovement) && clientMovement) {
            void* clientTransform = nullptr;
            if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(clientMovement) + offsets::field::MovementModel_Transform, &clientTransform) &&
                clientTransform && clientTransform != serverTransform) {
                applied = il2cpp::WriteTransformPos(clientTransform, pos) || applied;
            }
        }
        void* setMov = nullptr;
        if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(g_status.clientCharacter) + offsets::field::ClientChar_SetMovement, &setMov) && setMov) {
            il2cpp::SafeWrite<float>(setMov, offsets::field::SetMovementModel_X, pos.x);
            il2cpp::SafeWrite<float>(setMov, offsets::field::SetMovementModel_Y, pos.y);
            il2cpp::SafeWrite<float>(setMov, offsets::field::SetMovementModel_Z, pos.z);
            il2cpp::SafeWrite<float>(setMov, offsets::field::SetMovementModel_Vx, 0.0f);
            il2cpp::SafeWrite<float>(setMov, offsets::field::SetMovementModel_Vz, 0.0f);
        }
    }

    if (!applied) return false;
    g_status.playerPos = pos;
    if (g_cfg.noclipEnabled) {
        g_noclipPos = pos;
        g_hasNoclipPos = true;
    }
    return true;
}

void SetLocalSafeDoorUnlocked(bool unlocked) {
    if (!il2cpp::g_api.base || !g_status.locationSafeDoorModel) return;
    using fnSetBool = void (*)(void*, bool, const void*);
    const auto* method = FindObjectMethod(g_status.locationSafeDoorModel, RR_S("set_IsUnlocked").c_str(), 1);
    auto pSet = reinterpret_cast<fnSetBool>(il2cpp::GetMethodPointer(method));
    if (!pSet) {
        diagnostics::Log("Safe-door state failed: set_IsUnlocked method unavailable");
        return;
    }
    if (il2cpp::RunGuarded([&]() { pSet(g_status.locationSafeDoorModel, unlocked, method); })) {
        g_status.safeDoorUnlockedState = unlocked;
    } else {
        diagnostics::Log("Safe-door state failed: setter raised an exception");
    }
}

void OnMainThreadTick(void* unityEntry) {
    rr::il2cpp::detail::BeginMemoryAccessEpoch();
    rr::input::PollWindowThread(nullptr);
    g_status.mainThreadId.store(GetCurrentThreadId(), std::memory_order_release);
    g_status.lastMainThreadTickMs.store(GetTickCount64(), std::memory_order_release);
    g_activeNoclipBody.store(kInvalidBody,std::memory_order_release);
    if (g_unloadRequested.load()) {
        aimbot::ShutdownOnMainThread();
        // Lets the chained feature dispatcher clean up Unity-side state on this thread.
        if (auto extra = g_mainThreadExtraCallback.load(std::memory_order_acquire)) extra();
        g_mainThreadCleanupDone.store(true);
        return;
    }
    if (!g_qpcReady) {
        QueryPerformanceFrequency(&g_qpcFreq);
        QueryPerformanceCounter(&g_lastQpc);
        g_qpcReady = true;
    }

    LARGE_INTEGER nowQpc{};
    QueryPerformanceCounter(&nowQpc);
    float dt = static_cast<float>(nowQpc.QuadPart - g_lastQpc.QuadPart) / static_cast<float>(g_qpcFreq.QuadPart);
    g_lastQpc = nowQpc;
    if (!std::isfinite(dt)) dt = 0.016f;
    if (dt < 0.0005f) dt = 0.0005f;
    if (dt > 0.05f) dt = 0.05f;

    il2cpp::UpdateGamePointersOnMainThread(unityEntry);
    eac_guard::MaintainStartupGuard(unityEntry);
    UpdateServerSyncTelemetry();

    Vec3 requestedPosition{};
    bool teleportPending = false;
    bool syncToServerPending = false;
    int doorState = -1;
    {
        std::lock_guard<std::mutex> lock(g_actionMutex);
        teleportPending = g_teleportPending;
        syncToServerPending = g_syncToServerPending;
        requestedPosition = g_requestedPosition;
        doorState = g_requestedDoorState;
        g_teleportPending = false;
        g_syncToServerPending = false;
        g_requestedDoorState = -1;
    }
    if (syncToServerPending) SyncToServerPosition();
    if (teleportPending && !TeleportTo(requestedPosition))
        diagnostics::Log("Teleport failed: local position could not be updated");
    if (doorState >= 0) SetLocalSafeDoorUnlocked(doorState != 0);

    static void* previousCharacter = nullptr;
    if (previousCharacter != g_status.battleCharacter) {
        previousCharacter = g_status.battleCharacter;
        g_hasNoclipPos = false;
        g_hasServerProgressSample = false;
        g_status.hasSavedAnchor = false;
        ClearBattleInputSteeringIfNeeded();
    }

    static bool s_prevNoclip = false;
    static bool s_prevSave = false;
    static bool s_prevLoad = false;

    HWND foreground = GetForegroundWindow();
    DWORD foregroundPid = 0;
    if (foreground) GetWindowThreadProcessId(foreground, &foregroundPid);
    const bool focused = foregroundPid == GetCurrentProcessId();
    if (WasKeyJustPressed(g_cfg.toggleNoclipKey, s_prevNoclip) && focused && !g_cfg.menuOpen) {
        g_cfg.noclipEnabled = !g_cfg.noclipEnabled;
        if (g_cfg.noclipEnabled && g_status.hasLocalPlayer) {
            g_noclipPos = g_status.playerPos;
            g_hasNoclipPos = true;
            if (!g_status.hasSavedAnchor) SaveAnchor();
        } else {
            g_hasNoclipPos = false;
        }
    }
    if (g_cfg.noclipEnabled != g_prevNoclipEnabled) {
        g_prevNoclipEnabled = g_cfg.noclipEnabled;
        if (g_cfg.noclipEnabled && g_status.hasLocalPlayer) {
            g_noclipPos = g_status.hasServerPos ? g_status.serverPos : g_status.playerPos;
            g_hasNoclipPos = true;
            g_hasServerProgressSample = false;
        } else {
            g_hasNoclipPos = false;
            g_hasServerProgressSample = false;
            ClearBattleInputSteeringIfNeeded();
            if (g_status.hasLocalPlayer && g_status.battleCharacter) {
                if (g_cfg.noclipSyncOnDisable && g_status.hasServerPos) {
                    TeleportTo(g_status.serverPos);
                }
                void* velModel = nullptr;
                if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(g_status.battleCharacter) +
                        offsets::field::BattleChar_Velocity, &velModel) && velModel) {
                    il2cpp::SafeWrite<float>(velModel, offsets::field::CharVelocity_X, 0.0f);
                    il2cpp::SafeWrite<float>(velModel, offsets::field::CharVelocity_Y, 0.0f);
                    il2cpp::SafeWrite<float>(velModel, offsets::field::CharVelocity_Z, 0.0f);
                }
            }
        }
    }
    if (WasKeyJustPressed(g_cfg.saveAnchorKey, s_prevSave) && focused && !g_cfg.menuOpen) {
        SaveAnchor();
    }
    if (WasKeyJustPressed(g_cfg.returnAnchorKey, s_prevLoad) && focused && !g_cfg.menuOpen && g_status.hasSavedAnchor) {
        TeleportTo(g_status.anchorPos);
    }

    if (g_cfg.menuOpen) {
        il2cpp::ForceCursorMenuState(true);
    }

    if (g_cfg.noclipEnabled) {
        if (!g_noclipFeatureHooksInstalled.load(std::memory_order_acquire)) {
            InstallNoclipFeatureHooks();
        }
        PhysicsMovement physics{};
        const char* reason = nullptr;
        if (PreparePhysicsMovement(physics,reason))
            g_activeNoclipBody.store(physics.body,std::memory_order_release);
        else PauseNoclip(reason);
    } else {
        g_activeNoclipBody.store(kInvalidBody, std::memory_order_release);
        if (g_cfg.protectedLaunch && g_cfg.lazyNoclipHooks &&
            g_noclipFeatureHooksInstalled.load(std::memory_order_acquire) &&
            !LocalNoclipActive()) {
            UnhookFeatureHooks();
        }
    }
    ApplyNoclipMovement(dt);
    if (LocalNoclipActive() && g_cfg.noclipServerSync && !oMoveShooterInputUpdate && g_status.battleModel) {
        void* battleInput = nullptr;
        void* playerMove = nullptr;
        il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(g_status.battleModel) +
            offsets::field::BattleModel_BattleInputModel, &battleInput);
        il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(g_status.battleModel) +
            offsets::field::BattleModel_PlayerMovementInput, &playerMove);
        if (battleInput) WriteBattleInputSteering(battleInput, playerMove);
    }
    aimbot::OnMainThreadTick();
    if (auto extra = g_mainThreadExtraCallback.load(std::memory_order_acquire)) extra();
}

bool Initialize() {
    uintptr_t gaBase = il2cpp::g_api.base;
    if (!gaBase) return false;

    if (!g_cfg.protectedLaunch) {
        auto* entryCls = il2cpp::FindClass(RR_S("Game.dll"), RR_S("Start"), RR_S("UnityEntry"));
        if (entryCls && !g_status.unityUpdateHookActive) {
            const auto* mUpdate = il2cpp::FindMethod(entryCls, RR_S("Update"), 0);
            if (mUpdate) {
                if (!g_unityUpdateTarget)
                    g_unityUpdateTarget = reinterpret_cast<uintptr_t>(il2cpp::GetMethodPointer(mUpdate));
                g_status.unityUpdateHookActive = il2cpp::SetMethodPointer(
                    mUpdate, reinterpret_cast<void*>(&Hook_UnityEntryUpdate), reinterpret_cast<void**>(&oUnityEntryUpdate));
            }
        }
        if (g_cfg.allowInlineFallbacks && !g_cfg.preferDataHooksOnly && !g_cfg.protectedLaunch) {
            EnsureMainThreadHook();
        }
    }

    auto* iUpdater = il2cpp::FindClassAnyImage(RR_S("Core.Updater"), RR_S("IUpdater"));
    auto* builtInUpdaterCls = il2cpp::FindClass(RR_S("Game.dll"), RR_S("Game"), RR_S("BuiltInUpdater"));
    if (builtInUpdaterCls && !g_builtInUpdaterHooked.load(std::memory_order_acquire)) {
        const auto* mBuiltInUpd = il2cpp::FindMethod(builtInUpdaterCls, RR_S("Update"), 0);
        if (mBuiltInUpd) {
            bool hooked = il2cpp::PatchClassVirtualSlot(builtInUpdaterCls, mBuiltInUpd,
                reinterpret_cast<void*>(&Hook_BuiltInUpdaterUpdate), reinterpret_cast<void**>(&oBuiltInUpdaterUpdate));
            if (iUpdater && il2cpp::PatchClassInterfaceSlot(builtInUpdaterCls, iUpdater, 0,
                reinterpret_cast<void*>(&Hook_BuiltInUpdaterUpdate), reinterpret_cast<void**>(&oBuiltInUpdaterUpdate), mBuiltInUpd)) {
                hooked = true;
            }
            if (hooked) {
                if (!g_cfg.protectedLaunch)
                    il2cpp::SetMethodPointer(mBuiltInUpd,
                        reinterpret_cast<void*>(&Hook_BuiltInUpdaterUpdate), reinterpret_cast<void**>(&oBuiltInUpdaterUpdate));
                g_builtInUpdaterHooked.store(true, std::memory_order_release);
                g_status.unityUpdateHookActive = true;
                diagnostics::Log("Main-thread updater connected (vtable): BuiltInUpdater.Update");
            }
        }
    }

    if (!g_cfg.protectedLaunch || !g_cfg.lazyNoclipHooks || g_cfg.noclipEnabled) {
        InstallNoclipFeatureHooks();
    }

    if (!g_cfg.protectedLaunch && builtInUpdaterCls) {
        const auto* mLock = il2cpp::FindMethod(builtInUpdaterCls, "UpdateCursorLockMode", 0);
        if (mLock) {
            if (!g_cursorUpdateTarget)
                g_cursorUpdateTarget = reinterpret_cast<uintptr_t>(il2cpp::GetMethodPointer(mLock));
            il2cpp::SetMethodPointer(mLock, reinterpret_cast<void*>(&Hook_UpdateCursorLockMode), reinterpret_cast<void**>(&oUpdateCursorLockMode));
        }
    }
    if (g_cursorUpdateTarget && g_cfg.allowInlineFallbacks && !g_cfg.protectedLaunch && !g_cursorInlineInstalled) {
        g_cursorInlineInstalled = hooks::InstallInlineHook(
            g_cursorUpdateTarget,
            reinterpret_cast<void*>(&Hook_UpdateCursorLockMode),
            reinterpret_cast<void**>(&oUpdateCursorLockMode));
    }

    return g_status.unityUpdateHookActive || g_status.broadPhaseHooksActive;
}

bool EnsureMainThreadHook() {
    if (g_status.unityUpdateInlineFallback) return true;
    if (!g_cfg.allowInlineFallbacks || g_cfg.protectedLaunch || !g_unityUpdateTarget) return false;
    bool installed = hooks::InstallInlineHook(g_unityUpdateTarget,
        reinterpret_cast<void*>(&Hook_UnityEntryUpdate), reinterpret_cast<void**>(&oUnityEntryUpdate));
    g_status.unityUpdateInlineFallback = installed;
    if (installed) g_status.unityUpdateHookActive = true;
    diagnostics::Log("Unity update native fallback: %s", installed ? "installed" : "failed");
    return installed;
}

} // namespace rr::noclip

