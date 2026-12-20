#include "weapon.h"
#include "config.h"
#include "il2cpp.h"
#include "hook_engine.h"
#include "obf_str.h"
#include <atomic>
#include <cmath>

namespace rr::weapon {
namespace {

using Tick = void (*)(void*, void*, const void*);

struct TickHook {
    Tick original = nullptr;
    uintptr_t target = 0;
    bool metadataInstalled = false;
    bool nativeInstalled = false;
};

TickHook g_argsTick;
TickHook g_spreadTick;

void CaptureAndClearLocalSpread(bool clearIfEnabled) {
    if (!g_status.hasLocalPlayer || !g_status.battleCharacter) {
        g_status.lastLocalSpread.store(0.0f, std::memory_order_relaxed);
        return;
    }
    void* privateModel = nullptr;
    void* spreadArgs = nullptr;
    if (!il2cpp::SafeReadPtr(static_cast<const uint8_t*>(g_status.battleCharacter) +
            offsets::field::BattleChar_PrivateModel, &privateModel) || !privateModel ||
        !il2cpp::SafeReadPtr(static_cast<const uint8_t*>(privateModel) +
            offsets::field::PrivateChar_WeaponSpreadArgs, &spreadArgs) || !spreadArgs) return;

    uint8_t hasSpread = 0;
    float spread = 0.0f;
    if (il2cpp::SafeRead<uint8_t>(spreadArgs, offsets::field::WeaponSpreadArgs_HasSpread, &hasSpread) &&
        hasSpread &&
        il2cpp::SafeRead<float>(spreadArgs, offsets::field::WeaponSpreadArgs_Spread, &spread) &&
        std::isfinite(spread) && spread >= 0.0f && spread <= 1.0f) {
        g_status.lastLocalSpread.store(spread, std::memory_order_relaxed);
    }

    if (!clearIfEnabled || !g_cfg.noSpread) return;

    il2cpp::SafeWrite<uint8_t>(spreadArgs, offsets::field::WeaponSpreadArgs_HasSpread, 0);
    il2cpp::SafeWrite<float>(spreadArgs, offsets::field::WeaponSpreadArgs_Spread, 0.0f);
    il2cpp::SafeWrite<float>(spreadArgs, offsets::field::WeaponSpreadArgs_OffsetX, 0.0f);
    il2cpp::SafeWrite<float>(spreadArgs, offsets::field::WeaponSpreadArgs_OffsetY, 0.0f);
}

void HookArgsTick(void* object, void* tick, const void* method) {
    if (!il2cpp::GuardEnter()) return;
    if (g_argsTick.original) g_argsTick.original(object, tick, method);
    CaptureAndClearLocalSpread(true);
    il2cpp::GuardLeave();
}

void HookSpreadTick(void* object, void* tick, const void* method) {
    if (!il2cpp::GuardEnter()) return;
    if (g_spreadTick.original) g_spreadTick.original(object, tick, method);
    CaptureAndClearLocalSpread(true);
    il2cpp::GuardLeave();
}

bool InstallTick(TickHook& state, const char* className, Tick detour) {
    auto* klass = il2cpp::FindClass(RR_S("Models.dll"), RR_S("Models.Systems"), className);
    const auto* method = il2cpp::FindMethod(klass, RR_S("Tick"), 1);
    if (!method) return state.metadataInstalled || state.nativeInstalled;
    if (!state.target) {
        state.target = reinterpret_cast<uintptr_t>(il2cpp::GetMethodPointer(method));
        if (!state.target) return false;
    }
    if (!state.metadataInstalled) {
        const bool vtablePatched = il2cpp::PatchClassVirtualSlot(klass, method,
            reinterpret_cast<void*>(detour), reinterpret_cast<void**>(&state.original));
        // MethodInfo rewriting is skipped under a protected EAC session.
        const bool methodPatched = !g_cfg.protectedLaunch && il2cpp::SetMethodPointer(method,
            reinterpret_cast<void*>(detour), reinterpret_cast<void**>(&state.original));
        state.metadataInstalled = vtablePatched || methodPatched;
    }

    // ECS can retain native Tick entry points before metadata slots are patched,
    // so the inline lane installs whenever allowed (the trampoline is the
    // correct original for the native entry; metadata lanes above already ran).
    if (g_cfg.allowInlineFallbacks && !g_cfg.protectedLaunch && !state.nativeInstalled)
        state.nativeInstalled = hooks::InstallInlineHook(state.target,
            reinterpret_cast<void*>(detour), reinterpret_cast<void**>(&state.original));
    return state.metadataInstalled || state.nativeInstalled;
}

} // namespace

bool Initialize() {
    const bool args = InstallTick(g_argsTick, RR_S("WeaponSpreadArgsSystem"), &HookArgsTick);
    const bool spread = InstallTick(g_spreadTick, RR_S("WeaponSpreadSystem"), &HookSpreadTick);
    return args && spread;
}

void OnMainThreadTick() {
    CaptureAndClearLocalSpread(true);
}

void ShutdownOnMainThread() {
    hooks::RemovePointerHooksForDetour(reinterpret_cast<void*>(&HookArgsTick));
    hooks::RemovePointerHooksForDetour(reinterpret_cast<void*>(&HookSpreadTick));
    g_argsTick = TickHook{};
    g_spreadTick = TickHook{};
}

} // namespace rr::weapon
