#include "eac_guard.h"
#include "config.h"
#include "offsets.h"
#include "il2cpp.h"
#include "hook_engine.h"
#include "diagnostics.h"
#include <windows.h>
#include <atomic>
#include <cstring>

namespace rr::eac_guard {

namespace {

using fnIntegrityCb = void (*)(void*, void*, const void*);
using fnEosEntryPoint = void (*)(void*, const void*);
using fnSendViolation = void (*)(void*, int32_t, const void*);
using fnUpdaterUpdate = void (*)(void*, const void*);
using fnReporterReport = void (*)(void*, void*, const void*);
using fnEosInitializerInit = void* (*)(void*, void*, void*, const void*);

fnIntegrityCb oIntegrityCb = nullptr;
fnEosEntryPoint oEosEntryPoint = nullptr;
fnSendViolation oSendViolation = nullptr;
fnUpdaterUpdate oSecurityCheckUpdate = nullptr;
fnReporterReport oPlayerInfoReport = nullptr;
fnEosInitializerInit oEosInitializerInit = nullptr;

bool HasClassName(void* object, const char* expectedClass) {
    if (!object || !expectedClass) return false;
    il2cpp::Il2CppClass* klass = nullptr;
    if (!il2cpp::SafeReadPtr(object, reinterpret_cast<void**>(&klass)) || !klass) return false;
    if (!il2cpp::g_api.class_get_name) return false;
    __try {
        const char* name = il2cpp::g_api.class_get_name(klass);
        return name && std::strcmp(name, expectedClass) == 0;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

bool ReadValidatedObjectPtr(
    void* object,
    const char* expectedClass,
    const char* fieldName,
    uint32_t fallbackOffset,
    void** outPtr) {
    if (outPtr) *outPtr = nullptr;
    if (!object || !outPtr || !HasClassName(object, expectedClass)) return false;

    uint32_t offset = 0;
    if (!il2cpp::ResolveInstanceFieldOffset(object, fieldName, &offset)) {
        if (il2cpp::g_api.class_get_field_from_name != nullptr) return false;
        offset = fallbackOffset;
    }
    void* value = nullptr;
    if (!il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(object) + offset, &value) || !value) {
        return false;
    }
    *outPtr = value;
    return true;
}

bool ClearFlagByte(void* object, const char* expectedClass, const char* fieldName, uint32_t fallbackOffset) {
    if (!HasClassName(object, expectedClass)) return false;

    uint32_t offset = 0;
    if (!il2cpp::ResolveInstanceFieldOffset(object, fieldName, &offset)) {
        if (il2cpp::g_api.class_get_field_from_name != nullptr) return false;
        offset = fallbackOffset;
    }

    uint8_t cur = 0;
    if (il2cpp::SafeRead<uint8_t>(object, offset, &cur) && cur != 0) {
        if (il2cpp::SafeWrite<uint8_t>(object, offset, static_cast<uint8_t>(0))) {
            g_status.eosStartupPatched = true;
            return true;
        }
    }
    return false;
}

bool ClearEosOptionsAntiCheat(void* options) {
    void* eosOpts = nullptr;
    if (!ReadValidatedObjectPtr(options, "Options", "EosOptions", offsets::field::Options_EosOptions, &eosOpts))
        return false;
    return ClearFlagByte(eosOpts, "EosOptions", "HasAntiCheat", offsets::field::EosOptions_HasAntiCheat);
}

bool ClearEosGlobalModelAntiCheat(void* eosGlobalModel) {
    return ClearFlagByte(eosGlobalModel, "EosGlobalModel", "HasAntiCheat", offsets::field::EosGlobalModel_HasAntiCheat);
}

void* Hook_EosInitializerInitialize(void* thisPtr, void* options, void* eosConfig, const void* method) {
    if (g_cfg.guardEosAntiCheatStartup) {
        const bool optCleared = ClearEosOptionsAntiCheat(options);
        void* eosModel = nullptr;
        bool modelCleared = false;
        if (ReadValidatedObjectPtr(thisPtr, "EosInitializer", "_model", offsets::field::EosInitializer_Model, &eosModel)) {
            modelCleared = ClearEosGlobalModelAntiCheat(eosModel);
        }
        if (g_status.unityEntry) {
            MaintainStartupGuard(g_status.unityEntry);
        }
        if (optCleared || modelCleared) {
            static std::atomic<bool> loggedClear{false};
            if (!loggedClear.exchange(true))
                diagnostics::Log("EOS startup guard cleared HasAntiCheat before initialization");
        }
        g_status.eosStartupInitCount++;
    }
    return oEosInitializerInit ? oEosInitializerInit(thisPtr, options, eosConfig, method) : nullptr;
}

void Hook_OnIntegrityViolated(void* thisPtr, void* callbackInfo, const void* method) {
    if (g_cfg.guardIntegrityCallbacks) {
        g_status.integrityBlockedCount++;
        return;
    }
    if (oIntegrityCb) oIntegrityCb(thisPtr, callbackInfo, method);
}

void Hook_OnEosIntegrityEntryPoint(void* callbackInfoInternal, const void* method) {
    if (g_cfg.guardIntegrityCallbacks) {
        g_status.integrityBlockedCount++;
        return;
    }
    if (oEosEntryPoint) oEosEntryPoint(callbackInfoInternal, method);
}

void Hook_SendViolationType(void* thisPtr, int32_t violationType, const void* method) {
    if (g_cfg.guardIntegrityCallbacks) {
        g_status.integrityBlockedCount++;
        return;
    }
    if (oSendViolation) oSendViolation(thisPtr, violationType, method);
}

void Hook_SecurityViolationCheckUpdate(void* thisPtr, const void* method) {
    if (g_cfg.guardSecurityViolation) {
        return;
    }
    if (oSecurityCheckUpdate) oSecurityCheckUpdate(thisPtr, method);
}

void Hook_PlayerInfoReport(void* thisPtr, void* stringBuilder, const void* method) {
    if (g_cfg.sanitizePlayerReport) {
        return;
    }
    if (oPlayerInfoReport) oPlayerInfoReport(thisPtr, stringBuilder, method);
}

} // namespace

void MaintainStartupGuard(void* unityEntry) {
    if (!g_cfg.guardEosAntiCheatStartup || !unityEntry) return;

    void* viewContainer = nullptr;
    if (ReadValidatedObjectPtr(unityEntry, "UnityEntry", "_viewContainer", offsets::field::UnityEntry_ViewContainer, &viewContainer)) {
        void* options = nullptr;
        if (ReadValidatedObjectPtr(viewContainer, "ViewContainer", "<Options>k__BackingField", offsets::field::ViewContainer_Options, &options)) {
            ClearEosOptionsAntiCheat(options);
        }
    }

    void* game = nullptr;
    if (ReadValidatedObjectPtr(unityEntry, "UnityEntry", "_game", offsets::field::UnityEntry_Game, &game)) {
        void* builtInModel = nullptr;
        if (ReadValidatedObjectPtr(game, "Game", "<BuiltInModel>k__BackingField", offsets::field::Game_BuiltInModel, &builtInModel)) {
            void* eosGlobalModel = nullptr;
            if (ReadValidatedObjectPtr(builtInModel, "BuiltInModel", "EosGlobalModel", offsets::field::BuiltInModel_EosGlobalModel, &eosGlobalModel)) {
                ClearEosGlobalModelAntiCheat(eosGlobalModel);
            }
        }
    }
}

void EnsureEosPInvokeGuard() {
    // Clearing HasAntiCheat in Options/EosGlobalModel keeps EosInitializer from invoking
    // EOS AntiCheatClient native bindings, leaving lazy P/Invoke cache slots untouched.
}

bool Initialize() {
    uintptr_t gaBase = il2cpp::g_api.base;
    if (!gaBase) return false;

    bool anyOk = (oEosInitializerInit != nullptr);

    const auto installMethodHook = [&](const il2cpp::MethodInfo* method, void* detour, void** origOut) {
        if (!method) return false;
        if (*origOut) return true;
        if (il2cpp::SetMethodPointer(method, detour, origOut)) {
            anyOk = true;
            return true;
        }
        return false;
    };

    auto* iEosInitCls = il2cpp::FindClass("Game.dll", "Game.Start", "IEosInitializer");
    auto* eosInitCls = il2cpp::FindClass("Game.dll", "Game.Start", "EosInitializer");
    const il2cpp::MethodInfo* mEosInit = nullptr;
    if (eosInitCls) {
        mEosInit = il2cpp::FindMethod(eosInitCls, "Initialize", 2);
        installMethodHook(mEosInit, reinterpret_cast<void*>(&Hook_EosInitializerInitialize), reinterpret_cast<void**>(&oEosInitializerInit));
        if (iEosInitCls && mEosInit && il2cpp::PatchClassInterfaceSlot(
                eosInitCls,
                iEosInitCls,
                0,
                reinterpret_cast<void*>(&Hook_EosInitializerInitialize),
                reinterpret_cast<void**>(&oEosInitializerInit),
                mEosInit)) {
            anyOk = true;
        }
    }

    auto* iUpdaterCls = il2cpp::FindClassAnyImage("Core.Updater", "IUpdater");
    auto* secCls = il2cpp::FindClass("Game.dll", "Game.Network", "SecurityViolationCheckUpdater");
    if (g_cfg.guardSecurityViolation && secCls) {
        const il2cpp::MethodInfo* mSec = il2cpp::FindMethod(secCls, "Update", 0);
        installMethodHook(mSec, reinterpret_cast<void*>(&Hook_SecurityViolationCheckUpdate), reinterpret_cast<void**>(&oSecurityCheckUpdate));
        if (iUpdaterCls && mSec && il2cpp::PatchClassInterfaceSlot(
                secCls,
                iUpdaterCls,
                0,
                reinterpret_cast<void*>(&Hook_SecurityViolationCheckUpdate),
                reinterpret_cast<void**>(&oSecurityCheckUpdate),
                mSec)) {
            anyOk = true;
        }
    }

    auto* repCls = il2cpp::FindClass("Game.dll", "Game.ClientBuildInspector", "PlayerInfoReporter");
    const il2cpp::MethodInfo* mRep = nullptr;
    if (repCls) {
        mRep = il2cpp::FindMethod(repCls, "Report", 1);
        installMethodHook(mRep, reinterpret_cast<void*>(&Hook_PlayerInfoReport), reinterpret_cast<void**>(&oPlayerInfoReport));
        auto* iRepCls = il2cpp::FindClass("Game.dll", "Game.ClientBuildInspector", "IClientBuildInspectorReporter");
        if (iRepCls && mRep && il2cpp::PatchClassInterfaceSlot(
                repCls,
                iRepCls,
                1,
                reinterpret_cast<void*>(&Hook_PlayerInfoReport),
                reinterpret_cast<void**>(&oPlayerInfoReport),
                mRep)) {
            anyOk = true;
        }
    }

    auto* procCls = il2cpp::FindClass("Game.dll", "Game.Start", "StartGameProcessor");
    const il2cpp::MethodInfo* mSend = nullptr;
    const il2cpp::MethodInfo* mCb = nullptr;
    if (procCls) {
        mSend = il2cpp::FindMethod(procCls, "SendViolationType", 1);
        mCb = il2cpp::FindMethod(procCls, "<Process>b__14_0", 1);
        installMethodHook(mSend, reinterpret_cast<void*>(&Hook_SendViolationType), reinterpret_cast<void**>(&oSendViolation));
        installMethodHook(mCb, reinterpret_cast<void*>(&Hook_OnIntegrityViolated), reinterpret_cast<void**>(&oIntegrityCb));
    }

    auto* entryCls = il2cpp::FindClass(
        "EpicOnlineServices.SDK.dll",
        "Epic.OnlineServices.AntiCheatClient",
        "OnClientIntegrityViolatedCallbackInternalImplementation");
    const il2cpp::MethodInfo* mEntry = nullptr;
    if (entryCls) {
        mEntry = il2cpp::FindMethod(entryCls, "EntryPoint", 1);
        installMethodHook(mEntry, reinterpret_cast<void*>(&Hook_OnEosIntegrityEntryPoint), reinterpret_cast<void**>(&oEosEntryPoint));
    }

    EnsureEosPInvokeGuard();

    if (g_cfg.allowInlineFallbacks && !g_cfg.preferDataHooksOnly) {
        const auto resolveTarget = [&](const il2cpp::MethodInfo* method, uintptr_t fallbackRva) -> uintptr_t {
            if (void* p = il2cpp::GetMethodPointer(method)) return reinterpret_cast<uintptr_t>(p);
            return gaBase + fallbackRva;
        };
        if (!oEosInitializerInit) {
            hooks::InstallInlineHook(
                resolveTarget(mEosInit, offsets::rva::EosInitializer_Initialize),
                reinterpret_cast<void*>(&Hook_EosInitializerInitialize),
                reinterpret_cast<void**>(&oEosInitializerInit));
        }
        if (!oIntegrityCb) {
            hooks::InstallInlineHook(
                resolveTarget(mCb, offsets::rva::StartGameProcessor_IntegrityCallback),
                reinterpret_cast<void*>(&Hook_OnIntegrityViolated),
                reinterpret_cast<void**>(&oIntegrityCb));
        }
        if (!oSendViolation) {
            hooks::InstallInlineHook(
                resolveTarget(mSend, offsets::rva::StartGameProcessor_SendViolationType),
                reinterpret_cast<void*>(&Hook_SendViolationType),
                reinterpret_cast<void**>(&oSendViolation));
        }
        if (!oEosEntryPoint) {
            hooks::InstallInlineHook(
                resolveTarget(mEntry, offsets::rva::EOS_OnClientIntegrityViolated_EntryPoint),
                reinterpret_cast<void*>(&Hook_OnEosIntegrityEntryPoint),
                reinterpret_cast<void**>(&oEosEntryPoint));
        }
    }

    if (g_cfg.guardEosAntiCheatStartup && g_status.unityEntry) {
        MaintainStartupGuard(g_status.unityEntry);
    }

    g_status.eacGuardHooksActive = anyOk || g_status.eosIatGuardActive || (oEosInitializerInit != nullptr) || (oIntegrityCb != nullptr) || (oSendViolation != nullptr);
    if (g_status.eacGuardHooksActive) {
        static std::atomic<bool> loggedInit{false};
        if (!loggedInit.exchange(true))
            diagnostics::Log(
                g_cfg.guardSecurityViolation
                    ? "Startup guard initialized (EOS startup + integrity + security updaters)"
                    : "Startup guard initialized (EOS startup + integrity callbacks; security disconnect surfacing active)");
    }
    return g_status.eacGuardHooksActive;
}

} // namespace rr::eac_guard
