#include "target_visibility.h"
#include "il2cpp.h"
#include <atomic>
#include <cmath>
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
using NewHandle = uint32_t (*)(void*, bool);
using GetHandle = void* (*)(uint32_t);
using FreeHandle = void (*)(uint32_t);
using ValueSize = int32_t (*)(Il2CppClass*, uint32_t*);
using Ctor = void (*)(void*, void*, void*, bool, const MethodInfo*);
using ShotQuery = void (*)(void*, void*, void*, const Vec3*, const Vec3*, float, float, uint64_t, void*, const MethodInfo*);
using Closest = bool (*)(void*, Vec3*, Vec3*, uint64_t*, float*, int32_t*, uint8_t*, const MethodInfo*);
using EntityId = bool (*)(void*, uint64_t, int32_t*, const MethodInfo*);
struct Runtime {
    uintptr_t base = 0;
    DWORD owner = 0;
    Il2CppClass *worldClass = nullptr, *sceneClass = nullptr, *bodiesClass = nullptr, *dataClass = nullptr;
    Il2CppClass *rayClass = nullptr, *resultClass = nullptr;
    Il2CppClass *characterClass = nullptr, *bodyModelClass = nullptr;
    const MethodInfo *ctorMethod = nullptr, *shotMethod = nullptr, *closestMethod = nullptr, *entityMethod = nullptr;
    NewObject objectNew = nullptr; NewHandle handleNew = nullptr; GetHandle handleGet = nullptr; FreeHandle handleFree = nullptr;
    Ctor ctor = nullptr; ShotQuery shot = nullptr; Closest closest = nullptr; EntityId entityId = nullptr;
    uint32_t handle = 0;
    void *scene = nullptr, *bodies = nullptr;
    ULONGLONG retryAt = 0;
    bool resolved = false;
} g_runtime;
std::atomic<Result> g_result{Result::Unavailable};
std::atomic<uint64_t> g_queries{0}, g_blocked{0}, g_failures{0};
std::atomic<bool> g_ready{false};

bool Finite(const Vec3& value) { return std::isfinite(value.x) && std::isfinite(value.y) && std::isfinite(value.z); }
Il2CppClass* ClassOf(void* object) {
    Il2CppClass* result = nullptr;
    return il2cpp::SafeReadPtr(object,reinterpret_cast<void**>(&result)) ? result : nullptr;
}
bool Field(Il2CppClass* type, const char* name, uint32_t expected) {
    if (!type || !il2cpp::g_api.class_get_field_from_name || !il2cpp::g_api.field_get_offset) return false;
    auto* field = il2cpp::g_api.class_get_field_from_name(type,name);
    return field && il2cpp::g_api.field_get_offset(field) == expected;
}
template<class T> T Export(const char* name) {
    return reinterpret_cast<T>(il2cpp::GetExportByName(reinterpret_cast<HMODULE>(il2cpp::g_api.base),name));
}
template<class T> bool Method(Il2CppClass* type, const char* name, int arguments, const MethodInfo*& method, T& call) {
    method = il2cpp::FindMethod(type,name,arguments);
    call = reinterpret_cast<T>(il2cpp::GetMethodPointer(method));
    return call != nullptr;
}
void Release() {
    if (g_runtime.handle && g_runtime.handleFree && g_runtime.base == il2cpp::g_api.base)
        g_runtime.handleFree(g_runtime.handle);
    g_runtime.handle = 0; g_runtime.scene = g_runtime.bodies = nullptr;
    g_ready.store(false);
}
bool Resolve() {
    auto& r = g_runtime;
    r.worldClass = il2cpp::FindClass("Battle.dll","Game.Battle","BattleEntitiesModel");
    r.sceneClass = il2cpp::FindClass("Models.dll","Models.Models.PhysicsScene","PhysicsSceneModel");
    r.bodiesClass = il2cpp::FindClass("Models.dll","Models.Models.PhysicsBodies","PhysicsBodiesModel");
    r.dataClass = il2cpp::FindClass("Models.dll","Models.Physics.Scene","PhysicsData");
    r.rayClass = il2cpp::FindClass("Models.dll","Models.Models.Raycast","RaycastModel");
    r.resultClass = il2cpp::FindClass("Models.dll","Models.Physics.Utils","RaycastResult");
    r.characterClass = il2cpp::FindClass("Models.dll","Models.Models.BattleCharacter","BattleCharacterModel");
    r.bodyModelClass = il2cpp::FindClass("Models.dll","Models.Models.BodyId","BodyIdModel");
    auto* utils = il2cpp::FindClass("Models.dll","Models.Physics.Utils","RaycastUtils");
    auto* body = il2cpp::FindClass("Models.dll","Models.Physics.PhysicsBodies","PhysicsBodyId");
    auto* hit = il2cpp::FindClass("Models.dll","Models.Physics.Utils","RaycastHit");
    const auto size = Export<ValueSize>("il2cpp_class_value_size"); uint32_t alignment = 0;
    if (!r.dataClass || !size || !body || !hit || size(body,&alignment) != 8 || size(hit,&alignment) != 44 ||
        !Field(body,"Value",0x10) || !Field(body,"Type",0x14) ||
        !Field(r.characterClass,"<Id>k__BackingField",kCharacterId) ||
        !Field(r.characterClass,"<BodyIdModel>k__BackingField",kCharacterBody) ||
        !Field(r.bodyModelClass,"<Value>k__BackingField",kBodyValue) ||
        !Field(hit,"ContactBodyId",0x10) || !Field(hit,"ContactSqrDistance",0x30) ||
        !Field(r.worldClass,"_physicsSceneModel",kWorldScene) || !Field(r.worldClass,"_physicsBodiesModel",kWorldBodies) ||
        !Field(r.sceneClass,"_data",kSceneData) || !Field(r.sceneClass,"_scene",kSceneNative) || !Field(r.sceneClass,"_raycaster",kSceneRaycaster) ||
        !Field(r.rayClass,"_physicsSceneModel",kRayScene) || !Field(r.rayClass,"_physicsBodiesModel",kRayBodies) ||
        !Field(r.rayClass,"_hitBoxesEnabled",kRayHitBoxes) || !Field(r.rayClass,"_innerResult",kInnerResult) ||
        !Field(r.resultClass,"HitCount",kHitCount) || !Field(r.resultClass,"Hits",kHits)) return false;
    r.objectNew = Export<NewObject>("il2cpp_object_new");
    r.handleNew = Export<NewHandle>("il2cpp_gchandle_new"); r.handleGet = Export<GetHandle>("il2cpp_gchandle_get_target");
    r.handleFree = Export<FreeHandle>("il2cpp_gchandle_free");
    return r.objectNew && r.handleNew && r.handleGet && r.handleFree &&
        Method(r.rayClass,".ctor",3,r.ctorMethod,r.ctor) &&
        Method(r.rayClass,"ShotDirectionRaycast",8,r.shotMethod,r.shot) &&
        Method(utils,"GetClosestContactFromResult",7,r.closestMethod,r.closest) &&
        Method(r.bodiesClass,"TryGetEntityId",2,r.entityMethod,r.entityId);
}
Result Run(const Vec3& origin, const Vec3& target, int32_t targetEntityId) {
    auto& r = g_runtime;
    if (!il2cpp::g_api.initialized || !il2cpp::g_api.base || !g_status.hasLocalPlayer ||
        !g_status.battleEntities || !g_status.physicsSceneModel || !g_status.battleCharacter || g_status.playerBodyValue < 0 ||
        g_unloadRequested.load() || !Finite(origin) || !Finite(target)) return Result::Unavailable;
    if (r.base != il2cpp::g_api.base) { Release(); r = {}; r.base = il2cpp::g_api.base; }
    const DWORD thread = GetCurrentThreadId();
    if (r.owner && r.owner != thread) return Result::Unavailable;
    if (!r.resolved) {
        const auto now = GetTickCount64();
        if (now < r.retryAt) return Result::Unavailable;
        r.retryAt = now + 2000; r.owner = thread;
        if (!Resolve()) return Result::Unavailable;
        r.resolved = true;
    }
    if (ClassOf(g_status.battleEntities) != r.worldClass || ClassOf(g_status.physicsSceneModel) != r.sceneClass) return Result::Unavailable;
    void* localBody = nullptr; int32_t localId = -1, localValue = -1; uint8_t localType = 0;
    if (ClassOf(g_status.battleCharacter) != r.characterClass ||
        !il2cpp::SafeRead<int32_t>(g_status.battleCharacter,kCharacterId,&localId) || localId != g_status.playerEntityId ||
        !il2cpp::SafeRead<void*>(g_status.battleCharacter,kCharacterBody,&localBody) || ClassOf(localBody) != r.bodyModelClass ||
        !il2cpp::SafeRead<int32_t>(localBody,kBodyValue,&localValue) || localValue != g_status.playerBodyValue ||
        !il2cpp::SafeRead<uint8_t>(localBody,kBodyValue+4,&localType) || localType != g_status.playerBodyType) return Result::Unavailable;
    void *scene = nullptr, *bodies = nullptr, *data = nullptr, *nativeScene = nullptr, *raycaster = nullptr;
    if (!il2cpp::SafeRead<void*>(g_status.battleEntities,kWorldScene,&scene) || scene != g_status.physicsSceneModel ||
        !il2cpp::SafeRead<void*>(g_status.battleEntities,kWorldBodies,&bodies) || ClassOf(bodies) != r.bodiesClass ||
        !il2cpp::SafeRead<void*>(scene,kSceneData,&data) || ClassOf(data) != r.dataClass ||
        !il2cpp::SafeRead<void*>(scene,kSceneNative,&nativeScene) || !nativeScene ||
        !il2cpp::SafeRead<void*>(scene,kSceneRaycaster,&raycaster) || !raycaster) return Result::Unavailable;
    if (r.scene != scene || r.bodies != bodies) Release();
    if (!r.handle) {
        void* instance = r.objectNew(r.rayClass);
        if (!instance || ClassOf(instance) != r.rayClass) return Result::Unavailable;
        r.handle = r.handleNew(instance,true);
        if (!r.handle) return Result::Unavailable;
        r.ctor(instance,scene,bodies,false,r.ctorMethod);
        r.scene = scene; r.bodies = bodies;
    }
    void* instance = r.handleGet(r.handle);
    void *storedScene = nullptr, *storedBodies = nullptr, *result = nullptr;
    bool hitBoxes = true;
    if (ClassOf(instance) != r.rayClass ||
        !il2cpp::SafeRead<void*>(instance,kRayScene,&storedScene) || storedScene != scene ||
        !il2cpp::SafeRead<void*>(instance,kRayBodies,&storedBodies) || storedBodies != bodies ||
        !il2cpp::SafeRead<bool>(instance,kRayHitBoxes,&hitBoxes) || hitBoxes ||
        !il2cpp::SafeRead<void*>(instance,kInnerResult,&result) || ClassOf(result) != r.resultClass) {
        Release(); return Result::Unavailable;
    }
    const Vec3 delta{target.x-origin.x,target.y-origin.y,target.z-origin.z};
    const float length = std::sqrt(delta.x*delta.x + delta.y*delta.y + delta.z*delta.z);
    if (!std::isfinite(length) || length < kMinimumLength || length > kMaximumLength) return Result::Unavailable;
    const Vec3 direction{delta.x/length,delta.y/length,delta.z/length};
    const uint64_t ignoreBody = static_cast<uint32_t>(g_status.playerBodyValue) | (uint64_t{g_status.playerBodyType} << 32);
    // Verified native path 0x48da120: shot filters, then RemoveBrokenColliders,
    // RemoveTakenLootObjects, RemoveAccessEntitiesDisabledColliders. Unlike TargetRaycast,
    // this does not remove intact transparent-view colliders. No render layer/name guesses.
    r.shot(instance,data,nullptr,&origin,&direction,length,0.0f,ignoreBody,result,r.shotMethod);
    ++g_queries;
    int32_t count = -1; void* hits = nullptr; uintptr_t capacity = 0;
    if (!il2cpp::SafeRead<int32_t>(result,kHitCount,&count) || count < 0 || count > kMaximumHits ||
        !il2cpp::SafeRead<void*>(result,kHits,&hits) || !hits ||
        !il2cpp::SafeRead<uintptr_t>(hits,kArrayLength,&capacity) || capacity > kMaximumHits || static_cast<uintptr_t>(count) > capacity)
        return Result::Unavailable;
    g_ready.store(true);
    if (!count) return Result::Clear;
    Vec3 position{}, normal{}; uint64_t body = 0; float distanceSquared = 0; int32_t hitType = 0; uint8_t surface = 0;
    if (!r.closest(result,&position,&normal,&body,&distanceSquared,&hitType,&surface,r.closestMethod) ||
        !Finite(position) || !std::isfinite(distanceSquared) || distanceSquared < 0 ||
        distanceSquared > (length + 0.05f)*(length + 0.05f)) return Result::Unavailable;
    int32_t entity = 0;
    if (targetEntityId && r.entityId(bodies,body,&entity,r.entityMethod) && entity == targetEntityId) return Result::Clear;
    return Result::Blocked;
}
}
Result Check(const Vec3& origin, const Vec3& target, int32_t targetEntityId) {
    Result result = Result::Unavailable;
    __try { result = Run(origin,target,targetEntityId); }
    __except(EXCEPTION_EXECUTE_HANDLER) { result = Result::Unavailable; }
    if (result == Result::Unavailable && g_runtime.handle && !g_runtime.scene) {
        __try { Release(); } __except(EXCEPTION_EXECUTE_HANDLER) { g_runtime.handle = 0; }
    }
    g_result.store(result);
    if (result == Result::Unavailable) { ++g_failures; g_ready.store(false); }
    else if (result == Result::Blocked) ++g_blocked;
    return result;
}
Diagnostics GetDiagnostics() { return {g_result.load(),g_queries.load(),g_blocked.load(),g_failures.load(),g_ready.load()}; }
const char* StateName(Result result) {
    switch(result) { case Result::Clear:return "clear shot path"; case Result::Blocked:return "blocked by collision"; default:return "collision query unavailable"; }
}
void ShutdownOnMainThread() {
    if (g_runtime.owner && g_runtime.owner != GetCurrentThreadId()) return;
    __try { Release(); } __except(EXCEPTION_EXECUTE_HANDLER) {}
    g_runtime = {}; g_result.store(Result::Unavailable); g_ready.store(false);
}
}
