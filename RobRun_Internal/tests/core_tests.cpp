#include "il2cpp.h"
#include "hook_engine.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
#include <limits>
#include <array>
namespace {
int checks = 0;
void Check(bool value, const char* name) {
    ++checks;
    if (!value) { std::fprintf(stderr, "FAIL: %s\n", name); std::exit(1); }
}
using Function = int (*)(int);
Function original = nullptr;
int Detour(int value) { return original(value) + 100; }
int Replacement(int) { return 123; }
void TestInterfaceSlotBoundary() {
    using namespace rr::il2cpp;
    constexpr uint32_t interfaceOffset = 2;
    constexpr size_t slotCount = interfaceOffset + 257;
    alignas(void*) std::array<unsigned char,
        rr::offsets::il2cpp::Class_Vtable + slotCount * sizeof(VirtualInvokeData)> classBytes{};
    alignas(void*) std::array<unsigned char, sizeof(void*)> interfaceBytes{};
    auto* klass = reinterpret_cast<Il2CppClass*>(classBytes.data());
    auto* iface = reinterpret_cast<Il2CppClass*>(interfaceBytes.data());
    Il2CppRuntimeInterfaceOffsetPair pair{iface, interfaceOffset, 0};
    auto* pairs = &pair;
    const uint16_t interfaceCount = 1;
    std::memcpy(classBytes.data() + rr::offsets::il2cpp::Class_InterfaceOffsets,
        &pairs, sizeof(pairs));
    std::memcpy(classBytes.data() + rr::offsets::il2cpp::Class_InterfaceOffsetsCount,
        &interfaceCount, sizeof(interfaceCount));
    auto* slots = reinterpret_cast<VirtualInvokeData*>(
        classBytes.data() + rr::offsets::il2cpp::Class_Vtable);
    void* expectedNative = reinterpret_cast<void*>(&Replacement);
    void* otherNative = expectedNative;
    const auto* expectedMethod = reinterpret_cast<const MethodInfo*>(&expectedNative);
    const auto* otherMethod = reinterpret_cast<const MethodInfo*>(&otherNative);
    slots[interfaceOffset] = {expectedNative, expectedMethod};
    slots[interfaceOffset + 256] = {expectedNative, expectedMethod};
    const auto pristine = classBytes;
    void* captured = nullptr;
    auto reject = [&](uint32_t index, const MethodInfo* expected, const char* name) {
        const auto before = classBytes;
        void* const originalBefore = captured;
        Check(!PatchClassInterfaceSlot(klass, iface, index,
            reinterpret_cast<void*>(&Detour), &captured, expected), name);
        Check(captured == originalBefore && classBytes == before,
            "rejected interface patch preserves slot memory and original capture");
    };
    reject(0, nullptr, "reject interface patch without expected method descriptor");
    slots[interfaceOffset].method = otherMethod;
    reject(0, expectedMethod, "reject distinct descriptor with identical native pointer");
    slots[interfaceOffset].method = expectedMethod;
    slots[interfaceOffset].methodPtr = reinterpret_cast<void*>(&Detour);
    reject(0, expectedMethod, "reject unexpected native pointer before original capture");
    slots[interfaceOffset].methodPtr = expectedNative;
    reject(256, expectedMethod, "reject first out-of-range interface slot despite matching metadata");
    reject(std::numeric_limits<uint32_t>::max(), expectedMethod,
        "reject oversized interface slot index before address calculation");
    captured = reinterpret_cast<void*>(&Detour);
    reject(0, expectedMethod, "reject slot pointer different from supplied original");
    captured = nullptr;
    Check(PatchClassInterfaceSlot(klass, iface, 0, reinterpret_cast<void*>(&Detour),
        &captured, expectedMethod), "patch exact interface method and native pointer match");
    auto installed = pristine;
    void* const replacement = reinterpret_cast<void*>(&Detour);
    std::memcpy(installed.data() + rr::offsets::il2cpp::Class_Vtable +
        interfaceOffset * sizeof(VirtualInvokeData), &replacement, sizeof(replacement));
    Check(captured == expectedNative && classBytes == installed,
        "successful interface patch captures original and changes only target native pointer");
    reject(0, expectedMethod, "reject already-replaced interface pointer with captured original");
    rr::hooks::RemoveAllHooks();
    Check(classBytes == pristine, "restore complete synthetic interface metadata on removal");

    expectedNative = replacement;
    Check(PatchClassInterfaceSlot(klass, iface, 0, replacement, &captured, expectedMethod),
        "validate against supplied original after descriptor native pointer changes");
    Check(captured == reinterpret_cast<void*>(&Replacement), "retain supplied original after successful patch");
    rr::hooks::RemoveAllHooks();
    expectedNative = reinterpret_cast<void*>(&Replacement);
    Check(classBytes == pristine, "restore interface slot when original was already captured");

    captured = nullptr;
    Check(rr::hooks::InstallPointerHook(&slots[interfaceOffset].methodPtr, expectedNative, nullptr),
        "register isolated no-op slot hook for installation-failure regression");
    reject(0, expectedMethod, "conflicting hook installation does not capture an original");
    rr::hooks::RemoveAllHooks();
    Check(classBytes == pristine, "failed interface installation leaves restorable fixture unchanged");

    // Shifted Metadata v39 layout: Class_InterfaceOffsets header is empty,
    // while the exact {nativePtr, MethodInfo*} pair lives at an alternate vtable offset.
    alignas(void*) std::array<unsigned char, 0x300> shiftedClassBytes{};
    auto* shiftedClass = reinterpret_cast<Il2CppClass*>(shiftedClassBytes.data());
    auto* shiftedSlot = reinterpret_cast<VirtualInvokeData*>(shiftedClassBytes.data() + 0x168);
    *shiftedSlot = {expectedNative, expectedMethod};
    const auto shiftedPristine = shiftedClassBytes;
    captured = nullptr;
    Check(PatchClassVirtualSlot(shiftedClass, expectedMethod, replacement, &captured),
        "patch shifted vtable entry by exact {methodPtr, MethodInfo*} pair");
    Check(captured == expectedNative && shiftedSlot->methodPtr == replacement &&
        shiftedSlot->method == expectedMethod,
        "shifted vtable patch captures original and updates only methodPtr");
    Check(PatchClassVirtualSlot(shiftedClass, expectedMethod, replacement, &captured),
        "shifted vtable patch is idempotent when retried");
    rr::hooks::RemoveAllHooks();
    Check(shiftedClassBytes == shiftedPristine, "restore shifted vtable slot on removal");
}
void TestCode(const std::vector<unsigned char>& bytes, int zero, int one, const char* name) {
    auto memory = static_cast<unsigned char*>(VirtualAlloc(nullptr, 4096,
        MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE));
    Check(memory != nullptr, "allocate test code");
    std::memcpy(memory, bytes.data(), bytes.size());
    FlushInstructionCache(GetCurrentProcess(), memory, bytes.size());
    auto function = reinterpret_cast<Function>(memory);
    Check(function(0) == zero && function(1) == one, name);
    Check(rr::hooks::InstallInlineHook(reinterpret_cast<uintptr_t>(memory),
        reinterpret_cast<void*>(&Detour), reinterpret_cast<void**>(&original)), "install native detour");
    Check(function(0) == zero + 100 && function(1) == one + 100, "detour preserves both branches");
    Check(original(0) == zero && original(1) == one, "call original trampoline");
    rr::hooks::RemoveAllHooks();
    Check(function(0) == zero && std::memcmp(memory, bytes.data(), bytes.size()) == 0, "restore native bytes");
    VirtualFree(memory, 0, MEM_RELEASE);
}
}
int wmain(int argc, wchar_t** argv) {
    Check(argc == 2, "runtime fixture path");
    HMODULE fixture = LoadLibraryW(argv[1]);
    Check(fixture != nullptr, "load isolated runtime fixture");
    auto ready = reinterpret_cast<void (*)(bool)>(GetProcAddress(fixture, "RRTestSetReady"));
    auto attaches = reinterpret_cast<int (*)()>(GetProcAddress(fixture, "RRTestAttaches"));
    auto detaches = reinterpret_cast<int (*)()>(GetProcAddress(fixture, "RRTestDetaches"));
    Check(ready && attaches && detaches, "fixture exports");
    Check(!rr::il2cpp::Initialize(), "retry when domain is not ready");
    ready(true);
    Check(rr::il2cpp::Initialize(), "initialize without fixed domain global and with one assembly");
    Check(attaches() == 1, "attach native worker once");
    Check(rr::il2cpp::Initialize() && attaches() == 1, "initialization is idempotent");
    Check(rr::il2cpp::FindClass("test", "", "TestClass") != nullptr, "resolve assembly stem");
    auto metadataReady = reinterpret_cast<void (*)(bool)>(GetProcAddress(fixture, "RRTestSetMetadataReady"));
    auto camera = reinterpret_cast<void* (*)()>(GetProcAddress(fixture, "RRTestCamera"));
    auto charTransform = reinterpret_cast<void* (*)()>(GetProcAddress(fixture, "RRTestCharacterTransform"));
    auto replicatedTransform = reinterpret_cast<void* (*)()>(GetProcAddress(fixture, "RRTestReplicatedTransform"));
    auto cursorReleased = reinterpret_cast<bool (*)()>(GetProcAddress(fixture, "RRTestCursorReleased"));
    auto lookupEntry = reinterpret_cast<void (*)(void*)>(GetProcAddress(fixture, "RRTestSetLookupEntry"));
    auto safeDoor = reinterpret_cast<void* (*)()>(GetProcAddress(fixture, "RRTestSafeDoor"));
    auto createModels = reinterpret_cast<void* (*)(unsigned)>(GetProcAddress(fixture, "RRTestCreateModels"));
    auto modelObject = reinterpret_cast<void* (*)(unsigned, unsigned)>(GetProcAddress(fixture, "RRTestModelObject"));
    auto setModelPointer = reinterpret_cast<bool (*)(unsigned, unsigned, const char*, void*)>(
        GetProcAddress(fixture, "RRTestSetModelPointer"));
    auto setModelInt = reinterpret_cast<bool (*)(unsigned, unsigned, const char*, int32_t)>(
        GetProcAddress(fixture, "RRTestSetModelInt"));
    auto setFieldAvailable = reinterpret_cast<bool (*)(unsigned, unsigned, const char*, bool)>(
        GetProcAddress(fixture, "RRTestSetModelFieldAvailable"));
    auto setFieldOffset = reinterpret_cast<bool (*)(unsigned, unsigned, const char*, size_t)>(
        GetProcAddress(fixture, "RRTestSetModelFieldOffset"));
    Check(metadataReady && camera && charTransform && replicatedTransform && cursorReleased && lookupEntry && safeDoor,
        "runtime regression fixture exports");
    Check(createModels && modelObject && setModelPointer && setModelInt && setFieldAvailable && setFieldOffset,
        "relocated model metadata fixture exports");
    rr::g_status.mainCamera = camera();
    rr::Vec3 forward{}, right{}, up{}, camPos{};
    Check(!rr::il2cpp::GetMainCameraBasis(forward, right, up, camPos), "camera lookup waits for metadata");
    rr::il2cpp::ForceCursorMenuState(true);
    metadataReady(true);
    Check(rr::il2cpp::GetMainCameraBasis(forward, right, up, camPos) && forward.z == 1.0f &&
        right.x == 1.0f && camPos.y == 2.0f, "retry camera helpers after late metadata registration");
    rr::il2cpp::ForceCursorMenuState(true);
    Check(cursorReleased(), "retry cursor helpers after late metadata registration");
    float fov = 0.0f;
    Check(rr::il2cpp::GetMainCameraFov(fov) && fov == 75.0f, "read camera FOV through resolved getter");
    Check(rr::il2cpp::GetCameraFov(camera(), fov) && fov == 75.0f,
        "read FOV from an explicitly tracked camera during camera transitions");
    Check(rr::il2cpp::SetMainCameraFov(95.0f) && rr::il2cpp::GetMainCameraFov(fov) && fov == 95.0f,
        "set camera FOV through resolved setter");
    Check(!rr::il2cpp::SetMainCameraFov(std::numeric_limits<float>::quiet_NaN()) &&
        rr::il2cpp::GetMainCameraFov(fov) && fov == 95.0f, "reject non-finite FOV without writing camera");
    Check(rr::il2cpp::SetMainCameraFov(150.0f) && rr::il2cpp::GetMainCameraFov(fov) && fov == 150.0f,
        "restore original camera FOV outside menu slider range");
    Check(!rr::il2cpp::SetMainCameraFov(0.0f) && !rr::il2cpp::SetMainCameraFov(180.0f) &&
        rr::il2cpp::GetMainCameraFov(fov) && fov == 150.0f, "reject degenerate camera FOV bounds");
    rr::Vec3 position{};
    Check(rr::il2cpp::ReadTransformPos(charTransform(), position) && position.x == 4.0f,
        "read character transform coordinates");
    Check(rr::il2cpp::WriteTransformPos(charTransform(), {10.0f, 11.0f, 12.0f}) &&
        rr::il2cpp::ReadTransformPos(charTransform(), position) && position.z == 12.0f,
        "write character transform through resolved setter");
    Check(rr::il2cpp::ReadTransformPos(replicatedTransform(), position) && position.x == 7.0f,
        "read replicated transform through resolved getters");
    Check(rr::il2cpp::WriteTransformPos(replicatedTransform(), {20.0f, 21.0f, 22.0f}) &&
        rr::il2cpp::ReadTransformPos(replicatedTransform(), position) && position.y == 21.0f,
        "write replicated transform through resolved setter");
    Check(!rr::il2cpp::WriteTransformPos(charTransform(), {std::numeric_limits<float>::infinity(), 0.0f, 0.0f}),
        "reject non-finite transform coordinates");

    enum ModelIndex : unsigned {
        Entry, Game, GameModel, Battle, Entities, Player, Character, Body, Client, Rotation, Physics
    };
    void* entry = createModels(0);
    Check(entry != nullptr, "create runtime model graph with shifted instance fields");
    void* resolvedPointer = nullptr;
    Check(rr::il2cpp::ReadInstancePointer(entry, "_game", &resolvedPointer) &&
        resolvedPointer == modelObject(0, Game), "read named pointer using runtime class metadata");
    lookupEntry(entry);
    rr::il2cpp::UpdateGamePointersOnMainThread();
    Check(rr::g_status.unityEntry == entry && rr::g_status.hasLocalPlayer &&
        rr::g_status.playerEntityId == 77 && rr::g_status.playerBodyValue == 42 &&
        rr::g_status.playerBodyType == 2 && rr::g_status.playerPos.x == 10.0f,
        "resolve UnityEntry query and traverse metadata fields relocated from old build offsets");
    Check(rr::g_status.game == modelObject(0, Game) && rr::g_status.gameModel == modelObject(0, GameModel) &&
        rr::g_status.battleModel == modelObject(0, Battle) && rr::g_status.battleEntities == modelObject(0, Entities) &&
        rr::g_status.playerEntity == modelObject(0, Player) && rr::g_status.battleCharacter == modelObject(0, Character) &&
        rr::g_status.clientCharacter == modelObject(0, Client) && rr::g_status.playerRotationInput == modelObject(0, Rotation) &&
        rr::g_status.physicsSceneModel == modelObject(0, Physics), "publish resolved runtime model chain");
    Check(rr::g_status.safeDoorUnlockedState, "read safe-door state through resolved getter");
    Check(setModelInt(0, Body, "<Value>k__BackingField", 0), "set valid native body zero");
    rr::il2cpp::UpdateGamePointersOnMainThread(entry);
    Check(rr::g_status.playerBodyValue == 0 && rr::g_status.hasLocalPlayer,
        "retain valid native physics body zero during pointer refresh");
    Check(setModelInt(0, Body, "<Value>k__BackingField", -1), "set native null body sentinel");
    rr::il2cpp::UpdateGamePointersOnMainThread(entry);
    Check(rr::g_status.playerBodyValue == -1 && rr::g_status.playerBodyType == 0,
        "preserve native null body sentinel before dependent feature validation");
    Check(setModelPointer(0, Character, "<BodyIdModel>k__BackingField", nullptr) &&
        setModelPointer(0, Character, "<Transform>k__BackingField", nullptr) &&
        setModelPointer(0, Battle, "LocationSafeDoorModel", nullptr), "prepare partial scene teardown");
    resolvedPointer = reinterpret_cast<void*>(1);
    Check(rr::il2cpp::ReadInstancePointer(modelObject(0, Character), "<Transform>k__BackingField", &resolvedPointer) &&
        !resolvedPointer, "distinguish readable null instance field from failed metadata read");
    rr::g_status.safeDoorUnlockedState = true;
    rr::il2cpp::UpdateGamePointersOnMainThread(entry);
    Check(rr::g_status.playerBodyValue == -1 && rr::g_status.playerBodyType == 0 &&
        rr::g_status.playerPos.x == 0.0f && !rr::g_status.hasLocalPlayer && !rr::g_status.safeDoorUnlockedState,
        "clear stale body, position and safe-door state on partial scene teardown");

    void* lateEntry = createModels(1);
    Check(setFieldAvailable(1, Entry, "_game", false), "withhold required instance field metadata");
    rr::il2cpp::UpdateGamePointersOnMainThread(lateEntry);
    Check(!rr::g_status.hasLocalPlayer && !rr::g_status.game && !rr::g_status.battleEntities &&
        !rr::g_status.battleCharacter && rr::g_status.playerPos.x == 0.0f,
        "missing required metadata clears stale model state without legacy offset fallback");
    Check(setFieldAvailable(1, Entry, "_game", true), "publish late required instance field metadata");
    rr::il2cpp::UpdateGamePointersOnMainThread(lateEntry);
    Check(rr::g_status.hasLocalPlayer && rr::g_status.playerEntityId == 77,
        "retry missing instance field metadata after registration");

    void* unreadableEntry = createModels(2);
    SYSTEM_INFO systemInfo{};
    GetSystemInfo(&systemInfo);
    const size_t pageSize = systemInfo.dwPageSize;
    auto* guardedObject = static_cast<unsigned char*>(VirtualAlloc(nullptr, pageSize * 2,
        MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE));
    Check(guardedObject != nullptr, "allocate isolated model read-failure pages");
    std::memcpy(guardedObject, unreadableEntry, sizeof(void*));
    DWORD oldProtection = 0;
    Check(VirtualProtect(guardedObject + pageSize, pageSize, PAGE_NOACCESS, &oldProtection) != FALSE &&
        setFieldOffset(2, Entry, "_game", pageSize - sizeof(void*) / 2),
        "place required instance pointer across unreadable page boundary");
    rr::il2cpp::UpdateGamePointersOnMainThread(guardedObject);
    Check(!rr::g_status.hasLocalPlayer && !rr::g_status.game && !rr::g_status.battleCharacter &&
        rr::g_status.playerEntityId == 0 && rr::g_status.playerBodyValue == -1,
        "failed required instance read clears previous session state");
    void* failedPointer = reinterpret_cast<void*>(1);
    Check(!rr::il2cpp::ReadInstancePointer(guardedObject, "_game", &failedPointer) && !failedPointer,
        "metadata pointer reader clears output on inaccessible field read");
    VirtualFree(guardedObject, 0, MEM_RELEASE);

    void* noTransformEntry = createModels(3);
    Check(setFieldAvailable(3, Character, "<Transform>k__BackingField", false),
        "withhold required character transform metadata");
    rr::il2cpp::UpdateGamePointersOnMainThread(noTransformEntry);
    Check(!rr::g_status.hasLocalPlayer && rr::g_status.playerPos.x == 0.0f &&
        rr::g_status.playerEntityId == 0 && rr::g_status.playerBodyValue == -1 &&
        rr::g_status.playerBodyType == 0,
        "missing character transform fails local player resolution closed");

    void* optionalEntry = createModels(4);
    Check(setFieldAvailable(4, Battle, "LocationSafeDoorModel", false) &&
        setFieldAvailable(4, Battle, "<PlayerRotationInput>k__BackingField", false) &&
        setFieldAvailable(4, Entities, "_physicsSceneModel", false) &&
        setFieldAvailable(4, Player, "<ClientModel>k__BackingField", false) &&
        setFieldAvailable(4, Character, "<BodyIdModel>k__BackingField", false),
        "withhold optional scene and physics metadata");
    rr::il2cpp::UpdateGamePointersOnMainThread(optionalEntry);
    Check(rr::g_status.hasLocalPlayer && rr::g_status.playerEntityId == 77 &&
        rr::g_status.playerPos.x == 10.0f && !rr::g_status.physicsSceneModel &&
        !rr::g_status.clientCharacter && !rr::g_status.playerRotationInput &&
        !rr::g_status.locationSafeDoorModel && !rr::g_status.safeDoorUnlockedState &&
        rr::g_status.playerBodyValue == -1, "optional branches do not block local session and ESP prerequisites");

    void* invalidOffsetEntry = createModels(5);
    Check(setFieldOffset(5, Entry, "_game", std::numeric_limits<size_t>::max()),
        "prepare invalid field metadata offset");
    uint32_t invalidOffset = 123;
    Check(!rr::il2cpp::ResolveInstanceFieldOffset(invalidOffsetEntry, "_game", &invalidOffset) &&
        invalidOffset == 0, "reject out-of-range metadata field offset and clear output");
    lookupEntry(nullptr);
    rr::il2cpp::UpdateGamePointersOnMainThread();
    Check(!rr::g_status.unityEntry && !rr::g_status.hasLocalPlayer && !rr::g_status.battleCharacter,
        "clear dependent pointers when UnityEntry disappears");
    void* slot = reinterpret_cast<void*>(&Replacement);
    void* captured = nullptr;
    auto method = reinterpret_cast<const rr::il2cpp::MethodInfo*>(&slot);
    Check(rr::il2cpp::SetMethodPointer(method, reinterpret_cast<void*>(&Detour), &captured), "patch managed method");
    Check(slot == reinterpret_cast<void*>(&Detour) && captured == reinterpret_cast<void*>(&Replacement), "save original method");
    Check(rr::il2cpp::SetMethodPointer(method, reinterpret_cast<void*>(&Detour), &captured), "repeat method hook");
    Check(!rr::hooks::InstallPointerHook(&slot, reinterpret_cast<void*>(&Replacement), nullptr),
        "reject conflicting hooks on the same slot");
    rr::hooks::RemoveAllHooks();
    Check(slot == reinterpret_cast<void*>(&Replacement), "restore metadata on stop");
    TestInterfaceSlotBoundary();
    void* invalidResult = reinterpret_cast<void*>(1);
    Check(!rr::il2cpp::SafeReadPtr(nullptr, &invalidResult) && !invalidResult, "clear failed pointer read");
    int invalidValue = 123;
    Check(!rr::il2cpp::SafeRead<int>(nullptr, 0, &invalidValue) && invalidValue == 0,
        "clear failed primitive read");
    invalidValue = 123;
    Check(!rr::il2cpp::SafeRead<int>(reinterpret_cast<void*>(UINTPTR_MAX - 3), 16, &invalidValue) && invalidValue == 0,
        "reject pointer addition overflow and clear output");
    Check(!rr::il2cpp::SafeWrite<int>(reinterpret_cast<void*>(UINTPTR_MAX - 1), 0, 123),
        "reject write spanning address space boundary");

    std::vector<unsigned char> external(32, 0x90);
    const unsigned char first[] = {0x83,0xF9,0x00,0x74,0x11,0xB8,0x0B,0,0,0};
    std::memcpy(external.data(), first, sizeof(first)); external[21] = 0xC3;
    const unsigned char second[] = {0xB8,0x16,0,0,0,0xC3};
    std::memcpy(external.data()+22, second, sizeof(second));
    TestCode(external, 22, 11, "external short branch before hook");
    TestCode({0xB8,10,0,0,0,0x85,0xC9,0x74,3,0x83,0xC0,1,0x83,0xC0,2,0xC3},
        12, 13, "internal branch before hook");
    std::vector<unsigned char> nearBranch(48, 0x90);
    const unsigned char nearStart[] = {0x83,0xF9,0,0x0F,0x84,23,0,0,0,0xB8,11,0,0,0};
    std::memcpy(nearBranch.data(), nearStart, sizeof(nearStart)); nearBranch[20] = 0xC3;
    std::memcpy(nearBranch.data()+32, second, sizeof(second));
    TestCode(nearBranch,22,11,"near conditional branch before hook");
    std::vector<unsigned char> relative(80, 0x90);
    const unsigned char load[] = {0x8B,0x05,64,0,0,0};
    std::memcpy(relative.data(),load,sizeof(load)); relative[14] = 0xC3;
    int value = 37; std::memcpy(relative.data()+70,&value,sizeof(value));
    TestCode(relative,37,37,"RIP-relative load before hook");
    // The installed game's Update starts with a near branch at byte 13, so
    // the first whole-instruction patch spans 19 bytes rather than 14.
    std::vector<unsigned char> updateShape(64,0x90);
    const unsigned char updateStart[] = {0xB8,11,0,0,0,0x85,0xC9,0x90,0x90,0x90,0x90,0x90,0x90,
        0x0F,0x84,13,0,0,0};
    std::memcpy(updateShape.data(),updateStart,sizeof(updateStart));
    updateShape[20]=0xC3;
    std::memcpy(updateShape.data()+32,second,sizeof(second));
    TestCode(updateShape,22,11,"conditional branch spanning the patch boundary");
    {
        // Verify stack-live VEH fault guard recovery (nested & SafeRead in protected mode).
        rr::il2cpp::EnsureFaultGuard();
        Check(rr::il2cpp::g_guardInvokeFn.load() != nullptr, "publish stack-live fault guard dispatcher");
        const bool prevProtected = rr::g_cfg.protectedLaunch;
        rr::g_cfg.protectedLaunch = true;
        auto* noAccess = static_cast<unsigned char*>(VirtualAlloc(nullptr, 4096, MEM_RESERVE | MEM_COMMIT, PAGE_NOACCESS));
        Check(noAccess != nullptr, "allocate PAGE_NOACCESS probe page");
        int outVal = 99;
        Check(!rr::il2cpp::SafeRead<int>(noAccess, 0, &outVal) && outVal == 0,
              "protected SafeRead recovers cleanly via stack-live VEH");
        bool outerCompleted = false;
        bool innerFaulted = false;
        const bool outerOk = rr::il2cpp::RunGuarded([&]() {
            const bool innerOk = rr::il2cpp::RunGuarded([&]() {
                volatile int x = *reinterpret_cast<volatile int*>(noAccess);
                (void)x;
            });
            innerFaulted = !innerOk;
            outerCompleted = true;
        });
        Check(outerOk && innerFaulted && outerCompleted,
              "nested RunGuarded recovers inner access violation without corrupting outer stack frame");
        VirtualFree(noAccess, 0, MEM_RELEASE);
        rr::g_cfg.protectedLaunch = prevProtected;
        rr::il2cpp::ShutdownFaultGuard();
    }
    rr::il2cpp::DetachWorkerThread(); Check(detaches() == 1, "detach owned worker");
    rr::il2cpp::DetachWorkerThread(); Check(detaches() == 1, "repeated detach is safe");
    FreeLibrary(fixture);
    std::printf("PASS: %d runtime and hook checks\n", checks);
}
