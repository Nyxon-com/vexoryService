#include "silent_aim.h"
#include "hook_engine.h"
#include "il2cpp.h"
#include "target_visibility.h"
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>

namespace {
using rr::il2cpp::Il2CppClass;
using rr::il2cpp::FieldInfo;
using rr::il2cpp::MethodInfo;
using Capture = bool (*)(void*, int64_t, void*, const void*);
constexpr float kPi = 3.14159265358979323846f;
constexpr size_t kInputSize = 0xF8;
constexpr DWORD kTestException = 0xE0120011;
int checks = 0, originalCalls = 0, inputClassToken = 0;
int updaterClassToken = 0, updaterInterfaceToken = 0, dataModelClassToken = 0, dataStructClassToken = 0;
int privateClassToken = 0, camClassToken = 0, aimingClassToken = 0, crouchClassToken = 0, cfgClassToken = 0, tripodClassToken = 0;
int aimModeModelClassToken = 0, aimModeDescClassToken = 0, aimCamDescClassToken = 0, weaponModelClassToken = 0;
int timeModelClassToken = 0, battleCharClassToken = 0, privRandomClassToken = 0, seedBoxClassToken = 0;
int fireClassToken = 0, magClassToken = 0, reloadClassToken = 0, weaponDescClassToken = 0, cursorClassToken = 0;
int shotPosRangeClassToken = 0;
bool vtableMode = false, exposeTripod = false, exposeAdsTripod = false, exposeExtended = false;
bool tripodIsAimed = false, tripodIsLeft = false, crouchActive = false;
float mockCrouchBlend = 0.0f;
int32_t mockTickPeriod = 50;
int64_t mockPlayerTickIdx = 20, mockSimTickIdx = 20, mockShotEndTs = 980, mockShotCooldown = 120;
float mockWeaponRange = 100.0f, mockWeaponSpread = 0.04f;
bool mockIsAutomatic = false, mockFireBusy = false, mockMagEmpty = false, mockReloadBusy = false;
int mockCursorLockState = 1;
uint64_t mockRandomSeed = 0x123456789ABCDEF0ULL;
bool mockBlockHandRay = false;
rr::Vec3 mockLastHandRayOrigin{};
void* updaterVtableSlot = nullptr;
void* updaterInterfaceSlot = nullptr;
std::array<unsigned char, 0x40> battleInputUpdaterObj{};
std::array<unsigned char, 0x120> battleInputDataModelObj{};
std::array<unsigned char, 0x300> localBattleCharObj{};
std::array<unsigned char, 0x240> localPrivateObj{};
std::array<unsigned char, 0x48> camModelObj{};
std::array<unsigned char, 0x18> aimingModelObj{};
std::array<unsigned char, 0x18> crouchModelObj{};
std::array<unsigned char, 0x18> aimModeModelObj{};
std::array<unsigned char, 0x18> weaponModelObj{};
std::array<unsigned char, 0x18> weaponDescObj{};
std::array<unsigned char, 0x30> aimModeDescObj{};
std::array<unsigned char, 0x60> aimCamDescObj{};
std::array<unsigned char, 0x60> shotPosRangeObj{};
std::array<unsigned char, 0x40> timeModelObj{};
std::array<unsigned char, 0x20> charTransformObj{};
std::array<unsigned char, 0x40> shotInterpObj{};
std::array<unsigned char, 0x20> fireModelObj{};
std::array<unsigned char, 0x18> reloadModelObj{};
std::array<unsigned char, 0x18> magModelObj{};
std::array<unsigned char, 0x20> randomModelObj{};
std::array<unsigned char, 0x18> seedBoxObj{};
std::array<unsigned char, 0x30> weaponSpreadArgsObj{};
void* fakeCamFuncToken = &aimCamDescObj;
void* lastGetModeWeaponArg = nullptr;
std::array<unsigned char, 0x80> charCfgObj{};
int visibilityCalls = 0;
int32_t visibilityTargetEntityId = 0;
rr::target_visibility::Result visibilityResult = rr::target_visibility::Result::Clear;
rr::Vec3 visibilityOrigin{}, visibilityTarget{};
int worldToken = 0, playerToken = 0, cameraToken = 0, replacementCameraToken = 0;
bool exposeClass = false, captureResult = true, basisValid = true, raiseInCapture = false, reenter = false;
rr::Vec3 cameraPosition{};
std::array<unsigned char, 0x58> battleModel{};
std::array<unsigned char, 0x38> rotationModel{};
std::array<unsigned char, kInputSize> otherInput{};
void* inputStorage = nullptr;
unsigned char* input = nullptr;
size_t pageSize = 0;
Capture capture = nullptr;
struct Method { void* pointer = nullptr; const MethodInfo* ptr() const { return reinterpret_cast<const MethodInfo*>(this); } } captureMethod, updaterUpdateMethod, crouchGetMethod, crouchGetValMethod, camLeftMethod, aimedGetMethod, getModeMethod, getCamMethod, getShotPosMethod, weaponHasMethod, weaponValMethod, timePlayerIdxMethod, timeSimIdxMethod, timeStartTsMethod, charTransformMethod, charShotInterpMethod, charFireMethod, charWeaponMethod, charReloadMethod, privRandomMethod, privMagMethod, seedValMethod, fireBusyMethod, fireEndTsMethod, magEmptyMethod, relBusyMethod, descAutoMethod, descCooldownMethod, descRangeMethod, descSpreadMethod, cursorLockMethod;
struct Field { const char* name; size_t offset; };
Field fields[]{
    {"_lookDirection", 0x18}, {"<IsLookDirectionChanged>k__BackingField", 0x32},
    {"<IsShot>k__BackingField", 0x34}, {"<IsFirstShotInQueue>k__BackingField", 0x35},
    {"<ShotLookOffset>k__BackingField", 0x38},
    {"<ShotPlayerTimeOffset>k__BackingField", 0x3C},
    {"<ShotSimulatedTimeOffset>k__BackingField", 0x40}
};
Field updaterFields[]{
    {"_battleInputModel", 0x10}, {"_battleInputDataModel", 0x18}, {"_timeModel", 0x20}
};
Field dataModelFields[]{
    {"<HasNewInputData>k__BackingField", 0x10}, {"<InputData>k__BackingField", 0x18}
};
Field dataStructFields[]{
    {"<IsLookDirectionInput>k__BackingField", 0x24}, {"<Lx>k__BackingField", 0x28},
    {"<Ly>k__BackingField", 0x2C}, {"<IsShotInput>k__BackingField", 0x3C},
    {"<ShotLookOffset>k__BackingField", 0x48}
};
Field privateFields[]{ {"<CameraModel>k__BackingField", 0x10} };
Field camFields[]{ {"_battleCharacterConfig", 0x10}, {"_aimingModel", 0x18}, {"_weaponModel", 0x28}, {"_aimModeModel", 0x38} };
Field cfgFields[]{ {"<CameraStand>k__BackingField", 0x30}, {"<CameraCrouch>k__BackingField", 0x48} };
Field aimModeDescFields[]{ {"<CameraFunc>k__BackingField", 0x20} };
Field aimCamDescFields[]{ {"<Stand>k__BackingField", 0x20}, {"<Crouch>k__BackingField", 0x38} };
Field timeFields[]{ {"_serverTickPeriod", 0x10} };
Field rndFields[]{ {"_seed", 0x10} };
Field tripodFields[]{
    {"<Height>k__BackingField", 0x10}, {"<ShoulderOffset>k__BackingField", 0x14}, {"<Hand>k__BackingField", 0x20}
};
template<typename T> void Store(void* object, size_t offset, T value) {
    std::memcpy(static_cast<unsigned char*>(object) + offset, &value, sizeof(value));
}
template<typename T> T Load(void* object, size_t offset) {
    T result{}; std::memcpy(&result, static_cast<unsigned char*>(object) + offset, sizeof(result)); return result;
}
bool MockGetCrouching(void*, const void*) { return crouchActive; }
float MockGetCrouchValue(void*, int64_t, const void*) { return mockCrouchBlend; }
bool MockGetLeftShoulder(void*, const void*) { return tripodIsLeft; }
bool MockGetIsAimed(void*, const void*) { return tripodIsAimed; }
bool MockWeaponHasValue(void*, const void*) { return true; }
void* MockWeaponValue(void*, const void*) { return weaponDescObj.data(); }
void* MockGetAimMode(void* aimModeModel, void* weaponArg, const void*) {
    lastGetModeWeaponArg = weaponArg;
    if (weaponArg != weaponDescObj.data()) return nullptr;
    return aimModeModel ? aimModeDescObj.data() : nullptr;
}
void* MockGetAimCamera(void* aimModeDesc, const void*) {
    if (aimModeDesc != aimModeDescObj.data()) return nullptr;
    return Load<void*>(aimModeDesc, 0x20) ? aimCamDescObj.data() : nullptr;
}
void* MockGetShotPosition(void* aimModeDesc, const void*) {
    return (exposeExtended && aimModeDesc == aimModeDescObj.data()) ? shotPosRangeObj.data() : nullptr;
}
int64_t MockGetPlayerTickIdx(void*, const void*) { return mockPlayerTickIdx; }
int64_t MockGetSimTickIdx(void*, const void*) { return mockSimTickIdx; }
int64_t MockGetTickStartTs(void*, int64_t tickIdx, const void*) { return tickIdx * mockTickPeriod; }
void* MockGetCharTransform(void*, const void*) { return charTransformObj.data(); }
void* MockGetShotInterp(void*, const void*) { return shotInterpObj.data(); }
void* MockGetFireModel(void*, const void*) { return fireModelObj.data(); }
void* MockGetWeaponModel(void*, const void*) { return weaponModelObj.data(); }
void* MockGetReloadModel(void*, const void*) { return reloadModelObj.data(); }
void* MockGetPrivRandom(void*, const void*) { return randomModelObj.data(); }
void* MockGetPrivMag(void*, const void*) { return magModelObj.data(); }
uint64_t MockGetSeedVal(void*, const void*) { return mockRandomSeed; }
bool MockGetFireBusy(void*, const void*) { return mockFireBusy; }
int64_t MockGetShotEndTs(void*, const void*) { return mockShotEndTs; }
bool MockGetMagEmpty(void*, const void*) { return mockMagEmpty; }
bool MockGetRelBusy(void*, const void*) { return mockReloadBusy; }
bool MockGetIsAuto(void*, const void*) { return mockIsAutomatic; }
int64_t MockGetShotCooldown(void*, const void*) { return mockShotCooldown; }
float MockGetWeaponRange(void*, const void*) { return mockWeaponRange; }
float MockGetWeaponSpread(void*, const void*) { return mockWeaponSpread; }
int MockGetCursorLockState(const void*) { return mockCursorLockState; }
struct Observation {
    float yaw = 0.0f, pitch = 0.0f;
    bool shot = false, changed = false;
    int32_t lookOffset = 0, playerTime = 0, simulatedTime = 0;
    int64_t timestamp = 0;
    const void* method = nullptr;
};
void Check(bool value, const char* label) {
    ++checks;
    if (!value) { std::fprintf(stderr, "FAIL: %s\n", label); std::exit(1); }
}
bool Near(float a, float b) { return std::fabs(a - b) < 0.00001f; }
std::array<unsigned char, kInputSize> Snapshot() {
    std::array<unsigned char, kInputSize> result{};
    std::memcpy(result.data(), input, result.size());
    return result;
}
void ResetInput() {
    std::memset(input, 0, kInputSize);
    Store(input, 0, reinterpret_cast<Il2CppClass*>(&inputClassToken));
    Store(input, 0x10, 0.25f); Store(input, 0x14, -0.5f);
    Store(input, 0x18, -0.4f); Store(input, 0x1C, 0.1f);
    Store(input, 0x32, uint8_t{0}); Store(input, 0x34, uint8_t{1});
    Store(input, 0x35, uint8_t{1}); Store(input, 0x38, int32_t{17});
    Store(input, 0x3C, int32_t{9}); Store(input, 0x40, int32_t{11});
}
bool OriginalCapture(void* model, int64_t timestamp, void* output, const void* method) {
    ++originalCalls;
    if (reenter) {
        reenter = false;
        Observation nested;
        capture(model, timestamp, &nested, method);
    }
    if (output) {
        *static_cast<Observation*>(output) = {Load<float>(model, 0x18), Load<float>(model, 0x1C),
            Load<uint8_t>(model, 0x34) != 0, Load<uint8_t>(model, 0x32) != 0,
            Load<int32_t>(model, 0x38), Load<int32_t>(model, 0x3C), Load<int32_t>(model, 0x40), timestamp, method};
    }
    if (raiseInCapture) RaiseException(kTestException, 0, 0, nullptr);
    return output && captureResult;
}
bool CaptureException(Observation* result) {
    __try { capture(input, 123, result, captureMethod.ptr()); }
    __except (GetExceptionCode() == kTestException ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH) { return true; }
    return false;
}
DWORD WINAPI CaptureOnWorker(void* output) {
    return capture(input, 123, output, captureMethod.ptr()) ? 0 : 1;
}
FieldInfo* FindField(Il2CppClass* klass, const char* name) {
    if (klass == reinterpret_cast<Il2CppClass*>(&inputClassToken)) {
        for (auto& field : fields)
            if (std::strcmp(field.name, name) == 0) return reinterpret_cast<FieldInfo*>(&field);
    }
    if (vtableMode) {
        if (klass == reinterpret_cast<Il2CppClass*>(&updaterClassToken)) {
            for (auto& field : updaterFields)
                if (std::strcmp(field.name, name) == 0) return reinterpret_cast<FieldInfo*>(&field);
        }
        if (klass == reinterpret_cast<Il2CppClass*>(&dataModelClassToken)) {
            for (auto& field : dataModelFields)
                if (std::strcmp(field.name, name) == 0) return reinterpret_cast<FieldInfo*>(&field);
        }
        if (klass == reinterpret_cast<Il2CppClass*>(&dataStructClassToken)) {
            for (auto& field : dataStructFields)
                if (std::strcmp(field.name, name) == 0) return reinterpret_cast<FieldInfo*>(&field);
        }
        if (exposeTripod) {
            if (klass == reinterpret_cast<Il2CppClass*>(&privateClassToken)) {
                for (auto& field : privateFields)
                    if (std::strcmp(field.name, name) == 0) return reinterpret_cast<FieldInfo*>(&field);
            }
            if (klass == reinterpret_cast<Il2CppClass*>(&camClassToken)) {
                for (auto& field : camFields)
                    if (std::strcmp(field.name, name) == 0) return reinterpret_cast<FieldInfo*>(&field);
            }
            if (klass == reinterpret_cast<Il2CppClass*>(&cfgClassToken)) {
                for (auto& field : cfgFields)
                    if (std::strcmp(field.name, name) == 0) return reinterpret_cast<FieldInfo*>(&field);
            }
            if (klass == reinterpret_cast<Il2CppClass*>(&tripodClassToken)) {
                for (auto& field : tripodFields)
                    if (std::strcmp(field.name, name) == 0) return reinterpret_cast<FieldInfo*>(&field);
            }
            if (exposeAdsTripod) {
                if (klass == reinterpret_cast<Il2CppClass*>(&aimModeDescClassToken)) {
                    for (auto& field : aimModeDescFields)
                        if (std::strcmp(field.name, name) == 0) return reinterpret_cast<FieldInfo*>(&field);
                }
                if (klass == reinterpret_cast<Il2CppClass*>(&aimCamDescClassToken) ||
                    (exposeExtended && klass == reinterpret_cast<Il2CppClass*>(&shotPosRangeClassToken))) {
                    for (auto& field : aimCamDescFields)
                        if (std::strcmp(field.name, name) == 0) return reinterpret_cast<FieldInfo*>(&field);
                }
            }
            if (exposeExtended) {
                if (klass == reinterpret_cast<Il2CppClass*>(&timeModelClassToken)) {
                    for (auto& field : timeFields)
                        if (std::strcmp(field.name, name) == 0) return reinterpret_cast<FieldInfo*>(&field);
                }
                if (klass == reinterpret_cast<Il2CppClass*>(&privRandomClassToken)) {
                    for (auto& field : rndFields)
                        if (std::strcmp(field.name, name) == 0) return reinterpret_cast<FieldInfo*>(&field);
                }
            }
        }
    }
    return nullptr;
}
void OriginalUpdaterUpdate(void* updaterObj, const void*) {
    ++originalCalls;
    void* srcInput = Load<void*>(updaterObj, 0x10);
    void* dstDataModel = Load<void*>(updaterObj, 0x18);
    if (!srcInput || !dstDataModel) return;
    Store(dstDataModel, 0x10, uint8_t{1}); // HasNewInputData
    Store(dstDataModel, 0x18 + 0x14, Load<uint8_t>(srcInput, 0x32)); // IsLookDirectionInput
    Store(dstDataModel, 0x18 + 0x18, Load<float>(srcInput, 0x18));   // Lx
    Store(dstDataModel, 0x18 + 0x1C, Load<float>(srcInput, 0x1C));   // Ly
    Store(dstDataModel, 0x18 + 0x2C, Load<uint8_t>(srcInput, 0x34)); // IsShotInput
    Store(dstDataModel, 0x18 + 0x2D, Load<uint8_t>(srcInput, 0x35)); // IsFirstShotInQueue test shadow
    Store(dstDataModel, 0x18 + 0x38, Load<int32_t>(srcInput, 0x38)); // ShotLookOffset
    Store(dstDataModel, 0x18 + 0x40, Load<int32_t>(srcInput, 0x3C)); // ShotPlayerTimeOffset test shadow
    // Real BattleInputUpdater resets BattleInputModel after copying into BattleInputDataModel.
    Store(srcInput, 0x32, uint8_t{0});
    Store(srcInput, 0x34, uint8_t{0});
    Store(srcInput, 0x35, uint8_t{0});
    Store(srcInput, 0x38, int32_t{0});
    Store(srcInput, 0x3C, int32_t{0});
}
size_t FieldOffset(FieldInfo* field) { return reinterpret_cast<Field*>(field)->offset; }
void Unchanged(const std::array<unsigned char, kInputSize>& before, const char* label) {
    Check(std::memcmp(before.data(), input, before.size()) == 0, label);
}
} // namespace

namespace rr::il2cpp {
Il2CppClass* FindClass(const char* image, const char* ns, const char* name) {
    if (!exposeClass) return nullptr;
    if (std::strcmp(image, "Models.dll") == 0 &&
        std::strcmp(ns, "Models.Prediction.BattleInput") == 0 && std::strcmp(name, "BattleInputModel") == 0)
        return reinterpret_cast<Il2CppClass*>(&inputClassToken);
    if (vtableMode) {
        if (std::strcmp(image, "Client.dll") == 0 &&
            std::strcmp(ns, "ClientCore.Prediction.BattleInputUpdater") == 0 &&
            std::strcmp(name, "BattleInputUpdater") == 0)
            return reinterpret_cast<Il2CppClass*>(&updaterClassToken);
        if (std::strcmp(image, "Client.dll") == 0 &&
            std::strcmp(ns, "ClientCore.Prediction.BattleInputUpdater") == 0 &&
            std::strcmp(name, "IBattleInputUpdater") == 0)
            return reinterpret_cast<Il2CppClass*>(&updaterInterfaceToken);
        if (std::strcmp(image, "Client.dll") == 0 &&
            std::strcmp(ns, "ClientCore.Prediction.BattleInputDataModel") == 0 &&
            std::strcmp(name, "BattleInputDataModel") == 0)
            return reinterpret_cast<Il2CppClass*>(&dataModelClassToken);
        if (std::strcmp(image, "Models.dll") == 0 &&
            std::strcmp(ns, "Models.Prediction") == 0 &&
            std::strcmp(name, "BattleInputData") == 0)
            return reinterpret_cast<Il2CppClass*>(&dataStructClassToken);
        if (exposeTripod) {
            if (std::strcmp(image, "Models.dll") == 0 &&
                std::strcmp(ns, "Models.Models.BattleCharacterCamera") == 0 &&
                std::strcmp(name, "BattleCharacterCameraModel") == 0)
                return reinterpret_cast<Il2CppClass*>(&camClassToken);
            if (std::strcmp(image, "Models.dll") == 0 &&
                std::strcmp(ns, "Models.Models.Aiming") == 0 &&
                std::strcmp(name, "AimingModel") == 0)
                return reinterpret_cast<Il2CppClass*>(&aimingClassToken);
            if (std::strcmp(image, "Models.dll") == 0 &&
                std::strcmp(ns, "Models.References.Character") == 0 &&
                std::strcmp(name, "BattleCharacterConfig") == 0)
                return reinterpret_cast<Il2CppClass*>(&cfgClassToken);
            if (std::strcmp(image, "Models.dll") == 0 &&
                std::strcmp(ns, "Models.References") == 0 &&
                std::strcmp(name, "TripodDescription") == 0)
                return reinterpret_cast<Il2CppClass*>(&tripodClassToken);
            if (exposeAdsTripod) {
                if (std::strcmp(image, "Models.dll") == 0 &&
                    std::strcmp(ns, "Models.Models.WeaponAimModeModel") == 0 &&
                    std::strcmp(name, "WeaponAimModeModel") == 0)
                    return reinterpret_cast<Il2CppClass*>(&aimModeModelClassToken);
                if (std::strcmp(image, "Models.dll") == 0 &&
                    std::strcmp(ns, "Models.References.Weapon") == 0 &&
                    std::strcmp(name, "WeaponAimModeDescription") == 0)
                    return reinterpret_cast<Il2CppClass*>(&aimModeDescClassToken);
                if (std::strcmp(image, "Models.dll") == 0 &&
                    std::strcmp(ns, "Models.References.Weapon") == 0 &&
                    std::strcmp(name, "WeaponAimCameraDescription") == 0)
                    return reinterpret_cast<Il2CppClass*>(&aimCamDescClassToken);
                if (std::strcmp(image, "Models.dll") == 0 &&
                    std::strcmp(ns, "Models.Models.WeaponModel") == 0 &&
                    std::strcmp(name, "WeaponModel") == 0)
                    return reinterpret_cast<Il2CppClass*>(&weaponModelClassToken);
            }
            if (exposeExtended) {
                if (std::strcmp(image, "Client.dll") == 0 &&
                    std::strcmp(ns, "ClientCore.Time") == 0 && std::strcmp(name, "TimeModel") == 0)
                    return reinterpret_cast<Il2CppClass*>(&timeModelClassToken);
                if (std::strcmp(image, "Models.dll") == 0 &&
                    std::strcmp(ns, "Models.Models.Crouch") == 0 && std::strcmp(name, "CrouchModel") == 0)
                    return reinterpret_cast<Il2CppClass*>(&crouchClassToken);
                if (std::strcmp(image, "Models.dll") == 0 &&
                    std::strcmp(ns, "Models.Models.BattleCharacter") == 0 && std::strcmp(name, "BattleCharacterModel") == 0)
                    return reinterpret_cast<Il2CppClass*>(&battleCharClassToken);
                if (std::strcmp(image, "Models.dll") == 0 &&
                    std::strcmp(ns, "Models.Models.BattleCharacterPrivate") == 0 &&
                    std::strcmp(name, "BattleCharacterPrivateModel") == 0)
                    return reinterpret_cast<Il2CppClass*>(&privateClassToken);
                if (std::strcmp(image, "Models.dll") == 0 &&
                    std::strcmp(ns, "Models.Models.Fire") == 0 && std::strcmp(name, "FireModel") == 0)
                    return reinterpret_cast<Il2CppClass*>(&fireClassToken);
                if (std::strcmp(image, "Models.dll") == 0 &&
                    std::strcmp(ns, "Models.Models.WeaponMagazine") == 0 && std::strcmp(name, "WeaponMagazineModel") == 0)
                    return reinterpret_cast<Il2CppClass*>(&magClassToken);
                if (std::strcmp(image, "Models.dll") == 0 &&
                    std::strcmp(ns, "Models.Models.WeaponReload") == 0 && std::strcmp(name, "WeaponReloadModel") == 0)
                    return reinterpret_cast<Il2CppClass*>(&reloadClassToken);
                if (std::strcmp(image, "Models.dll") == 0 &&
                    std::strcmp(ns, "Models.References.Weapon") == 0 && std::strcmp(name, "WeaponDescription") == 0)
                    return reinterpret_cast<Il2CppClass*>(&weaponDescClassToken);
                if (std::strcmp(image, "Models.dll") == 0 &&
                    std::strcmp(ns, "Models.Models.Random") == 0 && std::strcmp(name, "RandomModel") == 0)
                    return reinterpret_cast<Il2CppClass*>(&privRandomClassToken);
                if (std::strcmp(image, "UnityEngine.CoreModule.dll") == 0 &&
                    std::strcmp(ns, "UnityEngine") == 0 && std::strcmp(name, "Cursor") == 0)
                    return reinterpret_cast<Il2CppClass*>(&cursorClassToken);
            }
        }
    }
    return nullptr;
}
const MethodInfo* FindMethod(Il2CppClass* klass, const char* name, int args) {
    if (klass == reinterpret_cast<Il2CppClass*>(&inputClassToken) && args == 2 &&
        std::strcmp(name, "TryGetInputData") == 0) return captureMethod.ptr();
    if (vtableMode && klass == reinterpret_cast<Il2CppClass*>(&updaterClassToken) && args == 0 &&
        std::strcmp(name, "Update") == 0) return updaterUpdateMethod.ptr();
    if (exposeTripod) {
        if (klass == reinterpret_cast<Il2CppClass*>(&crouchClassToken) && args == 0 &&
            std::strcmp(name, "get_IsCrouching") == 0) return crouchGetMethod.ptr();
        if (klass == reinterpret_cast<Il2CppClass*>(&camClassToken) && args == 0 &&
            std::strcmp(name, "get_IsLeftShoulder") == 0) return camLeftMethod.ptr();
        if (klass == reinterpret_cast<Il2CppClass*>(&aimingClassToken) && args == 0 &&
            std::strcmp(name, "get_IsAimed") == 0) return aimedGetMethod.ptr();
        if (exposeAdsTripod) {
            if (klass == reinterpret_cast<Il2CppClass*>(&aimModeModelClassToken) && args == 2 &&
                std::strcmp(name, "GetMode") == 0) return getModeMethod.ptr();
            if (klass == reinterpret_cast<Il2CppClass*>(&aimModeDescClassToken) && args == 0 &&
                std::strcmp(name, "get_Camera") == 0) return getCamMethod.ptr();
            if (exposeExtended && klass == reinterpret_cast<Il2CppClass*>(&aimModeDescClassToken) && args == 0 &&
                std::strcmp(name, "get_ShotPosition") == 0) return getShotPosMethod.ptr();
            if (klass == reinterpret_cast<Il2CppClass*>(&weaponModelClassToken) && args == 0 &&
                std::strcmp(name, "get_HasValue") == 0) return weaponHasMethod.ptr();
            if (klass == reinterpret_cast<Il2CppClass*>(&weaponModelClassToken) && args == 0 &&
                std::strcmp(name, "get_Value") == 0) return weaponValMethod.ptr();
        }
        if (exposeExtended) {
            if (klass == reinterpret_cast<Il2CppClass*>(&crouchClassToken) && args == 1 &&
                std::strcmp(name, "GetValue") == 0) return crouchGetValMethod.ptr();
            if (klass == reinterpret_cast<Il2CppClass*>(&timeModelClassToken)) {
                if (args == 0 && std::strcmp(name, "get_PlayerTickIndex") == 0) return timePlayerIdxMethod.ptr();
                if (args == 0 && std::strcmp(name, "get_SimulatedTickIndex") == 0) return timeSimIdxMethod.ptr();
                if (args == 1 && std::strcmp(name, "GetTickStartTs") == 0) return timeStartTsMethod.ptr();
            }
            if (klass == reinterpret_cast<Il2CppClass*>(&battleCharClassToken)) {
                if (args == 0 && std::strcmp(name, "get_Transform") == 0) return charTransformMethod.ptr();
                if (args == 0 && std::strcmp(name, "get_ShotInterpolationModel") == 0) return charShotInterpMethod.ptr();
                if (args == 0 && std::strcmp(name, "get_FireModel") == 0) return charFireMethod.ptr();
                if (args == 0 && std::strcmp(name, "get_Weapon") == 0) return charWeaponMethod.ptr();
                if (args == 0 && std::strcmp(name, "get_WeaponReload") == 0) return charReloadMethod.ptr();
            }
            if (klass == reinterpret_cast<Il2CppClass*>(&privateClassToken)) {
                if (args == 0 && std::strcmp(name, "get_Random") == 0) return privRandomMethod.ptr();
                if (args == 0 && std::strcmp(name, "get_Magazine") == 0) return privMagMethod.ptr();
            }
            if (klass == reinterpret_cast<Il2CppClass*>(&seedBoxClassToken) && args == 0 &&
                std::strcmp(name, "get_Value") == 0) return seedValMethod.ptr();
            if (klass == reinterpret_cast<Il2CppClass*>(&fireClassToken)) {
                if (args == 0 && std::strcmp(name, "get_IsInProcess") == 0) return fireBusyMethod.ptr();
                if (args == 0 && std::strcmp(name, "get_ShotEndTs") == 0) return fireEndTsMethod.ptr();
            }
            if (klass == reinterpret_cast<Il2CppClass*>(&magClassToken) && args == 0 &&
                std::strcmp(name, "IsEmpty") == 0) return magEmptyMethod.ptr();
            if (klass == reinterpret_cast<Il2CppClass*>(&reloadClassToken) && args == 0 &&
                std::strcmp(name, "get_IsInProcess") == 0) return relBusyMethod.ptr();
            if (klass == reinterpret_cast<Il2CppClass*>(&weaponDescClassToken)) {
                if (args == 0 && std::strcmp(name, "get_IsAutomatic") == 0) return descAutoMethod.ptr();
                if (args == 0 && std::strcmp(name, "get_ShotCooldown") == 0) return descCooldownMethod.ptr();
                if (args == 0 && std::strcmp(name, "get_Range") == 0) return descRangeMethod.ptr();
                if (args == 0 && std::strcmp(name, "get_Spread") == 0) return descSpreadMethod.ptr();
            }
            if (klass == reinterpret_cast<Il2CppClass*>(&cursorClassToken) && args == 0 &&
                std::strcmp(name, "get_lockState") == 0) return cursorLockMethod.ptr();
        }
    }
    return nullptr;
}
void* GetMethodPointer(const MethodInfo* method) {
    return method ? *reinterpret_cast<void* const*>(method) : nullptr;
}
bool SetMethodPointer(const MethodInfo* method, void* replacement, void** original) {
    if (!vtableMode || !method || !replacement) return false;
    auto* m = const_cast<Method*>(reinterpret_cast<const Method*>(method));
    if (original && !*original) *original = m->pointer;
    m->pointer = replacement;
    return true;
}
bool PatchClassVirtualSlot(Il2CppClass* klass, const MethodInfo* method, void* replacement, void** original) {
    if (!vtableMode || klass != reinterpret_cast<Il2CppClass*>(&updaterClassToken) ||
        method != updaterUpdateMethod.ptr() || !updaterVtableSlot) return false;
    return rr::hooks::InstallPointerHook(&updaterVtableSlot, replacement, original);
}
bool PatchClassInterfaceSlot(Il2CppClass* klass, Il2CppClass* iface, uint32_t slotIndex,
                             void* replacement, void** original, const MethodInfo*) {
    if (!vtableMode || klass != reinterpret_cast<Il2CppClass*>(&updaterClassToken) ||
        iface != reinterpret_cast<Il2CppClass*>(&updaterInterfaceToken) || slotIndex != 0 ||
        !updaterInterfaceSlot) return false;
    return rr::hooks::InstallPointerHook(&updaterInterfaceSlot, replacement, original);
}
bool GetMainCameraBasis(Vec3& forward, Vec3& right, Vec3& up, Vec3& position) {
    forward = {0, 0, 1}; right = {1, 0, 0}; up = {0, 1, 0}; position = cameraPosition;
    return basisValid;
}
bool GuardEnter() { return true; }
void GuardLeave() {}
} // namespace rr::il2cpp

namespace rr::target_visibility {
Result Check(const Vec3& origin, const Vec3& target, int32_t targetEntityId) {
    ++visibilityCalls;
    visibilityOrigin = origin; visibilityTarget = target; visibilityTargetEntityId = targetEntityId;
    if (mockBlockHandRay && std::fabs(origin.x - 0.15f) < 0.05f && std::fabs(origin.y - (-0.30f)) < 0.05f) {
        mockLastHandRayOrigin = origin;
        return Result::Blocked;
    }
    return visibilityResult;
}
} // namespace rr::target_visibility

int main(int argc, char** argv) {
    using namespace rr;
    using namespace rr::silent_aim;
    if (argc == 2 && std::strcmp(argv[1], "--vtable") == 0) {
        vtableMode = true;
        std::array<unsigned char, kInputSize> localInputBuf{};
        input = localInputBuf.data();
        ResetInput();
        g_cfg.protectedLaunch = true;
        g_cfg.preferDataHooksOnly = true;
        g_cfg.allowInlineFallbacks = false;
        g_cfg.menuOpen = false;
        g_cfg.silentAimEnabled = true;
        g_cfg.silentAimMaxDistance = 250.0f;
        g_cfg.silentAimIgnoreBehindWalls = false;
        g_status.hasLocalPlayer = true;
        g_status.battleModel = battleModel.data();
        g_status.battleEntities = &worldToken;
        g_status.playerEntity = &playerToken;
        g_status.playerRotationInput = rotationModel.data();
        g_status.mainCamera = &cameraToken;
        Store(battleModel.data(), offsets::field::BattleModel_BattleInputModel, input);
        Store(battleInputUpdaterObj.data(), 0x10, input);
        Store(battleInputUpdaterObj.data(), 0x18, battleInputDataModelObj.data());
        il2cpp::g_api.initialized = true;
        il2cpp::g_api.base = reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
        il2cpp::g_api.class_get_field_from_name = &FindField;
        il2cpp::g_api.field_get_offset = &FieldOffset;
        testing::SetFocused(true);
        exposeClass = true;
        updaterUpdateMethod.pointer = reinterpret_cast<void*>(&OriginalUpdaterUpdate);
        updaterVtableSlot = reinterpret_cast<void*>(&OriginalUpdaterUpdate);
        updaterInterfaceSlot = reinterpret_cast<void*>(&OriginalUpdaterUpdate);
        Check(Initialize() && GetDiagnostics().hooked, "connect BattleInputUpdater via data vtable with inline fallbacks disabled");
        using UpdaterFn = void (*)(void*, const void*);
        g_status.playerPos = {0.0f, -1.55f, 0.0f}; // eye origin at world origin
        const Vec3 target{std::sin(kPi / 9.0f) * 100.0f, 0, std::cos(kPi / 9.0f) * 100.0f};
        Schedule(target);
        reinterpret_cast<UpdaterFn>(updaterVtableSlot)(battleInputUpdaterObj.data(), updaterUpdateMethod.ptr());
        Check(originalCalls == 1 && GetDiagnostics().redirected == 1 && GetDiagnostics().state == State::Applied,
            "vtable silent aim redirects captured shot input inside BattleInputDataModel");
        Check(Load<uint8_t>(battleInputDataModelObj.data(), 0x18 + 0x14) == 1 &&
              Near(Load<float>(battleInputDataModelObj.data(), 0x18 + 0x18), 0.34906585f) &&
              Near(Load<float>(battleInputDataModelObj.data(), 0x18 + 0x1C), 0.0f) &&
              Load<int32_t>(battleInputDataModelObj.data(), 0x18 + 0x38) == 0,
            "captured BattleInputData receives exact target radians and cleared shot offset");
        // Verify IBattleInputUpdater interface dispatch also routes through the hook.
        ResetInput();
        Schedule(target);
        reinterpret_cast<UpdaterFn>(updaterInterfaceSlot)(battleInputUpdaterObj.data(), updaterUpdateMethod.ptr());
        Check(originalCalls == 2 && GetDiagnostics().redirected == 2 && GetDiagnostics().state == State::Applied,
            "IBattleInputUpdater interface slot dispatch also redirects shot input");
        // Non-shot ticks must pass through unmodified.
        ResetInput();
        Store(input, 0x34, uint8_t{0});
        Schedule(target);
        reinterpret_cast<UpdaterFn>(updaterVtableSlot)(battleInputUpdaterObj.data(), updaterUpdateMethod.ptr());
        Check(Near(Load<float>(battleInputDataModelObj.data(), 0x18 + 0x18), -0.4f) &&
              GetDiagnostics().redirected == 2,
            "non-shot vtable ticks leave captured look direction untouched");

        // 3rd-person shoulder tripod offset convergence.
        exposeTripod = true;
        crouchGetMethod.pointer = reinterpret_cast<void*>(&MockGetCrouching);
        camLeftMethod.pointer = reinterpret_cast<void*>(&MockGetLeftShoulder);
        aimedGetMethod.pointer = reinterpret_cast<void*>(&MockGetIsAimed);
        Store(crouchModelObj.data(), 0, &crouchClassToken);
        Store(aimingModelObj.data(), 0, &aimingClassToken);
        Store(camModelObj.data(), 0, &camClassToken);
        Store(camModelObj.data(), 0x10, charCfgObj.data());
        Store(camModelObj.data(), 0x18, aimingModelObj.data());
        Store(localPrivateObj.data(), 0, &privateClassToken);
        Store(localPrivateObj.data(), 0x10, camModelObj.data());
        Store(localBattleCharObj.data(), rr::offsets::field::BattleChar_PrivateModel, localPrivateObj.data());
        Store(localBattleCharObj.data(), rr::offsets::field::BattleChar_CrouchModel, crouchModelObj.data());
        // Stand TripodDescription at +0x30 (Height=+0x00, ShoulderOffset=+0x04, Hand=+0x10)
        Store(charCfgObj.data(), 0x30 + 0x00, 1.55f);
        Store(charCfgObj.data(), 0x30 + 0x04, Vec3{0.5f, 0.0f, 0.0f});
        Store(charCfgObj.data(), 0x30 + 0x10, 0.0f);
        // Crouch TripodDescription at +0x48
        Store(charCfgObj.data(), 0x48 + 0x00, 1.08f);
        Store(charCfgObj.data(), 0x48 + 0x04, Vec3{0.4f, 0.0f, 0.0f});
        Store(charCfgObj.data(), 0x48 + 0x10, 0.0f);
        g_status.battleCharacter = localBattleCharObj.data();
        g_status.playerPos = {0.0f, -1.55f, 0.0f};
        ResetInput();
        tripodIsLeft = false; tripodIsAimed = false; crouchActive = false;
        Schedule(Vec3{0.5f, 0.0f, 10.0f});
        reinterpret_cast<UpdaterFn>(updaterInterfaceSlot)(battleInputUpdaterObj.data(), updaterUpdateMethod.ptr());
        Check(Near(Load<float>(battleInputDataModelObj.data(), 0x18 + 0x18), 0.0f) &&
              Near(Load<float>(battleInputDataModelObj.data(), 0x18 + 0x1C), 0.0f),
            "right-shoulder tripod offset solves zero yaw for shoulder-aligned target");
        ResetInput();
        tripodIsLeft = true;
        Schedule(Vec3{-0.5f, 0.0f, 10.0f});
        reinterpret_cast<UpdaterFn>(updaterInterfaceSlot)(battleInputUpdaterObj.data(), updaterUpdateMethod.ptr());
        Check(Near(Load<float>(battleInputDataModelObj.data(), 0x18 + 0x18), 0.0f),
            "left-shoulder tripod mirror solves zero yaw for mirrored target");
        ResetInput();
        tripodIsLeft = false; tripodIsAimed = true;
        Schedule(Vec3{0.5f, 0.0f, 10.0f});
        reinterpret_cast<UpdaterFn>(updaterInterfaceSlot)(battleInputUpdaterObj.data(), updaterUpdateMethod.ptr());
        Check(Near(Load<float>(battleInputDataModelObj.data(), 0x18 + 0x18), std::atan2(0.5f, 10.0f)),
            "aimed state falls back to shooter eye origin");

        // ADS WeaponAimModeModel.GetMode must receive WeaponDescription from WeaponModel.get_Value(),
        // never raw WeaponModel* (previous bug crashed in-game on ADS fire).
        il2cpp::g_api.base += 0x1000; // reset TryReadTripodData static layout cache cleanly
        exposeAdsTripod = true;
        getModeMethod.pointer = reinterpret_cast<void*>(&MockGetAimMode);
        getCamMethod.pointer = reinterpret_cast<void*>(&MockGetAimCamera);
        weaponHasMethod.pointer = reinterpret_cast<void*>(&MockWeaponHasValue);
        weaponValMethod.pointer = reinterpret_cast<void*>(&MockWeaponValue);
        Store(weaponModelObj.data(), 0, &weaponModelClassToken);
        Store(camModelObj.data(), 0x28, weaponModelObj.data());
        Store(camModelObj.data(), 0x38, aimModeModelObj.data());
        Store(aimModeDescObj.data(), 0x20, fakeCamFuncToken);
        Store(aimCamDescObj.data(), 0x20 + 0x00, 1.55f);
        Store(aimCamDescObj.data(), 0x20 + 0x04, Vec3{0.35f, 0.0f, 0.0f});
        Store(aimCamDescObj.data(), 0x20 + 0x10, 0.0f);
        ResetInput();
        lastGetModeWeaponArg = nullptr;
        tripodIsLeft = false; tripodIsAimed = true; crouchActive = false;
        Schedule(Vec3{0.35f, 0.0f, 10.0f});
        reinterpret_cast<UpdaterFn>(updaterInterfaceSlot)(battleInputUpdaterObj.data(), updaterUpdateMethod.ptr());
        Check(lastGetModeWeaponArg == weaponDescObj.data() &&
              Near(Load<float>(battleInputDataModelObj.data(), 0x18 + 0x18), 0.0f),
            "ADS tripod passes WeaponDescription from get_Value to GetMode and solves zero yaw");
        il2cpp::g_api.base -= 0x1000;
        exposeAdsTripod = false;

        // Extended accuracy & rapid-fire tests: PCG32 spread inverse, continuous crouch lerp,
        // ADS null-Camera fallback, ShotInterpolationModel sub-tick pos, dual-tripod hand
        // obstruction, and semi-auto rapid fire with optimal ShotPlayerTimeOffset.
        {
            const Vec3 pivot = testing::ComputeTripodPivot(
                {1.0f, 2.0f, 3.0f}, 1.55f, {0.5f, 0.1f, 0.2f}, 0.25f, true, 0.0f, kPi / 4.0f);
            const float cp = std::cos(kPi / 4.0f), sp = std::sin(kPi / 4.0f);
            Check(Near(pivot.x, 1.0f - 0.5f) &&
                  Near(pivot.y, 2.0f + 0.1f + 1.55f + cp * 0.25f) &&
                  Near(pivot.z, 3.0f + 0.2f + sp * 0.25f),
                "ComputeTripodPivot matches TripodDescription::GetOffset shoulder, height, and pitched hand");

            const Vec3 testDirs[] = {
                {0.0f, 0.0f, 1.0f},
                {0.6f, 0.2f, 0.77459667f},
                {-0.45f, 0.55f, 0.70356236f},
                {0.1f, -0.75f, 0.65383484f}
            };
            const uint64_t testSeeds[] = {0x1ULL, 0xCAFEBABE12345678ULL, 0xF00DCAFE99887766ULL};
            const float testSpreads[] = {0.01f, 0.06f, 0.14f};
            for (const Vec3& rawTargetDir : testDirs) {
                const float len = std::sqrt(rawTargetDir.x * rawTargetDir.x + rawTargetDir.y * rawTargetDir.y +
                                            rawTargetDir.z * rawTargetDir.z);
                const Vec3 tDir{rawTargetDir.x / len, rawTargetDir.y / len, rawTargetDir.z / len};
                for (uint64_t seed : testSeeds) {
                    for (float spVal : testSpreads) {
                        const Vec3 comp = testing::CompensateSpreadPcg32(tDir, seed, spVal);
                        uint64_t sCopy = seed;
                        const Vec3 resulted = testing::ApplyGameSpread(comp, sCopy, spVal);
                        const float dot = resulted.x * tDir.x + resulted.y * tDir.y + resulted.z * tDir.z;
                        Check(dot > 0.99999f, "CompensateSpreadPcg32 cancels PCG32 game spread round-trip");
                    }
                }
            }
        }

        // Initialize extended IL2CPP mocks cleanly.
        il2cpp::g_api.base += 0x2000;
        exposeAdsTripod = true;
        exposeExtended = true;
        crouchGetValMethod.pointer = reinterpret_cast<void*>(&MockGetCrouchValue);
        getShotPosMethod.pointer = reinterpret_cast<void*>(&MockGetShotPosition);
        timePlayerIdxMethod.pointer = reinterpret_cast<void*>(&MockGetPlayerTickIdx);
        timeSimIdxMethod.pointer = reinterpret_cast<void*>(&MockGetSimTickIdx);
        timeStartTsMethod.pointer = reinterpret_cast<void*>(&MockGetTickStartTs);
        charTransformMethod.pointer = reinterpret_cast<void*>(&MockGetCharTransform);
        charShotInterpMethod.pointer = reinterpret_cast<void*>(&MockGetShotInterp);
        charFireMethod.pointer = reinterpret_cast<void*>(&MockGetFireModel);
        charWeaponMethod.pointer = reinterpret_cast<void*>(&MockGetWeaponModel);
        charReloadMethod.pointer = reinterpret_cast<void*>(&MockGetReloadModel);
        privRandomMethod.pointer = reinterpret_cast<void*>(&MockGetPrivRandom);
        privMagMethod.pointer = reinterpret_cast<void*>(&MockGetPrivMag);
        seedValMethod.pointer = reinterpret_cast<void*>(&MockGetSeedVal);
        fireBusyMethod.pointer = reinterpret_cast<void*>(&MockGetFireBusy);
        fireEndTsMethod.pointer = reinterpret_cast<void*>(&MockGetShotEndTs);
        magEmptyMethod.pointer = reinterpret_cast<void*>(&MockGetMagEmpty);
        relBusyMethod.pointer = reinterpret_cast<void*>(&MockGetRelBusy);
        descAutoMethod.pointer = reinterpret_cast<void*>(&MockGetIsAuto);
        descCooldownMethod.pointer = reinterpret_cast<void*>(&MockGetShotCooldown);
        descRangeMethod.pointer = reinterpret_cast<void*>(&MockGetWeaponRange);
        descSpreadMethod.pointer = reinterpret_cast<void*>(&MockGetWeaponSpread);
        cursorLockMethod.pointer = reinterpret_cast<void*>(&MockGetCursorLockState);

        Store(battleInputUpdaterObj.data(), 0x20, timeModelObj.data());
        Store(battleModel.data(), offsets::field::BattleModel_Time, timeModelObj.data());
        Store(timeModelObj.data(), 0x10, int32_t{50});
        Store(localBattleCharObj.data(), offsets::field::BattleChar_PrivateModel, localPrivateObj.data());
        Store(localPrivateObj.data(), offsets::field::PrivateChar_WeaponSpreadArgs, nullptr);
        Store(randomModelObj.data(), 0x10, seedBoxObj.data());
        Store(seedBoxObj.data(), 0, &seedBoxClassToken);
        Store(shotPosRangeObj.data(), 0, &shotPosRangeClassToken);
        Store(charTransformObj.data(), offsets::field::CharTransform_X, Vec3{0.0f, -1.55f, 0.0f});
        Store(shotInterpObj.data(), 0x10, Vec3{0.0f, -1.55f, 0.0f});
        Store(shotInterpObj.data(), 0x28, Vec3{0.0f, -1.55f, 0.0f});
        g_status.playerPos = {0.0f, -1.55f, 0.0f};
        mockTickPeriod = 50;
        mockPlayerTickIdx = 20;
        mockSimTickIdx = 20;
        mockCrouchBlend = 0.5f;
        tripodIsAimed = false;
        tripodIsLeft = false;

        // 1. Continuous CrouchModel::GetValue(simNow) mid-transition blend + TryEstimateShotOrigin.
        // Midpoint between Stand (1.55, 0.5) and Crouch (1.08, 0.4) at base y=-1.55 => (0.45, -0.235, 0).
        Vec3 estOrigin{};
        Check(TryEstimateShotOrigin(estOrigin) &&
              Near(estOrigin.x, 0.45f) && Near(estOrigin.y, -0.235f) && Near(estOrigin.z, 0.0f),
            "TryEstimateShotOrigin uses continuous CrouchModel lerp between stand and crouch");
        ResetInput();
        Schedule(Vec3{0.45f, -0.235f, 10.0f});
        reinterpret_cast<UpdaterFn>(updaterInterfaceSlot)(battleInputUpdaterObj.data(), updaterUpdateMethod.ptr());
        Check(Near(Load<float>(battleInputDataModelObj.data(), 0x18 + 0x18), 0.0f) &&
              Near(Load<float>(battleInputDataModelObj.data(), 0x18 + 0x1C), 0.0f),
            "continuous crouch interpolation solves exact zero yaw/pitch for mid-crouch origin");

        // 2. ADS null CameraFunc fallback uses hip camera tripod instead of raw eye height.
        mockCrouchBlend = 0.0f;
        tripodIsAimed = true;
        Store(aimModeDescObj.data(), 0x20, static_cast<void*>(nullptr));
        ResetInput();
        Schedule(Vec3{0.5f, 0.0f, 10.0f});
        reinterpret_cast<UpdaterFn>(updaterInterfaceSlot)(battleInputUpdaterObj.data(), updaterUpdateMethod.ptr());
        Check(Near(Load<float>(battleInputDataModelObj.data(), 0x18 + 0x18), 0.0f),
            "ADS null CameraFunc falls back cleanly to BattleCharacterConfig tripod");

        // 3. Sub-tick ShotInterpolationModel blend: currPos z=2.0, prevPos z=0.0, offset=25 / period=50 => z=1.0.
        tripodIsAimed = false;
        Store(charTransformObj.data(), offsets::field::CharTransform_X, Vec3{0.0f, -1.55f, 2.0f});
        Store(shotInterpObj.data(), 0x10, Vec3{0.0f, -1.55f, 2.0f});
        Store(shotInterpObj.data(), 0x28, Vec3{0.0f, -1.55f, 0.0f});
        ResetInput();
        Store(input, 0x3C, int32_t{25});
        Schedule(Vec3{0.5f, 1.0f, 11.0f}); // yaw=0 => shoulder fixed at x=0.5, y=0; dy=1.0, dz=11.0-1.0=10.0
        reinterpret_cast<UpdaterFn>(updaterInterfaceSlot)(battleInputUpdaterObj.data(), updaterUpdateMethod.ptr());
        Check(Near(Load<float>(battleInputDataModelObj.data(), 0x18 + 0x18), 0.0f) &&
              Near(Load<float>(battleInputDataModelObj.data(), 0x18 + 0x1C), -std::atan2(1.0f, 10.0f)),
            "ShotInterpolationModel blends sub-tick shooter position using ShotPlayerTimeOffset");
        Store(charTransformObj.data(), offsets::field::CharTransform_X, Vec3{0.0f, -1.55f, 0.0f});
        Store(shotInterpObj.data(), 0x10, Vec3{0.0f, -1.55f, 0.0f});
        Store(shotInterpObj.data(), 0x28, Vec3{0.0f, -1.55f, 0.0f});

        // 4. Dual-tripod hand obstruction check: camera clear at (0.5, 0, 0), hand blocked at (0.15, -0.30, 0).
        Store(aimModeDescObj.data(), 0x20, fakeCamFuncToken);
        Store(shotPosRangeObj.data(), 0x20 + 0x00, 1.25f); // Stand height => -1.55 + 1.25 = -0.30
        Store(shotPosRangeObj.data(), 0x20 + 0x04, Vec3{0.15f, 0.0f, 0.0f});
        Store(shotPosRangeObj.data(), 0x20 + 0x10, 0.0f);
        Store(shotPosRangeObj.data(), 0x38 + 0x00, 0.90f);
        Store(shotPosRangeObj.data(), 0x38 + 0x04, Vec3{0.15f, 0.0f, 0.0f});
        Store(shotPosRangeObj.data(), 0x38 + 0x10, 0.0f);
        g_cfg.silentAimIgnoreBehindWalls = true;
        visibilityResult = target_visibility::Result::Clear;
        mockBlockHandRay = true;
        const int visBefore = visibilityCalls;
        ResetInput();
        Schedule(Vec3{0.5f, 0.0f, 10.0f}, 777);
        reinterpret_cast<UpdaterFn>(updaterInterfaceSlot)(battleInputUpdaterObj.data(), updaterUpdateMethod.ptr());
        Check(visibilityCalls == visBefore + 2 && GetDiagnostics().state == State::Obstructed &&
              Near(Load<float>(battleInputDataModelObj.data(), 0x18 + 0x18), -0.4f),
            "dual-tripod obstruction rejects shot when gun-hand ray is blocked despite clear camera");
        mockBlockHandRay = false;
        g_cfg.silentAimIgnoreBehindWalls = false;

        // 5. Live deterministic PCG32 spread inverse compensation inside HookUpdaterUpdate.
        mockRandomSeed = 0x123456789ABCDEF0ULL;
        g_cfg.noSpread = false;
        Store(localPrivateObj.data(), offsets::field::PrivateChar_WeaponSpreadArgs, weaponSpreadArgsObj.data());
        Store(weaponSpreadArgsObj.data(), offsets::field::WeaponSpreadArgs_HasSpread, uint8_t{1});
        Store(weaponSpreadArgsObj.data(), offsets::field::WeaponSpreadArgs_Spread, 0.06f);
        ResetInput();
        const Vec3 spreadTarget{1.2f, 0.6f, 10.0f};
        Schedule(spreadTarget);
        reinterpret_cast<UpdaterFn>(updaterInterfaceSlot)(battleInputUpdaterObj.data(), updaterUpdateMethod.ptr());
        {
            const float outYaw = Load<float>(battleInputDataModelObj.data(), 0x18 + 0x18);
            const float outPitch = Load<float>(battleInputDataModelObj.data(), 0x18 + 0x1C);
            const Vec3 sentDir{std::sin(outYaw) * std::cos(outPitch), -std::sin(outPitch),
                               std::cos(outYaw) * std::cos(outPitch)};
            uint64_t sCopy = mockRandomSeed;
            const Vec3 landedDir = testing::ApplyGameSpread(sentDir, sCopy, 0.06f);
            // Expected direction from cam pivot (0.5, 0, 0) to spreadTarget:
            const Vec3 expRaw{spreadTarget.x - 0.5f, spreadTarget.y, spreadTarget.z};
            const float expLen = std::sqrt(expRaw.x * expRaw.x + expRaw.y * expRaw.y + expRaw.z * expRaw.z);
            const Vec3 expDir{expRaw.x / expLen, expRaw.y / expLen, expRaw.z / expLen};
            const float dot = landedDir.x * expDir.x + landedDir.y * expDir.y + landedDir.z * expDir.z;
            Check(dot > 0.99999f, "live HookUpdaterUpdate compensates deterministic PCG32 weapon spread onto target");
        }
        Store(localPrivateObj.data(), offsets::field::PrivateChar_WeaponSpreadArgs, nullptr);

        // 6. Auto-fire semi-auto (rapidFire) + optimal ShotPlayerTimeOffset + silent aim combination.
        g_cfg.rapidFire = true;
        mockIsAutomatic = false;
        mockShotCooldown = 120;
        mockWeaponRange = 100.0f;
        mockFireBusy = false;
        mockMagEmpty = false;
        mockReloadBusy = false;
        mockCursorLockState = 1;
        mockPlayerTickIdx = 20; // playerStartTs = 1000
        mockShotEndTs = 980;    // optimalOffset = 1000 - 980 = 20ms
        testing::SetFireKeyDown(true);

        // Cooldown ready & holding LMB -> injects IsShot=1, IsFirstShotInQueue=1, ShotPlayerTimeOffset=20 + redirects aim!
        ResetInput();
        Store(input, 0x34, uint8_t{0});
        Store(input, 0x35, uint8_t{0});
        Store(input, 0x3C, int32_t{0});
        Schedule(Vec3{1.5f, 0.0f, 10.0f});
        reinterpret_cast<UpdaterFn>(updaterInterfaceSlot)(battleInputUpdaterObj.data(), updaterUpdateMethod.ptr());
        {
            const float outYaw = Load<float>(battleInputDataModelObj.data(), 0x18 + 0x18);
            const float outPitch = Load<float>(battleInputDataModelObj.data(), 0x18 + 0x1C);
            const Vec3 pivot = testing::ComputeTripodPivot(
                {0.0f, -1.55f, 0.0f}, 1.55f, {0.5f, 0.0f, 0.0f}, 0.0f, false, outYaw, outPitch);
            const Vec3 ray{1.5f - pivot.x, 0.0f - pivot.y, 10.0f - pivot.z};
            const float rLen = std::sqrt(ray.x * ray.x + ray.y * ray.y + ray.z * ray.z);
            const float dot = (ray.x / rLen) * (std::sin(outYaw) * std::cos(outPitch)) +
                              (ray.y / rLen) * (-std::sin(outPitch)) +
                              (ray.z / rLen) * (std::cos(outYaw) * std::cos(outPitch));
            Check(Load<uint8_t>(battleInputDataModelObj.data(), 0x18 + 0x2C) == 1 &&
                  Load<uint8_t>(battleInputDataModelObj.data(), 0x18 + 0x2D) == 1 &&
                  Load<int32_t>(battleInputDataModelObj.data(), 0x18 + 0x40) == 20 &&
                  dot > 0.999999f,
                "rapidFire injects semi-auto shot with optimal ShotPlayerTimeOffset and combines with silent aim");
        }

        // Cooldown not elapsed -> must not inject shot.
        mockShotEndTs = 1010;
        ResetInput();
        Store(input, 0x34, uint8_t{0});
        reinterpret_cast<UpdaterFn>(updaterInterfaceSlot)(battleInputUpdaterObj.data(), updaterUpdateMethod.ptr());
        Check(Load<uint8_t>(battleInputDataModelObj.data(), 0x18 + 0x2C) == 0,
            "rapidFire waits cleanly until playerStartTs >= ShotEndTs");
        mockShotEndTs = 980;

        // Automatic weapon -> must not inject (engine AutomaticShotInputUpdater handles it).
        mockIsAutomatic = true;
        ResetInput();
        Store(input, 0x34, uint8_t{0});
        reinterpret_cast<UpdaterFn>(updaterInterfaceSlot)(battleInputUpdaterObj.data(), updaterUpdateMethod.ptr());
        Check(Load<uint8_t>(battleInputDataModelObj.data(), 0x18 + 0x2C) == 0,
            "rapidFire does not interfere with automatic weapons");
        mockIsAutomatic = false;

        // Unlocked cursor (inventory/UI) -> must not inject.
        mockCursorLockState = 0;
        ResetInput();
        Store(input, 0x34, uint8_t{0});
        reinterpret_cast<UpdaterFn>(updaterInterfaceSlot)(battleInputUpdaterObj.data(), updaterUpdateMethod.ptr());
        Check(Load<uint8_t>(battleInputDataModelObj.data(), 0x18 + 0x2C) == 0,
            "rapidFire is suppressed while Cursor.lockState != Locked");
        mockCursorLockState = 1;

        // Empty magazine -> must not inject.
        mockMagEmpty = true;
        ResetInput();
        Store(input, 0x34, uint8_t{0});
        reinterpret_cast<UpdaterFn>(updaterInterfaceSlot)(battleInputUpdaterObj.data(), updaterUpdateMethod.ptr());
        Check(Load<uint8_t>(battleInputDataModelObj.data(), 0x18 + 0x2C) == 0,
            "rapidFire is suppressed when weapon magazine is empty");
        mockMagEmpty = false;

        // Manual click with zero offset -> tightens ShotPlayerTimeOffset to optimalOffset.
        ResetInput();
        Store(input, 0x34, uint8_t{1});
        Store(input, 0x35, uint8_t{1});
        Store(input, 0x3C, int32_t{0});
        reinterpret_cast<UpdaterFn>(updaterInterfaceSlot)(battleInputUpdaterObj.data(), updaterUpdateMethod.ptr());
        Check(Load<int32_t>(battleInputDataModelObj.data(), 0x18 + 0x40) == 20,
            "rapidFire maximizes ShotPlayerTimeOffset on manual first-in-queue shots");

        // Rapid fire standalone with silent aim disabled still injects shots.
        g_cfg.silentAimEnabled = false;
        ResetInput();
        Store(input, 0x34, uint8_t{0});
        Store(input, 0x35, uint8_t{0});
        Store(input, 0x3C, int32_t{0});
        reinterpret_cast<UpdaterFn>(updaterInterfaceSlot)(battleInputUpdaterObj.data(), updaterUpdateMethod.ptr());
        Check(Load<uint8_t>(battleInputDataModelObj.data(), 0x18 + 0x2C) == 1 &&
              Load<uint8_t>(battleInputDataModelObj.data(), 0x18 + 0x2D) == 1 &&
              Load<int32_t>(battleInputDataModelObj.data(), 0x18 + 0x40) == 20 &&
              Near(Load<float>(battleInputDataModelObj.data(), 0x18 + 0x18), -0.4f),
            "rapidFire operates cleanly when silentAimEnabled is false");
        g_cfg.silentAimEnabled = true;

        testing::ClearFireKeyOverride();
        g_cfg.rapidFire = false;
        Store(battleModel.data(), offsets::field::BattleModel_Time, static_cast<void*>(nullptr));
        il2cpp::g_api.base -= 0x2000;
        exposeExtended = false;
        exposeAdsTripod = false;
        g_status.battleCharacter = nullptr;
        exposeTripod = false;

        Unhook();
        Check(!GetDiagnostics().hooked &&
              updaterVtableSlot == reinterpret_cast<void*>(&OriginalUpdaterUpdate) &&
              updaterInterfaceSlot == reinterpret_cast<void*>(&OriginalUpdaterUpdate),
            "silent_aim::Unhook restores both virtual and interface slots cleanly");
        Check(Initialize() && GetDiagnostics().hooked, "silent_aim re-initializes cleanly after Unhook");
        hooks::RemoveAllHooks();
        Check(updaterVtableSlot == reinterpret_cast<void*>(&OriginalUpdaterUpdate) &&
              updaterInterfaceSlot == reinterpret_cast<void*>(&OriginalUpdaterUpdate),
            "restore BattleInputUpdater virtual and interface slots on final teardown");
        std::printf("PASS: %d silent aim vtable checks\n", checks);
        return 0;
    }
    SYSTEM_INFO system{}; GetSystemInfo(&system); pageSize = system.dwPageSize;
    inputStorage = VirtualAlloc(nullptr, pageSize * 2, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    Check(inputStorage != nullptr, "allocate isolated input model across page boundary");
    input = static_cast<unsigned char*>(inputStorage) + pageSize - 0x20;
    ResetInput();
    g_cfg.menuOpen = false;
    g_cfg.silentAimEnabled = true;
    g_cfg.silentAimMaxDistance = 250.0f;
    g_cfg.allowInlineFallbacks = true;
    g_status.hasLocalPlayer = true;
    g_status.battleModel = battleModel.data();
    g_status.battleEntities = &worldToken;
    g_status.playerEntity = &playerToken;
    g_status.playerRotationInput = rotationModel.data();
    g_status.mainCamera = &cameraToken;
    // Shot direction now originates at the shooter eye (playerPos + 1.55 y);
    // model the eye at the origin these expectations were written against.
    g_status.playerPos = {0.0f, -1.55f, 0.0f};
    Store(battleModel.data(), offsets::field::BattleModel_BattleInputModel, input);
    Store(rotationModel.data(), offsets::field::RotInput_Yaw, 0.4f);
    Store(rotationModel.data(), offsets::field::RotInput_Pitch, -0.2f);
    Store(rotationModel.data(), offsets::field::RotInput_Roll, 0.1f);
    const auto originalRotation = rotationModel;
    il2cpp::g_api.initialized = true;
    il2cpp::g_api.base = reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
    il2cpp::g_api.class_get_field_from_name = &FindField;
    il2cpp::g_api.field_get_offset = &FieldOffset;
    testing::SetFocused(true);
    Check(!Initialize(), "missing input metadata does not select an arbitrary native RVA");
    exposeClass = true;
    fields[0].offset = 0x20;
    Check(!Initialize(), "reject a build whose input layout no longer matches verified fields");
    fields[0].offset = 0x18;
    void* code = VirtualAlloc(nullptr, 64, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
    Check(code != nullptr, "allocate isolated native capture entry");
    std::array<unsigned char, 64> thunk{}; thunk.fill(0x90);
    thunk[0] = 0x48; thunk[1] = 0xB8;
    const uintptr_t original = reinterpret_cast<uintptr_t>(&OriginalCapture);
    std::memcpy(thunk.data() + 2, &original, sizeof(original));
    thunk[10] = 0xFF; thunk[11] = 0xE0;
    std::memcpy(code, thunk.data(), thunk.size());
    FlushInstructionCache(GetCurrentProcess(), code, thunk.size());
    captureMethod.pointer = code;
    capture = reinterpret_cast<Capture>(code);
    Check(Initialize() && GetDiagnostics().hooked, "connect verified local input capture consumer");
    Check(Initialize(), "repeated initialization preserves original capture trampoline");
    Observation result;
    const Vec3 target{std::sin(kPi / 9.0f) * 100.0f, 0, std::cos(kPi / 9.0f) * 100.0f};
    const auto before = Snapshot();
    Schedule(target);
    Check(capture(input, 987, &result, captureMethod.ptr()), "native capture result is preserved");
    Check(Near(result.yaw, 0.34906585f) && Near(result.pitch, 0.0f), "shot capture contains target-facing native radians");
    Check(result.shot && result.changed && result.lookOffset == 0, "only actual shot input selects the current redirected direction");
    Check(result.playerTime == 9 && result.simulatedTime == 11 && result.timestamp == 987 &&
        result.method == captureMethod.ptr(), "preserve shot timestamps, delay settings, and native method arguments");
    Unchanged(before, "restore every live input byte after native capture");
    Check(rotationModel == originalRotation, "normal camera yaw pitch roll model is never modified");
    Check(GetDiagnostics().redirected == 1 && GetDiagnostics().restored == 1 && GetDiagnostics().state == State::Applied,
        "diagnostics count copied shot input and successful restoration");

    const auto unmodified = [&](State state, const char* label) {
        result = {}; capture(input, 123, &result, captureMethod.ptr());
        Check(Near(result.yaw, -0.4f) && Near(result.pitch, 0.1f) && result.lookOffset == 17 &&
            !result.changed && GetDiagnostics().state == state, label);
        Unchanged(before, "blocked path preserves all normal live input bytes");
    };
    Clear(); unmodified(State::NoTarget, "no selection preserves ordinary captured input");
    g_cfg.silentAimIgnoreBehindWalls = true;
    for (const auto obstruction : {target_visibility::Result::Blocked, target_visibility::Result::Unavailable}) {
        Clear(); visibilityResult = target_visibility::Result::Clear;
        Schedule(target,101);
        const auto beforeObstruction = GetDiagnostics().redirected;
        const int queriesAfterSchedule = visibilityCalls;
        visibilityResult = obstruction;
        const State expected = obstruction == target_visibility::Result::Blocked ? State::Obstructed : State::VisibilityUnavailable;
        unmodified(expected, "newly blocked or unavailable visibility preserves ordinary shot direction at consumption");
        Check(GetDiagnostics().redirected == beforeObstruction && visibilityCalls > queriesAfterSchedule &&
            visibilityTargetEntityId == 101 && Near(visibilityTarget.x,target.x) && Near(visibilityTarget.z,target.z) &&
            Near(visibilityOrigin.x,cameraPosition.x) && Near(visibilityOrigin.y,cameraPosition.y) && Near(visibilityOrigin.z,cameraPosition.z),
            "shot consumer rechecks visibility with the pending entity identity and current camera-to-target segment");
    }
    Clear(); visibilityResult = target_visibility::Result::Clear;
    const auto beforeVisible = GetDiagnostics().redirected;
    const int beforeVisibleQueries = visibilityCalls;
    Schedule(target,102); capture(input,123,&result,captureMethod.ptr());
    Check(Near(result.yaw,kPi / 9.0f) && GetDiagnostics().redirected == beforeVisible + 1 &&
        GetDiagnostics().state == State::Applied && visibilityCalls > beforeVisibleQueries && visibilityTargetEntityId == 102,
        "a fresh clear query permits redirected shot input for the matching entity");
    Unchanged(before,"clear visibility retains complete live-input restoration");
    Clear(); g_cfg.silentAimIgnoreBehindWalls = false; visibilityResult = target_visibility::Result::Blocked;
    const auto beforeBypass = GetDiagnostics().redirected;
    const int beforeBypassQueries = visibilityCalls;
    Schedule(target,103); capture(input,123,&result,captureMethod.ptr());
    Check(Near(result.yaw,kPi / 9.0f) && GetDiagnostics().redirected == beforeBypass + 1 &&
        visibilityCalls == beforeBypassQueries,"disabled silent obstruction filtering bypasses queries while retaining shot redirection");
    Unchanged(before,"disabled obstruction filtering still restores all temporary shot fields");
    g_cfg.silentAimIgnoreBehindWalls = true; visibilityResult = target_visibility::Result::Clear;
    Clear();
    Schedule(target); Store(input, 0x34, uint8_t{0});
    capture(input, 123, &result, captureMethod.ptr());
    Check(!result.shot && Near(result.yaw, -0.4f) && GetDiagnostics().state == State::WaitingShot,
        "movement and view-only input records are never redirected");
    Store(input, 0x34, uint8_t{1});
    g_cfg.silentAimEnabled = false; unmodified(State::Disabled, "disabled feature preserves real shot input");
    g_cfg.silentAimEnabled = true;
    g_cfg.menuOpen = true; Schedule(target); unmodified(State::MenuOpen, "open menu blocks shot redirection");
    g_cfg.menuOpen = false; unmodified(State::NoTarget, "closing menu cannot reuse a target captured while blocked");
    testing::SetFocused(false); Schedule(target); unmodified(State::Unfocused, "unfocused game blocks shot redirection");
    testing::SetFocused(true);
    Schedule(target); testing::AdvanceTime(151); unmodified(State::Stale, "expired target preserves unmodified shot input");
    Check(GetDiagnostics().expired == 1, "expired target increments bounded diagnostic once");
    Schedule(target); g_status.mainCamera = &replacementCameraToken;
    unmodified(State::InvalidModel, "camera transition cannot consume a previous camera selection");
    Schedule(target); capture(input, 123, &result, captureMethod.ptr());
    Check(Near(result.yaw, kPi / 9.0f), "fresh selection recovers on the replacement camera");
    g_status.mainCamera = &cameraToken;
    Schedule(target); basisValid = false;
    unmodified(State::InvalidDirection, "unavailable current camera origin blocks redirection"); basisValid = true;
    Schedule({1000, 0, 1000}); unmodified(State::InvalidDirection, "respect configured maximum shot selection distance");
    Schedule({0, 0, 0}); unmodified(State::InvalidDirection, "zero-length direction does not synthesize a shot angle");
    Schedule({std::numeric_limits<float>::quiet_NaN(), 0, 10});
    unmodified(State::NoTarget, "invalid target coordinates cannot remain scheduled");

    Schedule({0, 0, -100}); capture(input, 123, &result, captureMethod.ptr());
    Check(Near(std::fabs(result.yaw), kPi), "shot input can face a selected point behind the unchanged camera");
    Unchanged(before, "behind-camera selection still restores all live input");
    cameraPosition = {10, 2, 3};
    g_status.playerPos = {10.0f, 0.45f, 3.0f}; // eye = {10, 2, 3}
    Schedule({10, 12, 13}); capture(input, 123, &result, captureMethod.ptr());
    Check(Near(result.yaw, 0.0f) && Near(result.pitch, -kPi / 4.0f), "derive direction from current world eye origin");
    cameraPosition = {};
    g_status.playerPos = {0.0f, -1.55f, 0.0f};

    std::memcpy(otherInput.data(), input, otherInput.size());
    Schedule(target); capture(otherInput.data(), 123, &result, captureMethod.ptr());
    Check(Near(result.yaw, -0.4f) && result.lookOffset == 17, "other prediction input models retain native shot direction");
    HANDLE thread = CreateThread(nullptr, 0, &CaptureOnWorker, &result, 0, nullptr);
    Check(thread != nullptr, "start isolated non-owner input callback");
    Check(WaitForSingleObject(thread, 5000) == WAIT_OBJECT_0, "join isolated non-owner callback");
    CloseHandle(thread);
    // Scheduling (collection pass) and consumption (input updater) run on
    // different threads in the live game; identity + lifetime, not thread
    // ownership, gate consumption. The worker capture must redirect.
    Check(!Near(result.yaw, -0.4f) && GetDiagnostics().state == State::Applied,
        "cross-thread capture consumes a selection with matching identity");

    Schedule(target); captureResult = false;
    Check(!capture(input, 123, &result, captureMethod.ptr()), "preserve rejected native capture result");
    captureResult = true;
    Unchanged(before, "restore temporary input even when native capture returns false");
    Schedule(target); reenter = true;
    const auto redirectedBefore = GetDiagnostics().redirected;
    capture(input, 123, &result, captureMethod.ptr());
    Check(GetDiagnostics().redirected == redirectedBefore + 1, "reentrant native capture cannot nest temporary mutations");
    Unchanged(before, "outer capture restores the original input after a nested native call");
    Schedule(target); raiseInCapture = true;
    Check(CaptureException(&result), "native structured exception retains its normal propagation");
    raiseInCapture = false;
    Unchanged(before, "SEH finally restores all temporary fields when the original native consumer throws");

    DWORD oldProtection = 0, ignored = 0;
    Schedule(target);
    Check(VirtualProtect(inputStorage, pageSize, PAGE_READONLY, &oldProtection) != 0,
        "protect first input page for write-failure regression");
    unmodified(State::InvalidModel, "unwritable angle fields leave ordinary capture intact");
    Check(VirtualProtect(inputStorage, pageSize, oldProtection, &ignored) != 0, "restore first input page protection");
    Schedule(target);
    void* secondPage = static_cast<unsigned char*>(inputStorage) + pageSize;
    Check(VirtualProtect(secondPage, pageSize, PAGE_READONLY, &oldProtection) != 0,
        "protect later fields while angle fields remain writable");
    unmodified(State::InvalidModel, "partial mutation failure rolls angles back before native capture");
    Check(VirtualProtect(secondPage, pageSize, oldProtection, &ignored) != 0, "restore second input page protection");
    Schedule(target); g_unloadRequested = true; unmodified(State::Disabled, "unload request bypasses temporary shot changes");
    g_unloadRequested = false;
    ShutdownOnMainThread();
    Check(GetDiagnostics().state == State::NoTarget, "shutdown clears pending shot selection");
    Check(rotationModel == originalRotation, "all success and failure paths preserve the normal view rotation model");
    hooks::RemoveAllHooks();
    capture(input, 123, &result, captureMethod.ptr());
    Check(Near(result.yaw, -0.4f), "hook removal restores original native input capture");
    VirtualFree(code, 0, MEM_RELEASE);
    VirtualFree(inputStorage, 0, MEM_RELEASE);
    std::printf("PASS: %d shot-only input consumer checks (%d native calls)\n", checks, originalCalls);
}
