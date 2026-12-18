#pragma once
#include <windows.h>
#include <cstdint>
#include <vector>
#include <mutex>

namespace rr::hooks {

struct DataSlotHook {
    void** slot = nullptr;
    void* original = nullptr;
    void* replacement = nullptr;
};

struct InlineHookEntry {
    uintptr_t target = 0;
    void* detour = nullptr;
    void* trampoline = nullptr;
    size_t stolenSize = 0;
    uint8_t origBytes[32]{};
    bool active = false;
};

// Pointer / VMT / MethodInfo slot hook (does not modify .text pages)
bool InstallPointerHook(void** slotAddr, void* replacement, void** outOrig);
bool RemovePointerHooksForDetour(void* replacement);

// IAT hook for imported / delay-imported functions inside a specific PE module
bool InstallIatHook(HMODULE mod, const char* importDll, const char* procName, void* replacement, void** outOrig);

// Compact x64 instruction-boundary detour with RIP-relative relocation
bool InstallInlineHook(uintptr_t targetAddr, void* replacement, void** outTrampoline);

void RemoveAllHooks(bool releaseTrampolines = true);

} // namespace rr::hooks
