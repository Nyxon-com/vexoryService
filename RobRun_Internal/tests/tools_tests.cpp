#include "tools.h"
#include "hook_engine.h"
#include "il2cpp.h"
#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace {
using rr::il2cpp::Il2CppClass;
using rr::il2cpp::MethodInfo;
using RevealModel = void* (*)(void*, void*, void*, const void*);
struct Method {
    void* pointer = nullptr;
    const MethodInfo* ptr() const { return reinterpret_cast<const MethodInfo*>(this); }
} revealMethod, dummyMethod, containsMethod, countMethod, clearMethod;
struct Object { Il2CppClass* klass = nullptr; void* monitor = nullptr; void* snapshot = nullptr; } dummyObject, revealContainerObj;
struct DictObj { unsigned char pad[0x20]{}; int32_t count = 3; } snapshotDict;
int extensionsClass = 0, modelsClass = 0, dummyClass = 0, wrongClass = 0, revealContainerClass = 0;
int normalResult = 0, revealToken = 0, inventoryToken = 0, idToken = 0;
int dialogToken = 0, currentInvToken = 0, battleModelToken = 0;
int checks = 0, originalCalls = 0, getterCalls = 0, containsCalls = 0, countCalls = 0, clearCalls = 0;
bool exposeMetadata = false, exposeGetter = true, throwGetter = false, unloadInGetter = false;
bool exposeRevealContainer = false;
void* containsVtableSlot = nullptr;
void* countVtableSlot = nullptr;
void* nativeResult = &normalResult;
void* dummyResult = &dummyObject;
void* seenModel = nullptr;
void* seenInventory = nullptr;
void* seenId = nullptr;
const void* seenMethod = nullptr;
constexpr DWORD kGetterException = 0xE0120033;
void Check(bool condition, const char* description) {
    ++checks;
    if (!condition) { std::fprintf(stderr, "FAIL: %s\n", description); std::exit(1); }
}
void* OriginalReveal(void* model, void* inventory, void* id, const void* method) {
    ++originalCalls;
    seenModel = model; seenInventory = inventory; seenId = id; seenMethod = method;
    return nativeResult;
}
void* NativeDummy(const void* method) {
    ++getterCalls;
    Check(method == dummyMethod.ptr(), "native singleton getter receives its own MethodInfo");
    if (throwGetter) RaiseException(kGetterException, 0, 0, nullptr);
    if (unloadInGetter) rr::g_unloadRequested.store(true);
    return dummyResult;
}
bool OriginalContainsKey(void*, int32_t, const void*) {
    ++containsCalls;
    return snapshotDict.count > 0;
}
int32_t OriginalRevealingCount(void*, const void*) {
    ++countCalls;
    return snapshotDict.count;
}
void OriginalClear(void*, const void*) {
    ++clearCalls;
    snapshotDict.count = 0;
}
} // namespace

namespace rr::il2cpp {
Il2CppClass* FindClass(const char* image, const char* ns, const char* name) {
    if (!exposeMetadata) return nullptr;
    if (std::strcmp(image, "Battle.dll") == 0 && std::strcmp(ns, "Game.Battle.Inventory.Reveal") == 0 &&
        std::strcmp(name, "InventoryRevealExtensions") == 0) return reinterpret_cast<Il2CppClass*>(&extensionsClass);
    if (std::strcmp(image, "Global.dll") == 0 && std::strcmp(ns, "Game.Global.Inventory.Reveal.Models") == 0) {
        if (std::strcmp(name, "InventoryRevealModels") == 0) return reinterpret_cast<Il2CppClass*>(&modelsClass);
        if (std::strcmp(name, "DummyRevealContainerModel") == 0) return reinterpret_cast<Il2CppClass*>(&dummyClass);
        if (exposeRevealContainer && std::strcmp(name, "RevealContainerModel") == 0)
            return reinterpret_cast<Il2CppClass*>(&revealContainerClass);
    }
    return nullptr;
}
const MethodInfo* FindMethod(Il2CppClass* klass, const char* name, int args) {
    if (klass == reinterpret_cast<Il2CppClass*>(&extensionsClass) && std::strcmp(name, "GetRevealModel") == 0 && args == 3)
        return revealMethod.ptr();
    if (exposeGetter && klass == reinterpret_cast<Il2CppClass*>(&modelsClass) && std::strcmp(name, "get_Dummy") == 0 && args == 0)
        return dummyMethod.ptr();
    if (exposeRevealContainer && klass == reinterpret_cast<Il2CppClass*>(&revealContainerClass)) {
        if (std::strcmp(name, "ContainsKey") == 0 && args == 1) return containsMethod.ptr();
        if (std::strcmp(name, "get_RevealingCount") == 0 && args == 0) return countMethod.ptr();
        if (std::strcmp(name, "Clear") == 0 && args == 0) return clearMethod.ptr();
    }
    return nullptr;
}
void* GetMethodPointer(const MethodInfo* method) { return method ? *reinterpret_cast<void* const*>(method) : nullptr; }
bool SetMethodPointer(const MethodInfo* method, void* replacement, void** original) {
    if (!exposeRevealContainer || !method || !replacement) return false;
    auto* m = const_cast<Method*>(reinterpret_cast<const Method*>(method));
    if (original && !*original) *original = m->pointer;
    m->pointer = replacement;
    return true;
}
bool PatchClassVirtualSlot(Il2CppClass* klass, const MethodInfo* method, void* replacement, void** original) {
    if (!exposeRevealContainer || klass != reinterpret_cast<Il2CppClass*>(&revealContainerClass)) return false;
    if (method == containsMethod.ptr() && containsVtableSlot)
        return rr::hooks::InstallPointerHook(&containsVtableSlot, replacement, original);
    if (method == countMethod.ptr() && countVtableSlot)
        return rr::hooks::InstallPointerHook(&countVtableSlot, replacement, original);
    return false;
}
bool ReadInstancePointer(void* object, const char* field, void** outValue) {
    if (!outValue) return false;
    *outValue = nullptr;
    if (!exposeRevealContainer) return false;
    if (object == &battleModelToken && std::strcmp(field, "<InventoryDialogModel>k__BackingField") == 0) {
        *outValue = &dialogToken; return true;
    }
    if (object == &dialogToken && std::strcmp(field, "<CurrentInventoryModel>k__BackingField") == 0) {
        *outValue = &currentInvToken; return true;
    }
    if (object == &currentInvToken && std::strcmp(field, "<RevealContainerModel>k__BackingField") == 0) {
        *outValue = &revealContainerObj; return true;
    }
    return false;
}
} // namespace rr::il2cpp

int main(int argc, char** argv) {
    using namespace rr;
    using namespace rr::tools;
    if (argc == 2 && std::strcmp(argv[1], "--vtable") == 0) {
        g_cfg.protectedLaunch = true;
        g_cfg.preferDataHooksOnly = true;
        g_cfg.allowInlineFallbacks = false;
        g_cfg.instantLootReveal = true;
        il2cpp::g_api.initialized = true;
        g_status.battleModel = &battleModelToken;
        exposeMetadata = true;
        exposeRevealContainer = true;
        revealContainerObj.klass = reinterpret_cast<Il2CppClass*>(&revealContainerClass);
        revealContainerObj.snapshot = &snapshotDict;
        snapshotDict.count = 4;
        containsMethod.pointer = reinterpret_cast<void*>(&OriginalContainsKey);
        countMethod.pointer = reinterpret_cast<void*>(&OriginalRevealingCount);
        clearMethod.pointer = reinterpret_cast<void*>(&OriginalClear);
        containsVtableSlot = reinterpret_cast<void*>(&OriginalContainsKey);
        countVtableSlot = reinterpret_cast<void*>(&OriginalRevealingCount);
        Check(Initialize() && GetDiagnostics().hooked && GetDiagnostics().state == State::Ready,
            "connect RevealContainerModel via data vtable with inline fallbacks disabled");
        using ContainsFn = bool (*)(void*, int32_t, const void*);
        using CountFn = int32_t (*)(void*, const void*);
        Check(!reinterpret_cast<ContainsFn>(containsVtableSlot)(&revealContainerObj, 0, containsMethod.ptr()),
            "instant container reveal returns false from ContainsKey so slots display immediately");
        Check(reinterpret_cast<CountFn>(countVtableSlot)(&revealContainerObj, countMethod.ptr()) == 0,
            "instant container reveal reports zero pending revealing slots");
        Check(GetDiagnostics().callbacks == 1 && GetDiagnostics().revealed == 1 &&
              GetDiagnostics().state == State::Active,
            "vtable reveal updates diagnostics without inflating count for same container");
        Check(!reinterpret_cast<ContainsFn>(containsVtableSlot)(&revealContainerObj, 1, containsMethod.ptr()) &&
              GetDiagnostics().revealed == 1,
            "multiple slots in the same container count as one container reveal");
        OnMainThreadTick();
        Check(clearCalls == 1 && snapshotDict.count == 0,
            "main-thread tick clears active RevealContainerModel snapshot cleanly");
        g_cfg.instantLootReveal = false;
        snapshotDict.count = 2;
        Check(reinterpret_cast<ContainsFn>(containsVtableSlot)(&revealContainerObj, 0, containsMethod.ptr()) &&
              reinterpret_cast<CountFn>(countVtableSlot)(&revealContainerObj, countMethod.ptr()) == 2,
            "disabling instant container reveal restores native reveal behavior");
        hooks::RemoveAllHooks();
        Check(containsVtableSlot == reinterpret_cast<void*>(&OriginalContainsKey) &&
              countVtableSlot == reinterpret_cast<void*>(&OriginalRevealingCount),
            "hook removal restores RevealContainerModel vtable slots");
        std::printf("PASS: %d tools vtable checks\n", checks);
        return 0;
    }
    g_cfg.instantLootReveal = true;
    g_cfg.allowInlineFallbacks = true;
    Check(!Initialize() && GetDiagnostics().state == State::WaitingRuntime,
        "runtime not initialized stays waiting without guessing an RVA");
    il2cpp::g_api.initialized = true;
    Check(!Initialize() && GetDiagnostics().state == State::Unsupported,
        "missing inventory metadata leaves the native opening path unchanged");
    exposeMetadata = true;
    dummyMethod.pointer = reinterpret_cast<void*>(&NativeDummy);
    exposeGetter = false;
    Check(!Initialize(), "missing native singleton getter does not install a partial replacement");
    exposeGetter = true;
    g_cfg.allowInlineFallbacks = false;
    Check(!Initialize(), "respect disabled native detours rather than claim a metadata-only hook works");
    g_cfg.allowInlineFallbacks = true;

    void* code = VirtualAlloc(nullptr, 64, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
    Check(code != nullptr, "allocate isolated native opening entry");
    std::array<unsigned char, 64> thunk{}; thunk.fill(0x90);
    thunk[0] = 0x48; thunk[1] = 0xB8;
    const uintptr_t original = reinterpret_cast<uintptr_t>(&OriginalReveal);
    std::memcpy(thunk.data() + 2, &original, sizeof(original));
    thunk[10] = 0xFF; thunk[11] = 0xE0;
    std::memcpy(code, thunk.data(), thunk.size());
    FlushInstructionCache(GetCurrentProcess(), code, thunk.size());
    revealMethod.pointer = code;
    auto open = reinterpret_cast<RevealModel>(code);
    Check(Initialize() && GetDiagnostics().hooked && GetDiagnostics().state == State::Ready,
        "install actual compiled opening hook with runtime-resolved methods");
    Check(Initialize(), "repeated initialization keeps the original trampoline intact");
    dummyObject.klass = reinterpret_cast<Il2CppClass*>(&dummyClass);
    auto invoke = [&]() { return open(&revealToken, &inventoryToken, &idToken, revealMethod.ptr()); };
    Check(invoke() == &dummyObject && originalCalls == 1 && getterCalls == 1,
        "one opening selects the native fully visible model after exactly one original call");
    Check(seenModel == &revealToken && seenInventory == &inventoryToken && seenId == &idToken &&
        seenMethod == revealMethod.ptr(), "forward every original model, inventory, id, and MethodInfo argument unchanged");
    Check(GetDiagnostics().callbacks == 1 && GetDiagnostics().revealed == 1 &&
        GetDiagnostics().state == State::Active, "diagnostics count real compiled callbacks and redirected inventory openings");

    g_cfg.instantLootReveal = false;
    const int gettersBeforeDisabled = getterCalls;
    Check(invoke() == &normalResult && getterCalls == gettersBeforeDisabled &&
        GetDiagnostics().state == State::Disabled, "turning off restores the next opening without touching the singleton");
    g_cfg.instantLootReveal = true;
    Check(invoke() == &dummyObject, "turning on again reveals the next inventory immediately");
    const auto successful = GetDiagnostics().revealed;
    nativeResult = &dummyObject;
    Check(invoke() == &dummyObject && GetDiagnostics().revealed == successful,
        "already-visible native inventory retains its singleton without inflating reveal count");
    nativeResult = nullptr;
    const int gettersBeforeNull = getterCalls;
    Check(invoke() == nullptr && getterCalls == gettersBeforeNull && GetDiagnostics().state == State::InvalidData,
        "preserve a null native result without manufacturing an inventory model");
    nativeResult = &normalResult;
    dummyResult = nullptr;
    Check(invoke() == &normalResult && GetDiagnostics().state == State::InvalidData,
        "null singleton getter result safely preserves original inventory model");
    dummyResult = reinterpret_cast<void*>(uintptr_t{1});
    Check(invoke() == &normalResult, "invalid singleton pointer is rejected before use");
    dummyResult = &dummyObject;
    dummyObject.klass = reinterpret_cast<Il2CppClass*>(&wrongClass);
    Check(invoke() == &normalResult, "unrelated runtime class cannot stand in for the reveal singleton");
    dummyObject.klass = reinterpret_cast<Il2CppClass*>(&dummyClass);
    throwGetter = true;
    Check(invoke() == &normalResult, "native singleton getter failure safely preserves original result");
    throwGetter = false;
    Check(GetDiagnostics().failures == 5, "diagnostics report actual null, invalid-class, pointer, and getter failures");
    const auto failedRevealCount = GetDiagnostics().revealed;
    unloadInGetter = true;
    Check(invoke() == &normalResult && GetDiagnostics().revealed == failedRevealCount,
        "unload racing singleton resolution cannot redirect another inventory");
    unloadInGetter = false;
    g_unloadRequested.store(false);
    Check(invoke() == &dummyObject, "valid later opening recovers after temporary singleton failure");
    g_unloadRequested.store(true);
    const int gettersBeforeUnload = getterCalls;
    Check(invoke() == &normalResult && getterCalls == gettersBeforeUnload,
        "unload request follows original opening path and does not call the getter");
    g_unloadRequested.store(false);
    ShutdownOnMainThread();
    Check(invoke() == &normalResult && GetDiagnostics().state == State::Disabled,
        "shutdown disables substitution while retaining original callback until shared teardown");
    Check(!Initialize(), "shutdown cannot re-arm the native hook during teardown");
    hooks::RemoveAllHooks();
    Check(invoke() == &normalResult, "shared hook removal restores native opening entry");
    VirtualFree(code, 0, MEM_RELEASE);
    std::printf("PASS: %d native inventory opening checks (%d original calls)\n", checks, originalCalls);
}
