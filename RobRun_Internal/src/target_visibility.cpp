#include "target_visibility.h"
#include "il2cpp.h"
#include "obf_str.h"
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace rr::target_visibility {
namespace {
using il2cpp::Il2CppClass;
using il2cpp::MethodInfo;
// dump/Models.dll.cs and the installed x64 implementation agree on these layouts.
constexpr uint32_t kSceneData = 0x10, kSceneNative = 0x20, kSceneRaycaster = 0x28;
constexpr uint32_t kWorldScene = 0x10, kWorldBodies = 0x40;
constexpr uint32_t kRayScene = 0x10, kRayBodies = 0x18, kRayHitBoxes = 0x20, kInnerResult = 0x38;
constexpr uint32_t kHitCount = 0x10, kHits = 0x18, kArrayLength = 0x18;
constexpr uint32_t kCharacterId = 0x38, kCharacterBody = 0x50, kBodyValue = 0x10;
constexpr int32_t kMaximumHits = 512;
constexpr float kMinimumLength = 0.01f, kMaximumLength = 1000.0f;
using NewObject = void* (*)(Il2CppClass*);
// Installed x64 GC handles are tagged native slot addresses, not 32-bit IDs.
using ManagedHandle = uintptr_t;
using NewHandle = ManagedHandle (*)(void*, bool);
using GetHandle = void* (*)(ManagedHandle);
using FreeHandle = void (*)(ManagedHandle);
using ValueSize = int32_t (*)(Il2CppClass*, uint32_t*);
using Ctor = void (*)(void*, void*, void*, bool, const MethodInfo*);
using ShotQuery = void (*)(void*, void*, void*, const Vec3*, const Vec3*, float, float, uint64_t, void*, const MethodInfo*);
using RemoveTransparent = void (*)(void*, void*, const MethodInfo*);
using Closest = bool (*)(void*, Vec3*, Vec3*, uint64_t*, float*, int32_t*, uint8_t*, const MethodInfo*);
using EntityId = bool (*)(void*, uint64_t, int32_t*, const MethodInfo*);
struct FailureDetails {
    Stage stage = Stage::Idle;
    char detail[128] = "not queried";
    int64_t expected = -1, actual = -1;
    uint32_t exceptionCode = 0;
};
struct Runtime {
    uintptr_t base = 0;
    DWORD owner = 0;
    Il2CppClass *worldClass = nullptr, *sceneClass = nullptr, *bodiesClass = nullptr, *dataClass = nullptr;
    Il2CppClass *rayClass = nullptr, *resultClass = nullptr;
    Il2CppClass *characterClass = nullptr, *bodyModelClass = nullptr;
    const MethodInfo *ctorMethod = nullptr, *shotMethod = nullptr, *removeTransparentMethod = nullptr,
                   *closestMethod = nullptr, *entityMethod = nullptr;
    NewObject objectNew = nullptr; NewHandle handleNew = nullptr; GetHandle handleGet = nullptr; FreeHandle handleFree = nullptr;
    Ctor ctor = nullptr; ShotQuery shot = nullptr; RemoveTransparent removeTransparent = nullptr;
    Closest closest = nullptr; EntityId entityId = nullptr;
    ManagedHandle handle = 0;
    void *scene = nullptr, *bodies = nullptr;
    ULONGLONG retryAt = 0;
    bool resolved = false, resolving = false, hasResolveFailure = false;
    FailureDetails resolveFailure{};
} g_runtime;
std::atomic<Result> g_result{Result::Unavailable};
std::atomic<uint64_t> g_queries{0}, g_blocked{0}, g_failures{0};
std::atomic<bool> g_ready{false};
std::atomic<Stage> g_stage{Stage::Idle};
std::atomic<const char*> g_detail{"idle"};
char g_detailBuf[128]{};
std::atomic<int64_t> g_expected{-1}, g_actual{-1};
std::atomic<uint32_t> g_exceptionCode{0};

void Mark(Stage stage, const char* detail, int64_t expected = -1, int64_t actual = -1) {
    if (detail) {
        std::snprintf(g_detailBuf, sizeof(g_detailBuf), "%s", detail);
        g_detail.store(g_detailBuf);
    }
    g_expected.store(expected); g_actual.store(actual);
    g_exceptionCode.store(0); g_stage.store(stage);
}
Result Unavailable(Stage stage, const char* detail, int64_t expected = -1, int64_t actual = -1) {
    Mark(stage,detail,expected,actual); return Result::Unavailable;
}
void SaveResolveFailure() {
    auto& dst = g_runtime.resolveFailure;
    dst.stage = g_stage.load();
    const char* cur = g_detail.load();
    std::snprintf(dst.detail, sizeof(dst.detail), "%s", cur ? cur : "");
    dst.expected = g_expected.load();
    dst.actual = g_actual.load();
    dst.exceptionCode = g_exceptionCode.load();
    g_runtime.hasResolveFailure = true;
}
void RestoreResolveFailure() {
    const auto& failure = g_runtime.resolveFailure;
    Mark(failure.stage,failure.detail,failure.expected,failure.actual);
    g_exceptionCode.store(failure.exceptionCode);
}

bool Finite(const Vec3& value) { return std::isfinite(value.x) && std::isfinite(value.y) && std::isfinite(value.z); }
Il2CppClass* ClassOf(void* object) {
    Il2CppClass* result = nullptr;
    return il2cpp::SafeReadPtr(object,reinterpret_cast<void**>(&result)) ? result : nullptr;
}
bool Field(Il2CppClass* type, const char* name, uint32_t expected, const char* detail) {
    Mark(Stage::FieldLayout,detail,expected);
    if (!type || !il2cpp::g_api.class_get_field_from_name || !il2cpp::g_api.field_get_offset) return false;
    auto* field = il2cpp::g_api.class_get_field_from_name(type,name);
    if (!field) return false;
    const auto actual = il2cpp::g_api.field_get_offset(field);
    g_actual.store(static_cast<int64_t>(actual));
    return actual == expected;
}
template<class T> T Export(const char* name) {
    Mark(Stage::ExportBinding,name);
    return reinterpret_cast<T>(il2cpp::GetExportByName(reinterpret_cast<HMODULE>(il2cpp::g_api.base),name));
}
template<class T> bool Method(Il2CppClass* type, const char* name, int arguments, const MethodInfo*& method, T& call) {
    Mark(Stage::MethodBinding,name,arguments);
    method = il2cpp::FindMethod(type,name,arguments);
    call = reinterpret_cast<T>(il2cpp::GetMethodPointer(method));
    return call != nullptr;
}
Il2CppClass* Class(const char* image, const char* ns, const char* name, const char* detail) {
    Mark(Stage::ClassBinding,detail);
    return il2cpp::FindClass(image,ns,name);
}
void Release() {
    if (g_runtime.handle && g_runtime.handleFree && g_runtime.base == il2cpp::g_api.base)
        g_runtime.handleFree(g_runtime.handle);
    g_runtime.handle = 0; g_runtime.scene = g_runtime.bodies = nullptr;
    g_ready.store(false);
}
bool ValidateScratch(void* instance, void* scene, void* bodies, void*& result) {
    void *storedScene = nullptr, *storedBodies = nullptr;
    bool hitBoxes = true;
    Mark(Stage::Scratch, RR_S("RaycastModel runtime class"));
    if (ClassOf(instance) != g_runtime.rayClass) return false;
    Mark(Stage::Scratch, RR_S("RaycastModel._physicsSceneModel"));
    if (!il2cpp::SafeRead<void*>(instance,kRayScene,&storedScene) || storedScene != scene) return false;
    Mark(Stage::Scratch, RR_S("RaycastModel._physicsBodiesModel"));
    if (!il2cpp::SafeRead<void*>(instance,kRayBodies,&storedBodies) || storedBodies != bodies) return false;
    Mark(Stage::Scratch, RR_S("RaycastModel._hitBoxesEnabled"),0);
    if (!il2cpp::SafeRead<bool>(instance,kRayHitBoxes,&hitBoxes)) return false;
    g_actual.store(hitBoxes); if (hitBoxes) return false;
    Mark(Stage::Scratch, RR_S("RaycastModel._innerResult"));
    return il2cpp::SafeRead<void*>(instance,kInnerResult,&result) && ClassOf(result) == g_runtime.resultClass;
}
bool Resolve() {
    auto& r = g_runtime;
    if (!(r.worldClass = Class(RR_S("Battle.dll"),RR_S("Game.Battle"),RR_S("BattleEntitiesModel"),RR_S("Battle.dll:Game.Battle.BattleEntitiesModel")))) return false;
    if (!(r.sceneClass = Class(RR_S("Models.dll"),RR_S("Models.Models.PhysicsScene"),RR_S("PhysicsSceneModel"),RR_S("Models.dll:Models.Models.PhysicsScene.PhysicsSceneModel")))) return false;
    if (!(r.bodiesClass = Class(RR_S("Models.dll"),RR_S("Models.Models.PhysicsBodies"),RR_S("PhysicsBodiesModel"),RR_S("Models.dll:Models.Models.PhysicsBodies.PhysicsBodiesModel")))) return false;
    if (!(r.dataClass = Class(RR_S("Models.dll"),RR_S("Models.Physics.Scene"),RR_S("PhysicsData"),RR_S("Models.dll:Models.Physics.Scene.PhysicsData")))) return false;
    if (!(r.rayClass = Class(RR_S("Models.dll"),RR_S("Models.Models.Raycast"),RR_S("RaycastModel"),RR_S("Models.dll:Models.Models.Raycast.RaycastModel")))) return false;
    if (!(r.resultClass = Class(RR_S("Models.dll"),RR_S("Models.Physics.Utils"),RR_S("RaycastResult"),RR_S("Models.dll:Models.Physics.Utils.RaycastResult")))) return false;
    if (!(r.characterClass = Class(RR_S("Models.dll"),RR_S("Models.Models.BattleCharacter"),RR_S("BattleCharacterModel"),RR_S("Models.dll:Models.Models.BattleCharacter.BattleCharacterModel")))) return false;
    if (!(r.bodyModelClass = Class(RR_S("Models.dll"),RR_S("Models.Models.BodyId"),RR_S("BodyIdModel"),RR_S("Models.dll:Models.Models.BodyId.BodyIdModel")))) return false;
    auto* utils = Class(RR_S("Models.dll"),RR_S("Models.Physics.Utils"),RR_S("RaycastUtils"),RR_S("Models.dll:Models.Physics.Utils.RaycastUtils"));
    if (!utils) return false;
    auto* body = Class(RR_S("Models.dll"),RR_S("Models.Physics.PhysicsBodies"),RR_S("PhysicsBodyId"),RR_S("Models.dll:Models.Physics.PhysicsBodies.PhysicsBodyId"));
    if (!body) return false;
    auto* hit = Class(RR_S("Models.dll"),RR_S("Models.Physics.Utils"),RR_S("RaycastHit"),RR_S("Models.dll:Models.Physics.Utils.RaycastHit"));
    if (!hit) return false;
    const auto size = Export<ValueSize>(RR_S("il2cpp_class_value_size")); uint32_t alignment = 0;
    if (!size) return false;
    Mark(Stage::ValueLayout,RR_S("PhysicsBodyId"),8);
    const auto bodySize = size(body,&alignment);
    g_actual.store(bodySize);
    if (bodySize != 8) return false;
    Mark(Stage::ValueLayout,RR_S("RaycastHit"),44);
    const auto hitSize = size(hit,&alignment);
    g_actual.store(hitSize);
    if (hitSize != 44) return false;
    if (!Field(body,RR_S("Value"),0x10,RR_S("PhysicsBodyId.Value")) || !Field(body,RR_S("Type"),0x14,RR_S("PhysicsBodyId.Type")) ||
        !Field(r.characterClass,RR_S("<Id>k__BackingField"),kCharacterId,RR_S("BattleCharacterModel.Id")) ||
        !Field(r.characterClass,RR_S("<BodyIdModel>k__BackingField"),kCharacterBody,RR_S("BattleCharacterModel.BodyIdModel")) ||
        !Field(r.bodyModelClass,RR_S("<Value>k__BackingField"),kBodyValue,RR_S("BodyIdModel.Value")) ||
        !Field(hit,RR_S("ContactBodyId"),0x10,RR_S("RaycastHit.ContactBodyId")) || !Field(hit,RR_S("ContactSqrDistance"),0x30,RR_S("RaycastHit.ContactSqrDistance")) ||
        !Field(r.worldClass,RR_S("_physicsSceneModel"),kWorldScene,RR_S("BattleEntitiesModel._physicsSceneModel")) || !Field(r.worldClass,RR_S("_physicsBodiesModel"),kWorldBodies,RR_S("BattleEntitiesModel._physicsBodiesModel")) ||
        !Field(r.sceneClass,RR_S("_data"),kSceneData,RR_S("PhysicsSceneModel._data")) || !Field(r.sceneClass,RR_S("_scene"),kSceneNative,RR_S("PhysicsSceneModel._scene")) || !Field(r.sceneClass,RR_S("_raycaster"),kSceneRaycaster,RR_S("PhysicsSceneModel._raycaster")) ||
        !Field(r.rayClass,RR_S("_physicsSceneModel"),kRayScene,RR_S("RaycastModel._physicsSceneModel")) || !Field(r.rayClass,RR_S("_physicsBodiesModel"),kRayBodies,RR_S("RaycastModel._physicsBodiesModel")) ||
        !Field(r.rayClass,RR_S("_hitBoxesEnabled"),kRayHitBoxes,RR_S("RaycastModel._hitBoxesEnabled")) || !Field(r.rayClass,RR_S("_innerResult"),kInnerResult,RR_S("RaycastModel._innerResult")) ||
        !Field(r.resultClass,RR_S("HitCount"),kHitCount,RR_S("RaycastResult.HitCount")) || !Field(r.resultClass,RR_S("Hits"),kHits,RR_S("RaycastResult.Hits"))) return false;
    r.objectNew = Export<NewObject>(RR_S("il2cpp_object_new"));
    if (!r.objectNew) return false;
    r.handleNew = Export<NewHandle>(RR_S("il2cpp_gchandle_new"));
    if (!r.handleNew) return false;
    r.handleGet = Export<GetHandle>(RR_S("il2cpp_gchandle_get_target"));
    if (!r.handleGet) return false;
    r.handleFree = Export<FreeHandle>(RR_S("il2cpp_gchandle_free"));
    return r.objectNew && r.handleNew && r.handleGet && r.handleFree &&
        Method(r.rayClass,RR_S(".ctor"),3,r.ctorMethod,r.ctor) &&
        Method(r.rayClass,RR_S("ShotDirectionRaycast"),8,r.shotMethod,r.shot) &&
        Method(utils,RR_S("RemoveTransparentViewColliders"),2,r.removeTransparentMethod,r.removeTransparent) &&
        Method(utils,RR_S("GetClosestContactFromResult"),7,r.closestMethod,r.closest) &&
        Method(r.bodiesClass,RR_S("TryGetEntityId"),2,r.entityMethod,r.entityId);
}
Result Run(const Vec3& origin, const Vec3& target, int32_t targetEntityId) {
    auto& r = g_runtime;
    if (!il2cpp::g_api.initialized || !il2cpp::g_api.base) return Unavailable(Stage::Runtime,"IL2CPP runtime unavailable");
    if (g_unloadRequested.load()) return Unavailable(Stage::Runtime,"unloading");
    if (!g_status.hasLocalPlayer) return Unavailable(Stage::Player,"local actor unavailable");
    if (!g_status.battleEntities) return Unavailable(Stage::Player,"battle entities unavailable");
    if (!g_status.physicsSceneModel) return Unavailable(Stage::Player,"physics scene unavailable");
    if (!g_status.battleCharacter) return Unavailable(Stage::Player,"battle character unavailable");
    if (g_status.playerBodyValue < 0) return Unavailable(Stage::Player,"local physics body unavailable",0,g_status.playerBodyValue);
    if (!Finite(origin) || !Finite(target)) return Unavailable(Stage::Input,"nonfinite segment");
    if (r.base != il2cpp::g_api.base) { Release(); r = {}; r.base = il2cpp::g_api.base; }
    const DWORD thread = GetCurrentThreadId();
    const DWORD mainThread = g_status.mainThreadId.load(std::memory_order_acquire);
    if (mainThread != 0 && thread != mainThread)
        return Unavailable(Stage::Thread,"collision owner thread",mainThread,thread);
    if (r.owner && r.owner != thread) {
        if (mainThread != 0 && thread == mainThread) {
            Release();
            r = {};
            r.base = il2cpp::g_api.base;
        } else {
            return Unavailable(Stage::Thread,"collision owner thread",r.owner,thread);
        }
    }
    if (!r.resolved) {
        const auto now = GetTickCount64();
        if (now < r.retryAt) {
            if (r.hasResolveFailure) RestoreResolveFailure();
            return Result::Unavailable;
        }
        r.retryAt = now + 2000; r.owner = thread;
        r.resolving = true;
        const bool resolved = Resolve();
        r.resolving = false;
        if (!resolved) { SaveResolveFailure(); return Result::Unavailable; }
        r.resolved = true; r.hasResolveFailure = false;
    }
    Mark(Stage::WorldIdentity,RR_S("BattleEntitiesModel runtime class"));
    if (ClassOf(g_status.battleEntities) != r.worldClass) return Result::Unavailable;
    Mark(Stage::WorldIdentity,RR_S("PhysicsSceneModel runtime class"));
    if (ClassOf(g_status.physicsSceneModel) != r.sceneClass) return Result::Unavailable;
    void* localBody = nullptr; int32_t localId = -1, localValue = -1; uint8_t localType = 0;
    Mark(Stage::CharacterIdentity,RR_S("BattleCharacterModel runtime class"));
    if (ClassOf(g_status.battleCharacter) != r.characterClass) return Result::Unavailable;
    Mark(Stage::CharacterIdentity,RR_S("BattleCharacterModel.Id"),g_status.playerEntityId);
    if (!il2cpp::SafeRead<int32_t>(g_status.battleCharacter,kCharacterId,&localId)) return Result::Unavailable;
    g_actual.store(localId); if (localId != g_status.playerEntityId) return Result::Unavailable;
    Mark(Stage::CharacterIdentity,RR_S("BodyIdModel runtime class"));
    if (!il2cpp::SafeRead<void*>(g_status.battleCharacter,kCharacterBody,&localBody) || ClassOf(localBody) != r.bodyModelClass) return Result::Unavailable;
    Mark(Stage::CharacterIdentity,RR_S("BodyIdModel.Value"),g_status.playerBodyValue);
    if (!il2cpp::SafeRead<int32_t>(localBody,kBodyValue,&localValue)) return Result::Unavailable;
    g_actual.store(localValue); if (localValue != g_status.playerBodyValue) return Result::Unavailable;
    Mark(Stage::CharacterIdentity,RR_S("BodyIdModel.Type"),g_status.playerBodyType);
    if (!il2cpp::SafeRead<uint8_t>(localBody,kBodyValue+4,&localType)) return Result::Unavailable;
    g_actual.store(localType); if (localType != g_status.playerBodyType) return Result::Unavailable;
    void *scene = nullptr, *bodies = nullptr, *data = nullptr, *nativeScene = nullptr, *raycaster = nullptr;
    Mark(Stage::SceneContext,RR_S("BattleEntitiesModel._physicsSceneModel"));
    if (!il2cpp::SafeRead<void*>(g_status.battleEntities,kWorldScene,&scene) || scene != g_status.physicsSceneModel) return Result::Unavailable;
    Mark(Stage::SceneContext,RR_S("BattleEntitiesModel._physicsBodiesModel"));
    if (!il2cpp::SafeRead<void*>(g_status.battleEntities,kWorldBodies,&bodies) || ClassOf(bodies) != r.bodiesClass) return Result::Unavailable;
    Mark(Stage::SceneContext,RR_S("PhysicsSceneModel._data"));
    if (!il2cpp::SafeRead<void*>(scene,kSceneData,&data) || ClassOf(data) != r.dataClass) return Result::Unavailable;
    Mark(Stage::SceneContext,RR_S("PhysicsSceneModel._scene"));
    if (!il2cpp::SafeRead<void*>(scene,kSceneNative,&nativeScene) || !nativeScene) return Result::Unavailable;
    Mark(Stage::SceneContext,RR_S("PhysicsSceneModel._raycaster"));
    if (!il2cpp::SafeRead<void*>(scene,kSceneRaycaster,&raycaster) || !raycaster) return Result::Unavailable;
    if (r.scene != scene || r.bodies != bodies) Release();
    if (!r.handle) {
        Mark(Stage::Allocation,RR_S("RaycastModel allocation"));
        void* instance = r.objectNew(r.rayClass);
        if (!instance || ClassOf(instance) != r.rayClass) return Result::Unavailable;
        Mark(Stage::RootHandle,RR_S("RaycastModel GC root"));
        r.handle = r.handleNew(instance,true);
        if (!r.handle) return Result::Unavailable;
        Mark(Stage::Constructor,RR_S("RaycastModel.ctor"));
        r.ctor(instance,scene,bodies,false,r.ctorMethod);
        r.scene = scene; r.bodies = bodies;
    }
    Mark(Stage::RootHandle,RR_S("RaycastModel GC root target"));
    void* instance = r.handleGet(r.handle);
    void* result = nullptr;
    if (!ValidateScratch(instance,scene,bodies,result)) {
        Release(); return Result::Unavailable;
    }
    const Vec3 delta{target.x-origin.x,target.y-origin.y,target.z-origin.z};
    const float length = std::sqrt(delta.x*delta.x + delta.y*delta.y + delta.z*delta.z);
    if (!std::isfinite(length) || length < kMinimumLength || length > kMaximumLength) return Unavailable(Stage::Segment,"segment length out of bounds");
    const Vec3 direction{delta.x/length,delta.y/length,delta.z/length};
    const uint64_t ignoreBody = static_cast<uint32_t>(g_status.playerBodyValue) | (uint64_t{g_status.playerBodyType} << 32);
    // Verified native path 0x48da120: shot filters, then RemoveBrokenColliders,
    // RemoveTakenLootObjects, RemoveAccessEntitiesDisabledColliders. A plain
    // ShotDirectionRaycast still keeps intact transparent-view colliders (faded
    // plot walls, window glass); TargetRaycast strips them afterwards through
    // RemoveTransparentViewColliders, so mirror that before reading the closest
    // contact or every shot through faded plot geometry reports Blocked.
    Mark(Stage::ShotQuery,RR_S("RaycastModel.ShotDirectionRaycast"));
    r.shot(instance,data,nullptr,&origin,&direction,length,0.0f,ignoreBody,result,r.shotMethod);
    r.removeTransparent(result,bodies,r.removeTransparentMethod);
    ++g_queries;
    int32_t count = -1; void* hits = nullptr; uintptr_t capacity = 0;
    Mark(Stage::ResultBuffer,RR_S("RaycastResult.HitCount"),kMaximumHits);
    if (!il2cpp::SafeRead<int32_t>(result,kHitCount,&count)) return Result::Unavailable;
    g_actual.store(count); if (count < 0 || count > kMaximumHits) return Result::Unavailable;
    Mark(Stage::ResultBuffer,RR_S("RaycastResult.Hits"));
    if (!il2cpp::SafeRead<void*>(result,kHits,&hits) || !hits) return Result::Unavailable;
    Mark(Stage::ResultBuffer,RR_S("RaycastResult.Hits capacity"),count);
    if (!il2cpp::SafeRead<uintptr_t>(hits,kArrayLength,&capacity)) return Result::Unavailable;
    g_actual.store(static_cast<int64_t>(capacity));
    if (capacity > kMaximumHits || static_cast<uintptr_t>(count) > capacity) return Result::Unavailable;
    g_ready.store(true);
    if (!count) { Mark(Stage::Complete,"unobstructed segment"); return Result::Clear; }
    Vec3 position{}, normal{}; uint64_t body = 0; float distanceSquared = 0; int32_t hitType = 0; uint8_t surface = 0;
    Mark(Stage::ClosestContact,RR_S("RaycastUtils.GetClosestContactFromResult"));
    if (!r.closest(result,&position,&normal,&body,&distanceSquared,&hitType,&surface,r.closestMethod) ||
        !Finite(position) || !std::isfinite(distanceSquared) || distanceSquared < 0 ||
        distanceSquared > (length + 0.05f)*(length + 0.05f)) return Result::Unavailable;
    int32_t entity = 0;
    Mark(Stage::CollisionOwner,"PhysicsBodiesModel.TryGetEntityId");
    if (targetEntityId && r.entityId(bodies,body,&entity,r.entityMethod) && entity == targetEntityId) {
        Mark(Stage::Complete,"target owns closest collision"); return Result::Clear;
    }
    Mark(Stage::Complete,"obstacle before target");
    return Result::Blocked;
}
}
Result Check(const Vec3& origin, const Vec3& target, int32_t targetEntityId) {
    Result result = Result::Unavailable;
    if (g_cfg.protectedLaunch) {
        if (!il2cpp::RunGuarded([&]() { result = Run(origin, target, targetEntityId); })) {
            g_exceptionCode.store(EXCEPTION_ACCESS_VIOLATION);
            result = Result::Unavailable;
            if (g_runtime.resolving) {
                g_runtime.resolving = false;
                SaveResolveFailure();
            }
        }
    } else {
        __try { result = Run(origin,target,targetEntityId); }
        __except(EXCEPTION_EXECUTE_HANDLER) {
            g_exceptionCode.store(GetExceptionCode()); result = Result::Unavailable;
            if (g_runtime.resolving) {
                g_runtime.resolving = false;
                SaveResolveFailure();
            }
        }
    }
    if (result == Result::Unavailable && g_runtime.handle && !g_runtime.scene) {
        if (!il2cpp::RunGuarded([]() { Release(); })) g_runtime.handle = 0;
    }
    g_result.store(result);
    if (result == Result::Unavailable) { ++g_failures; g_ready.store(false); }
    else if (result == Result::Blocked) ++g_blocked;
    return result;
}
Diagnostics GetDiagnostics() {
    return {g_result.load(),g_queries.load(),g_blocked.load(),g_failures.load(),g_ready.load(),
        g_stage.load(),g_detail.load(),g_expected.load(),g_actual.load(),g_exceptionCode.load()};
}
const char* StateName(Result result) {
    switch(result) { case Result::Clear:return "clear shot path"; case Result::Blocked:return "blocked by collision"; default:return "collision query unavailable"; }
}
const char* StageName(Stage stage) {
    switch (stage) {
        case Stage::Idle:return "idle"; case Stage::Runtime:return "runtime";
        case Stage::Player:return "actor binding"; case Stage::Input:return "input validation";
        case Stage::Thread:return "owner thread"; case Stage::ClassBinding:return "class binding";
        case Stage::ExportBinding:return "export binding"; case Stage::ValueLayout:return "value size";
        case Stage::FieldLayout:return "field layout"; case Stage::MethodBinding:return "method binding";
        case Stage::WorldIdentity:return "world identity"; case Stage::CharacterIdentity:return "character identity";
        case Stage::SceneContext:return "scene context"; case Stage::Allocation:return "scratch allocation";
        case Stage::RootHandle:return "scratch GC root"; case Stage::Constructor:return "scratch constructor";
        case Stage::Scratch:return "scratch validation"; case Stage::Segment:return "segment validation";
        case Stage::ShotQuery:return "native shot query"; case Stage::ResultBuffer:return "result buffer";
        case Stage::ClosestContact:return "closest contact"; case Stage::CollisionOwner:return "collision owner";
        case Stage::Complete:return "complete"; default:return "unknown";
    }
}
void ShutdownOnMainThread() {
    if (g_runtime.owner && g_runtime.owner != GetCurrentThreadId()) return;
    il2cpp::RunGuarded([]() { Release(); });
    // Full reset including resolved bindings: Resolve() revalidates every
    // field offset, which is the fail-closed guarantee after layout drift.
    // (Keeping bindings across sessions was tried and broke layout-mismatch
    // detection; the re-resolve cost only lands on scene transitions.)
    g_runtime = {}; g_result.store(Result::Unavailable); g_ready.store(false);
    Mark(Stage::Idle,"not queried");
}
}
