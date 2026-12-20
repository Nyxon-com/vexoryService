#include "target_visibility.h"
#include "il2cpp.h"
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <thread>

namespace {
int checks = 0, queries = 0, allocations = 0, releases = 0;
bool badLayout = false, badSize = false, missingMethod = false, failAllocation = false, failHandle = false;
bool constructorException = false, handleTargetException = false, missingHandleTarget = false;
// High bits exercise the installed x64 runtime's opaque, pointer-width handles.
constexpr uintptr_t kPrivateHandle = (uintptr_t{1} << 36) | 0x15;
const char* missingClass = nullptr;
const char* missingExport = nullptr;
void Check(bool condition,const char* label) {
    ++checks; if(!condition) { std::fprintf(stderr,"FAIL: %s\n",label); std::exit(1); }
}
void ExpectDiagnostic(rr::target_visibility::Stage stage,const char* detail,
                      int64_t expected=-1,int64_t actual=-1,uint32_t exceptionCode=0) {
    const auto value=rr::target_visibility::GetDiagnostics();
    Check(value.stage==stage && value.detail && std::strcmp(value.detail,detail)==0 &&
        value.expected==expected && value.actual==actual && value.exceptionCode==exceptionCode,
        detail);
}
template<size_t Size> struct Object {
    alignas(16) std::array<unsigned char,Size> bytes{};
    void* ptr() { return bytes.data(); }
    template<class T> void Set(uint32_t offset,T value) {
        if(offset + sizeof(T) > Size) std::abort();
        std::memcpy(bytes.data()+offset,&value,sizeof(T));
    }
};
struct Class {
    const char* image;
    const char* namespc;
    const char* name;
    rr::il2cpp::Il2CppClass* ptr() { return reinterpret_cast<rr::il2cpp::Il2CppClass*>(this); }
};
// Independent identities from dump/Battle.dll.cs and dump/Models.dll.cs.
Class worldClass{"Battle.dll","Game.Battle","BattleEntitiesModel"},
    sceneClass{"Models.dll","Models.Models.PhysicsScene","PhysicsSceneModel"},
    bodiesClass{"Models.dll","Models.Models.PhysicsBodies","PhysicsBodiesModel"},
    dataClass{"Models.dll","Models.Physics.Scene","PhysicsData"},
    rayClass{"Models.dll","Models.Models.Raycast","RaycastModel"},
    resultClass{"Models.dll","Models.Physics.Utils","RaycastResult"},
    utilsClass{"Models.dll","Models.Physics.Utils","RaycastUtils"},
    bodyClass{"Models.dll","Models.Physics.PhysicsBodies","PhysicsBodyId"},
    hitClass{"Models.dll","Models.Physics.Utils","RaycastHit"},
    characterClass{"Models.dll","Models.Models.BattleCharacter","BattleCharacterModel"},
    bodyModelClass{"Models.dll","Models.Models.BodyId","BodyIdModel"};
Class* const fixtureClasses[]{&worldClass,&sceneClass,&bodiesClass,&dataClass,&rayClass,
    &resultClass,&utilsClass,&bodyClass,&hitClass,&characterClass,&bodyModelClass};
Object<0x80> world;
Object<0x60> scene;
Object<0xB0> bodies;
Object<0x30> data;
Object<0x40> ray;
Object<0x28> result;
Object<0x180> hits;
Object<0x80> character;
Object<0x30> bodyModel;
enum class Response { Clear, Wall, IntactGlass, BrokenGlass, Bush, Target, BushThenWall, CorruptCount, CorruptCapacity, InvalidDistance, Exception } response;
struct Call { rr::Vec3 origin{},direction{}; float length=0,offset=0; uint64_t ignoreBody=0; } last;
struct Method { void* call; const rr::il2cpp::MethodInfo* ptr() const { return reinterpret_cast<const rr::il2cpp::MethodInfo*>(this); } };

void* Allocate(rr::il2cpp::Il2CppClass* klass) {
    ++allocations;
    Check(klass==rayClass.ptr(),"allocate only private native raycast scratch model");
    if(failAllocation) return nullptr;
    ray.bytes={}; ray.Set(0,klass); return ray.ptr();
}
uintptr_t NewHandle(void* object,bool) { Check(object==ray.ptr(),"root private model before constructor allocations"); return failHandle ? 0 : kPrivateHandle; }
void* GetHandle(uintptr_t handle) {
    Check(handle==kPrivateHandle,"preserve all handle bits when retrieving private collision scratch");
    if(handleTargetException) RaiseException(EXCEPTION_ACCESS_VIOLATION,0,0,nullptr);
    return missingHandleTarget ? nullptr : ray.ptr();
}
void FreeHandle(uintptr_t handle) { Check(handle==kPrivateHandle,"release the full private handle without truncation"); ++releases; }
int32_t ValueSize(rr::il2cpp::Il2CppClass* klass,uint32_t* alignment) {
    *alignment=4;
    if(klass==bodyClass.ptr()) return 8;
    if(klass==hitClass.ptr()) return badSize ? 48 : 44;
    return -1;
}
void Constructor(void* self,void* inputScene,void* inputBodies,bool hitBoxes,const rr::il2cpp::MethodInfo*) {
    Check(self==ray.ptr() && inputScene==scene.ptr() && inputBodies==bodies.ptr() && !hitBoxes,
        "private constructor receives current collision context and disables missing hitbox data");
    if(constructorException) RaiseException(EXCEPTION_ACCESS_VIOLATION,0,0,nullptr);
    ray.Set(0x10,inputScene); ray.Set(0x18,inputBodies); ray.Set(0x20,false); ray.Set(0x38,result.ptr());
}
// Responses model the verified native shot path's outputs, not an independent
// reimplementation of material or breakable-state handling.
void Query(void* self,void* physics,void* hitbox,const rr::Vec3* origin,const rr::Vec3* direction,
           float length,float offset,uint64_t ignoreBody,void* output,const rr::il2cpp::MethodInfo*) {
    ++queries;
    Check(self==ray.ptr() && physics==data.ptr() && !hitbox && output==result.ptr(),
        "dispatch exact ShotDirectionRaycast ABI with private result and no borrowed hitbox scratch");
    last={*origin,*direction,length,offset,ignoreBody};
    if(response==Response::Exception) RaiseException(EXCEPTION_ACCESS_VIOLATION,0,0,nullptr);
    const bool clear=response==Response::Clear || response==Response::BrokenGlass || response==Response::Bush;
    result.Set(0x10,response==Response::CorruptCount ? int32_t{10000} : clear ? int32_t{0} : int32_t{1});
    hits.Set(0x18,response==Response::CorruptCapacity ? uintptr_t{0} : uintptr_t{8});
}
int transparentRemovals = 0;
void RemoveTransparent(void* input,void* physicsBodies,const rr::il2cpp::MethodInfo*) {
    ++transparentRemovals;
    Check(input==result.ptr() && physicsBodies==bodies.ptr(),
        "strip transparent-view colliders from the private result with current physics bodies");
    if(response==Response::IntactGlass) result.Set(0x10,int32_t{0});
}
bool Closest(void* input,rr::Vec3* position,rr::Vec3* normal,uint64_t* body,float* distance,int32_t* hit,uint8_t* surface,const rr::il2cpp::MethodInfo*) {
    Check(input==result.ptr(),"read only the private query result");
    *position={0,0,5}; *normal={0,0,-1}; *body=response==Response::Target ? 100 : 999;
    *distance=response==Response::InvalidDistance ? std::numeric_limits<float>::quiet_NaN() : 25;
    *hit=0; *surface=0; return true;
}
bool Entity(void* self,uint64_t body,int32_t* entity,const rr::il2cpp::MethodInfo*) {
    Check(self==bodies.ptr(),"identify collision owner through current physics registry");
    *entity=body==100 ? 42 : 0; return body==100;
}
Method ctorMethod{reinterpret_cast<void*>(&Constructor)}, queryMethod{reinterpret_cast<void*>(&Query)},
    removeTransparentMethod{reinterpret_cast<void*>(&RemoveTransparent)},
    closestMethod{reinterpret_cast<void*>(&Closest)}, entityMethod{reinterpret_cast<void*>(&Entity)};
struct Field { Class* klass; const char* name; size_t offset; };
Field fields[]{
    {&worldClass,"_physicsSceneModel",0x10},{&worldClass,"_physicsBodiesModel",0x40},
    {&sceneClass,"_data",0x10},{&sceneClass,"_scene",0x20},{&sceneClass,"_raycaster",0x28},
    {&rayClass,"_physicsSceneModel",0x10},{&rayClass,"_physicsBodiesModel",0x18},
    {&rayClass,"_hitBoxesEnabled",0x20},{&rayClass,"_innerResult",0x38},
    {&resultClass,"HitCount",0x10},{&resultClass,"Hits",0x18},
    {&bodyClass,"Value",0x10},{&bodyClass,"Type",0x14},
    {&characterClass,"<Id>k__BackingField",0x38},{&characterClass,"<BodyIdModel>k__BackingField",0x50},
    {&bodyModelClass,"<Value>k__BackingField",0x10},
    {&hitClass,"ContactBodyId",0x10},{&hitClass,"ContactSqrDistance",0x30}};
rr::il2cpp::FieldInfo* GetField(rr::il2cpp::Il2CppClass* klass,const char* name) {
    for(auto& field:fields) if(field.klass->ptr()==klass && std::strcmp(field.name,name)==0)
        return reinterpret_cast<rr::il2cpp::FieldInfo*>(&field);
    return nullptr;
}
size_t Offset(rr::il2cpp::FieldInfo* value) {
    auto* field=reinterpret_cast<Field*>(value);
    return field->offset + (badLayout && field->klass==&rayClass ? 8 : 0);
}
void Setup() {
    rr::target_visibility::ShutdownOnMainThread();
    badLayout=badSize=missingMethod=failAllocation=failHandle=constructorException=false;
    handleTargetException=missingHandleTarget=false;
    missingClass=missingExport=nullptr;
    rr::g_cfg={}; rr::g_status.hasLocalPlayer=true; rr::g_status.playerBodyValue=7; rr::g_status.playerBodyType=2;
    rr::g_status.battleEntities=world.ptr(); rr::g_status.physicsSceneModel=scene.ptr(); rr::g_unloadRequested.store(false);
    rr::g_status.battleCharacter=character.ptr(); rr::g_status.playerEntityId=7;
    character.Set(0,characterClass.ptr()); character.Set(0x38,int32_t{7}); character.Set(0x50,bodyModel.ptr());
    bodyModel.Set(0,bodyModelClass.ptr()); bodyModel.Set(0x10,int32_t{7}); bodyModel.Set(0x14,uint8_t{2});
    world.Set(0,worldClass.ptr()); world.Set(0x10,scene.ptr()); world.Set(0x40,bodies.ptr());
    scene.Set(0,sceneClass.ptr()); scene.Set(0x10,data.ptr()); scene.Set(0x20,data.ptr()); scene.Set(0x28,data.ptr());
    bodies.Set(0,bodiesClass.ptr()); data.Set(0,dataClass.ptr()); result.Set(0,resultClass.ptr()); result.Set(0x18,hits.ptr()); hits.Set(0x18,uintptr_t{8});
    rr::il2cpp::g_api.initialized=true; rr::il2cpp::g_api.base=1;
    rr::il2cpp::g_api.class_get_field_from_name=&GetField; rr::il2cpp::g_api.field_get_offset=&Offset;
    response=Response::Clear;
}
}
namespace rr::il2cpp {
Il2CppClass* FindClass(const char* image,const char* namespc,const char* name) {
    if(!image || !namespc || !name || (missingClass && std::strcmp(missingClass,name)==0)) return nullptr;
    for(auto* klass:fixtureClasses)
        if(std::strcmp(klass->image,image)==0 && std::strcmp(klass->namespc,namespc)==0 &&
            std::strcmp(klass->name,name)==0) return klass->ptr();
    return nullptr;
}
const MethodInfo* FindMethod(Il2CppClass* klass,const char* name,int count) {
    if(missingMethod) return nullptr;
    if(klass==rayClass.ptr() && !std::strcmp(name,".ctor") && count==3) return ctorMethod.ptr();
    if(klass==rayClass.ptr() && !std::strcmp(name,"ShotDirectionRaycast") && count==8) return queryMethod.ptr();
    if(klass==utilsClass.ptr() && !std::strcmp(name,"RemoveTransparentViewColliders") && count==2) return removeTransparentMethod.ptr();
    if(klass==utilsClass.ptr() && !std::strcmp(name,"GetClosestContactFromResult") && count==7) return closestMethod.ptr();
    if(klass==bodiesClass.ptr() && !std::strcmp(name,"TryGetEntityId") && count==2) return entityMethod.ptr();
    return nullptr;
}
void* GetMethodPointer(const MethodInfo* method) { return method ? reinterpret_cast<const Method*>(method)->call : nullptr; }
void* GetExportByName(HMODULE,const char* name) {
    if(missingExport && std::strcmp(missingExport,name)==0) return nullptr;
    if(!std::strcmp(name,"il2cpp_object_new")) return reinterpret_cast<void*>(&Allocate);
    if(!std::strcmp(name,"il2cpp_gchandle_new")) return reinterpret_cast<void*>(&NewHandle);
    if(!std::strcmp(name,"il2cpp_gchandle_get_target")) return reinterpret_cast<void*>(&GetHandle);
    if(!std::strcmp(name,"il2cpp_gchandle_free")) return reinterpret_cast<void*>(&FreeHandle);
    if(!std::strcmp(name,"il2cpp_class_value_size")) return reinterpret_cast<void*>(&ValueSize);
    return nullptr;
}
}
int main() {
    using namespace rr; using namespace target_visibility;
    const Vec3 from{0,0,0}, to{0,0,10};
    const auto unavailableWithoutQuery=[&](const char* label) {
        const int before=queries;
        ::Check(Check(from,to,42)==Result::Unavailable && queries==before,label);
    };
    ::Check(il2cpp::FindClass("Battle.dll","Models.Models.Raycast","RaycastModel")==nullptr &&
        il2cpp::FindClass("Models.dll","Models.Physics.Raycast","RaycastModel")==nullptr,
        "class fixture rejects matching names in the wrong assembly or namespace");
    Setup(); Check(Check(from,to,42)==Result::Clear,"accept native unobstructed shot result");
    ExpectDiagnostic(Stage::Complete,"unobstructed segment");
    ::Check(std::fabs(last.direction.z-1)<0.001f && last.length==10 && last.offset==0 && last.ignoreBody==((uint64_t{2}<<32)|7),
        "normalize segment and preserve packed local-body exclusion without camera-offset hole");
    const int allocationCount=allocations;
    response=Response::Wall; ::Check(Check(from,to,42)==Result::Blocked,"opaque collision blocks target");
    const int removalsBeforeGlass=transparentRemovals;
    response=Response::IntactGlass; ::Check(Check(from,to,42)==Result::Clear &&
        transparentRemovals==removalsBeforeGlass+1,
        "intact transparent-view collider is stripped before the closest contact is read");
    response=Response::BrokenGlass; ::Check(Check(from,to,42)==Result::Clear,"accept native query after broken collider removal");
    response=Response::Bush; ::Check(Check(from,to,42)==Result::Clear,"accept native shot-transparent foliage result");
    response=Response::BushThenWall; ::Check(Check(from,to,42)==Result::Blocked,"a solid obstacle beyond shot-transparent foliage still blocks");
    response=Response::Target; ::Check(Check(from,to,42)==Result::Clear,"target-owned capsule is not treated as an obstruction");
    ::Check(Check(from,to,43)==Result::Blocked,"another character's collider does not grant target visibility");
    ::Check(allocations==allocationCount,"reuse private rooted scratch between queries");
    auto diagnostics=GetDiagnostics(); ::Check(diagnostics.ready && diagnostics.queries>=8 && diagnostics.blocked>=3,"expose query readiness and blocked counts");
    response=Response::CorruptCount; ::Check(Check(from,to,42)==Result::Unavailable,"reject corrupt result count");
    response=Response::CorruptCapacity; ::Check(Check(from,to,42)==Result::Unavailable,"reject result count exceeding actual array capacity");
    response=Response::InvalidDistance; ::Check(Check(from,to,42)==Result::Unavailable,"reject nonfinite collision distance");
    response=Response::Exception; ::Check(Check(from,to,42)==Result::Unavailable,"contain native query access violation");
    ExpectDiagnostic(Stage::ShotQuery,"RaycastModel.ShotDirectionRaycast",-1,-1,EXCEPTION_ACCESS_VIOLATION);
    response=Response::Clear; ::Check(Check(from,to,42)==Result::Clear,"retry valid query after transient collision failure");
    ExpectDiagnostic(Stage::Complete,"unobstructed segment");
    ::Check(Check({std::numeric_limits<float>::quiet_NaN(),0,0},to,42)==Result::Unavailable,"reject nonfinite origin");
    ::Check(Check(from,from,42)==Result::Unavailable && Check(from,{0,0,2000},42)==Result::Unavailable,"bound degenerate and oversized segments");
    Result worker=Result::Clear; const int beforeThread=queries;
    std::thread thread([&]{worker=Check(from,to,42);}); thread.join();
    ::Check(worker==Result::Unavailable && queries==beforeThread,"do not execute collision scratch from another thread");
    g_unloadRequested.store(true); ::Check(Check(from,to,42)==Result::Unavailable,"block queries during unload"); g_unloadRequested.store(false);
    scene.Set(0x20,static_cast<void*>(nullptr)); ::Check(Check(from,to,42)==Result::Unavailable,"reject freed native scene");
    Setup(); badLayout=true; unavailableWithoutQuery("fail closed on runtime layout mismatch without executing a query");
    ExpectDiagnostic(Stage::FieldLayout,"RaycastModel._physicsSceneModel",16,24);
    badLayout=false;
    unavailableWithoutQuery("immediate resolve retry preserves layout failure while throttled");
    ExpectDiagnostic(Stage::FieldLayout,"RaycastModel._physicsSceneModel",16,24);
    Setup(); badSize=true; unavailableWithoutQuery("validate actual unboxed collision hit size without querying");
    ExpectDiagnostic(Stage::ValueLayout,"RaycastHit",44,48);
    Setup(); missingMethod=true; unavailableWithoutQuery("fail closed without exact named query");
    ExpectDiagnostic(Stage::MethodBinding,".ctor",3);
    g_status.hasLocalPlayer=false;
    unavailableWithoutQuery("temporary player loss supersedes the cached binding failure");
    ExpectDiagnostic(Stage::Player,"local actor unavailable");
    g_status.hasLocalPlayer=true;
    missingMethod=false;
    unavailableWithoutQuery("recovering player restores cached binding cause before resolve retry");
    ExpectDiagnostic(Stage::MethodBinding,".ctor",3);
    for(const auto* klass:fixtureClasses) {
        Setup(); missingClass=klass->name;
        unavailableWithoutQuery("a missing exact runtime class cannot reach native collision query");
        char detail[192]{};
        std::snprintf(detail,sizeof(detail),"%s:%s.%s",klass->image,klass->namespc,klass->name);
        ExpectDiagnostic(Stage::ClassBinding,detail);
        missingClass=nullptr;
        unavailableWithoutQuery("throttled class binding retry retains the original missing identity");
        ExpectDiagnostic(Stage::ClassBinding,detail);
    }
    const char* const exports[]{"il2cpp_class_value_size","il2cpp_object_new","il2cpp_gchandle_new",
        "il2cpp_gchandle_get_target","il2cpp_gchandle_free"};
    for(const auto* name:exports) {
        Setup(); missingExport=name;
        unavailableWithoutQuery("a missing required runtime export cannot reach native collision query");
        ExpectDiagnostic(Stage::ExportBinding,name);
        missingExport=nullptr;
        unavailableWithoutQuery("throttled export retry retains the original missing symbol");
        ExpectDiagnostic(Stage::ExportBinding,name);
    }
    Setup(); failAllocation=true; ::Check(Check(from,to,42)==Result::Unavailable,"handle managed allocation failure");
    Setup(); failHandle=true; ::Check(Check(from,to,42)==Result::Unavailable,"do not retain an unrooted scratch model");
    Setup(); handleTargetException=true;
    unavailableWithoutQuery("contain GC root target retrieval failure before any collision query");
    ExpectDiagnostic(Stage::RootHandle,"RaycastModel GC root target",-1,-1,EXCEPTION_ACCESS_VIOLATION);
    handleTargetException=false; ::Check(Check(from,to,42)==Result::Clear,"recover after transient GC root retrieval failure");
    Setup(); missingHandleTarget=true; const int releaseBeforeMissingTarget=releases;
    unavailableWithoutQuery("reject a missing rooted scratch object before any collision query");
    ::Check(releases==releaseBeforeMissingTarget+1,"release the full handle after a missing GC root target");
    ExpectDiagnostic(Stage::Scratch,"RaycastModel runtime class");
    missingHandleTarget=false; ::Check(Check(from,to,42)==Result::Clear,"recreate rooted scratch after a missing handle target");
    Setup(); constructorException=true; const int releaseBeforeConstructor=releases;
    ::Check(Check(from,to,42)==Result::Unavailable && releases==releaseBeforeConstructor+1,"release rooted scratch after constructor exception");
    ExpectDiagnostic(Stage::Constructor,"RaycastModel.ctor",-1,-1,EXCEPTION_ACCESS_VIOLATION);
    constructorException=false; ::Check(Check(from,to,42)==Result::Clear,"retry private model construction after an exception");
    ExpectDiagnostic(Stage::Complete,"unobstructed segment");
    Setup(); g_status.playerBodyValue=0; bodyModel.Set(0x10,int32_t{0});
    ::Check(Check(from,to,42)==Result::Clear && last.ignoreBody==(uint64_t{2}<<32),"preserve valid zero-valued physics body identity");
    g_status.playerBodyValue=-1; unavailableWithoutQuery("reject negative null physics body identity");
    ExpectDiagnostic(Stage::Player,"local physics body unavailable",0,-1);
    Setup(); bodyModel.Set(0x10,int32_t{8}); unavailableWithoutQuery("reject stale cached body identity after player replacement");
    ExpectDiagnostic(Stage::CharacterIdentity,"BodyIdModel.Value",7,8);
    Setup(); ::Check(Check(from,to,42)==Result::Clear,"recover with available runtime and scene");
    ExpectDiagnostic(Stage::Complete,"unobstructed segment");
    const int beforeRelease=releases; ShutdownOnMainThread(); ::Check(releases==beforeRelease+1 && !GetDiagnostics().ready,"release private managed handle during main-thread shutdown");
    std::printf("PASS: %d target visibility checks\n",checks);
}
