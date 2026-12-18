#include "eac_guard.h"
#include "config.h"
#include "il2cpp.h"
#include "offsets.h"
#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace {

using fnSecUpdate = void (*)(void*, const void*);
using fnEosInit = void* (*)(void*, void*, void*, const void*);

struct MethodSlot {
    void* pointer = nullptr;
    const rr::il2cpp::MethodInfo* ptr() const {
        return reinterpret_cast<const rr::il2cpp::MethodInfo*>(this);
    }
};

struct ClassDesc {
    const char* name = nullptr;
};

template <size_t Size = 0x100>
struct FakeObject {
    alignas(16) std::array<unsigned char, Size> bytes{};
    explicit FakeObject(ClassDesc* cls) { SetPtr(0, cls); }
    void* ptr() { return bytes.data(); }
    void SetPtr(size_t offset, void* v) { std::memcpy(bytes.data() + offset, &v, sizeof(v)); }
    void SetByte(size_t offset, uint8_t v) { bytes[offset] = v; }
    uint8_t GetByte(size_t offset) const { return bytes[offset]; }
};

ClassDesc clsEosInit{"EosInitializer"};
ClassDesc clsIEosInit{"IEosInitializer"};
ClassDesc clsIUpdater{"IUpdater"};
ClassDesc clsSecUpdater{"SecurityViolationCheckUpdater"};
ClassDesc clsOptions{"Options"};
ClassDesc clsEosOptions{"EosOptions"};
ClassDesc clsEosGlobalModel{"EosGlobalModel"};
ClassDesc clsUnityEntry{"UnityEntry"};
ClassDesc clsViewContainer{"ViewContainer"};
ClassDesc clsGame{"Game"};
ClassDesc clsBuiltInModel{"BuiltInModel"};

MethodSlot mEosInit{};
MethodSlot mSecUpdate{};
void* secInterfaceSlot = nullptr;
void* eosInterfaceSlot = nullptr;

int checks = 0;
int eosInitCalls = 0;
int securityUpdateCalls = 0;
int secSlotPatchCalls = 0;

void Check(bool ok, const char* label) {
    ++checks;
    if (!ok) {
        std::fprintf(stderr, "FAIL: %s\n", label);
        std::exit(1);
    }
}

void* OriginalEosInit(void*, void*, void*, const void*) {
    ++eosInitCalls;
    return reinterpret_cast<void*>(0x1234);
}

void OriginalSecurityUpdate(void*, const void*) {
    ++securityUpdateCalls;
}

const char* TestClassGetName(rr::il2cpp::Il2CppClass* klass) {
    if (!klass) return nullptr;
    return reinterpret_cast<const ClassDesc*>(klass)->name;
}

rr::il2cpp::FieldInfo* TestGetFieldFromName(rr::il2cpp::Il2CppClass*, const char*) {
    return nullptr; // Allows fallback offsets from offsets.h when runtime field descriptors are absent.
}

} // namespace

namespace rr::il2cpp {

Il2CppClass* FindClass(const char* imageName, const char* ns, const char* className) {
    if (!imageName || !ns || !className) return nullptr;
    if (std::strcmp(imageName, "Game.dll") == 0) {
        if (std::strcmp(ns, "Game.Start") == 0) {
            if (std::strcmp(className, "EosInitializer") == 0)
                return reinterpret_cast<Il2CppClass*>(&clsEosInit);
            if (std::strcmp(className, "IEosInitializer") == 0)
                return reinterpret_cast<Il2CppClass*>(&clsIEosInit);
        }
        if (std::strcmp(ns, "Game.Network") == 0 &&
            std::strcmp(className, "SecurityViolationCheckUpdater") == 0) {
            return reinterpret_cast<Il2CppClass*>(&clsSecUpdater);
        }
    }
    return nullptr;
}

Il2CppClass* FindClassAnyImage(const char* ns, const char* className) {
    if (ns && className && std::strcmp(ns, "Core.Updater") == 0 && std::strcmp(className, "IUpdater") == 0)
        return reinterpret_cast<Il2CppClass*>(&clsIUpdater);
    return nullptr;
}

const MethodInfo* FindMethod(Il2CppClass* klass, const char* name, int argCount) {
    if (klass == reinterpret_cast<Il2CppClass*>(&clsEosInit) &&
        name && std::strcmp(name, "Initialize") == 0 && argCount == 2) {
        return mEosInit.ptr();
    }
    if (klass == reinterpret_cast<Il2CppClass*>(&clsSecUpdater) &&
        name && std::strcmp(name, "Update") == 0 && argCount == 0) {
        return mSecUpdate.ptr();
    }
    return nullptr;
}

void* GetMethodPointer(const MethodInfo* method) {
    if (!method) return nullptr;
    return reinterpret_cast<const MethodSlot*>(method)->pointer;
}

bool SetMethodPointer(const MethodInfo* method, void* newPtr, void** outOrigPtr) {
    if (!method || !newPtr) return false;
    auto* slot = const_cast<MethodSlot*>(reinterpret_cast<const MethodSlot*>(method));
    if (outOrigPtr && !*outOrigPtr) *outOrigPtr = slot->pointer;
    slot->pointer = newPtr;
    return true;
}

bool PatchClassInterfaceSlot(
    Il2CppClass* implClass,
    Il2CppClass* ifaceClass,
    uint32_t slotIndex,
    void* newPtr,
    void** outOrigPtr,
    const MethodInfo* expectedMethod)
{
    if (!implClass || !ifaceClass || !newPtr || slotIndex != 0) return false;
    if (implClass == reinterpret_cast<Il2CppClass*>(&clsSecUpdater) &&
        ifaceClass == reinterpret_cast<Il2CppClass*>(&clsIUpdater)) {
        ++secSlotPatchCalls;
        if (expectedMethod != mSecUpdate.ptr()) return false;
        if (outOrigPtr && !*outOrigPtr) *outOrigPtr = secInterfaceSlot;
        secInterfaceSlot = newPtr;
        return true;
    }
    if (implClass == reinterpret_cast<Il2CppClass*>(&clsEosInit) &&
        ifaceClass == reinterpret_cast<Il2CppClass*>(&clsIEosInit)) {
        if (expectedMethod != mEosInit.ptr()) return false;
        if (outOrigPtr && !*outOrigPtr) *outOrigPtr = eosInterfaceSlot;
        eosInterfaceSlot = newPtr;
        return true;
    }
    return false;
}

bool ResolveInstanceFieldOffset(void* object, const char* fieldName, uint32_t* outOffset) {
    if (!object || !fieldName || !outOffset) return false;
    const char* clsName = TestClassGetName(*reinterpret_cast<Il2CppClass* const*>(object));
    if (!clsName) return false;
    struct FieldEntry { const char* cls; const char* field; uint32_t offset; };
    static constexpr FieldEntry kFields[] = {
        {"Options", "EosOptions", offsets::field::Options_EosOptions},
        {"EosOptions", "HasAntiCheat", offsets::field::EosOptions_HasAntiCheat},
        {"EosInitializer", "_model", offsets::field::EosInitializer_Model},
        {"EosGlobalModel", "HasAntiCheat", offsets::field::EosGlobalModel_HasAntiCheat},
        {"UnityEntry", "_viewContainer", offsets::field::UnityEntry_ViewContainer},
        {"UnityEntry", "_game", offsets::field::UnityEntry_Game},
        {"ViewContainer", "<Options>k__BackingField", offsets::field::ViewContainer_Options},
        {"Game", "<BuiltInModel>k__BackingField", offsets::field::Game_BuiltInModel},
        {"BuiltInModel", "EosGlobalModel", offsets::field::BuiltInModel_EosGlobalModel},
    };
    for (const auto& entry : kFields) {
        if (std::strcmp(clsName, entry.cls) == 0 && std::strcmp(fieldName, entry.field) == 0) {
            *outOffset = entry.offset;
            return true;
        }
    }
    return false;
}

} // namespace rr::il2cpp

int main() {
    using namespace rr;

    const Config defaults{};
    Check(!defaults.guardSecurityViolation,
        "default config disables guardSecurityViolation so SecurityViolationError surfaces instead of reloading");
    Check(defaults.guardEosAntiCheatStartup && defaults.guardIntegrityCallbacks,
        "default config keeps EOS startup and integrity guards active");

    g_cfg = Config{};
    g_status.eacGuardHooksActive = false;
    g_status.eosStartupPatched = false;
    g_status.eosStartupInitCount = 0;

    il2cpp::g_api.base = 0x1000;
    il2cpp::g_api.class_get_name = &TestClassGetName;
    il2cpp::g_api.class_get_field_from_name = &TestGetFieldFromName;

    mEosInit.pointer = reinterpret_cast<void*>(&OriginalEosInit);
    eosInterfaceSlot = reinterpret_cast<void*>(&OriginalEosInit);
    mSecUpdate.pointer = reinterpret_cast<void*>(&OriginalSecurityUpdate);
    secInterfaceSlot = reinterpret_cast<void*>(&OriginalSecurityUpdate);

    Check(eac_guard::Initialize(), "eac_guard::Initialize succeeds when EosInitializer metadata resolves");
    Check(secSlotPatchCalls == 0,
        "SecurityViolationCheckUpdater IUpdater slot is never patched when guardSecurityViolation is false");
    Check(mSecUpdate.pointer == reinterpret_cast<void*>(&OriginalSecurityUpdate) &&
        secInterfaceSlot == reinterpret_cast<void*>(&OriginalSecurityUpdate),
        "SecurityViolationCheckUpdater::Update pointer and interface slot stay unchanged by default");

    reinterpret_cast<fnSecUpdate>(mSecUpdate.pointer)(nullptr, mSecUpdate.ptr());
    reinterpret_cast<fnSecUpdate>(secInterfaceSlot)(nullptr, mSecUpdate.ptr());
    Check(securityUpdateCalls == 2,
        "SecurityViolationCheckUpdater::Update runs natively through both method and interface slots");

    // Verify EosInitializer still clears HasAntiCheat on direct launch.
    FakeObject eosOpts(&clsEosOptions);
    eosOpts.SetByte(offsets::field::EosOptions_HasAntiCheat, 1);
    FakeObject opts(&clsOptions);
    opts.SetPtr(offsets::field::Options_EosOptions, eosOpts.ptr());
    FakeObject eosModel(&clsEosGlobalModel);
    eosModel.SetByte(offsets::field::EosGlobalModel_HasAntiCheat, 1);
    FakeObject eosInitializer(&clsEosInit);
    eosInitializer.SetPtr(offsets::field::EosInitializer_Model, eosModel.ptr());

    void* initRes = reinterpret_cast<fnEosInit>(mEosInit.pointer)(
        eosInitializer.ptr(), opts.ptr(), nullptr, mEosInit.ptr());
    Check(initRes == reinterpret_cast<void*>(0x1234) && eosInitCalls == 1,
        "EosInitializer detour delegates cleanly to original Initialize");
    Check(eosOpts.GetByte(offsets::field::EosOptions_HasAntiCheat) == 0 &&
        eosModel.GetByte(offsets::field::EosGlobalModel_HasAntiCheat) == 0 &&
        g_status.eosStartupPatched,
        "EosInitializer detour still clears HasAntiCheat flags");

    // Verify MaintainStartupGuard works independently against UnityEntry model chain.
    eosOpts.SetByte(offsets::field::EosOptions_HasAntiCheat, 1);
    eosModel.SetByte(offsets::field::EosGlobalModel_HasAntiCheat, 1);
    FakeObject viewContainer(&clsViewContainer);
    viewContainer.SetPtr(offsets::field::ViewContainer_Options, opts.ptr());
    FakeObject builtInModel(&clsBuiltInModel);
    builtInModel.SetPtr(offsets::field::BuiltInModel_EosGlobalModel, eosModel.ptr());
    FakeObject game(&clsGame);
    game.SetPtr(offsets::field::Game_BuiltInModel, builtInModel.ptr());
    FakeObject unityEntry(&clsUnityEntry);
    unityEntry.SetPtr(offsets::field::UnityEntry_ViewContainer, viewContainer.ptr());
    unityEntry.SetPtr(offsets::field::UnityEntry_Game, game.ptr());

    eac_guard::MaintainStartupGuard(unityEntry.ptr());
    Check(eosOpts.GetByte(offsets::field::EosOptions_HasAntiCheat) == 0 &&
        eosModel.GetByte(offsets::field::EosGlobalModel_HasAntiCheat) == 0,
        "MaintainStartupGuard clears restored HasAntiCheat flags");

    // Opting in via g_cfg.guardSecurityViolation installs the guard on SecurityViolationCheckUpdater.
    g_cfg.guardSecurityViolation = true;
    Check(eac_guard::Initialize(), "opt-in guardSecurityViolation installs SecurityViolationCheckUpdater hook");
    Check(secSlotPatchCalls == 1 &&
        mSecUpdate.pointer != reinterpret_cast<void*>(&OriginalSecurityUpdate) &&
        secInterfaceSlot != reinterpret_cast<void*>(&OriginalSecurityUpdate),
        "opt-in guard patches both SecurityViolationCheckUpdater::Update and IUpdater slot");
    reinterpret_cast<fnSecUpdate>(secInterfaceSlot)(nullptr, mSecUpdate.ptr());
    Check(securityUpdateCalls == 2,
        "when guardSecurityViolation is explicitly enabled, Update is suppressed");

    g_cfg.guardSecurityViolation = false;
    reinterpret_cast<fnSecUpdate>(secInterfaceSlot)(nullptr, mSecUpdate.ptr());
    Check(securityUpdateCalls == 3,
        "disabling guardSecurityViolation at runtime restores forwarding to OriginalSecurityUpdate");

    std::printf("PASS: %d eac_guard checks\n", checks);
    return 0;
}
