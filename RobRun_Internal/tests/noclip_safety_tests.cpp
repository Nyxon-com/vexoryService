#include "noclip.h"
#include "il2cpp.h"
#include "hook_engine.h"
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>

namespace {
using rr::il2cpp::Il2CppClass;
using rr::il2cpp::MethodInfo;
struct Class { const char* name; Il2CppClass* ptr() { return reinterpret_cast<Il2CppClass*>(this); } };
Class characterClass{"BattleCharacterModel"}, sceneClass{"PhysicsSceneModel"}, vehicleClass{"InVehicleModel"},
    callbackClass{"DefaultBroadPhaseCallback"}, previousTicksClass{"SimulatePreviousTicksUpdater"},
    newTickClass{"SimulateNewTickUpdater"}, movementInterpClass{"MovementInterpolationUpdater"},
    playerMovementInterpClass{"PlayerMovementInterpolationUpdater"},
    jumpInputClass{"JumpInputUpdater"}, crouchInputClass{"CrouchInputUpdater"},
    groundSphereCastClass{"CharacterControllerGroundAndWaterCheckBySphereCastSystem"},
    stateByGroundClass{"CharacterControllerStateByGroundAndWaterSystem"},
    interruptByControllerClass{"BattleCharacterInterruptionsByCharacterControllerSystem"},
    stopOnMoveClass{"StopActionsOnMoveSystem"},
    stateDescClass{"CharacterControllerStateDescription"},
    primitiveStateClass{"PrimitiveModel`1"}, lastPositionClass{"LastPositionModel"},
    predictionPositionClass{"BattleCharacterPhysicsPredictionPositionUpdater"},
    builtInUpdaterClass{"BuiltInUpdater"}, updateCharsClass{"UpdateCharactersRuntimeModelsUpdater"},
    groundClass{"CharacterControllerGroundModel"},
    replicatedTransformClass{"CharacterReplicatedTransformModel"},
    prolongedClass{"ProlongedInteractionModel"},
    moveShooterInputClass{"MoveShooterKeyboardInputUpdater"},
    sprintDescClass{"SprintInputDescription"};
struct Method { void* pointer; const MethodInfo* ptr() { return reinterpret_cast<const MethodInfo*>(this); } };
template<size_t Size> struct Object {
    alignas(16) std::array<unsigned char,Size> bytes{};
    void* ptr() { return bytes.data(); }
    template<class T> void Set(size_t offset,T value) {
        if (offset + sizeof(value) > Size) std::abort();
        std::memcpy(bytes.data() + offset,&value,sizeof(value));
    }
    template<class T> T Get(size_t offset) {
        T value{}; std::memcpy(&value,bytes.data() + offset,sizeof(value)); return value;
    }
};
Object<0x380> character;
Object<0x40> groundModel;
Object<0x20> controllerStateModel, groundedStateToken, fallingStateToken, lastPosModel;
Object<0x40> clientCharacter, clientSetMovement, remoteSetMovement;
Object<0x30> scene,bodyModel,vehicle,transform,contact;
Object<0x20> implementation,data;
Object<0x30> replicatedTransform, prolongedModel, moveShooterUpdater, playerMoveInput;
Object<0x60> battleInputModel;
Object<0x20> sprintEnableToken, sprintDisableToken;
int checks = 0, containsCalls = 0, enabledCalls = 0, awakeCalls = 0, velocityCalls = 0, warpCalls = 0,
    positionWrites = 0, originalContacts = 0, originalPreviousTicks = 0, originalNewTicks = 0,
    originalMovementInterp = 0, originalPlayerMovementInterp = 0,
    originalJumpInputs = 0, originalCrouchInputs = 0, originalMoveShooterInputs = 0,
    originalGroundSphereCasts = 0, originalStateByGround = 0,
    originalInterruptByController = 0, originalStopOnMove = 0,
    originalPositionUpdates = 0,
    originalBuiltInUpdates = 0, originalUpdateChars = 0, extraTickCalls = 0;
bool containsBody = true, bodyEnabled = true, insideVehicle = false, throwOnWarp = false,
    throwOnContains = false, driftDuringNewTick = false,
    groundSphereCastContactSawSolid = false, interruptSawGrounded = false, stopOnMoveSawSyncedPos = false,
    prolongedInAnyProcess = false;
int32_t prolongedEntityId = 0;
rr::Vec3 serverReplicatedPos{1.0f, 2.0f, 3.0f};
void* currentControllerState = nullptr;
const char* missingMethod = nullptr;
uint64_t lastBody = 0;
rr::Vec3 lastDestination{};
void Check(bool condition,const char* label) {
    ++checks; if (!condition) { std::fprintf(stderr,"FAIL: %s\n",label); std::exit(1); }
}
bool Same(rr::Vec3 a,rr::Vec3 b) {
    return std::fabs(a.x - b.x) < 0.0001f && std::fabs(a.y - b.y) < 0.0001f && std::fabs(a.z - b.z) < 0.0001f;
}
void* GetVehicle(void* object,const void*) { Check(object == character.ptr(),"read vehicle state from local character"); return vehicle.ptr(); }
bool IsInside(void* object,const void*) { Check(object == vehicle.ptr(),"read current vehicle model"); return insideVehicle; }
bool Contains(void*,uint64_t body,const void*) {
    ++containsCalls; lastBody = body;
    if (throwOnContains) RaiseException(EXCEPTION_ACCESS_VIOLATION,0,0,nullptr);
    return containsBody;
}
bool Enabled(void*,uint64_t body,const void*) { ++enabledCalls; lastBody = body; return bodyEnabled; }
void Awake(void*,uint64_t body,const void*) { ++awakeCalls; lastBody = body; }
void Velocity(void*,uint64_t body,const rr::Vec3* value,const void*) {
    ++velocityCalls; lastBody = body; Check(value && Same(*value,{}),"zero native velocity with the correct vector ABI");
}
void Warp(void*,uint64_t body,const rr::Vec3* position,const rr::Quat* orientation,const void*) {
    ++warpCalls; lastBody = body;
    Check(position && orientation && orientation->w == 1,"warp passes vector and quaternion by address");
    if (throwOnWarp) RaiseException(EXCEPTION_ACCESS_VIOLATION,0,0,nullptr);
    lastDestination = *position;
}
void Contact(void*,uint64_t,int32_t,uint64_t,int32_t,void* result,const void*) {
    ++originalContacts;
    rr::il2cpp::SafeWrite<uint8_t>(result,rr::offsets::field::ContactInfo_IsShouldContact,1);
    rr::il2cpp::SafeWrite<uint8_t>(result,rr::offsets::field::ContactInfo_IsTriggerContact,1);
}
bool GroundFound(void* object,const void*) { return static_cast<unsigned char*>(object)[rr::offsets::field::CharGround_Found] != 0; }
float LastPosGetX(void* object,const void*) { return *reinterpret_cast<const float*>(static_cast<const unsigned char*>(object) + rr::offsets::field::LastPosition_X); }
void* GetGroundedDesc(const void*) { return groundedStateToken.ptr(); }
void SetPrimitiveObj(void* object,void* value,const void*) {
    if (object == controllerStateModel.ptr()) currentControllerState = value;
}
void PreviousTicks(void*,const void*) { ++originalPreviousTicks; }
void NewTick(void*,const void*) {
    ++originalNewTicks;
    if (driftDuringNewTick) {
        transform.Set(rr::offsets::field::CharTransform_X,rr::Vec3{1.0f,1.4f,3.0f});
    }
}
void MovementInterp(void*,const void*) { ++originalMovementInterp; }
void PlayerMovementInterp(void*,const void*) { ++originalPlayerMovementInterp; }
void JumpInput(void*,const void*) { ++originalJumpInputs; }
void CrouchInput(void*,const void*) { ++originalCrouchInputs; }
void MoveShooterInput(void*,const void*) { ++originalMoveShooterInputs; }
rr::Vec3* ReplicatedGetPos(rr::Vec3* outPos,void*,const void*) { *outPos = serverReplicatedPos; return outPos; }
bool ProlongedIsInAny(void*,const void*) { return prolongedInAnyProcess; }
int32_t ProlongedGetEntityId(void*,const void*) { return prolongedEntityId; }
void* GetSprintEnable(const void*) { return sprintEnableToken.ptr(); }
void* GetSprintDisable(const void*) { return sprintDisableToken.ptr(); }
void GroundSphereCastTick(void*,void*,const void*);
void StateByGroundTick(void*,void*,const void*) {
    ++originalStateByGround;
    currentControllerState = fallingStateToken.ptr();
}
void InterruptByControllerTick(void*,void*,const void*) {
    ++originalInterruptByController;
    interruptSawGrounded = (currentControllerState == groundedStateToken.ptr());
}
void StopOnMoveTick(void*,void*,const void*) {
    ++originalStopOnMove;
    stopOnMoveSawSyncedPos = Same(lastPosModel.Get<rr::Vec3>(rr::offsets::field::LastPosition_X),{1,2,3});
}
void PredictionPosition(void*,const void*) { ++originalPositionUpdates; }
void BuiltInUpdate(void*,const void*) { ++originalBuiltInUpdates; }
void UpdateChars(void*,const void*) { ++originalUpdateChars; }
void ExtraTick() { ++extraTickCalls; }
Method vehicleMethod{reinterpret_cast<void*>(&GetVehicle)}, insideMethod{reinterpret_cast<void*>(&IsInside)},
    containsMethod{reinterpret_cast<void*>(&Contains)}, enabledMethod{reinterpret_cast<void*>(&Enabled)},
    awakeMethod{reinterpret_cast<void*>(&Awake)}, velocityMethod{reinterpret_cast<void*>(&Velocity)},
    warpMethod{reinterpret_cast<void*>(&Warp)}, contactMethod{reinterpret_cast<void*>(&Contact)},
    groundFoundMethod{reinterpret_cast<void*>(&GroundFound)},
    lastPosGetXMethod{reinterpret_cast<void*>(&LastPosGetX)},
    getGroundedDescMethod{reinterpret_cast<void*>(&GetGroundedDesc)},
    setPrimitiveObjMethod{reinterpret_cast<void*>(&SetPrimitiveObj)},
    previousTicksMethod{reinterpret_cast<void*>(&PreviousTicks)}, newTickMethod{reinterpret_cast<void*>(&NewTick)},
    movementInterpMethod{reinterpret_cast<void*>(&MovementInterp)},
    playerMovementInterpMethod{reinterpret_cast<void*>(&PlayerMovementInterp)},
    jumpInputMethod{reinterpret_cast<void*>(&JumpInput)},
    crouchInputMethod{reinterpret_cast<void*>(&CrouchInput)},
    moveShooterInputMethod{reinterpret_cast<void*>(&MoveShooterInput)},
    replicatedGetPosMethod{reinterpret_cast<void*>(&ReplicatedGetPos)},
    prolongedIsInAnyMethod{reinterpret_cast<void*>(&ProlongedIsInAny)},
    prolongedEntityIdMethod{reinterpret_cast<void*>(&ProlongedGetEntityId)},
    sprintEnableMethod{reinterpret_cast<void*>(&GetSprintEnable)},
    sprintDisableMethod{reinterpret_cast<void*>(&GetSprintDisable)},
    groundSphereCastMethod{reinterpret_cast<void*>(&GroundSphereCastTick)},
    stateByGroundMethod{reinterpret_cast<void*>(&StateByGroundTick)},
    interruptByControllerMethod{reinterpret_cast<void*>(&InterruptByControllerTick)},
    stopOnMoveMethod{reinterpret_cast<void*>(&StopOnMoveTick)},
    positionMethod{reinterpret_cast<void*>(&PredictionPosition)},
    builtInMethod{reinterpret_cast<void*>(&BuiltInUpdate)}, updateCharsMethod{reinterpret_cast<void*>(&UpdateChars)};

void GroundSphereCastTick(void*,void*,const void*) {
    ++originalGroundSphereCasts;
    using ContactFn = void (*)(void*,uint64_t,int32_t,uint64_t,int32_t,void*,const void*);
    const uint64_t body0 = uint64_t{2} << 32;
    contact.Set(rr::offsets::field::ContactInfo_IsShouldContact,uint8_t{0});
    reinterpret_cast<ContactFn>(contactMethod.pointer)(nullptr,body0,0,77,0,contact.ptr(),nullptr);
    groundSphereCastContactSawSolid = contact.Get<uint8_t>(rr::offsets::field::ContactInfo_IsShouldContact) == 1;
    // Simulate hovering in mid-air where real spherecast still finds no floor below.
    groundModel.Set(rr::offsets::field::CharGround_Found,uint8_t{0});
}

void Reset(int32_t body = 0,uint8_t type = 2) {
    using namespace rr;
    g_cfg = Config{}; g_cfg.menuOpen = true; g_cfg.allowInlineFallbacks = false;
    g_cfg.toggleNoclipKey = g_cfg.saveAnchorKey = g_cfg.returnAnchorKey = 0;
    g_cfg.noclipFlyMode = false;
    g_unloadRequested.store(false);
    g_status.hasLocalPlayer = true; g_status.battleCharacter = character.ptr();
    g_status.clientCharacter = nullptr; g_status.physicsSceneModel = scene.ptr();
    g_status.playerBodyValue = body; g_status.playerBodyType = type; g_status.playerPos = {1,2,3};
    character.bytes = {}; scene.bytes = {}; bodyModel.bytes = {}; vehicle.bytes = {}; transform.bytes = {};
    character.Set(0,characterClass.ptr()); scene.Set(0,sceneClass.ptr()); vehicle.Set(0,vehicleClass.ptr());
    character.Set(offsets::field::BattleChar_BodyIdModel,bodyModel.ptr());
    character.Set(offsets::field::BattleChar_Id,int32_t{42}); g_status.playerEntityId = 42;
    character.Set(offsets::field::BattleChar_Transform,transform.ptr());
    bodyModel.Set(offsets::field::BodyIdModel_Value,body); bodyModel.Set(offsets::field::BodyIdModel_Value + 4,type);
    scene.Set(offsets::field::PhysicsSceneModel_Data,data.ptr());
    scene.Set(offsets::field::PhysicsSceneModel_Scene,implementation.ptr());
    transform.Set(offsets::field::CharTransform_X,Vec3{1,2,3});
    containsBody = bodyEnabled = true; insideVehicle = throwOnWarp = throwOnContains = false; missingMethod = nullptr;
    containsCalls = enabledCalls = awakeCalls = velocityCalls = warpCalls = positionWrites = 0;
    lastDestination = {}; lastBody = 0;
    il2cpp::g_api.initialized = true; il2cpp::g_api.base = 1;
}
void NoMutation(const char* label) {
    Check(awakeCalls == 0 && velocityCalls == 0 && warpCalls == 0 && positionWrites == 0 &&
        Same(transform.Get<rr::Vec3>(rr::offsets::field::CharTransform_X),{1,2,3}),label);
}
} // namespace

namespace rr::il2cpp {
Il2CppClass* FindClass(const char*,const char*,const char* name) {
    if (std::strcmp(name,"DefaultBroadPhaseCallback") == 0) return callbackClass.ptr();
    if (std::strcmp(name,"SimulatePreviousTicksUpdater") == 0) return previousTicksClass.ptr();
    if (std::strcmp(name,"SimulateNewTickUpdater") == 0) return newTickClass.ptr();
    if (std::strcmp(name,"MovementInterpolationUpdater") == 0) return movementInterpClass.ptr();
    if (std::strcmp(name,"PlayerMovementInterpolationUpdater") == 0) return playerMovementInterpClass.ptr();
    if (std::strcmp(name,"JumpInputUpdater") == 0) return jumpInputClass.ptr();
    if (std::strcmp(name,"CrouchInputUpdater") == 0) return crouchInputClass.ptr();
    if (std::strcmp(name,"MoveShooterKeyboardInputUpdater") == 0) return moveShooterInputClass.ptr();
    if (std::strcmp(name,"SprintInputDescription") == 0) return sprintDescClass.ptr();
    if (std::strcmp(name,"CharacterControllerGroundAndWaterCheckBySphereCastSystem") == 0) return groundSphereCastClass.ptr();
    if (std::strcmp(name,"CharacterControllerStateByGroundAndWaterSystem") == 0) return stateByGroundClass.ptr();
    if (std::strcmp(name,"BattleCharacterInterruptionsByCharacterControllerSystem") == 0) return interruptByControllerClass.ptr();
    if (std::strcmp(name,"StopActionsOnMoveSystem") == 0) return stopOnMoveClass.ptr();
    if (std::strcmp(name,"CharacterControllerStateDescription") == 0) return stateDescClass.ptr();
    if (std::strcmp(name,"BattleCharacterPhysicsPredictionPositionUpdater") == 0) return predictionPositionClass.ptr();
    if (std::strcmp(name,"BuiltInUpdater") == 0) return builtInUpdaterClass.ptr();
    if (std::strcmp(name,"UpdateCharactersRuntimeModelsUpdater") == 0) return updateCharsClass.ptr();
    return nullptr;
}
Il2CppClass* FindClassAnyImage(const char*,const char*) { return nullptr; }
const MethodInfo* FindMethod(Il2CppClass* cls,const char* name,int args) {
    if (missingMethod && std::strcmp(name,missingMethod) == 0) return nullptr;
    if (cls == characterClass.ptr() && args == 0 && std::strcmp(name,"get_InVehicleModel") == 0) return vehicleMethod.ptr();
    if (cls == vehicleClass.ptr() && args == 0 && std::strcmp(name,"get_IsInsideVehicle") == 0) return insideMethod.ptr();
    if (cls == sceneClass.ptr()) {
        if (args == 1 && std::strcmp(name,"ContainsBody") == 0) return containsMethod.ptr();
        if (args == 1 && std::strcmp(name,"IsEnabled") == 0) return enabledMethod.ptr();
        if (args == 1 && std::strcmp(name,"Awake") == 0) return awakeMethod.ptr();
        if (args == 2 && std::strcmp(name,"SetLinearVelocity") == 0) return velocityMethod.ptr();
        if (args == 3 && std::strcmp(name,"Warp") == 0) return warpMethod.ptr();
    }
    if (cls == groundClass.ptr() && args == 0 && std::strcmp(name,"get_GroundFound") == 0) return groundFoundMethod.ptr();
    if (cls == lastPositionClass.ptr() && args == 0 && std::strcmp(name,"get_X") == 0) return lastPosGetXMethod.ptr();
    if (cls == stateDescClass.ptr() && args == 0 && std::strcmp(name,"get_Grounded") == 0) return getGroundedDescMethod.ptr();
    if (cls == replicatedTransformClass.ptr() && args == 0 && std::strcmp(name,"get_Position") == 0) return replicatedGetPosMethod.ptr();
    if (cls == prolongedClass.ptr() && args == 0 && std::strcmp(name,"get_IsInAnyProcess") == 0) return prolongedIsInAnyMethod.ptr();
    if (cls == prolongedClass.ptr() && args == 0 && std::strcmp(name,"get_EntityId") == 0) return prolongedEntityIdMethod.ptr();
    if (cls == sprintDescClass.ptr() && args == 0 && std::strcmp(name,"get_Enable") == 0) return sprintEnableMethod.ptr();
    if (cls == sprintDescClass.ptr() && args == 0 && std::strcmp(name,"get_Disable") == 0) return sprintDisableMethod.ptr();
    if (cls == callbackClass.ptr() && args == 5 && std::strcmp(name,"HandleContact") == 0) return contactMethod.ptr();
    if (cls == movementInterpClass.ptr() && args == 0 && std::strcmp(name,"OnUpdate") == 0) return movementInterpMethod.ptr();
    if (args == 1 && std::strcmp(name,"Tick") == 0) {
        if (cls == groundSphereCastClass.ptr()) return groundSphereCastMethod.ptr();
        if (cls == stateByGroundClass.ptr()) return stateByGroundMethod.ptr();
        if (cls == interruptByControllerClass.ptr()) return interruptByControllerMethod.ptr();
        if (cls == stopOnMoveClass.ptr()) return stopOnMoveMethod.ptr();
    }
    if (args == 0 && std::strcmp(name,"Update") == 0) {
        if (cls == previousTicksClass.ptr()) return previousTicksMethod.ptr();
        if (cls == newTickClass.ptr()) return newTickMethod.ptr();
        if (cls == playerMovementInterpClass.ptr()) return playerMovementInterpMethod.ptr();
        if (cls == jumpInputClass.ptr()) return jumpInputMethod.ptr();
        if (cls == crouchInputClass.ptr()) return crouchInputMethod.ptr();
        if (cls == moveShooterInputClass.ptr()) return moveShooterInputMethod.ptr();
        if (cls == predictionPositionClass.ptr()) return positionMethod.ptr();
        if (cls == builtInUpdaterClass.ptr()) return builtInMethod.ptr();
        if (cls == updateCharsClass.ptr()) return updateCharsMethod.ptr();
    }
    return nullptr;
}
bool GetInterfaceMethodSlot(void* object,const char* ifacePrefix,uint32_t slotIndex,void** outFn,const MethodInfo** outMethod) {
    if (object == controllerStateModel.ptr() && ifacePrefix && std::strcmp(ifacePrefix,"IPrimitiveModel") == 0 && slotIndex == 1) {
        if (outFn) *outFn = setPrimitiveObjMethod.pointer;
        if (outMethod) *outMethod = setPrimitiveObjMethod.ptr();
        return true;
    }
    return false;
}
void* GetMethodPointer(const MethodInfo* method) { return method ? reinterpret_cast<const Method*>(method)->pointer : nullptr; }
bool SetMethodPointer(const MethodInfo* method,void* replacement,void** original) {
    auto* value = const_cast<Method*>(reinterpret_cast<const Method*>(method));
    if (original && !*original) *original = value->pointer;
    value->pointer = replacement; return true;
}
bool PatchClassInterfaceSlot(Il2CppClass*,Il2CppClass*,uint32_t,void*,void**,const MethodInfo*) { return false; }
bool PatchClassVirtualSlot(Il2CppClass*,const MethodInfo* method,void* replacement,void** original) {
    return SetMethodPointer(method,replacement,original);
}
bool ReadTransformPos(void* object,Vec3& outPos) {
    return SafeRead<Vec3>(object,offsets::field::CharTransform_X,&outPos);
}
bool WriteTransformPos(void* object,const Vec3& position) {
    ++positionWrites; return SafeWrite<Vec3>(object,offsets::field::CharTransform_X,position);
}
bool GuardEnter() { return true; }
void GuardLeave() {}
void UpdateGamePointersOnMainThread(void*) {}
void ForceCursorMenuState(bool) {}
bool GetMainCameraBasis(Vec3&,Vec3&,Vec3&,Vec3&) { return false; }
}
namespace rr::hooks {
bool InstallInlineHook(uintptr_t,void*,void**) { return false; }
bool RemovePointerHooksForDetour(void*) { return false; }
}
namespace rr::eac_guard { void EnsureEosPInvokeGuard() {} void MaintainStartupGuard(void*) {} }
namespace rr::aimbot { void OnMainThreadTick() {} void ShutdownOnMainThread() {} }

int main() {
    using namespace rr;
    const Vec3 destination{7,8,9};
    Reset(0);
    Check(noclip::TeleportTo(destination),"body index zero is a valid local physics body");
    Check(lastBody == (uint64_t{2} << 32) && containsCalls == 1 && enabledCalls == 1 && awakeCalls == 1 &&
        velocityCalls == 1 && warpCalls == 1 && positionWrites == 1 && Same(lastDestination,destination),
        "validate membership and enabled state before forwarding exact packed body and native move");

    Reset(-1);
    Check(!noclip::TeleportTo(destination),"reject native PhysicsBodyId.Null sentinel -1");
    NoMutation("null body cannot reach native physics or model writes");
    Reset(-2); Check(!noclip::TeleportTo(destination),"reject malformed negative body ID"); NoMutation("negative body leaves state intact");
    Reset(7,255); Check(!noclip::TeleportTo(destination),"reject unsupported body layer"); NoMutation("invalid layer leaves state intact");
    Reset(7); bodyModel.Set(offsets::field::BodyIdModel_Value,int32_t{8});
    Check(!noclip::TeleportTo(destination),"reject body ID that changed after pointer capture"); NoMutation("stale body leaves state intact");
    Reset(7); containsBody = false;
    Check(!noclip::TeleportTo(destination) && containsCalls == 1 && enabledCalls == 0,"removed body is rejected before enabled-state lookup");
    NoMutation("removed body never reaches unchecked native mutation");
    Reset(7); bodyEnabled = false;
    Check(!noclip::TeleportTo(destination),"reject disabled character physics body"); NoMutation("disabled body leaves state intact");
    Reset(7); insideVehicle = true;
    Check(!noclip::TeleportTo(destination) && containsCalls == 0,"reject seated vehicle state before physics queries");
    NoMutation("vehicle state cannot be teleported through the character body");
    Reset(7); scene.Set(offsets::field::PhysicsSceneModel_Data,static_cast<void*>(nullptr));
    Check(!noclip::TeleportTo(destination),"reject disposed physics scene"); NoMutation("disposed scene leaves state intact");
    Reset(7); scene.Set(offsets::field::PhysicsSceneModel_Scene,static_cast<void*>(nullptr));
    Check(!noclip::TeleportTo(destination),"reject missing scene implementation"); NoMutation("missing implementation leaves state intact");
    for (const char* name : {"ContainsBody","IsEnabled","get_InVehicleModel","get_IsInsideVehicle","Awake","SetLinearVelocity","Warp"}) {
        Reset(7); missingMethod = name;
        Check(!noclip::TeleportTo(destination),"missing required safety or movement method fails closed");
        NoMutation("missing method leaves native and model state intact");
    }
    Reset(7); throwOnContains = true;
    Check(!noclip::TeleportTo(destination),"contain native validation exception"); NoMutation("validation exception leaves state intact");
    Reset(7); throwOnWarp = true; g_cfg.noclipEnabled = true;
    Check(!noclip::TeleportTo(destination) && !g_cfg.noclipEnabled && positionWrites == 0,
        "native movement exception disables noclip before writing character transforms");
    Reset(7); g_unloadRequested.store(true);
    Check(!noclip::TeleportTo(destination),"unloading blocks native physics movement"); NoMutation("unloading leaves state intact");
    Reset(7); Check(!noclip::TeleportTo({std::numeric_limits<float>::quiet_NaN(),0,0}),"reject nonfinite position");
    NoMutation("nonfinite position leaves state intact");
    Reset(7); g_status.physicsSceneModel = nullptr;
    Check(noclip::TeleportTo(destination) && positionWrites == 1 && warpCalls == 0,
        "preserve transform-only teleport when no physics scene is bound and noclip is disabled");
    Reset(7); g_status.physicsSceneModel = nullptr; g_cfg.noclipEnabled = true;
    Check(!noclip::TeleportTo(destination) && !g_cfg.noclipEnabled,"active noclip fails closed when physics scene disappears");
    NoMutation("missing active scene leaves state intact");

    Reset(0); Check(noclip::Initialize(),"install isolated broadphase callback");
    using ContactFn = void (*)(void*,uint64_t,int32_t,uint64_t,int32_t,void*,const void*);
    const auto dispatch = reinterpret_cast<ContactFn>(contactMethod.pointer);
    const uint64_t body0 = uint64_t{2} << 32;
    g_cfg.noclipEnabled = true;
    Check(!g_cfg.disableTriggerContacts,"trigger contacts stay enabled by default so cabinets and triggers remain interactive");
    originalContacts = 0; dispatch(nullptr,body0,0,99,0,contact.ptr(),nullptr);
    Check(originalContacts == 1,"unvalidated noclip does not suppress local collision handling");
    noclip::OnMainThreadTick(nullptr);
    Check(g_cfg.noclipEnabled && warpCalls == 0,"enable valid noclip without repeatedly warping an idle character");
    contact.Set(offsets::field::ContactInfo_IsShouldContact,uint8_t{1});
    contact.Set(offsets::field::ContactInfo_IsTriggerContact,uint8_t{0});
    dispatch(nullptr,body0,0,99,0,contact.ptr(),nullptr);
    Check(originalContacts == 2 && contact.Get<uint8_t>(offsets::field::ContactInfo_IsShouldContact) == 0 &&
        contact.Get<uint8_t>(offsets::field::ContactInfo_IsTriggerContact) == 1,
        "default noclip clears solid collision while preserving trigger contacts from the original callback");
    g_cfg.disableTriggerContacts = true;
    contact.Set(offsets::field::ContactInfo_IsShouldContact,uint8_t{1});
    contact.Set(offsets::field::ContactInfo_IsTriggerContact,uint8_t{1});
    dispatch(nullptr,body0,0,99,0,contact.ptr(),nullptr);
    Check(originalContacts == 2 && contact.Get<uint8_t>(offsets::field::ContactInfo_IsShouldContact) == 0 &&
        contact.Get<uint8_t>(offsets::field::ContactInfo_IsTriggerContact) == 0,
        "validated body zero suppresses both solid and trigger contacts when trigger suppression is explicitly enabled");
    contact.Set(offsets::field::ContactInfo_IsShouldContact,uint8_t{1});
    dispatch(nullptr,body0 | 0xAABBCC0000000000ULL,0,99,0,contact.ptr(),nullptr);
    Check(originalContacts == 2 && contact.Get<uint8_t>(offsets::field::ContactInfo_IsShouldContact) == 0,
        "body-key matching ignores native struct padding bytes");
    g_cfg.disableTriggerContacts = false;
    using Update = void (*)(void*,const void*);
    reinterpret_cast<Update>(previousTicksMethod.pointer)(nullptr,nullptr);
    Check(originalPreviousTicks == 1,"noclip preserves global prediction simulation bookkeeping");

    // Verify SimulateNewTickUpdater post-pinning prevents gravity/server drift jitter and keeps ground state active.
    g_cfg.noclipFlyMode = true;
    noclip::OnMainThreadTick(nullptr);
    groundModel.bytes = {};
    groundModel.Set(0,groundClass.ptr());
    groundModel.Set(offsets::field::CharGround_Found,uint8_t{0});
    character.Set(offsets::field::BattleChar_GroundModel,groundModel.ptr());
    driftDuringNewTick = true;
    const int warpsBeforeTick = warpCalls;
    reinterpret_cast<Update>(newTickMethod.pointer)(nullptr,nullptr);
    driftDuringNewTick = false;
    Check(originalNewTicks == 1 && warpCalls == warpsBeforeTick + 1 &&
        Same(transform.Get<Vec3>(offsets::field::CharTransform_X),{1,2,3}) &&
        groundModel.Get<uint8_t>(offsets::field::CharGround_Found) == 1,
        "new-tick simulation drift is re-pinned to noclip position while keeping grounded state for cabinet interaction");
    character.Set(offsets::field::BattleChar_GroundModel,static_cast<void*>(nullptr));

    // Verify mid-tick ECS ground spherecast, controller state, interruption, and stop-on-move hooks
    // keep prolonged interactions (Breach/Unlock/Loot) alive while noclipping.
    using SystemTickFn = void (*)(void*,void*,const void*);
    controllerStateModel.bytes = {};
    controllerStateModel.Set(0,primitiveStateClass.ptr());
    currentControllerState = fallingStateToken.ptr();
    lastPosModel.bytes = {};
    lastPosModel.Set(0,lastPositionClass.ptr());
    lastPosModel.Set(offsets::field::LastPosition_X,Vec3{9.0f,9.0f,9.0f});
    character.Set(offsets::field::BattleChar_GroundModel,groundModel.ptr());
    character.Set(offsets::field::BattleChar_ControllerState,controllerStateModel.ptr());
    character.Set(offsets::field::BattleChar_LastPosition,lastPosModel.ptr());
    groundSphereCastContactSawSolid = false;
    reinterpret_cast<SystemTickFn>(groundSphereCastMethod.pointer)(nullptr,nullptr,nullptr);
    Check(originalGroundSphereCasts == 1 && groundSphereCastContactSawSolid &&
        groundModel.Get<uint8_t>(offsets::field::CharGround_Found) == 1,
        "ground spherecast keeps floor detection intact and forces GroundFound when hovering in noclip");
    reinterpret_cast<SystemTickFn>(stateByGroundMethod.pointer)(nullptr,nullptr,nullptr);
    Check(originalStateByGround == 1 && currentControllerState == groundedStateToken.ptr(),
        "controller state stays Grounded mid-tick via IPrimitiveModel interface slot fallback");
    currentControllerState = fallingStateToken.ptr();
    interruptSawGrounded = false;
    reinterpret_cast<SystemTickFn>(interruptByControllerMethod.pointer)(nullptr,nullptr,nullptr);
    Check(originalInterruptByController == 1 && interruptSawGrounded,
        "controller interruption system sees Grounded before cancelling Breach or prolonged interactions");
    stopOnMoveSawSyncedPos = false;
    reinterpret_cast<SystemTickFn>(stopOnMoveMethod.pointer)(nullptr,nullptr,nullptr);
    Check(originalStopOnMove == 1 && stopOnMoveSawSyncedPos,
        "stop-on-move system sees synced LastPositionModel when hovering idle during breach");
    character.Set(offsets::field::BattleChar_GroundModel,static_cast<void*>(nullptr));
    character.Set(offsets::field::BattleChar_ControllerState,static_cast<void*>(nullptr));
    character.Set(offsets::field::BattleChar_LastPosition,static_cast<void*>(nullptr));

    // Verify PlayerMovementInterpolationUpdater pins local SetMovementModel and Jump/Crouch inputs pause in fly mode.
    Object<0x40> playerInterpUpdater;
    playerInterpUpdater.Set(offsets::field::PlayerMovementInterp_SetMovement,clientSetMovement.ptr());
    clientSetMovement.Set(offsets::field::SetMovementModel_X,Vec3{9.0f,9.0f,9.0f});
    clientSetMovement.Set(offsets::field::SetMovementModel_Vx,5.0f);
    reinterpret_cast<Update>(playerMovementInterpMethod.pointer)(playerInterpUpdater.ptr(),nullptr);
    Check(originalPlayerMovementInterp == 0 && Same(clientSetMovement.Get<Vec3>(offsets::field::SetMovementModel_X),{1,2,3}) &&
        clientSetMovement.Get<float>(offsets::field::SetMovementModel_Vx) == 0.0f,
        "local PlayerMovementInterpolationUpdater stays pinned to noclip position");
    reinterpret_cast<Update>(jumpInputMethod.pointer)(nullptr,nullptr);
    reinterpret_cast<Update>(crouchInputMethod.pointer)(nullptr,nullptr);
    Check(originalJumpInputs == 0 && originalCrouchInputs == 0,
        "fly noclip suppresses Space jump and C/LCtrl crouch inputs that block interactions");

    // Verify MovementInterpolationUpdater pins local SetMovementModel without affecting remote characters.
    clientCharacter.bytes = {}; clientSetMovement.bytes = {}; remoteSetMovement.bytes = {};
    clientCharacter.Set(offsets::field::ClientChar_SetMovement,clientSetMovement.ptr());
    g_status.clientCharacter = clientCharacter.ptr();
    Object<0x40> interpUpdater;
    interpUpdater.Set(offsets::field::MovementInterp_SetMovement,clientSetMovement.ptr());
    clientSetMovement.Set(offsets::field::SetMovementModel_Vx,9.0f);
    reinterpret_cast<Update>(movementInterpMethod.pointer)(interpUpdater.ptr(),nullptr);
    Check(originalMovementInterp == 0 && Same(clientSetMovement.Get<Vec3>(offsets::field::SetMovementModel_X),{1,2,3}) &&
        clientSetMovement.Get<float>(offsets::field::SetMovementModel_Vx) == 0.0f,
        "movement interpolation updater stays pinned for local character during noclip");
    interpUpdater.Set(offsets::field::MovementInterp_SetMovement,remoteSetMovement.ptr());
    reinterpret_cast<Update>(movementInterpMethod.pointer)(interpUpdater.ptr(),nullptr);
    Check(originalMovementInterp == 1,"remote movement interpolation updaters remain unaffected by local noclip");
    g_status.clientCharacter = nullptr;

    Object<0x40> updater;
    updater.Set(0x18,character.ptr()); updater.Set(0x30,Vec3{4,5,6});
    reinterpret_cast<Update>(positionMethod.pointer)(updater.ptr(),nullptr);
    Check(originalPositionUpdates == 0 && Same(updater.Get<Vec3>(0x30),{}),
        "position-offset suppression applies only to the validated local character");
    Object<0x40> remoteCharacter;
    remoteCharacter.Set(offsets::field::BattleChar_Id,int32_t{43});
    updater.Set(0x18,remoteCharacter.ptr()); updater.Set(0x30,Vec3{4,5,6});
    reinterpret_cast<Update>(positionMethod.pointer)(updater.ptr(),nullptr);
    Check(originalPositionUpdates == 1 && Same(updater.Get<Vec3>(0x30),{4,5,6}),
        "remote position-prediction callbacks and data remain unchanged");
    int contactsBefore = originalContacts;
    dispatch(nullptr,body0 + 1,0,99,0,contact.ptr(),nullptr);
    Check(originalContacts == contactsBefore + 1,"remote collisions preserve original handling");
    insideVehicle = true; noclip::OnMainThreadTick(nullptr);
    Check(!g_cfg.noclipEnabled,"entering vehicle disables active noclip before movement");
    reinterpret_cast<Update>(jumpInputMethod.pointer)(nullptr,nullptr);
    reinterpret_cast<Update>(crouchInputMethod.pointer)(nullptr,nullptr);
    Check(originalJumpInputs == 1 && originalCrouchInputs == 1,
        "disabling noclip immediately restores normal Jump and Crouch inputs");
    contactsBefore = originalContacts;
    dispatch(nullptr,body0,0,99,0,contact.ptr(),nullptr);
    Check(originalContacts == contactsBefore + 1,"vehicle transition restores original collision handling");
    Reset(0); g_cfg.noclipEnabled = true; noclip::OnMainThreadTick(nullptr);
    g_unloadRequested.store(true);
    contactsBefore = originalContacts;
    dispatch(nullptr,body0,0,99,0,contact.ptr(),nullptr);
    Check(originalContacts == contactsBefore + 1,"unload gate immediately restores original collision handling");

    Reset(0);
    g_cfg.protectedLaunch = true;
    g_cfg.allowInlineFallbacks = false;
    g_cfg.noclipEnabled = true;
    noclip::SetMainThreadExtraCallback(&ExtraTick);
    Check(g_status.unityUpdateHookActive,"BuiltInUpdater vtable hook activates main-thread updates without inline fallbacks");
    reinterpret_cast<Update>(builtInMethod.pointer)(nullptr,nullptr);
    Check(originalBuiltInUpdates == 1 && extraTickCalls == 1 && g_status.mainThreadId.load() == GetCurrentThreadId(),
        "BuiltInUpdater vtable hook runs main-thread movement and registered callbacks under protected launch");
    noclip::SetMainThreadExtraCallback(nullptr);

    // Verify server-sync telemetry, MoveShooterKeyboardInputUpdater steering, interaction hold, and sync-on-disable.
    Reset(0);
    g_cfg.noclipEnabled = true;
    g_cfg.noclipFlyMode = true;
    g_cfg.noclipServerSync = true;
    g_cfg.noclipSyncOnDisable = true;
    replicatedTransform.bytes = {};
    replicatedTransform.Set(0, replicatedTransformClass.ptr());
    prolongedModel.bytes = {};
    prolongedModel.Set(0, prolongedClass.ptr());
    character.Set(offsets::field::BattleChar_ReplicatedTransform, replicatedTransform.ptr());
    character.Set(offsets::field::BattleChar_ProlongedInteraction, prolongedModel.ptr());
    serverReplicatedPos = {1.0f, 2.0f, 3.0f};
    prolongedInAnyProcess = false;
    prolongedEntityId = 0;
    noclip::OnMainThreadTick(nullptr);
    Check(g_status.hasServerPos && Same(g_status.serverPos, {1, 2, 3}) && g_status.serverDesyncDist < 0.01f,
        "reads authoritative server position via CharacterReplicatedTransformModel::get_Position");

    // Move local noclip position 4m ahead along +Z while server body lags at (1,2,3).
    Check(noclip::TeleportTo({1.0f, 2.0f, 7.0f}), "advance local noclip position ahead of server");
    noclip::OnMainThreadTick(nullptr);
    Check(g_status.serverDesyncDist > 3.9f && g_status.serverDesyncDist < 4.1f,
        "tracks live 3D server desync distance");

    battleInputModel.bytes = {};
    playerMoveInput.bytes = {};
    moveShooterUpdater.bytes = {};
    moveShooterUpdater.Set(offsets::field::MoveShooterInput_BattleInput, battleInputModel.ptr());
    moveShooterUpdater.Set(offsets::field::MoveShooterInput_PlayerMovement, playerMoveInput.ptr());
    originalMoveShooterInputs = 0;
    reinterpret_cast<Update>(moveShooterInputMethod.pointer)(moveShooterUpdater.ptr(), nullptr);
    Check(originalMoveShooterInputs == 0 &&
        std::fabs(battleInputModel.Get<float>(offsets::field::BattleInput_MoveDirection)) < 0.01f &&
        battleInputModel.Get<float>(offsets::field::BattleInput_MoveDirection + 4) > 0.99f &&
        battleInputModel.Get<void*>(offsets::field::BattleInput_SprintInput) == sprintEnableToken.ptr(),
        "steers server BattleInputModel move vector and sprint toward noclip position");

    // When a prolonged interaction (breach / take cash) starts, server move input must immediately zero.
    prolongedInAnyProcess = true;
    prolongedEntityId = 777;
    noclip::OnMainThreadTick(nullptr);
    Check(g_status.interactionActive && g_status.interactionEntityId == 777,
        "detects active prolonged interaction and target entity id");
    reinterpret_cast<Update>(moveShooterInputMethod.pointer)(moveShooterUpdater.ptr(), nullptr);
    Check(std::fabs(battleInputModel.Get<float>(offsets::field::BattleInput_MoveDirection)) < 0.0001f &&
        std::fabs(battleInputModel.Get<float>(offsets::field::BattleInput_MoveDirection + 4)) < 0.0001f &&
        battleInputModel.Get<void*>(offsets::field::BattleInput_SprintInput) == sprintDisableToken.ptr(),
        "holds server move input at zero during prolonged interaction so StopActionsOnMoveSystem never cancels it");

    // RequestSyncToServer snaps client cleanly back to authoritative server position.
    prolongedInAnyProcess = false;
    noclip::RequestSyncToServer();
    noclip::OnMainThreadTick(nullptr);
    Check(Same(g_status.playerPos, {1.0f, 2.0f, 3.0f}) && g_status.serverDesyncDist < 0.01f,
        "RequestSyncToServer aligns client transform to authoritative server position");

    // Disabling noclip with noclipSyncOnDisable snaps cleanly back to server position.
    Check(noclip::TeleportTo({5.0f, 2.0f, 8.0f}), "offset noclip before disabling");
    g_cfg.noclipEnabled = false;
    noclip::OnMainThreadTick(nullptr);
    Check(Same(g_status.playerPos, {1.0f, 2.0f, 3.0f}),
        "disabling noclip cleanly syncs local position back to authoritative server position");

    std::printf("PASS: %d noclip safety checks\n",checks);
}
