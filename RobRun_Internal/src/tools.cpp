#include "tools.h"
#include "config.h"
#include "diagnostics.h"
#include "hook_engine.h"
#include "il2cpp.h"
#include "obf_str.h"
#include <atomic>
#include <mutex>

namespace rr::tools {
namespace {
using RevealModel = void* (*)(void*, void*, void*, const void*);
using DummyModel = void* (*)(const void*);
using ContainsKeyFn = bool (*)(void*, int32_t, const void*);
using RevealingCountFn = int32_t (*)(void*, const void*);
using ClearContainerFn = void (*)(void*, const void*);
std::mutex g_initializeMutex;
std::atomic<RevealModel> g_original{nullptr};
std::atomic<ContainsKeyFn> g_originalContainsKey{nullptr};
std::atomic<RevealingCountFn> g_originalRevealingCount{nullptr};
std::atomic<bool> g_installing{false}, g_hooked{false}, g_stopped{false};
std::atomic<uint64_t> g_callbacks{0}, g_revealed{0}, g_failures{0};
std::atomic<State> g_state{State::WaitingRuntime};
std::atomic<void*> g_lastRevealedContainer{nullptr};
DummyModel g_getDummy = nullptr;
const il2cpp::MethodInfo* g_dummyMethod = nullptr;
il2cpp::Il2CppClass* g_dummyClass = nullptr;
il2cpp::Il2CppClass* g_revealContainerClass = nullptr;
ClearContainerFn g_clearContainer = nullptr;
const il2cpp::MethodInfo* g_clearMethod = nullptr;

bool Enabled() {
    return g_cfg.instantLootReveal && !g_stopped.load(std::memory_order_acquire) &&
        !g_unloadRequested.load(std::memory_order_acquire);
}

void* ReadDummyModel() {
    if (!g_getDummy || !g_dummyMethod || !g_dummyClass) return nullptr;
    // get_Dummy performs its own static initialization. Only the exact native
    // singleton class may replace a container's normal reveal model.
    void* dummy = nullptr;
    if (!il2cpp::RunGuarded([&]() { dummy = g_getDummy(g_dummyMethod); })) return nullptr;
    void* klass = nullptr;
    return il2cpp::SafeReadPtr(dummy, &klass) && klass == g_dummyClass ? dummy : nullptr;
}

void* HookGetRevealModel(void* revealModel, void* inventory, void* revealId, const void* method) {
    while (g_installing.load(std::memory_order_acquire)) SwitchToThread();
    const auto original = g_original.load(std::memory_order_acquire);
    if (!original) return nullptr;
    ++g_callbacks;
    // Keep normal cache construction and inventory loading, and retain the
    // native return value on every unsupported, disabled, or invalid path.
    void* result = original(revealModel, inventory, revealId, method);
    if (!Enabled()) return result;
    if (!result) {
        ++g_failures;
        g_state.store(State::InvalidData, std::memory_order_relaxed);
        return result;
    }
    void* dummy = ReadDummyModel();
    if (!dummy) {
        ++g_failures;
        g_state.store(State::InvalidData, std::memory_order_relaxed);
        return result;
    }
    if (!Enabled()) return result;
    if (result != dummy) ++g_revealed;
    g_state.store(State::Active, std::memory_order_relaxed);
    return dummy;
}
bool HookRevealContainsKey(void* container, int32_t key, const void* method) {
    while (g_installing.load(std::memory_order_acquire)) SwitchToThread();
    const auto original = g_originalContainsKey.load(std::memory_order_acquire);
    if (!original) return false;
    ++g_callbacks;
    const bool contains = original(container, key, method);
    if (!Enabled()) return contains;
    if (contains) {
        if (g_lastRevealedContainer.exchange(container, std::memory_order_acq_rel) != container) {
            ++g_revealed;
        }
        g_state.store(State::Active, std::memory_order_relaxed);
    }
    // InventoryRevealExtensions::IsRevealed checks !ContainsKey(slot).
    return false;
}

int32_t HookRevealCount(void* container, const void* method) {
    while (g_installing.load(std::memory_order_acquire)) SwitchToThread();
    const auto original = g_originalRevealingCount.load(std::memory_order_acquire);
    if (!original) return 0;
    if (Enabled()) return 0;
    return original(container, method);
}

bool TryClearRevealContainer(void* container) {
    if (!container || !g_revealContainerClass || !g_clearContainer || !g_clearMethod) return false;
    void* klass = nullptr;
    if (!il2cpp::SafeReadPtr(container, &klass) || klass != g_revealContainerClass) return false;
    // Check RevealContainerModel._snapshot (+0x10) dictionary _count (+0x20).
    // Never invoke Clear blind: if the snapshot/count cannot be validated,
    // skip this tick instead of calling into native code on an unknown state.
    void* snapshot = nullptr;
    int32_t count = 0;
    if (!il2cpp::SafeReadPtr(static_cast<const uint8_t*>(container) + 0x10, &snapshot) || !snapshot ||
        !il2cpp::SafeRead<int32_t>(snapshot, offsets::field::Dict_Count, &count)) {
        return false;
    }
    if (count <= 0) return false;
    if (il2cpp::RunGuarded([&]() { g_clearContainer(container, g_clearMethod); })) {
        return true;
    }
    ++g_failures;
    g_state.store(State::InvalidData, std::memory_order_relaxed);
    return false;
}

void Unhook() {
    std::lock_guard<std::mutex> lock(g_initializeMutex);
    if (!g_hooked.load(std::memory_order_acquire)) return;
    hooks::RemovePointerHooksForDetour(reinterpret_cast<void*>(&HookRevealContainsKey));
    hooks::RemovePointerHooksForDetour(reinterpret_cast<void*>(&HookRevealCount));
    g_originalContainsKey.store(nullptr, std::memory_order_release);
    g_originalRevealingCount.store(nullptr, std::memory_order_release);
    g_lastRevealedContainer.store(nullptr, std::memory_order_release);
    g_hooked.store(false, std::memory_order_release);
    g_state.store(State::Disabled, std::memory_order_relaxed);
}
} // namespace

bool Initialize() {
    std::lock_guard<std::mutex> lock(g_initializeMutex);
    if (g_stopped.load(std::memory_order_acquire) || g_unloadRequested.load(std::memory_order_acquire)) return false;
    if (g_hooked.load(std::memory_order_acquire)) return true;
    if (!il2cpp::g_api.initialized) {
        g_state.store(State::WaitingRuntime, std::memory_order_relaxed);
        return false;
    }

    if (!g_cfg.allowInlineFallbacks || g_cfg.protectedLaunch) {
        // Data-hook-only mode (protected launch): patch RevealContainerModel's
        // heap IRevealContainerModel vtable entries with zero .text writes.
        auto* containerClass = il2cpp::FindClass(RR_S("Global.dll"), RR_S("Game.Global.Inventory.Reveal.Models"), RR_S("RevealContainerModel"));
        const auto* containsMethod = il2cpp::FindMethod(containerClass, RR_S("ContainsKey"), 1);
        const auto* countMethod = il2cpp::FindMethod(containerClass, RR_S("get_RevealingCount"), 0);
        const auto* clearMethod = il2cpp::FindMethod(containerClass, RR_S("Clear"), 0);
        void* containsTarget = il2cpp::GetMethodPointer(containsMethod);
        if (!containerClass || !containsMethod || !containsTarget) {
            g_state.store(State::Unsupported, std::memory_order_relaxed);
            return false;
        }
        g_revealContainerClass = containerClass;
        g_clearMethod = clearMethod;
        g_clearContainer = reinterpret_cast<ClearContainerFn>(il2cpp::GetMethodPointer(clearMethod));

        void* origContains = nullptr;
        void* origCount = nullptr;
        g_installing.store(true, std::memory_order_release);
        const bool installed = il2cpp::PatchClassVirtualSlot(containerClass, containsMethod,
            reinterpret_cast<void*>(&HookRevealContainsKey), &origContains);
        if (installed && origContains) {
            if (!g_cfg.protectedLaunch)
                il2cpp::SetMethodPointer(containsMethod, reinterpret_cast<void*>(&HookRevealContainsKey), &origContains);
            g_originalContainsKey.store(reinterpret_cast<ContainsKeyFn>(origContains), std::memory_order_release);
            if (countMethod && il2cpp::GetMethodPointer(countMethod)) {
                if (il2cpp::PatchClassVirtualSlot(containerClass, countMethod,
                    reinterpret_cast<void*>(&HookRevealCount), &origCount) && origCount) {
                    if (!g_cfg.protectedLaunch)
                        il2cpp::SetMethodPointer(countMethod, reinterpret_cast<void*>(&HookRevealCount), &origCount);
                    g_originalRevealingCount.store(reinterpret_cast<RevealingCountFn>(origCount), std::memory_order_release);
                }
            }
            g_hooked.store(true, std::memory_order_release);
            g_state.store(State::Ready, std::memory_order_relaxed);
        } else {
            ++g_failures;
            g_state.store(State::Unsupported, std::memory_order_relaxed);
        }
        g_installing.store(false, std::memory_order_release);
        if (g_hooked.load(std::memory_order_acquire))
            diagnostics::Log("Tools: connected inventory reveal-container vtable path");
        return g_hooked.load(std::memory_order_acquire);
    }

    auto* extensions = il2cpp::FindClass(RR_S("Battle.dll"), RR_S("Game.Battle.Inventory.Reveal"), RR_S("InventoryRevealExtensions"));
    auto* models = il2cpp::FindClass(RR_S("Global.dll"), RR_S("Game.Global.Inventory.Reveal.Models"), RR_S("InventoryRevealModels"));
    auto* dummyClass = il2cpp::FindClass(RR_S("Global.dll"), RR_S("Game.Global.Inventory.Reveal.Models"), RR_S("DummyRevealContainerModel"));
    const auto* reveal = il2cpp::FindMethod(extensions, RR_S("GetRevealModel"), 3);
    const auto* dummy = il2cpp::FindMethod(models, RR_S("get_Dummy"), 0);
    void* target = il2cpp::GetMethodPointer(reveal);
    void* getter = il2cpp::GetMethodPointer(dummy);
    if (!target || !getter || !dummyClass || target == getter) {
        g_state.store(State::Unsupported, std::memory_order_relaxed);
        return false;
    }

    // Native verification: Battle.dll.cs GetRevealModel RVA 0xa633f0 returns
    // this singleton for inventories without a reveal id. TryAdd... at
    // 0xa63ba0 explicitly skips reveal updaters for that exact singleton.
    // Both IsRevealed overloads (0xa63a90/0xa63b30) test !ContainsKey(slot);
    // DummyRevealContainerModel.ContainsKey is constant false. Reusing this
    // existing presentation mode needs no slot writes or per-item timer loop.
    g_getDummy = reinterpret_cast<DummyModel>(getter);
    g_dummyMethod = dummy;
    g_dummyClass = dummyClass;
    void* original = nullptr;
    g_installing.store(true, std::memory_order_release);
    const bool installed = hooks::InstallInlineHook(reinterpret_cast<uintptr_t>(target),
        reinterpret_cast<void*>(&HookGetRevealModel), &original);
    if (installed && original) {
        g_original.store(reinterpret_cast<RevealModel>(original), std::memory_order_release);
        g_hooked.store(true, std::memory_order_release);
        g_state.store(State::Ready, std::memory_order_relaxed);
    } else {
        ++g_failures;
        g_state.store(State::Unsupported, std::memory_order_relaxed);
    }
    g_installing.store(false, std::memory_order_release);
    if (g_hooked.load(std::memory_order_acquire))
        diagnostics::Log("Tools: connected native inventory reveal-model opening path");
    return g_hooked.load(std::memory_order_acquire);
}

void OnMainThreadTick() {
    if (g_cfg.protectedLaunch && !g_stopped.load(std::memory_order_acquire) &&
        !g_unloadRequested.load(std::memory_order_acquire)) {
        if (g_cfg.instantLootReveal && !g_hooked.load(std::memory_order_acquire)) {
            static ULONGLONG s_lastInitAttempt = 0;
            const ULONGLONG now = GetTickCount64();
            if (s_lastInitAttempt == 0 || now - s_lastInitAttempt >= 1500) {
                s_lastInitAttempt = now;
                Initialize();
            }
        } else if (!g_cfg.instantLootReveal && g_hooked.load(std::memory_order_acquire)) {
            Unhook();
        }
    }
    if (!Enabled() || !il2cpp::g_api.initialized || !g_status.battleModel) return;
    if (!g_revealContainerClass) {
        static ULONGLONG s_lastClassAttempt = 0;
        const ULONGLONG now = GetTickCount64();
        if (s_lastClassAttempt != 0 && now - s_lastClassAttempt < 2000) return;
        s_lastClassAttempt = now;
        g_revealContainerClass = il2cpp::FindClass(RR_S("Global.dll"), RR_S("Game.Global.Inventory.Reveal.Models"), RR_S("RevealContainerModel"));
        if (g_revealContainerClass) {
            g_clearMethod = il2cpp::FindMethod(g_revealContainerClass, RR_S("Clear"), 0);
            g_clearContainer = reinterpret_cast<ClearContainerFn>(il2cpp::GetMethodPointer(g_clearMethod));
        }
    }
    if (!g_revealContainerClass || !g_clearContainer) return;

    void* dialogModel = nullptr;
    void* currentInventory = nullptr;
    void* revealContainer = nullptr;
    if (!il2cpp::ReadInstancePointer(g_status.battleModel, RR_S("<InventoryDialogModel>k__BackingField"), &dialogModel) || !dialogModel)
        return;
    if (!il2cpp::ReadInstancePointer(dialogModel, RR_S("<CurrentInventoryModel>k__BackingField"), &currentInventory) || !currentInventory)
        return;
    if (!il2cpp::ReadInstancePointer(currentInventory, RR_S("<RevealContainerModel>k__BackingField"), &revealContainer) || !revealContainer)
        return;

    if (TryClearRevealContainer(revealContainer)) {
        if (g_lastRevealedContainer.exchange(revealContainer, std::memory_order_acq_rel) != revealContainer) {
            ++g_revealed;
        }
        g_state.store(State::Active, std::memory_order_relaxed);
    }
}

void ShutdownOnMainThread() {
    // Shared hook teardown restores the entry after all feature callbacks have
    // been disabled. Keep its original trampoline valid until that teardown.
    g_stopped.store(true, std::memory_order_release);
    if (g_cfg.protectedLaunch) {
        Unhook();
    }
    g_lastRevealedContainer.store(nullptr, std::memory_order_release);
    g_state.store(State::Disabled, std::memory_order_relaxed);
}

Diagnostics GetDiagnostics() {
    return {g_hooked.load(std::memory_order_acquire), g_callbacks.load(std::memory_order_relaxed),
        g_revealed.load(std::memory_order_relaxed), g_failures.load(std::memory_order_relaxed),
        Enabled() ? g_state.load(std::memory_order_relaxed) : State::Disabled};
}

const char* StateName(State state) {
    switch (state) {
        case State::Disabled: return "Disabled";
        case State::WaitingRuntime: return "Waiting for runtime";
        case State::Ready: return "Ready for next inventory";
        case State::Active: return "Instant view applied";
        case State::Unsupported: return "Opening path unavailable";
        case State::InvalidData: return "Native model unavailable";
    }
    return "Unknown";
}
} // namespace rr::tools
