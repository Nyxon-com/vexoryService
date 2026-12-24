#include "aimbot.h"
#include "aim_control.h"
#include "config.h"
#include "hook_engine.h"
#include "il2cpp.h"
#include "noclip.h"
#include "esp_geometry.h"
#include "renderer.h"
#include "target_point.h"
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>

extern "C" void RRTestResetDrawCalls();
extern "C" int RRTestDrawCalls();
extern "C" void RRTestSetViewport(int width, int height);
extern "C" size_t RRTestLineCount();
extern "C" bool RRTestGetLine(size_t index, float* coordinates, uint32_t* color);
extern "C" bool RRTestLastOutline(float* rectangle, uint32_t* color);
extern "C" bool RRTestHasDrawnText(const char* exactText);
extern "C" bool RRTestHasDrawnTextContaining(const char* needle);

namespace {
using rr::il2cpp::Il2CppAssembly;
using rr::il2cpp::Il2CppClass;
using rr::il2cpp::Il2CppDomain;
using rr::il2cpp::Il2CppImage;
using rr::il2cpp::Il2CppObject;
using rr::il2cpp::FieldInfo;
using rr::il2cpp::MethodInfo;
using Update = void (*)(void*, const void*);
using SystemTick = void (*)(void*, void*, const void*);

int checks = 0;
int originalUpdates = 0;
int originalCursorUpdates = 0;
int originalSpreadArgsTicks = 0;
int originalSpreadTicks = 0;
void* lastSpreadTick = nullptr;
void* localSpreadArgs = nullptr;
void* remoteSpreadArgs = nullptr;
struct CameraFovEntry { void* camera = nullptr; float value = 75.0f; };
std::array<CameraFovEntry, 4> cameraFovs{};
int metadataLookups = 0;
int matrixCalls = 0;
int nativeProjectionCalls = 0;
rr::esp::Viewport cameraViewport{};
bool validMatrices = true;
bool validCameraBasis = true;
bool tracerPerspectiveProj = false;
std::array<void*, 19> humanoidBones{};
void Check(bool value, const char* label) {
    ++checks;
    if (!value) {
        std::fprintf(stderr, "FAIL: %s\n", label);
        std::exit(1);
    }
}

template <size_t Size>
struct Object {
    alignas(16) std::array<unsigned char, Size> data{};
    void* ptr() { return data.data(); }
    template <typename T> void Set(size_t offset, const T& value) {
        Check(offset + sizeof(T) <= Size, "fixture field stays within object");
        std::memcpy(data.data() + offset, &value, sizeof(value));
    }
    template <typename T> T Get(size_t offset) const {
        T value{};
        std::memcpy(&value, data.data() + offset, sizeof(value));
        return value;
    }
};

struct FakeClass {
    Object<0x300> runtime;
    const char* image;
    const char* namespc;
    const char* name;
    Il2CppClass* ptr() { return reinterpret_cast<Il2CppClass*>(runtime.ptr()); }
};
struct FakeMethod {
    void* pointer = nullptr;
    std::array<unsigned char, 0x78> metadata{};
    const MethodInfo* ptr() const { return reinterpret_cast<const MethodInfo*>(this); }
};

FakeClass classes[] = {
    {{}, "Game.dll", "Start", "UnityEntry"},
    {{}, "Models.dll", "Models.Models.TransformModel", "CharacterTransformModel"},
    {{}, "Battle.dll", "Game.Battle.EntityModel.Player", "PlayerEntityModel"},
    {{}, "Battle.dll", "Game.Battle.EntityModel.BattleCharacter", "BattleCharacterEntityModel"},
    {{}, "UnityEngine.CoreModule.dll", "UnityEngine", "Camera"},
    {{}, "Game.dll", "Game", "BuiltInUpdater"},
    {{}, "Models.dll", "Models.Systems", "WeaponSpreadArgsSystem"},
    {{}, "Models.dll", "Models.Systems", "WeaponSpreadSystem"},
    {{}, "Models.dll", "Models.Models.TransformModel", "TransformModel"},
    {{}, "Game.dll", "Game", "Game"},
    {{}, "Core.dll", "System.Collections.Generic", "List`1"},
    {{}, "Battle.dll", "Game.Battle", "BattleEntitiesUpdater"},
    {{}, "Core.dll", "System.Collections.Generic", "Dictionary`2"},
    {{}, "Battle.dll", "Game.Battle.EntityModel.BattleCharacter.Views", "BattleCharacterEntityView"},
    {{}, "Battle.dll", "Game.Battle.Entities.BattleCharacter", "CharacterMovementView"},
    {{}, "Battle.dll", "Game.Battle.Entities.BattleCharacter", "CharacterAnimationView"},
    {{}, "UnityEngine.CoreModule.dll", "UnityEngine", "Animator"},
    {{}, "UnityEngine.CoreModule.dll", "UnityEngine", "Transform"},
    {{}, "Game.dll", "Game", "ScreenManager"},
    {{}, "Battle.dll", "Game.Battle", "StartGameScreenUpdater"},
    {{}, "Battle.dll", "Game.Battle", "BattleScreenUpdater"},
    {{}, "Battle.dll", "Game.Battle", "BattleUpdater"},
    {{}, "Models.dll", "Models.Models", "TestBooleanModel"},
    {{}, "Game.dll", "Game", "GameModel"},
    {{}, "Battle.dll", "Game.Battle", "BattleModel"},
    {{}, "Battle.dll", "Game.Battle", "BattleEntitiesModel"},
    {{}, "Battle.dll", "Game.Battle.EntityModel.Player", "PlayerClientModel"},
    {{}, "Models.dll", "Models.Models.BattleCharacter", "BattleCharacterModel"},
    {{}, "Models.dll", "Models.Models.BattleCharacterPrivate", "BattleCharacterPrivateModel"},
    {{}, "Models.dll", "Models.Models.BodyId", "BodyIdModel"},
    {{}, "UnityEngine.CoreModule.dll", "UnityEngine", "Component"},
    {{}, "Models.dll", "Models.Models.Knockout", "KnockoutModel"},
    {{}, "Models.dll", "Models.Models.BattleCharacterStateModel", "BattleCharacterStateModel"},
    {{}, "Models.dll", "Models.Models.ShotArgs", "ShotArgsModel"},
    {{}, "Models.dll", "Models.Models.ShotResultModel", "ShotResultModel"},
    {{}, "Models.dll", "Models.References.Weapon", "WeaponDescription"},
    {{}, "Battle.dll", "Game.Battle.EntityModel.BattleCharacter.Location", "IsHiddenModel"},
    {{}, "Models.dll", "Models.Models.CharacterHideObjectState", "CharacterHideObjectStateModel"}
};

// Spare slot inside the 0x300-byte fake BattleCharacterModel for its velocity model.
constexpr uint32_t kVelocityModelField = 0x2E0;
constexpr uint32_t kShotArgsModelField = 0xF8;
constexpr uint32_t kShotResultModelField = 0x100;
constexpr uint32_t kClientIsHiddenModelField = 0x28;
constexpr uint32_t kPrivateHideStateField = 0x218;

struct FakeField {
    size_t classIndex;
    const char* name;
    uint32_t offset;
};
const FakeField fields[] = {
    {0, "_game", rr::offsets::field::UnityEntry_Game},
    {9, "<GameModel>k__BackingField", rr::offsets::field::Game_GameModel},
    {23, "_battleModel", rr::offsets::field::GameModel_BattleModel},
    {24, "<BattleEntitiesModel>k__BackingField", rr::offsets::field::BattleModel_BattleEntitiesModel},
    {24, "LocationSafeDoorModel", rr::offsets::field::BattleModel_LocationSafeDoorModel},
    {24, "<PlayerRotationInput>k__BackingField", rr::offsets::field::BattleModel_PlayerRotationInput},
    {25, "_physicsSceneModel", rr::offsets::field::BattleEntities_PhysicsSceneModel},
    {25, "<Player>k__BackingField", rr::offsets::field::BattleEntities_Player},
    {25, "_models", rr::offsets::field::BattleEntities_ModelsDict},
    {2, "<ClientModel>k__BackingField", rr::offsets::field::PlayerEntity_ClientModel},
    {2, "<ServerModel>k__BackingField", rr::offsets::field::PlayerEntity_ServerModel},
    {3, "<ServerModel>k__BackingField", rr::offsets::field::BattleCharEntity_ServerModel},
    {27, "<Id>k__BackingField", rr::offsets::field::BattleChar_Id},
    {27, "<BodyIdModel>k__BackingField", rr::offsets::field::BattleChar_BodyIdModel},
    {27, "<Transform>k__BackingField", rr::offsets::field::BattleChar_Transform},
    {27, "<PrivateModel>k__BackingField", rr::offsets::field::BattleChar_PrivateModel},
    {27, "<IsDead>k__BackingField", rr::offsets::field::BattleChar_IsDead},
    {27, "<KnockoutModel>k__BackingField", rr::offsets::field::BattleChar_KnockoutModel},
    {27, "<StateModel>k__BackingField", rr::offsets::field::BattleChar_StateModel},
    {27, "<CrouchModel>k__BackingField", rr::offsets::field::BattleChar_CrouchModel},
    {27, "<Velocity>k__BackingField", kVelocityModelField},
    {27, "<ShotArgsModel>k__BackingField", kShotArgsModelField},
    {27, "<ShotResultModel>k__BackingField", kShotResultModelField},
    {34, "<ShotResult>k__BackingField", 0x10},
    {34, "<HasResult>k__BackingField", 0x18},
    {34, "<TargetTickIndex>k__BackingField", 0x20},
    {34, "<Count>k__BackingField", 0x28},
    {34, "<Weapon>k__BackingField", 0x30},
    {35, "<Range>k__BackingField", 0x30},
    {28, "<Health>k__BackingField", rr::offsets::field::PrivateChar_Health},
    {28, "<HideObjectStateModel>k__BackingField", kPrivateHideStateField},
    {26, "<IsHiddenModel>k__BackingField", kClientIsHiddenModelField},
    {36, "IsHidden", 0x10},
    {29, "<Value>k__BackingField", rr::offsets::field::BodyIdModel_Value},
    {1, "<X>k__BackingField", rr::offsets::field::CharTransform_X},
    {1, "<Y>k__BackingField", rr::offsets::field::CharTransform_Y},
    {1, "<Z>k__BackingField", rr::offsets::field::CharTransform_Z},
    {12, "_entries", rr::offsets::field::Dict_Entries},
    {12, "_count", rr::offsets::field::Dict_Count}
};
const char* imageNames[] = {"Game.dll", "Models.dll", "Battle.dll", "UnityEngine.CoreModule.dll"};
const Il2CppAssembly* assemblies[4]{};
FakeMethod updateMethod;
FakeMethod setPositionMethod;
FakeMethod cameraMainMethod;
FakeMethod projectionMethod;
FakeMethod cursorMethod;
FakeMethod getFovMethod;
FakeMethod setFovMethod;
FakeMethod spreadArgsTickMethod;
FakeMethod spreadTickMethod;
FakeMethod viewMatrixMethod;
FakeMethod projectionMatrixMethod;
FakeMethod viewportMethod;
FakeMethod renderedPositionMethod;
FakeMethod humanMethod;
FakeMethod boneMethod;
FakeMethod deadValueMethod;
FakeMethod knockedOutMethod;
FakeMethod characterStateValueMethod;
FakeMethod cameraTransformMethod;
FakeMethod cameraForwardMethod;
FakeMethod cameraRightMethod;
FakeMethod shotArgsPositionMethod;
FakeMethod hideStateIsHiddenMethod;
FakeMethod hideStateEntityIdMethod;
struct ExtraFakeClass {
    const char* image = nullptr;
    const char* namespc = nullptr;
    const char* name = nullptr;
    FakeClass klass{};
};
struct ExtraFakeField {
    Il2CppClass* klass = nullptr;
    FakeField field{};
};
struct ExtraFakeMethod {
    Il2CppClass* klass = nullptr;
    const char* name = nullptr;
    int count = 0;
    FakeMethod method{};
};
std::array<ExtraFakeClass, 24> extraClasses{};
std::array<ExtraFakeField, 24> extraFields{};
std::array<ExtraFakeMethod, 24> extraMethods{};
size_t extraClassCount = 0;
size_t extraFieldCount = 0;
size_t extraMethodCount = 0;

void ResetExtraFakeTypes() {
    extraClassCount = 0;
    extraFieldCount = 0;
    extraMethodCount = 0;
}

Il2CppClass* AddExtraClass(const char* image, const char* namespc, const char* name) {
    auto& entry = extraClasses[extraClassCount++];
    entry.image = image;
    entry.namespc = namespc;
    entry.name = name;
    entry.klass = {};
    entry.klass.image = image;
    entry.klass.namespc = namespc;
    entry.klass.name = name;
    entry.klass.runtime.Set(0x10, name);
    return entry.klass.ptr();
}

void AddExtraField(Il2CppClass* klass, const char* name, uint32_t offset) {
    extraFields[extraFieldCount++] = {klass, {0, name, offset}};
}

void AddExtraMethod(Il2CppClass* klass, const char* name, int count, void* pointer) {
    auto& entry = extraMethods[extraMethodCount++];
    entry.klass = klass;
    entry.name = name;
    entry.count = count;
    entry.method.pointer = pointer;
}
Object<0x20> camera;
Object<0x20> cameraTransform;

Il2CppDomain* Domain() { return reinterpret_cast<Il2CppDomain*>(imageNames); }
const Il2CppAssembly** Assemblies(const Il2CppDomain*, size_t* count) {
    *count = std::size(assemblies);
    return assemblies;
}
const Il2CppImage* Image(const Il2CppAssembly* value) {
    return reinterpret_cast<const Il2CppImage*>(value);
}
const char* ImageName(const Il2CppImage* value) {
    return reinterpret_cast<const char*>(value);
}
const char* ClassName(Il2CppClass* klass) {
    for (auto& item : classes) if (item.ptr() == klass) return item.name;
    for (size_t i = 0; i < extraClassCount; ++i)
        if (extraClasses[i].klass.ptr() == klass) return extraClasses[i].name;
    return nullptr;
}
Il2CppClass* ObjectClass(Il2CppObject* object) {
    Il2CppClass* klass = nullptr;
    if (object) std::memcpy(&klass, object, sizeof(klass));
    return klass;
}
FieldInfo* Field(Il2CppClass* klass, const char* name) {
    ++metadataLookups;
    for (const auto& field : fields)
        if (classes[field.classIndex].ptr() == klass && std::strcmp(field.name, name) == 0)
            return reinterpret_cast<FieldInfo*>(const_cast<FakeField*>(&field));
    for (size_t i = 0; i < extraFieldCount; ++i)
        if (extraFields[i].klass == klass && std::strcmp(extraFields[i].field.name, name) == 0)
            return reinterpret_cast<FieldInfo*>(&extraFields[i].field);
    return nullptr;
}
size_t FieldOffset(FieldInfo* field) {
    return reinterpret_cast<const FakeField*>(field)->offset;
}
Il2CppClass* Class(const Il2CppImage* image, const char* namespc, const char* name) {
    ++metadataLookups;
    for (auto& item : classes) {
        if (std::strcmp(item.image, ImageName(image)) == 0 &&
            std::strcmp(item.namespc, namespc) == 0 && std::strcmp(item.name, name) == 0)
            return item.ptr();
    }
    for (size_t i = 0; i < extraClassCount; ++i) {
        if (std::strcmp(extraClasses[i].image, ImageName(image)) == 0 &&
            std::strcmp(extraClasses[i].namespc, namespc) == 0 &&
            std::strcmp(extraClasses[i].name, name) == 0)
            return extraClasses[i].klass.ptr();
    }
    return nullptr;
}
const MethodInfo* Method(Il2CppClass* klass, const char* name, int count) {
    ++metadataLookups;
    if (klass == classes[0].ptr() && count == 0 && std::strcmp(name, "Update") == 0)
        return updateMethod.ptr();
    if (klass == classes[1].ptr() && count == 3 && std::strcmp(name, "SetPosition") == 0)
        return setPositionMethod.ptr();
    if (klass == classes[4].ptr() && count == 0 && std::strcmp(name, "get_main") == 0)
        return cameraMainMethod.ptr();
    if (klass == classes[4].ptr() && count == 1 && std::strcmp(name, "WorldToScreenPoint") == 0)
        return projectionMethod.ptr();
    if (klass == classes[4].ptr() && count == 0 && std::strcmp(name, "get_fieldOfView") == 0)
        return getFovMethod.ptr();
    if (klass == classes[4].ptr() && count == 1 && std::strcmp(name, "set_fieldOfView") == 0)
        return setFovMethod.ptr();
    if (klass == classes[4].ptr() && count == 0 && std::strcmp(name, "get_worldToCameraMatrix") == 0)
        return viewMatrixMethod.ptr();
    if (klass == classes[4].ptr() && count == 0 && std::strcmp(name, "get_nonJitteredProjectionMatrix") == 0)
        return projectionMatrixMethod.ptr();
    if (klass == classes[4].ptr() && count == 0 && std::strcmp(name, "get_rect") == 0)
        return viewportMethod.ptr();
    if (klass == classes[5].ptr() && count == 0 && std::strcmp(name, "UpdateCursorLockMode") == 0)
        return cursorMethod.ptr();
    if (klass == classes[6].ptr() && count == 1 && std::strcmp(name, "Tick") == 0)
        return spreadArgsTickMethod.ptr();
    if (klass == classes[7].ptr() && count == 1 && std::strcmp(name, "Tick") == 0)
        return spreadTickMethod.ptr();
    if (klass == classes[17].ptr() && count == 0 && std::strcmp(name, "get_position") == 0)
        return renderedPositionMethod.ptr();
    if (klass == classes[16].ptr() && count == 0 && std::strcmp(name, "get_isHuman") == 0)
        return humanMethod.ptr();
    if (klass == classes[16].ptr() && count == 1 && std::strcmp(name, "GetBoneTransform") == 0)
        return boneMethod.ptr();
    if (klass == classes[22].ptr() && count == 0 && std::strcmp(name, "get_Value") == 0)
        return deadValueMethod.ptr();
    if (klass == classes[31].ptr() && count == 0 && std::strcmp(name, "get_IsKnockedOut") == 0)
        return knockedOutMethod.ptr();
    if (klass == classes[32].ptr() && count == 0 && std::strcmp(name, "get_Value") == 0)
        return characterStateValueMethod.ptr();
    if (klass == classes[30].ptr() && count == 0 && std::strcmp(name, "get_transform") == 0)
        return cameraTransformMethod.ptr();
    if (klass == classes[17].ptr() && count == 0 && std::strcmp(name, "get_forward") == 0)
        return cameraForwardMethod.ptr();
    if (klass == classes[17].ptr() && count == 0 && std::strcmp(name, "get_right") == 0)
        return cameraRightMethod.ptr();
    if (klass == classes[33].ptr() && count == 0 && std::strcmp(name, "get_Position") == 0)
        return shotArgsPositionMethod.ptr();
    if (klass == classes[37].ptr() && count == 0 && std::strcmp(name, "get_IsHidden") == 0)
        return hideStateIsHiddenMethod.ptr();
    if (klass == classes[37].ptr() && count == 0 && std::strcmp(name, "get_HideObjectEntityId") == 0)
        return hideStateEntityIdMethod.ptr();
    for (size_t i = 0; i < extraMethodCount; ++i) {
        if (extraMethods[i].klass == klass && extraMethods[i].count == count &&
            std::strcmp(extraMethods[i].name, name) == 0)
            return extraMethods[i].method.ptr();
    }
    return nullptr;
}
void NativeUpdate(void*, const void*) { ++originalUpdates; }
bool HideStateIsHidden(void* object, const void*) {
    uint8_t value = 0;
    if (object) std::memcpy(&value, static_cast<unsigned char*>(object) + 0x10, sizeof(value));
    return value != 0;
}
int32_t HideStateEntityId(void* object, const void*) {
    int32_t value = 0;
    if (object) std::memcpy(&value, static_cast<unsigned char*>(object) + 0x14, sizeof(value));
    return value;
}
bool DeadValue(void* object, const void*) {
    bool value = false;
    std::memcpy(&value, static_cast<unsigned char*>(object) + 0x10, sizeof(value));
    return value;
}
bool KnockedOutValue(void* object, const void*) {
    bool value = false;
    std::memcpy(&value, static_cast<unsigned char*>(object) + 0x10, sizeof(value));
    return value;
}
int32_t CharacterStateValue(void* object, const void*) {
    int32_t value = 0;
    std::memcpy(&value, static_cast<unsigned char*>(object) + 0x10, sizeof(value));
    return value;
}
void NativeCursorUpdate(void*, const void*) { ++originalCursorUpdates; }
void SetSpread(void* object, float value) {
    using namespace rr::offsets::field;
    const uint8_t hasSpread = 1;
    auto data = static_cast<unsigned char*>(object);
    std::memcpy(data + WeaponSpreadArgs_HasSpread, &hasSpread, sizeof(hasSpread));
    std::memcpy(data + WeaponSpreadArgs_Spread, &value, sizeof(value));
    std::memcpy(data + WeaponSpreadArgs_OffsetX, &value, sizeof(value));
    std::memcpy(data + WeaponSpreadArgs_OffsetY, &value, sizeof(value));
}
bool SpreadEquals(void* object, float expected) {
    using namespace rr::offsets::field;
    auto data = static_cast<unsigned char*>(object);
    uint8_t hasSpread = 0;
    float spread = -1.0f, x = -1.0f, y = -1.0f;
    std::memcpy(&hasSpread, data + WeaponSpreadArgs_HasSpread, sizeof(hasSpread));
    std::memcpy(&spread, data + WeaponSpreadArgs_Spread, sizeof(spread));
    std::memcpy(&x, data + WeaponSpreadArgs_OffsetX, sizeof(x));
    std::memcpy(&y, data + WeaponSpreadArgs_OffsetY, sizeof(y));
    return hasSpread == (expected == 0.0f ? 0 : 1) && spread == expected && x == expected && y == expected;
}
void NativeSpreadArgsTick(void*, void* tick, const void*) {
    ++originalSpreadArgsTicks;
    lastSpreadTick = tick;
    SetSpread(localSpreadArgs, 3.0f);
    SetSpread(remoteSpreadArgs, 7.0f);
}
void NativeSpreadTick(void*, void* tick, const void*) {
    ++originalSpreadTicks;
    lastSpreadTick = tick;
    SetSpread(localSpreadArgs, 3.0f);
    SetSpread(remoteSpreadArgs, 7.0f);
}
void SetPosition(void* object, float x, float y, float z, const void*) {
    const rr::Vec3 value{x, y, z};
    std::memcpy(static_cast<unsigned char*>(object) + rr::offsets::field::CharTransform_X,
        &value, sizeof(value));
}
void* MainCamera(const void*) { return camera.ptr(); }
void* CameraTransform(void*, const void*) { return cameraTransform.ptr(); }
rr::Vec3 CameraForward(void*, const void*) {
    return {0.0f, 0.0f, validCameraBasis ? 1.0f : std::numeric_limits<float>::quiet_NaN()};
}
rr::Vec3 CameraRight(void*, const void*) { return {1.0f, 0.0f, 0.0f}; }
float& CameraFov(void* cameraValue) {
    for (auto& entry : cameraFovs) if (entry.camera == cameraValue) return entry.value;
    for (auto& entry : cameraFovs) if (!entry.camera) { entry.camera = cameraValue; return entry.value; }
    return cameraFovs.back().value;
}
float GetFov(void* cameraValue, const void*) { return CameraFov(cameraValue); }
void SetFov(void* cameraValue, float value, const void*) { CameraFov(cameraValue) = value; }
rr::Vec3 Project(void*, rr::Vec3 world, const void*) {
    ++nativeProjectionCalls;
    return {400.0f + world.x * 10.0f, 300.0f + world.y * 10.0f, world.z};
}
rr::esp::Matrix ViewMatrix(void*, const void*) {
    ++matrixCalls;
    rr::esp::Matrix result{};
    result.m[0] = result.m[5] = result.m[10] = result.m[15] = 1.0f;
    return result;
}
rr::esp::Matrix ProjectionMatrix(void*, const void*) {
    ++matrixCalls;
    rr::esp::Matrix result{};
    if (tracerPerspectiveProj) {
        result.m[0] = result.m[5] = result.m[10] = result.m[11] = 1.0f;
        return result;
    }
    result.m[0] = validMatrices ? 0.025f : std::numeric_limits<float>::quiet_NaN();
    result.m[5] = 1.0f / 30.0f;
    result.m[10] = result.m[15] = 1.0f;
    return result;
}
rr::Vec3* ShotArgsPosition(rr::Vec3* out, void* object, const void*) {
    std::memcpy(out, static_cast<unsigned char*>(object) + 0x10, sizeof(*out));
    return out;
}
rr::esp::Viewport Viewport(void*, const void*) { return cameraViewport; }
rr::esp::Matrix CloseAimProjection(void*, const void*) {
    rr::esp::Matrix result{};
    result.m[0] = 0.025f;
    result.m[5] = result.m[10] = result.m[15] = 1.0f;
    return result;
}
rr::Vec3 RenderedPosition(void* object, const void*) {
    rr::Vec3 position{};
    std::memcpy(&position, static_cast<unsigned char*>(object) + 0x10, sizeof(position));
    return position;
}
bool IsHuman(void*, const void*) { return true; }
void* HumanoidBone(void*, int id, const void*) {
    return id >= 0 && id < static_cast<int>(humanoidBones.size()) ? humanoidBones[static_cast<size_t>(id)] : nullptr;
}

// A known instruction stream makes cached native calls independent of compiler
// inlining and prologue selection. The original body remains ordinary C++.
void* CreateThunk(void* target) {
    auto code = static_cast<unsigned char*>(VirtualAlloc(nullptr, 4096,
        MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE));
    Check(code != nullptr, "allocate isolated update thunk");
    std::memset(code, 0x90, 16);
    code[16] = 0xFF;
    code[17] = 0x25;
    std::memset(code + 18, 0, 4);
    std::memcpy(code + 22, &target, sizeof(target));
    DWORD previous = 0;
    Check(VirtualProtect(code, 4096, PAGE_EXECUTE_READ, &previous) != FALSE,
        "make isolated update thunk executable");
    FlushInstructionCache(GetCurrentProcess(), code, 4096);
    return code;
}

struct World {
    static constexpr size_t kActorCapacity = 8;
    Object<0x30> entry;
    Object<0xF0> game;
    Object<0x18> gameModel;
    Object<0xA0> battle;
    Object<0xF0> entities;
    Object<0x30> localEntity;
    Object<0x38> client;
    Object<0x360> localCharacter;
    Object<0x228> localPrivate;
    Object<0x50> localWeaponSpreadArgs;
    Object<0x20> serverTransform;
    Object<0x20> clientTransform;
    Object<0x20> movement;
    Object<0x38> setMovement;
    Object<0x30> remoteEntity;
    Object<0x360> remoteCharacter;
    Object<0x228> remotePrivate;
    Object<0x50> remoteWeaponSpreadArgs;
    Object<0x20> remoteTransform;
    Object<0x30> dictionary;
    Object<0x20 + kActorCapacity * 0x18> entries;
    std::array<Object<0x30>, kActorCapacity - 1> extraEntities;
    std::array<Object<0x360>, kActorCapacity - 1> extraCharacters;
    std::array<Object<0x20>, kActorCapacity - 1> extraTransforms;

    void SetActorCount(size_t count) {
        using namespace rr::offsets::field;
        Check(count > 0 && count <= kActorCapacity, "actor count stays within fixture capacity");
        dictionary.Set(Dict_Count, static_cast<int32_t>(count));
        entries.Set(Array_Length, count);
        for (size_t i = 1; i < count; ++i) {
            const int32_t id = static_cast<int32_t>(i) + 2;
            extraEntities[i - 1].Set(0, classes[2].ptr());
            extraEntities[i - 1].Set(0x10, id);
            extraEntities[i - 1].Set(PlayerEntity_ServerModel, extraCharacters[i - 1].ptr());
            extraCharacters[i - 1].Set(0, classes[27].ptr());
            extraCharacters[i - 1].Set(BattleChar_Id, id);
            extraCharacters[i - 1].Set(BattleChar_Transform, extraTransforms[i - 1].ptr());
            extraTransforms[i - 1].Set(0, classes[1].ptr());
            extraTransforms[i - 1].Set(CharTransform_X, rr::Vec3{5.0f + static_cast<float>(i) * 2.0f, 0.0f, 10.0f});
            const size_t offset = Array_Data + i * DictIntObj_Stride;
            entries.Set(offset + DictIntObj_EntryHash, id);
            entries.Set(offset + DictIntObj_EntryKey, id);
            entries.Set(offset + DictIntObj_EntryValue, extraEntities[i - 1].ptr());
        }
    }

    World() {
        using namespace rr::offsets::field;
        entry.Set(0, classes[0].ptr());
        game.Set(0, classes[9].ptr());
        gameModel.Set(0, classes[23].ptr());
        battle.Set(0, classes[24].ptr());
        entities.Set(0, classes[25].ptr());
        client.Set(0, classes[26].ptr());
        localCharacter.Set(0, classes[27].ptr());
        remoteCharacter.Set(0, classes[27].ptr());
        localPrivate.Set(0, classes[28].ptr());
        remotePrivate.Set(0, classes[28].ptr());
        dictionary.Set(0, classes[12].ptr());
        entry.Set(UnityEntry_Game, game.ptr());
        game.Set(Game_GameModel, gameModel.ptr());
        gameModel.Set(GameModel_BattleModel, battle.ptr());
        battle.Set(BattleModel_BattleEntitiesModel, entities.ptr());
        entities.Set(BattleEntities_Player, localEntity.ptr());
        entities.Set(BattleEntities_ModelsDict, dictionary.ptr());
        localEntity.Set(PlayerEntity_ClientModel, client.ptr());
        localEntity.Set(0, classes[2].ptr());
        localEntity.Set(0x10, int32_t{1});
        localEntity.Set(PlayerEntity_ServerModel, localCharacter.ptr());
        localCharacter.Set(BattleChar_Id, int32_t{1});
        localCharacter.Set(BattleChar_Transform, serverTransform.ptr());
        localCharacter.Set(BattleChar_PrivateModel, localPrivate.ptr());
        localPrivate.Set(PrivateChar_WeaponSpreadArgs, localWeaponSpreadArgs.ptr());
        serverTransform.Set(0, classes[1].ptr());
        serverTransform.Set(CharTransform_X, rr::Vec3{1.0f, 2.0f, 3.0f});
        clientTransform.Set(0, classes[1].ptr());
        clientTransform.Set(CharTransform_X, rr::Vec3{1.0f, 2.0f, 3.0f});
        client.Set(ClientChar_Movement, movement.ptr());
        client.Set(ClientChar_SetMovement, setMovement.ptr());
        movement.Set(MovementModel_Transform, clientTransform.ptr());
        remoteEntity.Set(0, classes[2].ptr());
        remoteEntity.Set(0x10, int32_t{2});
        remoteEntity.Set(PlayerEntity_ServerModel, remoteCharacter.ptr());
        remoteCharacter.Set(BattleChar_Id, int32_t{2});
        remoteCharacter.Set(BattleChar_Transform, remoteTransform.ptr());
        remoteCharacter.Set(BattleChar_PrivateModel, remotePrivate.ptr());
        remotePrivate.Set(PrivateChar_WeaponSpreadArgs, remoteWeaponSpreadArgs.ptr());
        remoteTransform.Set(0, classes[1].ptr());
        remoteTransform.Set(CharTransform_X, rr::Vec3{5.0f, 0.0f, 10.0f});
        dictionary.Set(Dict_Entries, entries.ptr());
        dictionary.Set(Dict_Count, int32_t{1});
        entries.Set(Array_Length, uint32_t{1});
        entries.Set(Array_Data + DictIntObj_EntryHash, int32_t{1});
        entries.Set(Array_Data + DictIntObj_EntryKey, int32_t{2});
        entries.Set(Array_Data + DictIntObj_EntryValue, remoteEntity.ptr());
        SetActorCount(1);
    }
};

bool SamePosition(rr::Vec3 actual, rr::Vec3 expected) {
    return std::fabs(actual.x - expected.x) < 0.0001f &&
        std::fabs(actual.y - expected.y) < 0.0001f &&
        std::fabs(actual.z - expected.z) < 0.0001f;
}
void ExpectSnapshot() {
    rr::aimbot::OnMainThreadTick();
    Check(rr::g_status.espEntityCount == 1, "collect mock remote character snapshot");
    RRTestResetDrawCalls();
    rr::aimbot::RenderOverlay();
    Check(RRTestDrawCalls() > 0, "render collected remote character snapshot");
}
void ExpectCleared() {
    rr::g_status.aimLocked = true;
    rr::aimbot::OnMainThreadTick();
    Check(rr::g_status.espEntityCount == 0 && !rr::g_status.aimLocked,
        "clear target status after unavailable model data");
    RRTestResetDrawCalls();
    rr::aimbot::RenderOverlay();
    Check(RRTestDrawCalls() == 0, "discard stale render snapshots");
}

bool HasLine(float x1, float y1, float x2, float y2) {
    float coordinates[4]{};
    uint32_t color = 0;
    for (size_t i = 0; i < RRTestLineCount(); ++i)
        if (RRTestGetLine(i, coordinates, &color) &&
            std::fabs(coordinates[0] - x1) < 0.01f && std::fabs(coordinates[1] - y1) < 0.01f &&
            std::fabs(coordinates[2] - x2) < 0.01f && std::fabs(coordinates[3] - y2) < 0.01f) return true;
    return false;
}

void TestProjectionPerformance(World& world) {
    using namespace rr;
    const auto savedConfig = g_cfg;
    g_cfg.espOutline = false;
    g_cfg.espDeclutter = false;
    const int nativeBefore = nativeProjectionCalls;
    ExpectSnapshot();
    Check(nativeProjectionCalls > nativeBefore, "native projection fallback remains available");

    viewMatrixMethod.pointer = reinterpret_cast<void*>(&ViewMatrix);
    projectionMatrixMethod.pointer = reinterpret_cast<void*>(&ProjectionMatrix);
    viewportMethod.pointer = reinterpret_cast<void*>(&Viewport);
    g_cfg.espEnabled = false;
    aimbot::OnMainThreadTick();
    g_cfg.espEnabled = true;
    g_cfg.espSkeleton = false;
    g_cfg.espSmooth = false;
    g_cfg.espBoxes = false;
    g_cfg.espHealthBar = false;
    g_cfg.espHeadDot = false;
    g_cfg.espRoleTag = false;
    g_cfg.espDistance = false;
    g_cfg.espSnaplines = true;
    const int oneActorMatrices = matrixCalls;
    const int oneActorNative = nativeProjectionCalls;
    aimbot::OnMainThreadTick();
    Check(g_status.espEntityCount == 1 && matrixCalls == oneActorMatrices + 2 &&
        nativeProjectionCalls == oneActorNative, "one actor uses exactly two camera matrix calls per frame");
    RRTestResetDrawCalls();
    aimbot::RenderOverlay();
    float line[4]{};
    uint32_t color = 0;
    Check(RRTestLineCount() == 1 && RRTestGetLine(RRTestLineCount() - 1, line, &color), "capture one neutral actor snapline");
    Check(std::fabs(line[0] - 400.0f) < 0.01f && std::fabs(line[1] - 600.0f) < 0.01f &&
        std::fabs(line[2] - 450.0f) < 0.01f && std::fabs(line[3] - 300.0f) < 0.01f,
        "snapline joins viewport bottom center to projected actor root");
    Check((color & 0xFFFFFFu) == (esp::RoleColor(-1, false) & 0xFFFFFFu),
        "unknown role snapline retains neutral hue at its quieter opacity");
    const int warmedLookups = metadataLookups;
    aimbot::OnMainThreadTick();
    Check(metadataLookups == warmedLookups, "warmed feature callback performs no repeated metadata lookup");

    world.SetActorCount(World::kActorCapacity);
    g_cfg.espEnabled = false;
    aimbot::OnMainThreadTick();
    g_cfg.espEnabled = true;
    const int manyActorMatrices = matrixCalls;
    const int manyActorNative = nativeProjectionCalls;
    aimbot::OnMainThreadTick();
    Check(g_status.espEntityCount == static_cast<int>(World::kActorCapacity), "collect every bounded fixture actor");
    Check(matrixCalls == manyActorMatrices + 2 && nativeProjectionCalls == manyActorNative,
        "camera matrix call count stays constant as actor count increases");
    const int manyActorLookups = metadataLookups;
    aimbot::OnMainThreadTick();
    Check(metadataLookups == manyActorLookups, "warmed multi-actor callback reuses resolved metadata");
    RRTestResetDrawCalls();
    aimbot::RenderOverlay();
    Check(RRTestLineCount() == World::kActorCapacity, "render one root snapline per actor");

    world.entries.Set(rr::offsets::field::Array_Length, size_t{1});
    aimbot::OnMainThreadTick();
    Check(g_status.espEntityCount == 1,
        "nonzero capacity shrink invalidates cached actors without pointer or count change");
    world.entries.Set(rr::offsets::field::Array_Length, World::kActorCapacity);
    aimbot::OnMainThreadTick();
    Check(g_status.espEntityCount == static_cast<int>(World::kActorCapacity),
        "capacity restoration rediscovers actors immediately");

    RRTestSetViewport(1600, 900);
    RRTestResetDrawCalls();
    aimbot::RenderOverlay();
    Check(RRTestDrawCalls() == 0, "resize discards snapshots projected for previous viewport");
    aimbot::OnMainThreadTick();
    RRTestResetDrawCalls();
    aimbot::RenderOverlay();
    Check(HasLine(800.0f, 900.0f, 900.0f, 450.0f),
        "new viewport dimensions update snapline origin and projected root");

    RRTestSetViewport(800, 600);
    g_cfg.espSmooth = true;
    cameraViewport = {};
    aimbot::OnMainThreadTick();
    Sleep(20);
    cameraViewport = {0.10f, 0.0f, 0.90f, 1.0f};
    aimbot::OnMainThreadTick();
    Sleep(20);
    RRTestResetDrawCalls();
    aimbot::RenderOverlay();
    Check(HasLine(400.0f, 600.0f, 485.0f, 300.0f),
        "same-camera viewport rect change resets prediction before drawing new projection");
    g_cfg.espSmooth = false;
    cameraViewport = {0.25f, 0.25f, 0.5f, 0.5f};
    aimbot::OnMainThreadTick();
    RRTestResetDrawCalls();
    aimbot::RenderOverlay();
    Check(HasLine(400.0f, 600.0f, 425.0f, 300.0f),
        "camera sub-viewport is applied once during CPU projection");
    cameraViewport = {};
    validMatrices = false;
    const int invalidMatrixNative = nativeProjectionCalls;
    aimbot::OnMainThreadTick();
    Check(g_status.espEntityCount == static_cast<int>(World::kActorCapacity) &&
        nativeProjectionCalls > invalidMatrixNative, "invalid camera matrices retain working native projection fallback");
    validMatrices = true;

    aimbot::OnMainThreadTick();
    Sleep(220);
    RRTestResetDrawCalls();
    aimbot::RenderOverlay();
    Check(RRTestDrawCalls() == 0, "snapshots expire when main-thread updates stop");

    world.SetActorCount(1);
    g_cfg.espEnabled = false;
    aimbot::OnMainThreadTick();
    g_cfg = savedConfig;
    ExpectSnapshot();
}

void TestRenderedPoseIntegration(World& world) {
    using namespace rr;
    const auto savedConfig = g_cfg;
    g_cfg.espOutline = false;
    g_cfg.espDeclutter = false;
    g_cfg.espSkeletonOpacity = 1.0f;
    Object<0x30> updaterList;
    Object<0x28> updaterItems;
    Object<0x58> screenManager;
    Object<0xC0> startGameUpdater;
    Object<0x20> battleScreenUpdater;
    Object<0x98> battleUpdater;
    Object<0x118> updater;
    Object<0x30> viewDictionary;
    Object<0x38> viewEntries;
    Object<0xF0> view;
    Object<0x30> movementView, animationView, animator, root;
    std::array<Object<0x20>, 5> bones;
    world.game.Set(0, classes[9].ptr());
    world.game.Set(0x20, updaterList.ptr());
    updaterList.Set(0, classes[10].ptr());
    updaterList.Set(0x10, updaterItems.ptr());
    updaterList.Set(0x18, int32_t{1});
    updaterItems.Set(0x18, size_t{1});
    updaterItems.Set(0x20, screenManager.ptr());
    screenManager.Set(0, classes[18].ptr());
    screenManager.Set(0x50, startGameUpdater.ptr());
    startGameUpdater.Set(0, classes[19].ptr());
    startGameUpdater.Set(0xB8, battleScreenUpdater.ptr());
    battleScreenUpdater.Set(0, classes[20].ptr());
    battleScreenUpdater.Set(0x18, battleUpdater.ptr());
    battleUpdater.Set(0, classes[21].ptr());
    battleUpdater.Set(0x90, updater.ptr());
    updater.Set(0, classes[11].ptr());
    updater.Set(0x110, viewDictionary.ptr());
    viewDictionary.Set(0, classes[12].ptr());
    viewDictionary.Set(0x18, viewEntries.ptr());
    viewDictionary.Set(0x20, int32_t{1});
    viewEntries.Set(0x18, size_t{1});
    viewEntries.Set(0x20, int32_t{2});
    viewEntries.Set(0x24, int32_t{-1});
    viewEntries.Set(0x28, int32_t{2});
    viewEntries.Set(0x30, view.ptr());
    view.Set(0, classes[13].ptr());
    view.Set(0x20, movementView.ptr());
    view.Set(0x28, animationView.ptr());
    movementView.Set(0, classes[14].ptr());
    movementView.Set(0x20, root.ptr());
    animationView.Set(0, classes[15].ptr());
    animationView.Set(0x20, animator.ptr());
    animator.Set(0, classes[16].ptr());
    root.Set(0, classes[17].ptr());
    root.Set(0x10, Vec3{8.0f, 0.0f, 10.0f});
    constexpr std::array<int, 5> ids{11, 10, 8, 7, 0};
    constexpr std::array<float, 5> heights{1.6f, 1.45f, 1.25f, 1.0f, 0.85f};
    for (size_t i = 0; i < bones.size(); ++i) {
        bones[i].Set(0, classes[17].ptr());
        bones[i].Set(0x10, Vec3{8.0f, heights[i], 10.0f});
    }
    renderedPositionMethod.pointer = reinterpret_cast<void*>(&RenderedPosition);
    humanMethod.pointer = reinterpret_cast<void*>(&IsHuman);
    boneMethod.pointer = reinterpret_cast<void*>(&HumanoidBone);
    humanoidBones = {};
    humanoidBones[11] = bones[0].ptr();
    const auto previousClassName = il2cpp::g_api.class_get_name;
    il2cpp::g_api.class_get_name = &ClassName;
    g_cfg.espEnabled = false;
    aimbot::OnMainThreadTick();
    g_cfg.espEnabled = true;
    g_cfg.espSkeleton = true;
    g_cfg.espSmooth = false;
    g_cfg.espBoxes = true;
    g_cfg.espCornerBox = false;
    g_cfg.espHeadDot = false;
    g_cfg.espHealthBar = false;
    g_cfg.espSnaplines = false;
    g_cfg.espDistance = false;
    g_cfg.espRoleTag = false;
    aimbot::OnMainThreadTick();
    RRTestResetDrawCalls();
    aimbot::RenderOverlay();
    float rectangle[4]{};
    uint32_t color = 0;
    Check(g_status.espEntityCount == 1 && RRTestLastOutline(rectangle, &color),
        "render head-only live pose with visible actor box");
    Check(rectangle[2] >= 9.0f && rectangle[3] >= 15.0f &&
        std::fabs(rectangle[0] + rectangle[2] * 0.5f - 480.0f) < 0.01f,
        "incomplete live pose preserves body-sized bounds anchored to rendered root");
    g_cfg.espBoxes = false;
    RRTestResetDrawCalls();
    aimbot::RenderOverlay();
    Check(RRTestLineCount() == 0, "head-only live pose emits no fabricated skeleton links");

    for (size_t i = 0; i < ids.size(); ++i) humanoidBones[static_cast<size_t>(ids[i])] = bones[i].ptr();
    g_cfg.espBoxes = false;
    aimbot::OnMainThreadTick();
    RRTestResetDrawCalls();
    aimbot::RenderOverlay();
    float line[4]{};
    Check(RRTestLineCount() == 4 && RRTestGetLine(0, line, &color),
        "actual head neck chest spine and pelvis transforms emit four skeleton links");
    Check(std::fabs(line[0] - 480.0f) < 0.01f && std::fabs(line[1] - 284.0f) < 0.01f &&
        std::fabs(line[2] - 480.0f) < 0.01f && std::fabs(line[3] - 285.5f) < 0.01f,
        "rendered skeleton link endpoints match actual world bone projection");
    const auto red = color & 255u;
    const auto green = (color >> 8) & 255u;
    const auto blue = (color >> 16) & 255u;
    Check(red >= 180u && green >= 180u && blue >= 180u &&
        (std::max)({red, green, blue}) - (std::min)({red, green, blue}) <= 32u,
        "live skeleton remains readable neutral geometry without ally inference");
    g_cfg.espSkeleton = false;
    g_cfg.espSnaplines = true;
    g_cfg.espSmooth = true;
    aimbot::OnCameraRender(g_status.mainCamera);
    Sleep(20);
    root.Set(0x10, Vec3{12.0f, 0.5f, 10.0f});
    aimbot::OnCameraRender(g_status.mainCamera);
    Sleep(20);
    RRTestResetDrawCalls();
    aimbot::RenderOverlay();
    Check(g_status.espCameraSynchronized.load() && g_status.espRenderedCount.load() == 1,
        "camera callback publishes rendered-world poses for its camera");
    Check(RRTestLineCount() == 1 && RRTestGetLine(0, line, &color) &&
        std::fabs(line[2] - 520.0f) < 0.01f && std::fabs(line[3] - 295.0f) < 0.01f,
        "render-aligned moving vehicle root stays exact without screen-space extrapolation");
    aimbot::OnCameraRender(reinterpret_cast<void*>(0x1234));
    RRTestResetDrawCalls();
    aimbot::RenderOverlay();
    Check(RRTestGetLine(0, line, &color) && std::fabs(line[2] - 520.0f) < 0.01f,
        "unrelated camera callbacks cannot replace the active player snapshot");

    Object<0x20> rotation;
    void* const savedRotation = g_status.playerRotationInput;
    g_status.playerRotationInput = rotation.ptr();
    g_cfg.menuOpen = false;
    g_cfg.aimbotEnabled = true;
    g_cfg.aimRequireKey = false;
    g_cfg.aimIgnoreBehindWalls = false;
    g_cfg.aimTeamCheck = false;
    g_cfg.aimIgnoreDead = true;
    g_cfg.aimBone = 0;
    g_cfg.aimFovPx = 90.0f;
    g_cfg.aimMaxDistance = 100.0f;
    root.Set(0x10, Vec3{8.0f, 0.0f, 10.0f});
    auto scheduled = aim_control::GetDiagnostics().scheduled;
    aimbot::OnCameraRender(g_status.mainCamera);
    Check(aim_control::GetDiagnostics().scheduled == scheduled + 1 &&
        std::fabs(aimbot::GetAcquisitionDiagnostics().nearestFovPx - std::hypot(80.0f, 16.7f)) < 0.01f,
        "head mode schedules the animated joint when the root-based estimate would be outside FOV");

    bones[0].Set(0x10, Vec3{8.2f, 1.75f, 10.0f}); // pose-space move: 0.36 m from neck
    scheduled = aim_control::GetDiagnostics().scheduled;
    aimbot::OnCameraRender(g_status.mainCamera);    Check(aim_control::GetDiagnostics().scheduled == scheduled + 1 &&
        std::fabs(aimbot::GetAcquisitionDiagnostics().nearestFovPx - 84.349f) < 0.05f,
        "head mode follows each updated joint position");

    humanoidBones[11] = nullptr;
    scheduled = aim_control::GetDiagnostics().scheduled;
    aimbot::OnCameraRender(g_status.mainCamera);
    Check(aim_control::GetDiagnostics().scheduled == scheduled + 1,
        "missing head joint falls back to the real neck joint instead of fabricating a point above it");
    humanoidBones[10] = nullptr;
    root.Set(0x10, Vec3{0.0f, 0.0f, 10.0f});
    scheduled = aim_control::GetDiagnostics().scheduled;
    aimbot::OnCameraRender(g_status.mainCamera);
    Check(aim_control::GetDiagnostics().scheduled == scheduled + 1 &&
        aimbot::GetAcquisitionDiagnostics().missingHead == 0 && g_status.espEntityCount == 1,
        "missing head and neck joints fall back to a root-anchored synthetic head estimate");

    humanoidBones[11] = bones[0].ptr();
    humanoidBones[10] = bones[1].ptr();
    root.Set(0x10, Vec3{8.0f, 0.0f, 10.0f});
    scheduled = aim_control::GetDiagnostics().scheduled;
    aimbot::OnCameraRender(g_status.mainCamera);
    Check(aim_control::GetDiagnostics().scheduled == scheduled + 1,
        "head acquisition uses real joints again when the rig returns");

    Object<0x20> deadModel;
    deadModel.Set(0, classes[22].ptr());
    deadModel.Set(0x10, true);
    void* const savedDead = world.remoteCharacter.Get<void*>(offsets::field::BattleChar_IsDead);
    world.remoteCharacter.Set(offsets::field::BattleChar_IsDead, deadModel.ptr());
    world.SetActorCount(2);
    scheduled = aim_control::GetDiagnostics().scheduled;
    aimbot::OnCameraRender(g_status.mainCamera);
    Check(aim_control::GetDiagnostics().scheduled == scheduled + 1 &&
        aimbot::GetAcquisitionDiagnostics().dead == 1 &&
        aimbot::GetAcquisitionDiagnostics().missingHead == 0,
        "auto-switch skips the dead actor and locks the living rig-less actor through its synthetic head");
    world.SetActorCount(1);
    world.remoteCharacter.Set(offsets::field::BattleChar_IsDead, savedDead);
    g_cfg.aimbotEnabled = false;
    g_status.playerRotationInput = savedRotation;
    humanoidBones = {};
    world.game.Set(0, classes[9].ptr());
    world.game.Set(0x20, static_cast<void*>(nullptr));
    il2cpp::g_api.class_get_name = previousClassName;
    g_cfg.espEnabled = false;
    aimbot::OnMainThreadTick();
    g_cfg = savedConfig;
    ExpectSnapshot();
}

bool TestProlongedIsUseHideObject(void* prolonged, const void*) {
    uint8_t value = 0;
    if (prolonged) std::memcpy(&value, static_cast<unsigned char*>(prolonged) + 0x10, sizeof(value));
    return value != 0;
}

int32_t TestObjectEntityId14(void* object, const void*) {
    int32_t value = -1;
    if (object) std::memcpy(&value, static_cast<unsigned char*>(object) + 0x14, sizeof(value));
    return value;
}

void TestRemoteCabinetHiddenEsp(World& world) {
    using namespace rr;
    using namespace rr::offsets::field;
    const Config saved = g_cfg;
    const Vec3 savedRemotePos = world.remoteTransform.Get<Vec3>(CharTransform_X);
    void* const savedPrivate = world.remoteCharacter.Get<void*>(BattleChar_PrivateModel);

    g_cfg = Config{};
    g_cfg.aimbotEnabled = false;
    g_cfg.silentAimEnabled = false;
    g_cfg.espEnabled = true;
    g_cfg.espBoxes = true;
    g_cfg.espCornerBox = false;
    g_cfg.espOutline = true;
    g_cfg.espSmooth = false;
    g_cfg.espDeclutter = false;
    g_cfg.espHideDead = true;
    g_cfg.espMaxDistance = 250.0f;

    auto* customEntitiesCls = AddExtraClass("Battle.dll", "Game.Battle", "BattleEntitiesModel");
    auto* customCharCls = AddExtraClass("Models.dll", "Models.Models.BattleCharacter", "BattleCharacterModel");
    auto* worldEntitiesCls = AddExtraClass("Models.dll", "Models.Models.WorldEntities", "WorldEntitiesModel");
    auto* hideObjCls = AddExtraClass("Models.dll", "Models.Models.HideObject", "HideObjectModel");
    auto* locDescCls = AddExtraClass("Models.dll", "Models.References.HideObject", "LocationHideObjectDescription");
    auto* prolongedCls = AddExtraClass("Models.dll", "Models.Models.ProlongedInteraction", "ProlongedInteractionModel");
    auto* extCls = AddExtraClass("Models.dll", "Models.Utils.Extensions", "ProlongedInteractionExtensions");

    AddExtraField(customEntitiesCls, "<Player>k__BackingField", BattleEntities_Player);
    AddExtraField(customEntitiesCls, "_models", BattleEntities_ModelsDict);
    AddExtraField(customEntitiesCls, "<WorldEntitiesModel>k__BackingField", 0x60);
    AddExtraField(customCharCls, "<Id>k__BackingField", BattleChar_Id);
    AddExtraField(customCharCls, "<Transform>k__BackingField", BattleChar_Transform);
    AddExtraField(customCharCls, "<PrivateModel>k__BackingField", BattleChar_PrivateModel);
    AddExtraField(customCharCls, "<StateModel>k__BackingField", BattleChar_StateModel);
    AddExtraField(customCharCls, "<ProlongedInteractionModel>k__BackingField", 0x280);
    AddExtraField(worldEntitiesCls, "<HideObjects>k__BackingField", 0x10);
    AddExtraField(hideObjCls, "<EntityId>k__BackingField", 0x14);
    AddExtraField(hideObjCls, "<Description>k__BackingField", 0x18);
    AddExtraField(locDescCls, "<Position>k__BackingField", 0x10);
    AddExtraMethod(extCls, "IsUseHideObjectInProcess", 1, reinterpret_cast<void*>(&TestProlongedIsUseHideObject));
    AddExtraMethod(prolongedCls, "IsUseHideObjectInProcess", 0, reinterpret_cast<void*>(&TestProlongedIsUseHideObject));
    AddExtraMethod(hideObjCls, "get_EntityId", 0, reinterpret_cast<void*>(&TestObjectEntityId14));
    AddExtraMethod(prolongedCls, "get_EntityId", 0, reinterpret_cast<void*>(&TestObjectEntityId14));

    // Remote actors use fresh classes so prior test negative field caches do not mask dynamic fields.
    world.entities.Set(0, customEntitiesCls);
    world.remoteCharacter.Set(0, customCharCls);
    world.remoteCharacter.Set(BattleChar_PrivateModel, static_cast<void*>(nullptr));

    Object<0x20> stateObj;
    stateObj.Set(0, classes[32].ptr());
    stateObj.Set(0x10, int32_t{3}); // BattleCharacterState::Hidden
    world.remoteCharacter.Set(BattleChar_StateModel, stateObj.ptr());

    aimbot::OnMainThreadTick();
    Check(g_status.espEntityCount == 1,
          "remote character with StateModel==Hidden (3) stays visible when HideDead is enabled");

    // Verify ProlongedInteractionModel + WorldEntitiesModel.HideObjects fallback when transform sits at origin.
    stateObj.Set(0x10, int32_t{0});
    Object<0x20> prolongedObj;
    prolongedObj.Set(0, prolongedCls);
    prolongedObj.Set(0x10, uint8_t{1});
    prolongedObj.Set(0x14, int32_t{77});
    world.remoteCharacter.Set(0x280, prolongedObj.ptr());
    world.remoteTransform.Set(CharTransform_X, Vec3{0.0f, 0.0f, 0.0f});

    Object<0x30> locDesc;
    locDesc.Set(0, locDescCls);
    locDesc.Set(0x10, Vec3{12.0f, 0.0f, 15.0f});

    Object<0x30> hideObj;
    hideObj.Set(0, hideObjCls);
    hideObj.Set(0x14, int32_t{-1}); // occupant not yet replicated on HideObjectModel; ProlongedInteractionModel supplies id=77
    hideObj.Set(0x18, locDesc.ptr());

    Object<0x20 + 0x18> hideEntries;
    hideEntries.Set(Array_Length, size_t{1});
    hideEntries.Set(Array_Data + DictIntObj_EntryHash, int32_t{1});
    hideEntries.Set(Array_Data + DictIntObj_EntryKey, int32_t{77});
    hideEntries.Set(Array_Data + DictIntObj_EntryValue, hideObj.ptr());

    Object<0x30> hideDict;
    hideDict.Set(0, classes[12].ptr());
    hideDict.Set(Dict_Entries, hideEntries.ptr());
    hideDict.Set(Dict_Count, int32_t{1});

    Object<0x20> worldEntities;
    worldEntities.Set(0, worldEntitiesCls);
    worldEntities.Set(0x10, hideDict.ptr());
    world.entities.Set(0x60, worldEntities.ptr());

    aimbot::OnMainThreadTick();
    Check(g_status.espEntityCount == 1,
          "prolonged UseHideObject keeps remote actor in ESP even at origin transform");
    RRTestResetDrawCalls();
    aimbot::RenderOverlay();
    float box[4]{};
    uint32_t boxColor = 0;
    Check(RRTestLastOutline(box, &boxColor) && std::fabs((box[0] + box[2] * 0.5f) - 520.0f) < 1.0f,
          "HideObjects cabinet fallback places ESP box at cabinet world position (12, 0, 15)");

    // Occupied HideObjectModel synthesizes ESP even when remote entity is absent from _models (AOI-culled).
    world.remoteCharacter.Set(0x280, static_cast<void*>(nullptr));
    world.dictionary.Set(Dict_Count, int32_t{0});
    hideObj.Set(0x14, int32_t{99}); // occupant entityId = 99
    aimbot::OnMainThreadTick();
    Check(g_status.espEntityCount == 1,
          "occupied HideObjectModel synthesizes ESP target when character entity is AOI-culled");
    RRTestResetDrawCalls();
    aimbot::RenderOverlay();
    Check(RRTestLastOutline(box, &boxColor) && std::fabs((box[0] + box[2] * 0.5f) - 520.0f) < 1.0f,
          "synthesized cabinet ESP box projects at occupied cabinet position");

    world.entities.Set(0, classes[25].ptr());
    world.entities.Set(0x60, static_cast<void*>(nullptr));
    world.remoteCharacter.Set(0, classes[27].ptr());
    world.remoteCharacter.Set(BattleChar_StateModel, static_cast<void*>(nullptr));
    world.remoteCharacter.Set(BattleChar_PrivateModel, savedPrivate);
    world.remoteTransform.Set(CharTransform_X, savedRemotePos);
    world.dictionary.Set(Dict_Count, int32_t{1});
    ResetExtraFakeTypes();
    g_cfg = saved;
    aimbot::OnMainThreadTick();
}

void TestAimDistanceIndependence(World& world) {
    using namespace rr;
    const Config saved = g_cfg;
    const auto position = world.remoteTransform.Get<Vec3>(offsets::field::CharTransform_X);
    g_cfg.espEnabled = g_cfg.aimbotEnabled = g_cfg.silentAimEnabled = false;
    aimbot::OnMainThreadTick();
    g_cfg.aimbotEnabled = true; g_cfg.aimIgnoreBehindWalls = false;
    g_cfg.aimMaxDistance = 20.0f; g_cfg.espMaxDistance = 250.0f;
    world.remoteTransform.Set(offsets::field::CharTransform_X,Vec3{0,0,80});
    aimbot::OnMainThreadTick();
    Check(g_status.espEntityCount == 0,"camera targeting rejects a distant actor even when ESP range is larger");
    g_cfg.aimMaxDistance = 100.0f; g_cfg.espMaxDistance = 30.0f;
    aimbot::OnMainThreadTick();
    Check(g_status.espEntityCount == 1,"camera acquisition distance is independent of the shorter ESP range");
    g_cfg.aimMaxDistance = std::numeric_limits<float>::quiet_NaN();
    aimbot::OnMainThreadTick();
    Check(g_status.espEntityCount == 0,"invalid camera acquisition distance cannot admit arbitrary targets");
    g_cfg.espEnabled = true; g_cfg.espMaxDistance = 250.0f;
    aimbot::OnMainThreadTick();
    Check(g_status.espEntityCount == 1,"invalid aim range does not disable the independently configured ESP");
    g_cfg.espEnabled = g_cfg.aimbotEnabled = false;
    aimbot::OnMainThreadTick();
    world.remoteTransform.Set(offsets::field::CharTransform_X,position);
    g_cfg = saved;
    ExpectSnapshot();
    TestRemoteCabinetHiddenEsp(world);
}

void TestAimAcquisitionBlockers(World& world) {
    using namespace rr;
    using aim_control::State;
    const Config saved = g_cfg;
    const bool savedCameraBasis = validCameraBasis;
    validCameraBasis = true;
    const bool hadPlayer = g_status.hasLocalPlayer;
    void* const cameraPointer = g_status.mainCamera;
    void* const entitiesPointer = g_status.battleEntities;
    const auto position = world.remoteTransform.Get<Vec3>(offsets::field::CharTransform_X);
    g_cfg.aimbotEnabled = true;
    g_cfg.espEnabled = g_cfg.silentAimEnabled = false;
    g_cfg.aimBone = 1;
    g_cfg.aimIgnoreBehindWalls = true;
    g_cfg.aimMaxDistance = 250.0f;
    g_cfg.aimFovPx = 450.0f;
    g_status.hasLocalPlayer = false;
    aimbot::OnMainThreadTick();
    Check(aim_control::GetDiagnostics().state == State::WaitingPlayer && !g_status.aimLocked,
        "missing local binding reports waiting for player instead of no target");
    g_status.hasLocalPlayer = true;
    g_status.mainCamera = nullptr;
    aimbot::OnMainThreadTick();
    Check(aim_control::GetDiagnostics().state == State::WaitingCamera,
        "missing camera reports its acquisition blocker");
    g_status.mainCamera = cameraPointer;
    g_status.battleEntities = nullptr;
    aimbot::OnMainThreadTick();
    Check(aim_control::GetDiagnostics().state == State::EntitiesUnavailable,
        "missing world reports an unavailable entity list");
    g_status.battleEntities = entitiesPointer;
    world.dictionary.Set(offsets::field::Dict_Entries, static_cast<void*>(nullptr));
    aimbot::OnCameraRender(cameraPointer);
    Check(aim_control::GetDiagnostics().state == State::EntitiesUnavailable,
        "unreadable acquisition entries preserve their failure state");
    world.dictionary.Set(offsets::field::Dict_Entries, world.entries.ptr());
    world.remoteTransform.Set(offsets::field::CharTransform_X, Vec3{0, 0, 20});
    const auto before = aim_control::GetDiagnostics().scheduled;
    aimbot::OnCameraRender(cameraPointer);
    Check(g_status.espEntityCount == 1 && aim_control::GetDiagnostics().scheduled == before &&
        aim_control::GetDiagnostics().state == State::VisibilityUnavailable && !g_status.aimLocked,
        "eligible actor with unavailable visibility reports the blocker without scheduling correction");
    auto acquisition = aimbot::GetAcquisitionDiagnostics();
    Check(acquisition.traceRequired && acquisition.traceOriginAvailable &&
        acquisition.inFov == 1 && acquisition.visibilityUnavailable == 1 && acquisition.selected == 0,
        "available camera trace origin is distinct from an unavailable collision query");
    validCameraBasis = false;
    aimbot::OnCameraRender(cameraPointer);
    acquisition = aimbot::GetAcquisitionDiagnostics();
    Check(acquisition.traceRequired && !acquisition.traceOriginAvailable &&
        acquisition.inFov == 1 && acquisition.visibilityUnavailable == 1 && acquisition.selected == 0 &&
        aim_control::GetDiagnostics().scheduled == before &&
        aim_control::GetDiagnostics().state == State::VisibilityUnavailable && !g_status.aimLocked,
        "nonfinite camera basis reports missing trace origin and fails closed without scheduling");
    validCameraBasis = true;
    aimbot::OnCameraRender(cameraPointer);
    acquisition = aimbot::GetAcquisitionDiagnostics();
    Check(acquisition.traceRequired && acquisition.traceOriginAvailable &&
        aim_control::GetDiagnostics().scheduled == before && acquisition.selected == 0,
        "recovering camera trace origin preserves collision-query failure without scheduling");
    world.remoteTransform.Set(offsets::field::CharTransform_X, position);
    g_status.hasLocalPlayer = hadPlayer;
    validCameraBasis = savedCameraBasis;
    g_cfg = saved;
    ExpectSnapshot();
    TestRemoteCabinetHiddenEsp(world);
}

void TestEspFilterIndependence(World& world) {
    using namespace rr;
    const Config saved = g_cfg;
    Object<0x20> deadModel;
    deadModel.Set(0, classes[22].ptr());
    deadModel.Set(0x10, true);
    world.remoteCharacter.Set(offsets::field::BattleChar_IsDead, deadModel.ptr());
    g_cfg.espEnabled = false;
    g_cfg.aimbotEnabled = false;
    g_cfg.silentAimEnabled = false;
    aimbot::OnMainThreadTick();
    g_cfg.espEnabled = true;
    g_cfg.espHideDead = false;
    g_cfg.aimIgnoreDead = true;
    aimbot::OnMainThreadTick();
    RRTestResetDrawCalls();
    aimbot::RenderOverlay();
    Check(g_status.espEntityCount == 1 && RRTestDrawCalls() > 0,
        "ESP shows a dead character when requested despite aim ignoring dead targets");
    g_cfg.espHideDead = true;
    g_cfg.aimIgnoreDead = false;
    aimbot::OnMainThreadTick();
    RRTestResetDrawCalls();
    aimbot::RenderOverlay();
    Check(g_status.espEntityCount == 0 && RRTestDrawCalls() == 0,
        "ESP hides dead characters independently of aim target preferences");
    world.remoteCharacter.Set(offsets::field::BattleChar_IsDead, static_cast<void*>(nullptr));
    g_cfg.espEnabled = false;
    aimbot::OnMainThreadTick();
    g_cfg = saved;
    ExpectSnapshot();
    TestRemoteCabinetHiddenEsp(world);
}

void TestSuccessfulAimAcquisition(World& world) {
    using namespace rr;
    const Config savedConfig = g_cfg;
    const Vec3 savedPosition = world.remoteTransform.Get<Vec3>(offsets::field::CharTransform_X);
    void* const savedRotation = g_status.playerRotationInput;
    void* const savedDead = world.remoteCharacter.Get<void*>(offsets::field::BattleChar_IsDead);
    const auto savedViewport = cameraViewport;
    const bool savedValidMatrices = validMatrices;
    void* const savedView = viewMatrixMethod.pointer;
    void* const savedProjection = projectionMatrixMethod.pointer;
    void* const savedRect = viewportMethod.pointer;
    const int savedWidth = renderer::GetScreenWidth();
    const int savedHeight = renderer::GetScreenHeight();
    Object<0x20> rotation;
    Object<0x20> deadModel;
    deadModel.Set(0, classes[22].ptr());
    deadModel.Set(0x10, true);
    g_status.playerRotationInput = rotation.ptr();
    cameraViewport = {};
    validMatrices = true;
    viewMatrixMethod.pointer = reinterpret_cast<void*>(&ViewMatrix);
    projectionMatrixMethod.pointer = reinterpret_cast<void*>(&ProjectionMatrix);
    viewportMethod.pointer = reinterpret_cast<void*>(&Viewport);
    RRTestSetViewport(800, 600);
    aim_control::testing::SetGates(true, true);
    g_cfg.menuOpen = false;
    g_cfg.aimRequireKey = false;
    g_cfg.aimTeamCheck = true;
    g_cfg.aimIgnoreDead = true;
    g_cfg.aimIgnoreBehindWalls = false;
    g_cfg.aimBone = 1;
    g_cfg.aimFovPx = 160.0f;
    g_cfg.aimMaxDistance = 100.0f;
    g_cfg.espMaxDistance = 250.0f;
    g_cfg.silentAimEnabled = false;
    const auto reset = [&] {
        g_cfg.aimbotEnabled = g_cfg.espEnabled = false;
        aimbot::OnCameraRender(g_status.mainCamera);
        g_cfg.aimbotEnabled = true;
    };

    world.remoteCharacter.Set(offsets::field::BattleChar_IsDead, static_cast<void*>(nullptr));
    world.remoteTransform.Set(offsets::field::CharTransform_X, Vec3{0.0f, 0.0f, 20.0f});
    reset();
    auto before = aim_control::GetDiagnostics().scheduled;
    aimbot::OnCameraRender(g_status.mainCamera);
    Check(aim_control::GetDiagnostics().scheduled == before + 1 &&
        aim_control::GetDiagnostics().state == aim_control::State::WaitingInput,
        "centered living nonally reaches real aim scheduling with ESP disabled");
    g_cfg.espEnabled = true;
    before = aim_control::GetDiagnostics().scheduled;
    aimbot::OnCameraRender(g_status.mainCamera);
    Check(aim_control::GetDiagnostics().scheduled == before + 1,
        "enabling ESP does not change successful aim acquisition");

    reset();
    g_cfg.espEnabled = true;
    world.remoteTransform.Set(offsets::field::CharTransform_X, Vec3{30.0f, 0.0f, 20.0f});
    before = aim_control::GetDiagnostics().scheduled;
    aimbot::OnCameraRender(g_status.mainCamera);
    Check(aim_control::GetDiagnostics().scheduled == before && g_status.espEntityCount == 1,
        "ESP-visible actor beyond acquisition radius does not schedule aim");
    Check(aim_control::GetDiagnostics().state == aim_control::State::OutsideFov &&
        aimbot::GetAcquisitionDiagnostics().outsideFov == 1 &&
        aimbot::GetAcquisitionDiagnostics().nearestFovPx > g_cfg.aimFovPx,
        "FOV rejection reports the measured radius instead of generic no target");

    reset();
    g_cfg.espEnabled = true;
    world.remoteTransform.Set(offsets::field::CharTransform_X, Vec3{0.0f, 0.0f, 200.0f});
    before = aim_control::GetDiagnostics().scheduled;
    aimbot::OnCameraRender(g_status.mainCamera);
    Check(aim_control::GetDiagnostics().scheduled == before && g_status.espEntityCount == 1,
        "centered actor inside ESP distance but beyond aim distance does not schedule");
    Check(aim_control::GetDiagnostics().state == aim_control::State::OutOfRange &&
        aimbot::GetAcquisitionDiagnostics().outsideRange == 1 &&
        aimbot::GetAcquisitionDiagnostics().nearestDistanceM > g_cfg.aimMaxDistance,
        "range rejection reports the measured distance while ESP remains active");

    reset();
    world.remoteTransform.Set(offsets::field::CharTransform_X, Vec3{0.0f, 0.0f, 20.0f});
    world.remoteCharacter.Set(offsets::field::BattleChar_IsDead, deadModel.ptr());
    before = aim_control::GetDiagnostics().scheduled;
    aimbot::OnCameraRender(g_status.mainCamera);
    Check(aim_control::GetDiagnostics().scheduled == before,
        "centered dead actor does not reach aim scheduling");
    Check(aim_control::GetDiagnostics().state == aim_control::State::DeadFiltered &&
        aimbot::GetAcquisitionDiagnostics().dead == 1,
        "dead filter reports its actual acquisition blocker");
    reset();
    g_cfg.aimIgnoreDead = false;
    before = aim_control::GetDiagnostics().scheduled;
    aimbot::OnCameraRender(g_status.mainCamera);
    Check(aim_control::GetDiagnostics().scheduled == before + 1,
        "disabling dead filter restores acquisition of the same actor");

    reset();
    g_cfg.aimIgnoreDead = true;
    world.remoteCharacter.Set(offsets::field::BattleChar_IsDead, static_cast<void*>(nullptr));
    world.remoteTransform.Set(offsets::field::CharTransform_X, Vec3{0.0f, -2.1f, 20.0f});
    projectionMatrixMethod.pointer = reinterpret_cast<void*>(&CloseAimProjection);
    g_cfg.aimFovPx = 300.0f;
    esp::Point feet{}, chest{};
    const auto lens = CloseAimProjection(nullptr, nullptr);
    Check(esp::Project(lens, {}, Vec3{0.0f, -2.1f, 20.0f}, 800, 600, feet) &&
        feet.y > 900.0f && esp::Project(lens, {}, Vec3{0.0f, -0.92f, 20.0f}, 800, 600, chest) &&
        std::hypot(chest.x - 400.0f, chest.y - 300.0f) < g_cfg.aimFovPx,
        "close actor fixture places feet outside expanded ESP view and chest inside aim radius");
    before = aim_control::GetDiagnostics().scheduled;
    aimbot::OnCameraRender(g_status.mainCamera);
    Check(aim_control::GetDiagnostics().scheduled == before + 1,
        "visible aim point schedules when actor feet lie outside expanded ESP view");
    Check(aimbot::GetAcquisitionDiagnostics().outsideView == 1 &&
        aimbot::GetAcquisitionDiagnostics().selected == 1 &&
        aimbot::GetAcquisitionDiagnostics().inFov == 1,
        "diagnostics distinguish off-screen feet from a valid selected aim point");
    g_cfg.espEnabled = true;
    before = aim_control::GetDiagnostics().scheduled;
    aimbot::OnCameraRender(g_status.mainCamera);
    Check(aim_control::GetDiagnostics().scheduled == before + 1,
        "ESP admission cannot suppress a valid close aim point");

    reset();
    g_cfg.aimbotEnabled = false;
    aimbot::OnCameraRender(g_status.mainCamera);
    world.remoteTransform.Set(offsets::field::CharTransform_X, savedPosition);
    world.remoteCharacter.Set(offsets::field::BattleChar_IsDead, savedDead);
    g_status.playerRotationInput = savedRotation;
    viewMatrixMethod.pointer = savedView;
    projectionMatrixMethod.pointer = savedProjection;
    viewportMethod.pointer = savedRect;
    cameraViewport = savedViewport;
    validMatrices = savedValidMatrices;
    RRTestSetViewport(savedWidth, savedHeight);
    aim_control::testing::SetGates(true, true);
    g_cfg = savedConfig;
    ExpectSnapshot();
}

void TestAimSwitchOnTargetDown(World& world) {
    using namespace rr;
    const Config savedConfig = g_cfg;
    void* const savedRotation = g_status.playerRotationInput;
    const auto savedViewport = cameraViewport;
    const bool savedValidMatrices = validMatrices;
    void* const savedView = viewMatrixMethod.pointer;
    void* const savedProjection = projectionMatrixMethod.pointer;
    void* const savedRect = viewportMethod.pointer;
    const int savedWidth = renderer::GetScreenWidth();
    const int savedHeight = renderer::GetScreenHeight();
    const Vec3 savedRemotePos = world.remoteTransform.Get<Vec3>(offsets::field::CharTransform_X);

    Object<0x20> rotation;
    g_status.playerRotationInput = rotation.ptr();
    cameraViewport = {};
    validMatrices = true;
    viewMatrixMethod.pointer = reinterpret_cast<void*>(&ViewMatrix);
    projectionMatrixMethod.pointer = reinterpret_cast<void*>(&ProjectionMatrix);
    viewportMethod.pointer = reinterpret_cast<void*>(&Viewport);
    RRTestSetViewport(800, 600);
    aim_control::testing::SetGates(true, true);
    g_cfg.menuOpen = false;
    g_cfg.aimRequireKey = false;
    g_cfg.aimTeamCheck = false;
    g_cfg.aimIgnoreDead = true;
    g_cfg.aimIgnoreBehindWalls = false;
    g_cfg.aimBone = 1;
    g_cfg.aimFovPx = 80.0f;
    g_cfg.aimMaxDistance = 120.0f;
    g_cfg.espEnabled = false;
    g_cfg.silentAimEnabled = false;

    // 3 enemies:
    //   actor 0 (id=2): centered inside FOV at z=15
    //   actor 1 (id=3): nearest other living enemy at (25, 0, 18) -> outside 80px FOV
    //   actor 2 (id=4): farther living enemy at (25, 0, 45) -> outside 80px FOV
    world.SetActorCount(3);
    world.remoteTransform.Set(offsets::field::CharTransform_X, Vec3{0.0f, 0.0f, 15.0f});
    world.extraTransforms[0].Set(offsets::field::CharTransform_X, Vec3{25.0f, 0.0f, 18.0f});
    world.extraTransforms[1].Set(offsets::field::CharTransform_X, Vec3{25.0f, 0.0f, 45.0f});

    Object<0x20> ko1, state2, dead3;
    ko1.Set(0, classes[31].ptr());
    ko1.Set(0x10, false);
    state2.Set(0, classes[32].ptr());
    state2.Set(0x10, int32_t{0}); // Idle
    dead3.Set(0, classes[22].ptr());
    dead3.Set(0x10, false);

    world.remoteCharacter.Set(offsets::field::BattleChar_IsDead, static_cast<void*>(nullptr));
    world.remoteCharacter.Set(offsets::field::BattleChar_KnockoutModel, ko1.ptr());
    world.extraCharacters[0].Set(offsets::field::BattleChar_StateModel, state2.ptr());
    world.extraCharacters[1].Set(offsets::field::BattleChar_IsDead, dead3.ptr());

    g_cfg.aimbotEnabled = false;
    aimbot::OnCameraRender(g_status.mainCamera);
    g_cfg.aimbotEnabled = true;

    // Frame 1: lock onto centered living target (id=2).
    auto before = aim_control::GetDiagnostics().scheduled;
    aimbot::OnCameraRender(g_status.mainCamera);
    Check(aim_control::GetDiagnostics().scheduled == before + 1 &&
        aimbot::GetAcquisitionDiagnostics().selected == 1,
        "acquire living centered target before knockout");

    // Frame 2: target 1 gets downed (IsKnockedOut == true, IsDead still false).
    // Must switch IMMEDIATELY (no 150ms metadata lag) to nearest living target (id=3) even outside FOV.
    ko1.Set(0x10, true);
    before = aim_control::GetDiagnostics().scheduled;
    aimbot::OnCameraRender(g_status.mainCamera);
    Check(aim_control::GetDiagnostics().scheduled == before + 1 &&
        aimbot::GetAcquisitionDiagnostics().dead == 1 &&
        aimbot::GetAcquisitionDiagnostics().selected == 1,
        "downed target via KnockoutModel immediately switches aim to nearest living target");

    // Frame 3: while still turning toward target 2 (still outside FOV), stay locked on target 2.
    before = aim_control::GetDiagnostics().scheduled;
    aimbot::OnCameraRender(g_status.mainCamera);
    Check(aim_control::GetDiagnostics().scheduled == before + 1 &&
        aimbot::GetAcquisitionDiagnostics().selected == 1,
        "switched living target remains tracked across subsequent frames while camera turns");

    // Frame 4: target 2 gets knocked out via StateModel == KnockedOut (5) -> switch to target 3 (id=4).
    state2.Set(0x10, int32_t{5});
    before = aim_control::GetDiagnostics().scheduled;
    aimbot::OnCameraRender(g_status.mainCamera);
    Check(aim_control::GetDiagnostics().scheduled == before + 1 &&
        aimbot::GetAcquisitionDiagnostics().dead == 2 &&
        aimbot::GetAcquisitionDiagnostics().selected == 1,
        "knocked-out state via StateModel chains aim to the next nearest living target");

    // Frame 5: target 3 dies -> no living targets left -> report DeadFiltered and stop scheduling.
    dead3.Set(0x10, true);
    before = aim_control::GetDiagnostics().scheduled;
    aimbot::OnCameraRender(g_status.mainCamera);
    Check(aim_control::GetDiagnostics().scheduled == before &&
        aim_control::GetDiagnostics().state == aim_control::State::DeadFiltered &&
        aimbot::GetAcquisitionDiagnostics().dead == 3,
        "clears aim cleanly with DeadFiltered once every nearby target is down or dead");

    // Cleanup fixture state.
    g_cfg.aimbotEnabled = false;
    aimbot::OnCameraRender(g_status.mainCamera);
    world.remoteCharacter.Set(offsets::field::BattleChar_KnockoutModel, static_cast<void*>(nullptr));
    world.extraCharacters[0].Set(offsets::field::BattleChar_StateModel, static_cast<void*>(nullptr));
    world.extraCharacters[1].Set(offsets::field::BattleChar_IsDead, static_cast<void*>(nullptr));
    world.SetActorCount(1);
    world.remoteTransform.Set(offsets::field::CharTransform_X, savedRemotePos);
    g_status.playerRotationInput = savedRotation;
    viewMatrixMethod.pointer = savedView;
    projectionMatrixMethod.pointer = savedProjection;
    viewportMethod.pointer = savedRect;
    cameraViewport = savedViewport;
    validMatrices = savedValidMatrices;
    RRTestSetViewport(savedWidth, savedHeight);
    aim_control::testing::SetGates(true, true);
    g_cfg = savedConfig;
    ExpectSnapshot();
}
}

void TestNativeVelocityLead(World& world) {
    using namespace rr;
    const Config savedConfig = g_cfg;
    const Vec3 savedPosition = world.remoteTransform.Get<Vec3>(offsets::field::CharTransform_X);
    void* const savedRotation = g_status.playerRotationInput;
    void* const savedDead = world.remoteCharacter.Get<void*>(offsets::field::BattleChar_IsDead);
    const auto savedViewport = cameraViewport;
    const bool savedValidMatrices = validMatrices;
    void* const savedView = viewMatrixMethod.pointer;
    void* const savedProjection = projectionMatrixMethod.pointer;
    void* const savedRect = viewportMethod.pointer;
    const int savedWidth = renderer::GetScreenWidth();
    const int savedHeight = renderer::GetScreenHeight();
    Object<0x20> rotation;
    Object<0x20> velocityModel;
    g_status.playerRotationInput = rotation.ptr();
    cameraViewport = {};
    validMatrices = true;
    viewMatrixMethod.pointer = reinterpret_cast<void*>(&ViewMatrix);
    projectionMatrixMethod.pointer = reinterpret_cast<void*>(&ProjectionMatrix);
    viewportMethod.pointer = reinterpret_cast<void*>(&Viewport);
    RRTestSetViewport(800, 600);
    aim_control::testing::SetGates(true, true);
    g_cfg.menuOpen = false;
    g_cfg.aimRequireKey = false;
    g_cfg.aimTeamCheck = true;
    g_cfg.aimIgnoreDead = true;
    g_cfg.aimIgnoreBehindWalls = false;
    g_cfg.aimBone = 1;
    g_cfg.aimFovPx = 160.0f;
    g_cfg.aimMaxDistance = 100.0f;
    g_cfg.espMaxDistance = 250.0f;
    g_cfg.silentAimEnabled = false;
    g_cfg.aimSmooth = 1.0f;
    g_cfg.aimPredictionStrength = 1.0f;
    g_cfg.aimPredictAcceleration = false;
    world.remoteCharacter.Set(offsets::field::BattleChar_IsDead, static_cast<void*>(nullptr));
    world.remoteTransform.Set(offsets::field::CharTransform_X, Vec3{0.0f, 0.0f, 20.0f});
    const auto reset = [&] {
        g_cfg.aimbotEnabled = g_cfg.espEnabled = false;
        aimbot::OnCameraRender(g_status.mainCamera);
        g_cfg.aimbotEnabled = true;
    };

    // Fixture lens: 10 px per metre on both axes, depth independent. The chest
    // estimate sits 1.18 m over the root, so a still target is 11.8 px off centre.
    world.remoteCharacter.Set(kVelocityModelField, static_cast<void*>(nullptr));
    reset();
    auto before = aim_control::GetDiagnostics().scheduled;
    aimbot::OnCameraRender(g_status.mainCamera);
    const float still = aimbot::GetAcquisitionDiagnostics().nearestFovPx;
    Check(aim_control::GetDiagnostics().scheduled == before + 1 && std::fabs(still - 11.8f) < 0.01f,
        "target without a velocity model is aimed at its unled chest point");

    // 20 m/s along +x with a 0.025 s pipeline lead moves the point 0.5 m = 5 px.
    velocityModel.Set(offsets::field::CharVelocity_X, Vec3{20.0f, 0.0f, 0.0f});
    world.remoteCharacter.Set(kVelocityModelField, velocityModel.ptr());
    reset();
    before = aim_control::GetDiagnostics().scheduled;
    aimbot::OnCameraRender(g_status.mainCamera);
    Check(aim_control::GetDiagnostics().scheduled == before + 1 &&
        std::fabs(aimbot::GetAcquisitionDiagnostics().nearestFovPx - std::hypot(5.0f, 11.8f)) < 0.02f,
        "native velocity moves the aim point by lead time times velocity");

    velocityModel.Set(offsets::field::CharVelocity_X, Vec3{0.0f, 0.0f, 0.0f});
    reset();
    before = aim_control::GetDiagnostics().scheduled;
    aimbot::OnCameraRender(g_status.mainCamera);
    Check(aim_control::GetDiagnostics().scheduled == before + 1 &&
        std::fabs(aimbot::GetAcquisitionDiagnostics().nearestFovPx - 11.8f) < 0.01f,
        "a stopped target carries no lead from earlier motion");

    // The fixture lens ignores depth, so a point behind the camera still
    // projects inside the aim circle; only the shared point validation stops it.
    world.remoteCharacter.Set(kVelocityModelField, static_cast<void*>(nullptr));
    world.remoteTransform.Set(offsets::field::CharTransform_X, Vec3{0.0f, 0.0f, -20.0f});
    reset();
    before = aim_control::GetDiagnostics().scheduled;
    aimbot::OnCameraRender(g_status.mainCamera);
    Check(aim_control::GetDiagnostics().scheduled == before &&
        aimbot::GetAcquisitionDiagnostics().pointRejects == 1 &&
        aimbot::GetAcquisitionDiagnostics().lastPointReject ==
            static_cast<uint8_t>(target_point::Reject::BehindCamera) &&
        aim_control::GetDiagnostics().state == aim_control::State::ProjectionUnavailable,
        "aim point behind the camera is rejected before it can schedule a correction");
    world.remoteTransform.Set(offsets::field::CharTransform_X, Vec3{0.0f, 0.0f, 20.0f});
    reset();
    before = aim_control::GetDiagnostics().scheduled;
    aimbot::OnCameraRender(g_status.mainCamera);
    Check(aim_control::GetDiagnostics().scheduled == before + 1 &&
        aimbot::GetAcquisitionDiagnostics().pointRejects == 0,
        "the same actor in front of the camera schedules normally");

    reset();
    g_cfg.aimbotEnabled = false;
    aimbot::OnCameraRender(g_status.mainCamera);
    world.remoteCharacter.Set(kVelocityModelField, static_cast<void*>(nullptr));
    world.remoteTransform.Set(offsets::field::CharTransform_X, savedPosition);
    world.remoteCharacter.Set(offsets::field::BattleChar_IsDead, savedDead);
    g_status.playerRotationInput = savedRotation;
    viewMatrixMethod.pointer = savedView;
    projectionMatrixMethod.pointer = savedProjection;
    viewportMethod.pointer = savedRect;
    cameraViewport = savedViewport;
    validMatrices = savedValidMatrices;
    RRTestSetViewport(savedWidth, savedHeight);
    aim_control::testing::SetGates(true, true);
    g_cfg = savedConfig;
    ExpectSnapshot();
}

void TestLocalOnlyTracers(World& world) {
    using namespace rr;
    const Config savedConfig = g_cfg;
    const bool savedHasLocal = g_status.hasLocalPlayer;
    const DWORD savedMainTid = g_status.mainThreadId.load(std::memory_order_acquire);
    void* const savedLocalArgs = world.localCharacter.Get<void*>(kShotArgsModelField);
    void* const savedLocalResult = world.localCharacter.Get<void*>(kShotResultModelField);
    void* const savedRemoteArgs = world.remoteCharacter.Get<void*>(kShotArgsModelField);
    void* const savedRemoteResult = world.remoteCharacter.Get<void*>(kShotResultModelField);

    Object<0x20> localShotArgs, remoteShotArgs;
    Object<0x40> localShotResult, remoteShotResult, localWeapon;
    // Array of 1 ShotResult struct (0x20 header + 0x44 bytes = 0x64).
    Object<0x80> localResultsBuf, remoteResultsBuf;

    localShotArgs.Set(0, classes[33].ptr());
    localShotArgs.Set(0x10, Vec3{0.4f, -0.2f, -2.0f});
    localWeapon.Set(0, classes[35].ptr());
    localWeapon.Set(0x30, 50.0f);
    localShotResult.Set(0, classes[34].ptr());
    localShotResult.Set(0x10, localResultsBuf.ptr());
    localShotResult.Set(0x18, uint8_t{0}); // HasResult = false initially
    localShotResult.Set(0x20, int64_t{0}); // TargetTickIndex = 0
    localShotResult.Set(0x28, int32_t{1}); // Count = 1
    localShotResult.Set(0x30, localWeapon.ptr());
    localResultsBuf.Set(offsets::field::Array_Length, uint32_t{1});
    localResultsBuf.Set(offsets::field::Array_Data + 0x00, uint8_t{0}); // miss -> uses weapon Range + ShotDirection
    localResultsBuf.Set(offsets::field::Array_Data + 0x30, Vec3{0.2f, 0.1f, 1.0f});

    remoteShotArgs.Set(0, classes[33].ptr());
    remoteShotArgs.Set(0x10, Vec3{0.0f, 0.0f, 4.0f});
    remoteShotResult.Set(0, classes[34].ptr());
    remoteShotResult.Set(0x10, remoteResultsBuf.ptr());
    remoteShotResult.Set(0x18, uint8_t{1}); // Remote fires immediately
    remoteShotResult.Set(0x20, int64_t{5});
    remoteShotResult.Set(0x28, int32_t{1});
    remoteResultsBuf.Set(offsets::field::Array_Length, uint32_t{1});
    remoteResultsBuf.Set(offsets::field::Array_Data + 0x00, uint8_t{1});
    remoteResultsBuf.Set(offsets::field::Array_Data + 0x18, Vec3{2.0f, 1.0f, 16.0f});

    world.localCharacter.Set(kShotArgsModelField, localShotArgs.ptr());
    world.localCharacter.Set(kShotResultModelField, localShotResult.ptr());
    world.remoteCharacter.Set(kShotArgsModelField, remoteShotArgs.ptr());
    world.remoteCharacter.Set(kShotResultModelField, remoteShotResult.ptr());

    tracerPerspectiveProj = true;
    cameraViewport = {0.0f, 0.0f, 1.0f, 1.0f};
    RRTestSetViewport(960, 540);
    g_status.mainThreadId.store(GetCurrentThreadId(), std::memory_order_release);
    g_status.hasLocalPlayer = true;
    g_cfg.protectedLaunch = true;
    g_cfg.espEnabled = false;
    g_cfg.aimbotEnabled = false;
    g_cfg.silentAimEnabled = false;
    g_cfg.noRecoil = false;
    g_cfg.noSpread = false;
    g_cfg.tracerEnabled = true;

    // Frame 1: seed local actor (HasResult=false) while remote already fired.
    aimbot::OnMainThreadTick();
    // Remote fires a second time while local still has not fired.
    remoteShotResult.Set(0x20, int64_t{6});
    aimbot::OnMainThreadTick();
    RRTestResetDrawCalls();
    aimbot::RenderOverlay();
    Check(RRTestLineCount() == 0, "remote entity shots never emit bullet tracers");

    // Frame 3: local player fires first shot on TargetTickIndex=0 starting behind near plane.
    localShotResult.Set(0x18, uint8_t{1});
    aimbot::OnMainThreadTick();
    RRTestResetDrawCalls();
    aimbot::RenderOverlay();
    Check(RRTestLineCount() > 0, "local player first shot on tick 0 behind near plane draws tracer");

    // Same tick repeated must not double-emit.
    const size_t firstShotLines = RRTestLineCount();
    aimbot::OnMainThreadTick();
    RRTestResetDrawCalls();
    aimbot::RenderOverlay();
    Check(RRTestLineCount() == firstShotLines, "steady ShotResult tick does not duplicate tracer");

    tracerPerspectiveProj = false;
    world.localCharacter.Set(kShotArgsModelField, savedLocalArgs);
    world.localCharacter.Set(kShotResultModelField, savedLocalResult);
    world.remoteCharacter.Set(kShotArgsModelField, savedRemoteArgs);
    world.remoteCharacter.Set(kShotResultModelField, savedRemoteResult);
    g_status.mainThreadId.store(savedMainTid, std::memory_order_release);
    g_status.hasLocalPlayer = savedHasLocal;
    g_cfg = savedConfig;
}

void TestProtectedLazySpreadHooks() {
    using namespace rr;
    const Config savedConfig = g_cfg;
    void* origArgsPtr = spreadArgsTickMethod.pointer;
    void* origSpreadPtr = spreadTickMethod.pointer;
    // Populate fake Il2CppClass vtable slot 0 on WeaponSpreadArgsSystem and WeaponSpreadSystem.
    classes[6].runtime.Set(offsets::il2cpp::Class_Vtable + 0, origArgsPtr);
    classes[6].runtime.Set(offsets::il2cpp::Class_Vtable + 8, spreadArgsTickMethod.ptr());
    classes[7].runtime.Set(offsets::il2cpp::Class_Vtable + 0, origSpreadPtr);
    classes[7].runtime.Set(offsets::il2cpp::Class_Vtable + 8, spreadTickMethod.ptr());

    g_cfg.protectedLaunch = true;
    g_cfg.allowInlineFallbacks = false;
    g_cfg.preferDataHooksOnly = true;
    g_cfg.espEnabled = false;
    g_cfg.aimbotEnabled = false;
    g_cfg.silentAimEnabled = false;
    g_cfg.noRecoil = false;
    g_cfg.noSpread = false;

    aimbot::OnMainThreadTick();
    Check(classes[6].runtime.Get<void*>(offsets::il2cpp::Class_Vtable) == origArgsPtr &&
          classes[7].runtime.Get<void*>(offsets::il2cpp::Class_Vtable) == origSpreadPtr &&
          !g_status.aimHooksActive,
        "protected launch installs zero spread vtable hooks while disabled");

    g_cfg.noSpread = true;
    aimbot::OnMainThreadTick();
    Check(classes[6].runtime.Get<void*>(offsets::il2cpp::Class_Vtable) != origArgsPtr &&
          classes[7].runtime.Get<void*>(offsets::il2cpp::Class_Vtable) != origSpreadPtr &&
          spreadArgsTickMethod.pointer == origArgsPtr &&
          spreadTickMethod.pointer == origSpreadPtr &&
          g_status.aimHooksActive,
        "enabling spread in protected launch patches only vtable slots without editing MethodInfo");

    g_cfg.noSpread = false;
    aimbot::OnMainThreadTick();
    Check(classes[6].runtime.Get<void*>(offsets::il2cpp::Class_Vtable) == origArgsPtr &&
          classes[7].runtime.Get<void*>(offsets::il2cpp::Class_Vtable) == origSpreadPtr &&
          !g_status.aimHooksActive,
        "disabling spread in protected launch restores both vtable slots");

    g_cfg = savedConfig;
}

int main() {
    using namespace rr;
    using namespace rr::offsets::field;
    for (size_t i = 0; i < std::size(assemblies); ++i)
        assemblies[i] = reinterpret_cast<const Il2CppAssembly*>(imageNames[i]);
    auto& api = il2cpp::g_api;
    api.base = reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
    api.domain_get = &Domain;
    api.domain_get_assemblies = &Assemblies;
    api.assembly_get_image = &Image;
    api.image_get_name = &ImageName;
    api.class_from_name = &Class;
    api.class_get_method_from_name = &Method;
    api.object_get_class = &ObjectClass;
    api.class_get_field_from_name = &Field;
    api.field_get_offset = &FieldOffset;
    api.initialized = true;
    camera.Set(0, classes[4].ptr());
    setPositionMethod.pointer = reinterpret_cast<void*>(&SetPosition);
    cameraMainMethod.pointer = reinterpret_cast<void*>(&MainCamera);
    projectionMethod.pointer = reinterpret_cast<void*>(&Project);
    getFovMethod.pointer = reinterpret_cast<void*>(&GetFov);
    setFovMethod.pointer = reinterpret_cast<void*>(&SetFov);
    deadValueMethod.pointer = reinterpret_cast<void*>(&DeadValue);
    knockedOutMethod.pointer = reinterpret_cast<void*>(&KnockedOutValue);
    characterStateValueMethod.pointer = reinterpret_cast<void*>(&CharacterStateValue);
    cameraTransform.Set(0, classes[17].ptr());
    cameraTransform.Set(0x10, Vec3{});
    cameraTransformMethod.pointer = reinterpret_cast<void*>(&CameraTransform);
    cameraForwardMethod.pointer = reinterpret_cast<void*>(&CameraForward);
    cameraRightMethod.pointer = reinterpret_cast<void*>(&CameraRight);
    renderedPositionMethod.pointer = reinterpret_cast<void*>(&RenderedPosition);
    shotArgsPositionMethod.pointer = reinterpret_cast<void*>(&ShotArgsPosition);
    void* thunk = CreateThunk(reinterpret_cast<void*>(&NativeUpdate));
    updateMethod.pointer = thunk;
    void* cursorThunk = CreateThunk(reinterpret_cast<void*>(&NativeCursorUpdate));
    cursorMethod.pointer = cursorThunk;
    void* spreadArgsThunk = CreateThunk(reinterpret_cast<void*>(&NativeSpreadArgsTick));
    void* spreadThunk = CreateThunk(reinterpret_cast<void*>(&NativeSpreadTick));
    spreadArgsTickMethod.pointer = spreadArgsThunk;
    spreadTickMethod.pointer = spreadThunk;
    const Update cachedUpdate = reinterpret_cast<Update>(thunk);
    const Update cachedCursorUpdate = reinterpret_cast<Update>(cursorThunk);
    const SystemTick cachedSpreadArgsTick = reinterpret_cast<SystemTick>(spreadArgsThunk);
    const SystemTick cachedSpreadTick = reinterpret_cast<SystemTick>(spreadThunk);
    World world;
    localSpreadArgs = world.localWeaponSpreadArgs.ptr();
    remoteSpreadArgs = world.remoteWeaponSpreadArgs.ptr();
    g_cfg.menuOpen = false;
    g_cfg.espEnabled = true;
    g_cfg.aimbotEnabled = false;
    g_cfg.aimShowFov = false;
    g_cfg.drawCrosshair = false;

    cachedUpdate(world.entry.ptr(), nullptr);
    Check(originalUpdates == 1 && g_status.mainTickCount == 0,
        "cached native update starts outside feature scheduling");
    Check(noclip::Initialize(), "initialize feature update scheduling");
    Check(noclip::EnsureMainThreadHook(), "connect cached native update dispatch");
    auto ticks = g_status.mainTickCount.load();
    auto originals = originalUpdates;
    cachedUpdate(world.entry.ptr(), nullptr);
    Check(g_status.mainTickCount == ticks + 1 && originalUpdates == originals + 1,
        "native dispatch executes original and feature tick exactly once");
    Check(g_status.hasLocalPlayer && g_status.playerEntityId == 1,
        "resolve local player from isolated object graph");
    Check(SamePosition(g_status.playerPos, {1.0f, 2.0f, 3.0f}), "read local transform position");
    cachedCursorUpdate(world.entry.ptr(), nullptr);
    Check(originalCursorUpdates == 1, "cached cursor update preserves original dispatch");

    Check(noclip::Initialize() && noclip::EnsureMainThreadHook(), "repeat feature initialization");
    ticks = g_status.mainTickCount.load();
    originals = originalUpdates;
    cachedUpdate(world.entry.ptr(), nullptr);
    Check(g_status.mainTickCount == ticks + 1 && originalUpdates == originals + 1,
        "repeat initialization preserves original trampoline");
    cachedCursorUpdate(world.entry.ptr(), nullptr);
    Check(originalCursorUpdates == 2, "repeat initialization preserves cursor trampoline");
    reinterpret_cast<Update>(cursorMethod.pointer)(world.entry.ptr(), cursorMethod.ptr());
    Check(originalCursorUpdates == 3, "cursor metadata dispatch preserves original call");
    ticks = g_status.mainTickCount.load();
    originals = originalUpdates;
    reinterpret_cast<Update>(updateMethod.pointer)(world.entry.ptr(), updateMethod.ptr());
    Check(g_status.mainTickCount == ticks + 1 && originalUpdates == originals + 1,
        "metadata dispatch also executes exactly once");

    const Vec3 destination{7.0f, 8.0f, 9.0f};
    noclip::RequestTeleport(destination);
    Check(SamePosition(world.serverTransform.Get<Vec3>(CharTransform_X), {1.0f, 2.0f, 3.0f}),
        "queue movement until main-thread dispatch");
    cachedUpdate(world.entry.ptr(), nullptr);
    Check(SamePosition(world.serverTransform.Get<Vec3>(CharTransform_X), destination),
        "apply queued movement to authoritative local transform");
    Check(SamePosition(world.clientTransform.Get<Vec3>(CharTransform_X), destination),
        "apply queued movement to client interpolation transform");
    Check(SamePosition(world.setMovement.Get<Vec3>(SetMovementModel_X), destination),
        "update client movement model alongside transforms");
    noclip::RequestTeleport({std::numeric_limits<float>::quiet_NaN(), 0.0f, 0.0f});
    cachedUpdate(world.entry.ptr(), nullptr);
    Check(SamePosition(world.serverTransform.Get<Vec3>(CharTransform_X), destination),
        "reject nonfinite movement without altering transform");

    aimbot::Initialize();
    int tickToken = 1;
    g_cfg.noSpread = false;
    cachedSpreadArgsTick(nullptr, &tickToken, nullptr);
    Check(originalSpreadArgsTicks == 1 && lastSpreadTick == &tickToken,
        "preserve spread args Tick and forward its context");
    Check(SpreadEquals(localSpreadArgs, 3.0f) && SpreadEquals(remoteSpreadArgs, 7.0f),
        "disabled spread override preserves both models");
    g_cfg.noSpread = true;
    cachedSpreadArgsTick(nullptr, &tickToken, nullptr);
    Check(originalSpreadArgsTicks == 2 && SpreadEquals(localSpreadArgs, 0.0f),
        "clear local spread args after original system Tick");
    Check(SpreadEquals(remoteSpreadArgs, 7.0f), "leave remote spread args untouched");
    cachedSpreadTick(nullptr, &tickToken, nullptr);
    Check(originalSpreadTicks == 1 && lastSpreadTick == &tickToken &&
        SpreadEquals(localSpreadArgs, 0.0f) && SpreadEquals(remoteSpreadArgs, 7.0f),
        "clear local spread after spread system without suppressing Tick");
    aimbot::Initialize();
    cachedSpreadArgsTick(nullptr, &tickToken, nullptr);
    Check(originalSpreadArgsTicks == 3 && SpreadEquals(localSpreadArgs, 0.0f),
        "repeat spread hook initialization preserves original trampoline");
    g_cfg.noSpread = false;
    cachedSpreadTick(nullptr, &tickToken, nullptr);
    Check(originalSpreadTicks == 2 && SpreadEquals(localSpreadArgs, 3.0f),
        "disabling override restores normal spread computation");
    g_cfg.noSpread = true;
    aimbot::OnMainThreadTick();
    Check(SpreadEquals(localSpreadArgs, 0.0f) && SpreadEquals(remoteSpreadArgs, 7.0f),
        "main-thread maintenance clears local spread only");
    g_cfg.noSpread = false;

    TestProjectionPerformance(world);
    TestRenderedPoseIntegration(world);
    TestAimDistanceIndependence(world);
    TestAimAcquisitionBlockers(world);
    TestEspFilterIndependence(world);
    TestSuccessfulAimAcquisition(world);
    TestAimSwitchOnTargetDown(world);
    TestNativeVelocityLead(world);
    ExpectSnapshot();
    world.dictionary.Set(Dict_Entries, static_cast<void*>(nullptr));
    ExpectCleared();
    world.dictionary.Set(Dict_Entries, world.entries.ptr());
    ExpectSnapshot();
    world.entries.Set(Array_Length, uint32_t{0});
    ExpectCleared();
    world.entries.Set(Array_Length, uint32_t{1});
    ExpectSnapshot();
    g_status.hasLocalPlayer = false;
    ExpectCleared();

    void* const firstFovCamera = g_status.mainCamera;
    Object<0x20> replacementFovCamera;
    replacementFovCamera.Set(0, classes[4].ptr());
    g_cfg.customFov = 105.0f;
    g_cfg.customFovEnabled = true;
    aimbot::OnMainThreadTick();
    Check(std::fabs(CameraFov(firstFovCamera) - 105.0f) < 0.001f, "apply custom FOV to the active camera");
    g_cfg.customFov = 108.0f;
    aimbot::OnMainThreadTick();
    Check(std::fabs(CameraFov(firstFovCamera) - 108.0f) < 0.001f,
        "custom FOV slider updates while the override stays enabled");
    CameraFov(firstFovCamera) = 75.0f;   // simulate Cinemachine rewriting the camera lens after Update
    aimbot::OnMainThreadTick();
    Check(std::fabs(CameraFov(firstFovCamera) - 108.0f) < 0.001f,
        "custom FOV reapplies after the native camera writer resets it");
    g_cfg.customFov = 200.0f;
    aimbot::OnMainThreadTick();
    Check(std::fabs(CameraFov(firstFovCamera) - 120.0f) < 0.001f, "custom FOV clamps the upper bound");
    g_cfg.customFov = 10.0f;
    aimbot::OnMainThreadTick();
    Check(std::fabs(CameraFov(firstFovCamera) - 60.0f) < 0.001f, "custom FOV clamps the lower bound");
    g_cfg.customFov = 105.0f;
    aimbot::OnMainThreadTick();
    g_status.mainCamera = replacementFovCamera.ptr();
    aimbot::OnMainThreadTick();
    Check(std::fabs(CameraFov(firstFovCamera) - 75.0f) < 0.001f &&
        std::fabs(CameraFov(g_status.mainCamera) - 105.0f) < 0.001f,
        "camera replacement restores the old lens and applies the setting to the new camera");
    g_cfg.customFovEnabled = false;
    aimbot::OnMainThreadTick();
    Check(std::fabs(CameraFov(g_status.mainCamera) - 75.0f) < 0.001f, "restore original FOV when disabled");
    g_cfg.customFovEnabled = true;
    g_cfg.customFov = 110.0f;
    aimbot::OnMainThreadTick();
    Check(std::fabs(CameraFov(g_status.mainCamera) - 110.0f) < 0.001f, "apply FOV again before shutdown");
    aimbot::ShutdownOnMainThread();
    Check(std::fabs(CameraFov(g_status.mainCamera) - 75.0f) < 0.001f, "restore original FOV on feature shutdown");
    g_status.mainCamera = firstFovCamera;
    Check(g_status.espEntityCount == 0 && !g_status.aimLocked, "clear feature state on shutdown");

    hooks::RemoveAllHooks();
    originals = originalUpdates;
    ticks = g_status.mainTickCount.load();
    cachedUpdate(world.entry.ptr(), nullptr);
    Check(originalUpdates == originals + 1 && g_status.mainTickCount == ticks,
        "restore cached native dispatch when hooks stop");
    Check(updateMethod.pointer == thunk, "restore metadata method on stop");
    Check(cursorMethod.pointer == cursorThunk, "restore cursor metadata on stop");
    Check(spreadArgsTickMethod.pointer == spreadArgsThunk && spreadTickMethod.pointer == spreadThunk,
        "restore spread system metadata on stop");
    int spreadBefore = originalSpreadTicks;
    cachedSpreadTick(nullptr, &tickToken, nullptr);
    Check(originalSpreadTicks == spreadBefore + 1 && SpreadEquals(localSpreadArgs, 3.0f),
        "restore native spread system on stop");
    TestLocalOnlyTracers(world);
    // Verify closet/hide-object ESP uses server transforms and flags hidden targets.
    {
        using namespace rr;
        const auto savedConfig = g_cfg;
        const auto savedHasLocal = g_status.hasLocalPlayer;
        const auto savedViewport = cameraViewport;
        const int savedW = renderer::GetScreenWidth();
        const int savedH = renderer::GetScreenHeight();
        const auto savedPos = world.remoteTransform.Get<Vec3>(offsets::field::CharTransform_X);
        RRTestSetViewport(800, 600);
        cameraViewport = {};
        g_status.hasLocalPlayer = true;
        Object<0x38> remoteClient;
        Object<0x20> isHiddenModel;
        Object<0x20> hideState;
        Object<0x30> updaterList;
        Object<0x28> updaterItems;
        Object<0x58> screenManager;
        Object<0xC0> startGameUpdater;
        Object<0x20> battleScreenUpdater;
        Object<0x98> battleUpdater;
        Object<0x118> updater;
        Object<0x30> viewDictionary;
        Object<0x38> viewEntries;
        Object<0xF0> view;
        Object<0x30> movementView, displacedRoot;
        remoteClient.Set(0, classes[26].ptr());
        isHiddenModel.Set(0, classes[36].ptr());
        hideState.Set(0, classes[37].ptr());
        hideStateIsHiddenMethod.pointer = reinterpret_cast<void*>(&HideStateIsHidden);
        hideStateEntityIdMethod.pointer = reinterpret_cast<void*>(&HideStateEntityId);

        world.game.Set(0x20, updaterList.ptr());
        updaterList.Set(0, classes[10].ptr());
        updaterList.Set(0x10, updaterItems.ptr());
        updaterList.Set(0x18, int32_t{1});
        updaterItems.Set(0x18, size_t{1});
        updaterItems.Set(0x20, screenManager.ptr());
        screenManager.Set(0, classes[18].ptr());
        screenManager.Set(0x50, startGameUpdater.ptr());
        startGameUpdater.Set(0, classes[19].ptr());
        startGameUpdater.Set(0xB8, battleScreenUpdater.ptr());
        battleScreenUpdater.Set(0, classes[20].ptr());
        battleScreenUpdater.Set(0x18, battleUpdater.ptr());
        battleUpdater.Set(0, classes[21].ptr());
        battleUpdater.Set(0x90, updater.ptr());
        updater.Set(0, classes[11].ptr());
        updater.Set(0x110, viewDictionary.ptr());
        viewDictionary.Set(0, classes[12].ptr());
        viewDictionary.Set(0x18, viewEntries.ptr());
        viewDictionary.Set(0x20, int32_t{1});
        viewEntries.Set(0x18, size_t{1});
        viewEntries.Set(0x20, int32_t{2});
        viewEntries.Set(0x24, int32_t{-1});
        viewEntries.Set(0x28, int32_t{2});
        viewEntries.Set(0x30, view.ptr());
        view.Set(0, classes[13].ptr());
        view.Set(0x20, movementView.ptr());
        movementView.Set(0, classes[14].ptr());
        movementView.Set(0x20, displacedRoot.ptr());
        displacedRoot.Set(0, classes[17].ptr());
        displacedRoot.Set(0x10, Vec3{99.0f, -50.0f, 99.0f});
        const auto savedRenderedPos = renderedPositionMethod.pointer;
        renderedPositionMethod.pointer = reinterpret_cast<void*>(&RenderedPosition);

        g_cfg.espEnabled = true;
        g_cfg.espBoxes = false;
        g_cfg.espSkeleton = false;
        g_cfg.espHealthBar = false;
        g_cfg.espHeadDot = false;
        g_cfg.espRoleTag = false;
        g_cfg.espDistance = false;
        g_cfg.espSmooth = false;
        g_cfg.espSnaplines = true;
        world.remoteTransform.Set(offsets::field::CharTransform_X, Vec3{5.0f, 0.0f, 10.0f});
        world.remoteEntity.Set(offsets::field::PlayerEntity_ClientModel, remoteClient.ptr());
        remoteClient.Set(kClientIsHiddenModelField, isHiddenModel.ptr());
        isHiddenModel.Set(0x10, uint8_t{1});
        aimbot::OnMainThreadTick();
        RRTestResetDrawCalls();
        aimbot::RenderOverlay();
        Check(g_status.espEntityCount == 1 && HasLine(400.0f, 600.0f, 450.0f, 300.0f),
            "client IsHiddenModel anchors closet ESP to server root instead of displaced view");

        isHiddenModel.Set(0x10, uint8_t{0});
        world.remotePrivate.Set(kPrivateHideStateField, hideState.ptr());
        hideState.Set(0x10, uint8_t{0});
        hideState.Set(0x14, int32_t{42});
        aimbot::OnMainThreadTick();
        RRTestResetDrawCalls();
        aimbot::RenderOverlay();
        Check(g_status.espEntityCount == 1 && HasLine(400.0f, 600.0f, 450.0f, 300.0f),
            "server HideObjectStateModel HideObjectEntityId anchors closet ESP to server root");

        world.remotePrivate.Set(kPrivateHideStateField, static_cast<void*>(nullptr));
        world.remoteEntity.Set(offsets::field::PlayerEntity_ClientModel, static_cast<void*>(nullptr));
        world.game.Set(0x20, static_cast<void*>(nullptr));
        world.remoteTransform.Set(offsets::field::CharTransform_X, savedPos);
        renderedPositionMethod.pointer = savedRenderedPos;
        hideStateIsHiddenMethod.pointer = nullptr;
        hideStateEntityIdMethod.pointer = nullptr;
        cameraViewport = savedViewport;
        RRTestSetViewport(savedW, savedH);
        g_status.hasLocalPlayer = savedHasLocal;
        g_cfg = savedConfig;
        aimbot::OnMainThreadTick();
    }
    // Verify BribeModel pointer dereference & real inventory/cargo/bribe ESP value calculation.
    {
        ResetExtraFakeTypes();
        auto* bribeCls = AddExtraClass("Models.dll", "Models.Models.Bribe", "BribeModel");
        auto* intDataCls = AddExtraClass("Models.dll", "Models.Data", "IntData");
        auto* costCls = AddExtraClass("Models.dll", "Models.Models.RobberInventoryCost", "RobberInventoryCostModel");
        auto* cargoModelCls = AddExtraClass("Models.dll", "Models.Models.Cargo", "CharacterCargoModel");
        auto* cargoDescCls = AddExtraClass("Models.dll", "Models.References", "CargoDescription");
        auto* refDataCls = AddExtraClass("Models.dll", "Models.Data", "ReferenceData`1");
        auto* usableModelCls = AddExtraClass("Models.dll", "Models.Models.UsableItem", "UsableItemModel");
        auto* invItemDescCls = AddExtraClass("Models.dll", "Models.References", "InventoryItemDescription");
        auto* realmAssetsCls = AddExtraClass("Models.dll", "Models.Utils.Extensions", "RealmAssetsValueExtensions");

        auto bribeGetCoins = +[](void* obj, const void*) -> int32_t {
            if (!obj) return 0;
            void* pData = nullptr;
            std::memcpy(&pData, static_cast<unsigned char*>(obj) + 0x10, sizeof(pData));
            if (!pData) return 0;
            int32_t v = 0;
            std::memcpy(&v, static_cast<unsigned char*>(pData) + 0x18, sizeof(v));
            return v;
        };
        auto bribeHasOffer = +[](void* obj, const void*) -> bool {
            if (!obj) return false;
            void* pData = nullptr;
            std::memcpy(&pData, static_cast<unsigned char*>(obj) + 0x10, sizeof(pData));
            if (!pData) return false;
            int32_t v = 0;
            std::memcpy(&v, static_cast<unsigned char*>(pData) + 0x18, sizeof(v));
            return v > 0;
        };
        auto cargoGet = +[](void* obj, const void*) -> void* {
            if (!obj) return nullptr;
            void* pData = nullptr;
            std::memcpy(&pData, static_cast<unsigned char*>(obj) + 0x10, sizeof(pData));
            if (!pData) return nullptr;
            void* pProp = nullptr;
            std::memcpy(&pProp, static_cast<unsigned char*>(pData) + 0x20, sizeof(pProp));
            if (!pProp) return nullptr;
            void* desc = nullptr;
            std::memcpy(&desc, static_cast<unsigned char*>(pProp) + 0x18, sizeof(desc));
            return desc;
        };
        auto usableHasValue = +[](void* obj, const void*) -> bool {
            if (!obj) return false;
            uint8_t hasVal = 0;
            std::memcpy(&hasVal, static_cast<unsigned char*>(obj) + 0x10, sizeof(hasVal));
            return hasVal != 0;
        };
        auto usableGetValue = +[](void* obj, const void*) -> void* {
            if (!obj) return nullptr;
            void* val = nullptr;
            std::memcpy(&val, static_cast<unsigned char*>(obj) + 0x18, sizeof(val));
            return val;
        };
        auto realmGetInvItemVal = +[](void* itemDesc, int32_t count, int32_t, int32_t, const void*) -> int32_t {
            return itemDesc ? 1200 * (count > 0 ? count : 1) : 0;
        };
        AddExtraMethod(bribeCls, "get_HasOffer", 0, reinterpret_cast<void*>(bribeHasOffer));
        AddExtraMethod(bribeCls, "get_CoinsAmount", 0, reinterpret_cast<void*>(bribeGetCoins));
        AddExtraMethod(cargoModelCls, "get_Cargo", 0, reinterpret_cast<void*>(cargoGet));
        AddExtraMethod(usableModelCls, "get_HasValue", 0, reinterpret_cast<void*>(usableHasValue));
        AddExtraMethod(usableModelCls, "get_Value", 0, reinterpret_cast<void*>(usableGetValue));
        AddExtraMethod(realmAssetsCls, "GetInventoryItemAssetsValue", 4, reinterpret_cast<void*>(realmGetInvItemVal));

        Object<0x30> bribeNoOffer{};
        Object<0x30> intDataZero{};
        bribeNoOffer.Set(0, bribeCls);
        intDataZero.Set(0, intDataCls);
        intDataZero.Set(rr::offsets::field::BasePrimitiveData_Value, int32_t{0});
        bribeNoOffer.Set(rr::offsets::field::BribeModel_CoinsAmountData, intDataZero.ptr());

        Object<0x30> bribeOffer{};
        Object<0x30> intData2500{};
        bribeOffer.Set(0, bribeCls);
        intData2500.Set(0, intDataCls);
        intData2500.Set(rr::offsets::field::BasePrimitiveData_Value, int32_t{2500});
        bribeOffer.Set(rr::offsets::field::BribeModel_CoinsAmountData, intData2500.ptr());

        Object<0x30> costModel{};
        costModel.Set(0, costCls);
        costModel.Set(rr::offsets::field::RobberInvCost_CharacterEquip, int32_t{4000});
        costModel.Set(rr::offsets::field::RobberInvCost_CharacterInventoryItems, int32_t{3500});

        Object<0x40> cargoDesc{};
        cargoDesc.Set(0, cargoDescCls);
        cargoDesc.Set(rr::offsets::field::CargoDesc_ExchangeCoinsReward, int32_t{1500});
        Object<0x30> cargoProp{};
        cargoProp.Set(0, refDataCls);
        cargoProp.Set(rr::offsets::field::BasePrimitiveData_Value, cargoDesc.ptr());
        Object<0x30> cargoData{};
        cargoData.Set(0, cargoModelCls);
        cargoData.Set(rr::offsets::field::CharacterCargoData_Prop, cargoProp.ptr());
        Object<0x20> cargoModel{};
        cargoModel.Set(0, cargoModelCls);
        cargoModel.Set(rr::offsets::field::CharacterCargo_Data, cargoData.ptr());

        // Regression fixture for phantom $553: ReferenceData._value is null while _serializer (+0x10)
        // contains bytes that previously decrypted as CargoDescription.ExchangeCoinsReward = 553.
        Object<0x50> fakeSerializer{};
        fakeSerializer.Set(0, intDataCls);
        fakeSerializer.Set(rr::offsets::field::CargoDesc_ExchangeCoinsReward, int32_t{553});
        Object<0x30> emptyCargoProp{};
        emptyCargoProp.Set(0, refDataCls);
        emptyCargoProp.Set(0x10, fakeSerializer.ptr());
        emptyCargoProp.Set(rr::offsets::field::BasePrimitiveData_Value, static_cast<void*>(nullptr));
        Object<0x30> emptyCargoData{};
        emptyCargoData.Set(0, refDataCls);
        emptyCargoData.Set(rr::offsets::field::CharacterCargoData_Prop, emptyCargoProp.ptr());
        Object<0x20> emptyCargoModel{};
        emptyCargoModel.Set(0, cargoModelCls);
        emptyCargoModel.Set(rr::offsets::field::CharacterCargo_Data, emptyCargoData.ptr());

        Object<0xA0> usableItemDesc{};
        usableItemDesc.Set(0, invItemDescCls);
        usableItemDesc.Set(rr::offsets::field::InventoryItemDesc_HasDurability, uint8_t{0});

        Object<0x30> emptyUsableModel{};
        emptyUsableModel.Set(0, usableModelCls);
        emptyUsableModel.Set(0x10, uint8_t{0});
        emptyUsableModel.Set(0x18, usableItemDesc.ptr());

        Object<0x30> activeUsableModel{};
        activeUsableModel.Set(0, usableModelCls);
        activeUsableModel.Set(0x10, uint8_t{1});
        activeUsableModel.Set(0x18, usableItemDesc.ptr());

        const auto savedCfg = g_cfg;
        const bool savedHasLocal = g_status.hasLocalPlayer;
        const auto savedViewport = cameraViewport;
        const int savedW = renderer::GetScreenWidth();
        const int savedH = renderer::GetScreenHeight();
        const auto savedRemotePos = world.remoteTransform.Get<Vec3>(offsets::field::CharTransform_X);
        RRTestSetViewport(800, 600);
        cameraViewport = {};
        g_status.hasLocalPlayer = true;
        g_cfg.espEnabled = true;
        g_cfg.espBoxes = true;
        g_cfg.espInventoryValue = true;
        g_cfg.espMaxDistance = 200.0f;
        world.SetActorCount(3);
        world.remoteTransform.Set(offsets::field::CharTransform_X, Vec3{-20.0f, 0.0f, 15.0f});
        world.extraTransforms[0].Set(offsets::field::CharTransform_X, Vec3{-6.0f, 0.0f, 15.0f});
        world.extraTransforms[1].Set(offsets::field::CharTransform_X, Vec3{8.0f, 0.0f, 15.0f});

        // Distinct fresh entity IDs & BattleCharacterEntityModel class ensure remote players evaluate inventory values.
        auto setRemotePlayerActor = [&](size_t idx, int32_t id) {
            using namespace rr::offsets::field;
            world.extraEntities[idx - 1].Set(0, classes[3].ptr());
            world.extraEntities[idx - 1].Set(0x10, id);
            world.extraEntities[idx - 1].Set(BattleCharEntity_ServerModel, world.extraCharacters[idx - 1].ptr());
            world.extraCharacters[idx - 1].Set(BattleChar_Id, id);
            const size_t offset = Array_Data + idx * DictIntObj_Stride;
            world.entries.Set(offset + DictIntObj_EntryHash, id);
            world.entries.Set(offset + DictIntObj_EntryKey, id);
        };
        setRemotePlayerActor(1, 501);
        setRemotePlayerActor(2, 502);

        world.extraCharacters[0].Set(rr::offsets::field::BattleChar_BribeModel, bribeNoOffer.ptr());
        world.extraCharacters[0].Set(rr::offsets::field::BattleChar_CargoModel, emptyCargoModel.ptr());
        world.extraCharacters[0].Set(rr::offsets::field::BattleChar_UsableItem, emptyUsableModel.ptr());
        world.extraCharacters[1].Set(rr::offsets::field::BattleChar_BribeModel, bribeOffer.ptr());
        world.extraCharacters[1].Set(rr::offsets::field::BattleChar_RobberInventoryCostModel, costModel.ptr());
        world.extraCharacters[1].Set(rr::offsets::field::BattleChar_CargoModel, cargoModel.ptr());

        aimbot::OnCameraRender(g_status.mainCamera);
        RRTestResetDrawCalls();
        aimbot::RenderOverlay();
        Check(RRTestHasDrawnText("$0"),
            "empty player renders $0 instead of phantom _serializer $553 or unequipped usable item");
        Check(!RRTestHasDrawnTextContaining("$553"),
            "null ReferenceData._value never leaks _serializer bytes as $553");
        Check(RRTestHasDrawnText("$11,500"),
            "player ESP sums replicated cost, carried cargo, and genuine bribe offer cleanly");
        Check(!RRTestHasDrawnTextContaining("$1,5"),
            "no corrupted pointer value rendered on player ESP");

        // Also verify active UsableItemModel (get_HasValue() == true) prices held item when RobberInventoryCostModel == 0.
        setRemotePlayerActor(1, 503);
        world.extraCharacters[0].Set(rr::offsets::field::BattleChar_UsableItem, activeUsableModel.ptr());
        aimbot::OnCameraRender(g_status.mainCamera);
        RRTestResetDrawCalls();
        aimbot::RenderOverlay();
        Check(RRTestHasDrawnText("$1,200"),
            "active UsableItemModel with get_HasValue() == true prices held InventoryItemDescription");

        g_cfg = savedCfg;
        g_status.hasLocalPlayer = savedHasLocal;
        cameraViewport = savedViewport;
        RRTestSetViewport(savedW, savedH);
        world.remoteTransform.Set(offsets::field::CharTransform_X, savedRemotePos);
        world.extraCharacters[0].Set(rr::offsets::field::BattleChar_BribeModel, static_cast<void*>(nullptr));
        world.extraCharacters[0].Set(rr::offsets::field::BattleChar_CargoModel, static_cast<void*>(nullptr));
        world.extraCharacters[0].Set(rr::offsets::field::BattleChar_UsableItem, static_cast<void*>(nullptr));
        world.extraCharacters[1].Set(rr::offsets::field::BattleChar_BribeModel, static_cast<void*>(nullptr));
        world.extraCharacters[1].Set(rr::offsets::field::BattleChar_RobberInventoryCostModel, static_cast<void*>(nullptr));
        world.extraCharacters[1].Set(rr::offsets::field::BattleChar_CargoModel, static_cast<void*>(nullptr));
        world.extraCharacters[1].Set(rr::offsets::field::BattleChar_UsableItem, static_cast<void*>(nullptr));
        world.SetActorCount(1);
        ResetExtraFakeTypes();
        aimbot::OnMainThreadTick();
    }
    TestProtectedLazySpreadHooks();
    hooks::RemoveAllHooks();
    VirtualFree(thunk, 0, MEM_RELEASE);
    VirtualFree(cursorThunk, 0, MEM_RELEASE);
    VirtualFree(spreadArgsThunk, 0, MEM_RELEASE);
    VirtualFree(spreadThunk, 0, MEM_RELEASE);
    std::printf("PASS: %d isolated feature checks\n", checks);
}
