#include "il2cpp.h"
#include <winternl.h>
#include "hook_engine.h"
#include "diagnostics.h"
#include "obf_str.h"
#include <cstdio>
#include <cmath>
#include <type_traits>
#include <array>
#include <cstring>
#include <mutex>

namespace rr::il2cpp {

// ---------------------------------------------------------------------------
// Stack-live VEH fault guard (used only in direct/test builds; protected launches
// keep LdrpVectorHandlerList completely empty and use VirtualQuery validation).
// ---------------------------------------------------------------------------
namespace {

using FnAddVeh = PVOID(WINAPI*)(ULONG, PVECTORED_EXCEPTION_HANDLER);
using FnRemoveVeh = ULONG(WINAPI*)(PVOID);
using FnRtlCaptureContext = VOID(NTAPI*)(PCONTEXT);
using FnRtlRestoreContext = VOID(NTAPI*)(PCONTEXT, PEXCEPTION_RECORD);

FnAddVeh g_fnAddVeh = nullptr;
FnRemoveVeh g_fnRemoveVeh = nullptr;
FnRtlCaptureContext g_fnCaptureCtx = nullptr;
FnRtlRestoreContext g_fnRestoreCtx = nullptr;

bool EnsureDynamicVehApis() {
    if (g_fnAddVeh && g_fnRemoveVeh && g_fnCaptureCtx && g_fnRestoreCtx) return true;
    HMODULE k32 = GetModuleHandleW(RR_WS(L"kernel32.dll"));
    if (!k32) return false;
    if (!g_fnAddVeh) g_fnAddVeh = reinterpret_cast<FnAddVeh>(GetProcAddress(k32, RR_S("AddVectoredExceptionHandler")));
    if (!g_fnRemoveVeh) g_fnRemoveVeh = reinterpret_cast<FnRemoveVeh>(GetProcAddress(k32, RR_S("RemoveVectoredExceptionHandler")));
    if (!g_fnCaptureCtx) g_fnCaptureCtx = reinterpret_cast<FnRtlCaptureContext>(GetProcAddress(k32, RR_S("RtlCaptureContext")));
    if (!g_fnRestoreCtx) g_fnRestoreCtx = reinterpret_cast<FnRtlRestoreContext>(GetProcAddress(k32, RR_S("RtlRestoreContext")));
    return g_fnAddVeh && g_fnRemoveVeh && g_fnCaptureCtx && g_fnRestoreCtx;
}

constexpr size_t kMaxGuardDepth = 4;
constexpr size_t kMaxGuardSlots = 8;

struct GuardSlot {
    volatile LONG threadId = 0;
    volatile LONG armed = 0;
    volatile LONG depth = 0;
    volatile LONG faulted[kMaxGuardDepth]{};
    volatile DWORD lastFaultCode = 0;
    volatile uintptr_t lastFaultAddress = 0;
    CONTEXT contexts[kMaxGuardDepth]{};
};

GuardSlot g_guardSlots[kMaxGuardSlots]{};
PVOID g_guardHandler = nullptr;
std::atomic<ULONGLONG> g_lastUnguardedLogMs{0};

GuardSlot* FindGuardSlot(DWORD tid) {
    const LONG key = static_cast<LONG>(tid);
    for (auto& slot : g_guardSlots) {
        if (slot.threadId == key) return &slot;
    }
    return nullptr;
}

GuardSlot* AcquireGuardSlot(DWORD tid) {
    const LONG key = static_cast<LONG>(tid);
    if (!key) return nullptr;
    for (auto& slot : g_guardSlots) {
        if (slot.threadId == key) return &slot;
    }
    for (auto& slot : g_guardSlots) {
        if (InterlockedCompareExchange(&slot.threadId, key, 0) == 0) {
            slot.armed = 0;
            slot.depth = 0;
            for (auto& flag : slot.faulted) flag = 0;
            slot.lastFaultCode = 0;
            slot.lastFaultAddress = 0;
            for (auto& ctx : slot.contexts) SecureZeroMemory(&ctx, sizeof(ctx));
            return &slot;
        }
    }
    return nullptr;
}

LONG CALLBACK GuardHandler(EXCEPTION_POINTERS* info) {
    if (!info || !info->ExceptionRecord) return EXCEPTION_CONTINUE_SEARCH;
    const DWORD code = info->ExceptionRecord->ExceptionCode;
    // IL2CPP managed exceptions reach the kernel as MSVC C++ EH throws
    // (0xE06D7363) or CLR raise codes. The manually mapped image has no
    // loader-registered .pdata, so letting one unwind through our frames
    // aborts inside RtlLookupFunctionEntry. Treat a managed throw exactly
    // like a guarded hardware fault and resume at the captured invoke site.
    const bool isManagedThrow = code == 0xE06D7363u || code == 0xE0434352u;
    const bool isFault =
        code == EXCEPTION_ACCESS_VIOLATION ||
        code == EXCEPTION_IN_PAGE_ERROR ||
        code == EXCEPTION_ILLEGAL_INSTRUCTION ||
        code == EXCEPTION_PRIV_INSTRUCTION ||
        code == EXCEPTION_DATATYPE_MISALIGNMENT ||
        code == EXCEPTION_INT_DIVIDE_BY_ZERO;
    if (!isFault && !isManagedThrow) return EXCEPTION_CONTINUE_SEARCH;

    const DWORD tid = GetCurrentThreadId();
    GuardSlot* slot = FindGuardSlot(tid);
    if (slot && slot->armed && slot->depth > 0) {
        // Never invoke loader/file/heap APIs inside a VEH for a guarded fault:
        // record minimal telemetry and resume immediately in InvokeGuardedImpl.
        const LONG resumeIdx = slot->depth - 1;
        bool contextSane = false;
        if (resumeIdx >= 0 && static_cast<size_t>(resumeIdx) < kMaxGuardDepth) {
            const CONTEXT& captured = slot->contexts[resumeIdx];
            const uintptr_t rip = static_cast<uintptr_t>(captured.Rip);
            const uintptr_t rsp = static_cast<uintptr_t>(captured.Rsp);
            const NT_TIB* tib = reinterpret_cast<const NT_TIB*>(NtCurrentTeb());
            const uintptr_t stackBase = reinterpret_cast<uintptr_t>(tib->StackBase);
            const uintptr_t stackLimit = reinterpret_cast<uintptr_t>(tib->StackLimit);
            const uintptr_t imageBase = reinterpret_cast<uintptr_t>(rr::g_selfModule);
            // Stale slot (dead thread's context after TID reuse) fails these:
            // RIP must be in our image (when the base is known) and RSP on
            // this thread's live stack.
            contextSane = (imageBase == 0 || (rip >= imageBase && rip < imageBase + 0x800000)) &&
                rsp >= stackLimit && rsp < stackBase;
        }
        if (contextSane) {
            slot->lastFaultCode = code;
            slot->lastFaultAddress = reinterpret_cast<uintptr_t>(info->ExceptionRecord->ExceptionAddress);
            slot->depth = resumeIdx;
            slot->armed = resumeIdx > 0 ? 1 : 0;
            slot->faulted[resumeIdx] = 1;
            if (g_fnRestoreCtx) g_fnRestoreCtx(&slot->contexts[resumeIdx], nullptr);
        }
        return EXCEPTION_CONTINUE_SEARCH;
    }

    // Only unguarded hardware faults in our own mapped image get telemetry;
    // managed throws outside a guard are the game's to handle.
    if (!isFault) return EXCEPTION_CONTINUE_SEARCH;
    const uintptr_t imageBase = reinterpret_cast<uintptr_t>(rr::g_selfModule);
    const uintptr_t faultAddr = reinterpret_cast<uintptr_t>(info->ExceptionRecord->ExceptionAddress);
    if (imageBase && faultAddr >= imageBase && faultAddr < imageBase + 0x800000) {
        const ULONGLONG now = GetTickCount64();
        ULONGLONG prev = g_lastUnguardedLogMs.load(std::memory_order_relaxed);
        if (now - prev >= 1000 && g_lastUnguardedLogMs.compare_exchange_strong(prev, now)) {
            const auto* record = info->ExceptionRecord;
            diagnostics::LogFaultForce("UNGUARDED FAULT code=0x%08lX at=%p thread=%lu arg0=%p offset=0x%llX",
                code, record->ExceptionAddress, tid,
                record->NumberParameters > 0
                    ? reinterpret_cast<void*>(record->ExceptionInformation[0]) : nullptr,
                static_cast<unsigned long long>(faultAddr - imageBase));
        }
    }
    return EXCEPTION_CONTINUE_SEARCH;
}

#pragma optimize("", off)
__declspec(noinline) bool InvokeGuardedImpl(void (*fn)(void*), void* ctx) {
    if (!fn) return false;
    GuardSlot* volatile slot = AcquireGuardSlot(GetCurrentThreadId());
    if (!slot) return false;
    const volatile LONG idx = slot->depth;
    if (idx < 0 || static_cast<size_t>(idx) >= kMaxGuardDepth) return false;

    slot->faulted[idx] = 0;
    if (!g_fnCaptureCtx) return false;
    g_fnCaptureCtx(&slot->contexts[idx]);
    if (slot->faulted[idx]) {
        slot->faulted[idx] = 0;
        if (idx == 0) {
            slot->armed = 0;
            slot->depth = 0;
            InterlockedExchange(&slot->threadId, 0);
        }
        return false;
    }

    slot->depth = idx + 1;
    MemoryBarrier();
    slot->armed = 1;
    MemoryBarrier();

    fn(ctx);

    // Clear instruction/stack pointers so a recycled thread TID cannot match this slot;
    // skipping a full 1.2 KB SecureZeroMemory per normal read cuts hot-path cost dramatically.
    slot->contexts[idx].Rip = 0;
    slot->contexts[idx].Rsp = 0;
    slot->depth = idx;
    slot->armed = (idx > 0) ? 1 : 0;
    MemoryBarrier();
    if (idx == 0) {
        InterlockedExchange(&slot->threadId, 0);
    }
    return true;
}
#pragma optimize("", on)

} // namespace

void EnsureFaultGuard() {
    if (rr::g_cfg.protectedLaunch) return;
    if (!EnsureDynamicVehApis()) return;
    if (!g_guardHandler) {
        PVOID handler = g_fnAddVeh(1, &GuardHandler);
        if (!handler) return;
        if (InterlockedCompareExchangePointer(&g_guardHandler, handler, nullptr) != nullptr) {
            if (g_fnRemoveVeh) g_fnRemoveVeh(handler);
        }
    }
    if (g_guardHandler && !g_guardInvokeFn.load(std::memory_order_acquire)) {
        g_guardInvokeFn.store(&InvokeGuardedImpl, std::memory_order_release);
    }
}

bool GuardEnter() {
    EnsureFaultGuard();
    return true;
}

void GuardLeave() {
}

void ShutdownFaultGuard() {
    g_guardInvokeFn.store(nullptr, std::memory_order_release);
    for (auto& slot : g_guardSlots) {
        slot.armed = 0;
        slot.depth = 0;
        for (auto& flag : slot.faulted) flag = 0;
        slot.threadId = 0;
    }
    if (PVOID handler = InterlockedExchangePointer(&g_guardHandler, nullptr)) {
        if (g_fnRemoveVeh) g_fnRemoveVeh(handler);
    }
}


namespace {

// Plain static, not thread_local: the image is manually mapped with no TLS
// directory and _tls_index never gets assigned by a loader.
Il2CppThread* g_ownedThread = nullptr;

constexpr uint32_t kObjectHeaderBytes = 2 * sizeof(void*);
constexpr uint32_t kMaxModelFieldOffset = 1024 * 1024;
constexpr size_t kFieldCacheSlots = 1024; // power of 2
struct FieldCacheEntry {
    Il2CppClass* klass = nullptr;
    const char* namePtr = nullptr;
    char name[96]{};
    uint32_t offset = 0;
};
SRWLOCK g_fieldLock = SRWLOCK_INIT;
uintptr_t g_fieldCacheBase = 0;
std::array<FieldCacheEntry, kFieldCacheSlots> g_fieldCache{};

inline size_t HashFieldKey(Il2CppClass* klass, const char* name) {
    size_t h = (reinterpret_cast<uintptr_t>(klass) >> 4) * 0x9E3779B97F4A7C15ULL;
    for (const char* p = name; *p; ++p)
        h = (h * 131u) ^ static_cast<unsigned char>(*p);
    return h;
}

Il2CppClass* CheckedObjectClass(void* object) {
    if (!object || !g_api.object_get_class) return nullptr;
    void* header = nullptr;
    if (!SafeReadPtr(object, &header) || !header) return nullptr;
    Il2CppClass* result = nullptr;
    if (!RunGuarded([&]() {
        result = g_api.object_get_class(reinterpret_cast<Il2CppObject*>(object));
    })) return nullptr;
    return result;
}

bool QueryFieldOffset(Il2CppClass* klass, const char* name, uint32_t* offset) {
    if (!klass || !g_api.class_get_field_from_name || !g_api.field_get_offset) return false;
    bool ok = false;
    uint32_t resolved = 0;
    if (!RunGuarded([&]() {
        FieldInfo* field = g_api.class_get_field_from_name(klass, name);
        if (!field) return;
        const size_t value = g_api.field_get_offset(field);
        if (value < kObjectHeaderBytes || value > kMaxModelFieldOffset) return;
        resolved = static_cast<uint32_t>(value);
        ok = true;
    })) return false;
    if (ok) *offset = resolved;
    return ok;
}

void ReportPlayerBinding(const char* status, const char* reason = nullptr,
                         void* object = nullptr, const char* field = nullptr) {
    static const char* previousReason = nullptr;
    static Il2CppClass* previousClass = nullptr;
    Il2CppClass* klass = object ? CheckedObjectClass(object) : nullptr;
    const char* previous = g_status.playerBindingStatus.exchange(status, std::memory_order_release);
    if (previous == status && previousReason == reason && previousClass == klass) return;
    previousReason = reason;
    previousClass = klass;
    if (!reason) { diagnostics::Log("Player binding: %s", status); return; }
    diagnostics::Log("Player binding: %s [%s; object=%p field=%s]", status, reason,
        object, field ? field : "<none>");
}

bool RequiredModelPointer(void* object, const char* field, void** value, const char* status) {
    *value = nullptr;
    uint32_t offset = 0;
    if (!ResolveInstanceFieldOffset(object, field, &offset)) {
        ReportPlayerBinding(status, "instance field metadata unavailable", object, field); return false;
    }
    if (!SafeRead<void*>(object, offset, value)) {
        ReportPlayerBinding(status, "instance field unreadable", object, field); return false;
    }
    if (!*value) {
        ReportPlayerBinding(status, "instance field is null", object, field); return false;
    }
    return true;
}

bool MatchesImageName(const char* imgName, const char* target) {
    if (!imgName || !target) return false;
    if (_stricmp(imgName, target) == 0) return true;
    const char* base = strrchr(imgName, '\\');
    if (!base) base = strrchr(imgName, '/');
    base = base ? base + 1 : imgName;
    if (_stricmp(base, target) == 0) return true;

    size_t tLen = strlen(target);
    if (_strnicmp(base, target, tLen) == 0 &&
        (base[tLen] == '\0' || _stricmp(base + tLen, RR_S(".dll")) == 0)) {
        return true;
    }
    return false;
}

Il2CppObject* FindFirstObjectOfClass(Il2CppClass* klass) {
    if (!klass || !g_api.class_get_type || !g_api.type_get_object || !g_api.runtime_invoke)
        return nullptr;

    Il2CppClass* objCls = FindClass(RR_S("UnityEngine.CoreModule.dll"), RR_S("UnityEngine"), RR_S("Object"));
    if (!objCls) return nullptr;

    // The one-argument name is shared with the generic bool overload. The
    // (System.Type, bool) overload identifies the object query unambiguously.
    const MethodInfo* findMethod = FindMethod(objCls, RR_S("FindObjectsOfType"), 2);
    const Il2CppType* ilType = g_api.class_get_type(klass);
    if (!ilType) return nullptr;
    Il2CppObject* sysType = g_api.type_get_object(ilType);
    if (!sysType) return nullptr;

    Il2CppObject* arrObj = nullptr;
    if (findMethod) {
        bool includeInactive = false;
        void* params[2] = { sysType, &includeInactive };
        Il2CppObject* exc = nullptr;
        arrObj = g_api.runtime_invoke(findMethod, nullptr, params, &exc);
        if (exc) arrObj = nullptr;
    } else if (g_api.base) {
        using fnFind = Il2CppObject* (*)(Il2CppObject*, const void*);
        auto fn = reinterpret_cast<fnFind>(g_api.base + offsets::rva::UnityObject_FindObjectsOfType);
        arrObj = fn(sysType, nullptr);
    }
    if (!arrObj) return nullptr;

    // Il2CppArray: max_length / count at +0x18 (int32/size_t), elements start at +0x20
    size_t count = 0;
    if (!SafeRead<size_t>(arrObj, 0x18, &count) || count == 0 || count > 4096)
        return nullptr;
    void* firstElem = nullptr;
    if (!SafeReadPtr(reinterpret_cast<const uint8_t*>(arrObj) + 0x20, &firstElem))
        return nullptr;
    return reinterpret_cast<Il2CppObject*>(firstElem);
}

} // namespace

void* GetExportByName(HMODULE mod, const char* name) {
    if (!mod || !name) return nullptr;
    auto base = reinterpret_cast<uintptr_t>(mod);
    auto dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
    if (dos->e_magic != IMAGE_DOS_SIGNATURE) return nullptr;
    auto nt = reinterpret_cast<const IMAGE_NT_HEADERS64*>(base + dos->e_lfanew);
    if (nt->Signature != IMAGE_NT_SIGNATURE) return nullptr;

    const auto& expDir = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXPORT];
    if (expDir.VirtualAddress == 0 || expDir.Size == 0) return nullptr;

    auto exp = reinterpret_cast<const IMAGE_EXPORT_DIRECTORY*>(base + expDir.VirtualAddress);
    auto names = reinterpret_cast<const uint32_t*>(base + exp->AddressOfNames);
    auto funcs = reinterpret_cast<const uint32_t*>(base + exp->AddressOfFunctions);
    auto ords = reinterpret_cast<const uint16_t*>(base + exp->AddressOfNameOrdinals);

    for (uint32_t i = 0; i < exp->NumberOfNames; ++i) {
        const char* expName = reinterpret_cast<const char*>(base + names[i]);
        if (strcmp(expName, name) == 0) {
            uint32_t rva = funcs[ords[i]];
            if (rva >= expDir.VirtualAddress && rva < expDir.VirtualAddress + expDir.Size) {
                return reinterpret_cast<void*>(GetProcAddress(mod, name));
            }
            return reinterpret_cast<void*>(base + rva);
        }
    }
    return nullptr;
}

bool ResolveInstanceFieldOffset(void* object, const char* fieldName, uint32_t* outOffset) {
    if (!outOffset) return false;
    *outOffset = 0;
    if (!g_api.initialized || !fieldName || !*fieldName ||
        !g_api.class_get_field_from_name || !g_api.field_get_offset) return false;
    Il2CppClass* klass = CheckedObjectClass(object);
    if (!klass) return false;

    const size_t baseHash = HashFieldKey(klass, fieldName);
    const size_t nameLen = std::strlen(fieldName);
    const bool cacheable = (nameLen < sizeof(FieldCacheEntry::name));
    if (cacheable) {
        AcquireSRWLockShared(&g_fieldLock);
        if (g_fieldCacheBase == g_api.base) {
            for (size_t probe = 0; probe < 8; ++probe) {
                const auto& slot = g_fieldCache[(baseHash + probe) & (kFieldCacheSlots - 1)];
                if (!slot.klass) break;
                if (slot.klass == klass &&
                    (slot.namePtr == fieldName || std::strcmp(slot.name, fieldName) == 0)) {
                    *outOffset = slot.offset;
                    ReleaseSRWLockShared(&g_fieldLock);
                    return true;
                }
            }
        }
        ReleaseSRWLockShared(&g_fieldLock);
    }

    uint32_t offset = 0;
    if (!QueryFieldOffset(klass, fieldName, &offset)) return false;

    if (cacheable) {
        AcquireSRWLockExclusive(&g_fieldLock);
        if (g_fieldCacheBase != g_api.base) {
            g_fieldCache.fill({});
            g_fieldCacheBase = g_api.base;
        }
        size_t targetIdx = (baseHash) & (kFieldCacheSlots - 1);
        for (size_t probe = 0; probe < 8; ++probe) {
            const size_t idx = (baseHash + probe) & (kFieldCacheSlots - 1);
            if (!g_fieldCache[idx].klass ||
                (g_fieldCache[idx].klass == klass && std::strcmp(g_fieldCache[idx].name, fieldName) == 0)) {
                targetIdx = idx;
                break;
            }
        }
        auto& dst = g_fieldCache[targetIdx];
        dst.klass = klass;
        dst.namePtr = fieldName;
        std::memcpy(dst.name, fieldName, nameLen + 1);
        dst.offset = offset;
        ReleaseSRWLockExclusive(&g_fieldLock);
    }
    *outOffset = offset;
    return true;
}

bool ReadInstancePointer(void* object, const char* fieldName, void** outValue) {
    return ReadInstanceField<void*>(object, fieldName, outValue);
}


uintptr_t ResolveModuleByVirtualQuery(const char* exportName) {
    if (!exportName) return 0;
    SYSTEM_INFO si{};
    GetSystemInfo(&si);
    uintptr_t cursor = reinterpret_cast<uintptr_t>(si.lpMinimumApplicationAddress);
    const uintptr_t limit = reinterpret_cast<uintptr_t>(si.lpMaximumApplicationAddress);
    while (cursor < limit) {
        MEMORY_BASIC_INFORMATION mbi{};
        if (VirtualQuery(reinterpret_cast<LPCVOID>(cursor), &mbi, sizeof(mbi)) == 0) break;
        const uintptr_t next = reinterpret_cast<uintptr_t>(mbi.BaseAddress) + mbi.RegionSize;
        if (next <= cursor) break;
        cursor = next;

        if (mbi.State != MEM_COMMIT || mbi.Type != MEM_IMAGE) continue;
        if (mbi.BaseAddress != mbi.AllocationBase) continue;
        if (mbi.Protect & (PAGE_GUARD | PAGE_NOACCESS)) continue;

        HMODULE candidate = reinterpret_cast<HMODULE>(mbi.BaseAddress);
        void* found = nullptr;
        if (RunGuarded([&]() { found = GetExportByName(candidate, exportName); }) && found) {
            return reinterpret_cast<uintptr_t>(candidate);
        }
    }
    return 0;
}

bool Initialize() {
    EnsureFaultGuard();
    if (g_api.initialized) return true;
    HMODULE ga = GetModuleHandleW(RR_WS(L"GameAssembly.dll"));
    if (!ga) ga = reinterpret_cast<HMODULE>(ResolveModuleByVirtualQuery(RR_S("il2cpp_domain_get")));
    if (!ga) {
        static std::atomic<bool> loggedModule{false};
        if (!loggedModule.exchange(true))
            diagnostics::Log("IL2CPP init: GameAssembly.dll not visible");
        return false;
    }

    g_api.base = reinterpret_cast<uintptr_t>(ga);
    g_status.gameAssemblyBase = g_api.base;
    g_status.unityPlayerBase = reinterpret_cast<uintptr_t>(GetModuleHandleW(RR_WS(L"UnityPlayer.dll")));
    g_status.dxgiBase = reinterpret_cast<uintptr_t>(GetModuleHandleW(RR_WS(L"dxgi.dll")));
    g_status.eosSdkBase = reinterpret_cast<uintptr_t>(GetModuleHandleW(RR_WS(L"EOSSDK-Win64-Shipping.dll")));

    auto res = [&](const char* name, auto& outFn) {
        void* p = GetExportByName(ga, name);
        if (!p) p = reinterpret_cast<void*>(GetProcAddress(ga, name));
        outFn = reinterpret_cast<std::decay_t<decltype(outFn)>>(p);
    };

    res(RR_S("il2cpp_domain_get"), g_api.domain_get);
    res(RR_S("il2cpp_domain_get_assemblies"), g_api.domain_get_assemblies);
    res(RR_S("il2cpp_assembly_get_image"), g_api.assembly_get_image);
    res(RR_S("il2cpp_image_get_name"), g_api.image_get_name);
    res(RR_S("il2cpp_class_from_name"), g_api.class_from_name);
    res(RR_S("il2cpp_class_get_method_from_name"), g_api.class_get_method_from_name);
    res(RR_S("il2cpp_class_get_field_from_name"), g_api.class_get_field_from_name);
    res(RR_S("il2cpp_field_get_offset"), g_api.field_get_offset);
    res(RR_S("il2cpp_runtime_invoke"), g_api.runtime_invoke);
    res(RR_S("il2cpp_thread_attach"), g_api.thread_attach);
    res(RR_S("il2cpp_thread_current"), g_api.thread_current);
    res(RR_S("il2cpp_thread_detach"), g_api.thread_detach);
    res(RR_S("il2cpp_class_get_type"), g_api.class_get_type);
    res(RR_S("il2cpp_type_get_object"), g_api.type_get_object);
    res(RR_S("il2cpp_resolve_icall"), g_api.resolve_icall);
    res(RR_S("il2cpp_object_get_class"), g_api.object_get_class);
    res(RR_S("il2cpp_class_get_name"), g_api.class_get_name);
    res(RR_S("il2cpp_class_get_namespace"), g_api.class_get_namespace);

    if (!g_api.domain_get || !g_api.domain_get_assemblies || !g_api.class_from_name ||
        !g_api.assembly_get_image || !g_api.image_get_name ||
        !g_api.class_get_method_from_name || !g_api.thread_attach || !g_api.thread_detach) {
        static std::atomic<bool> loggedExports{false};
        if (!loggedExports.exchange(true))
            diagnostics::Log("IL2CPP init: required exports missing");
        return false;
    }

    Il2CppDomain* dom = g_api.domain_get();
    if (!dom) {
        static std::atomic<bool> loggedDomain{false};
        if (!loggedDomain.exchange(true))
            diagnostics::Log("IL2CPP init: domain_get returned null");
        return false;
    }

    // A CreateThread worker is not automatically registered with the managed runtime.
    // Use the exported domain API rather than a build-specific internal global.
    if (!g_ownedThread && (!g_api.thread_current || !g_api.thread_current())) {
        g_ownedThread = g_api.thread_attach(dom);
        if (!g_ownedThread) {
            static std::atomic<bool> loggedAttach{false};
            if (!loggedAttach.exchange(true))
                diagnostics::Log("IL2CPP init: thread_attach failed");
            return false;
        }
    }

    size_t asmCount = 0;
    const Il2CppAssembly** assemblies = g_api.domain_get_assemblies(dom, &asmCount);
    if (!assemblies || asmCount == 0) {
        static std::atomic<bool> loggedAssemblies{false};
        if (!loggedAssemblies.exchange(true))
            diagnostics::Log("IL2CPP init: domain_get_assemblies returned %llu",
                             (unsigned long long)asmCount);
        return false;
    }

    g_api.initialized = true;
    return true;
}

void DetachWorkerThread() {
    if (g_ownedThread && g_api.thread_detach) {
        g_api.thread_detach(g_ownedThread);
        g_ownedThread = nullptr;
    }
}

const Il2CppImage* FindImage(const char* nameOrStem) {
    if (!g_api.initialized || !nameOrStem) return nullptr;
    struct CachedImage {
        char name[64]{};
        const Il2CppImage* image = nullptr;
    };
    static std::mutex s_imageCacheMutex;
    static std::atomic<uintptr_t> s_cachedBase{0};
    static CachedImage s_imageCache[32]{};
    static std::atomic<size_t> s_imageCacheCount{0};
    if (s_cachedBase.load(std::memory_order_acquire) != g_api.base) {
        std::lock_guard<std::mutex> lock(s_imageCacheMutex);
        if (s_cachedBase.load(std::memory_order_relaxed) != g_api.base) {
            s_imageCacheCount.store(0, std::memory_order_release);
            s_cachedBase.store(g_api.base, std::memory_order_release);
        }
    }
    const size_t cacheCount = s_imageCacheCount.load(std::memory_order_acquire);
    for (size_t i = 0; i < cacheCount && i < std::size(s_imageCache); ++i) {
        if (_stricmp(s_imageCache[i].name, nameOrStem) == 0)
            return s_imageCache[i].image;
    }

    Il2CppDomain* dom = g_api.domain_get();
    if (!dom) return nullptr;

    size_t count = 0;
    const Il2CppAssembly** assemblies = g_api.domain_get_assemblies(dom, &count);
    if (!assemblies || count == 0) return nullptr;

    for (size_t i = 0; i < count; ++i) {
        const Il2CppImage* img = g_api.assembly_get_image(assemblies[i]);
        if (!img) continue;
        const char* imgName = g_api.image_get_name ? g_api.image_get_name(img) : nullptr;
        if (MatchesImageName(imgName, nameOrStem)) {
            {
                std::lock_guard<std::mutex> lock(s_imageCacheMutex);
                if (s_cachedBase.load(std::memory_order_relaxed) != g_api.base) {
                    s_imageCacheCount.store(0, std::memory_order_release);
                    s_cachedBase.store(g_api.base, std::memory_order_release);
                }
                const size_t index = s_imageCacheCount.load(std::memory_order_relaxed);
                if (index < std::size(s_imageCache)) {
                    std::snprintf(s_imageCache[index].name,
                                  sizeof(s_imageCache[index].name), "%s", nameOrStem);
                    s_imageCache[index].image = img;
                    s_imageCacheCount.store(index + 1, std::memory_order_release);
                }
            }
            return img;
        }
    }
    return nullptr;
}

Il2CppClass* FindClass(const char* imageName, const char* ns, const char* className) {
    if (!g_api.initialized || !className) return nullptr;
    const Il2CppImage* img = FindImage(imageName);
    if (!img) return nullptr;
    return g_api.class_from_name(img, ns ? ns : "", className);
}

Il2CppClass* FindClassAnyImage(const char* ns, const char* className) {
    if (!g_api.initialized || !className) return nullptr;
    Il2CppDomain* dom = g_api.domain_get();
    if (!dom) return nullptr;

    size_t count = 0;
    const Il2CppAssembly** assemblies = g_api.domain_get_assemblies(dom, &count);
    if (!assemblies || count == 0) return nullptr;
    for (size_t i = 0; i < count; ++i) {
        const Il2CppImage* img = g_api.assembly_get_image(assemblies[i]);
        if (!img) continue;
        Il2CppClass* cls = g_api.class_from_name(img, ns ? ns : "", className);
        if (cls) return cls;
    }
    return nullptr;
}

const MethodInfo* FindMethod(Il2CppClass* klass, const char* name, int argCount) {
    if (!g_api.initialized || !klass || !name || !g_api.class_get_method_from_name)
        return nullptr;
    if (argCount >= 0) {
        return g_api.class_get_method_from_name(klass, name, argCount);
    }
    for (int i = 0; i <= 10; ++i) {
        const MethodInfo* m = g_api.class_get_method_from_name(klass, name, i);
        if (m) return m;
    }
    return nullptr;
}

void* GetMethodPointer(const MethodInfo* method) {
    void* ptr = nullptr;
    if (!method) return nullptr;
    SafeReadPtr(reinterpret_cast<const uint8_t*>(method) + offsets::il2cpp::MethodInfo_MethodPointer, &ptr);
    if (!ptr) {
        // Some virtual/interface methods carry their entry point in the
        // virtualMethodPointer slot while methodPointer is null.
        SafeReadPtr(reinterpret_cast<const uint8_t*>(method) + offsets::il2cpp::MethodInfo_VirtualMethodPointer, &ptr);
    }
    return ptr;
}

bool UnityObjectAlive(void* object) {
    if (!object) return false;
    Il2CppClass* klass = nullptr;
    if (!SafeReadPtr(object, reinterpret_cast<void**>(&klass)) || !klass) return false;
    // Real UnityEngine.Object wrappers (and subclasses) carry m_CachedPtr at
    // +0x10; engine wrappers throw NullReferenceException once it is cleared
    // by scene teardown. Plain managed objects/test doubles lack the field
    // and are treated as alive.
    static std::atomic<Il2CppClass*> cachedKlass{nullptr};
    static std::atomic<int> cachedState{0};   // 0 unknown, 1 has ptr, -1 no field
    int state = cachedKlass.load(std::memory_order_acquire) == klass
        ? cachedState.load(std::memory_order_relaxed) : 0;
    if (state == 0) {
        const bool hasField = g_api.class_get_field_from_name &&
            g_api.class_get_field_from_name(klass, RR_S("m_CachedPtr")) != nullptr;
        state = hasField ? 1 : -1;
        cachedKlass.store(klass, std::memory_order_release);
        cachedState.store(state, std::memory_order_relaxed);
    }
    if (state < 0) return true;
    void* native = nullptr;
    if (!SafeReadPtr(reinterpret_cast<const uint8_t*>(object) + 0x10, &native)) return false;
    return native != nullptr;
}

bool SetMethodPointer(const MethodInfo* method, void* newPtr, void** outOrigPtr) {
    // Metadata pointer rewrites are a protected-launch invariant break: refuse
    // at the sink even if a new caller forgets the call-site gate.
    if (g_cfg.protectedLaunch) return false;
    if (!method || !newPtr) return false;
    auto target = const_cast<uint8_t*>(reinterpret_cast<const uint8_t*>(method) + offsets::il2cpp::MethodInfo_MethodPointer);
    void* original = nullptr;
    if (!hooks::InstallPointerHook(reinterpret_cast<void**>(target), newPtr, &original)) return false;
    if (outOrigPtr && !*outOrigPtr) *outOrigPtr = original;
    return true;
}

bool PatchClassVirtualSlot(Il2CppClass* implClass, const MethodInfo* expectedMethod,
    void* newPtr, void** outOrigPtr) {
    if (!implClass || !expectedMethod || !newPtr) return false;
    void* expectedOriginal = outOrigPtr && *outOrigPtr ? *outOrigPtr : GetMethodPointer(expectedMethod);
    if (!expectedOriginal || expectedOriginal == newPtr) return false;

    MEMORY_BASIC_INFORMATION mbi{};
    if (!VirtualQuery(implClass, &mbi, sizeof(mbi)) ||
        mbi.State != MEM_COMMIT ||
        (mbi.Protect & (PAGE_GUARD | PAGE_NOACCESS)) != 0 ||
        (mbi.Protect & (PAGE_EXECUTE | PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY)) != 0) {
        return false;
    }

    const uintptr_t base = reinterpret_cast<uintptr_t>(implClass);
    const uintptr_t regionEnd = reinterpret_cast<uintptr_t>(mbi.BaseAddress) + mbi.RegionSize;
    if (regionEnd <= base + 0x100 + sizeof(VirtualInvokeData)) return false;

    const size_t maxBytes = regionEnd - base;
    const size_t scanLimit = maxBytes < 0x1800 ? maxBytes : 0x1800;

    bool patchedAny = false;
    bool alreadyPatched = false;
    for (size_t offset = 0x100; offset + sizeof(VirtualInvokeData) <= scanLimit; offset += sizeof(void*)) {
        auto* slot = reinterpret_cast<VirtualInvokeData*>(base + offset);
        void* slotPtr = nullptr;
        const MethodInfo* slotMethod = nullptr;
        if (!SafeReadPtr(&slot->methodPtr, &slotPtr) ||
            !SafeRead<const MethodInfo*>(slot, offsetof(VirtualInvokeData, method), &slotMethod)) {
            break;
        }
        if (slotMethod != expectedMethod) continue;
        if (slotPtr == newPtr) {
            alreadyPatched = true;
            if (outOrigPtr && !*outOrigPtr) *outOrigPtr = expectedOriginal;
            continue;
        }
        if (slotPtr != expectedOriginal) continue;
        void* installedOriginal = nullptr;
        if (hooks::InstallPointerHook(&slot->methodPtr, newPtr, &installedOriginal)) {
            if (outOrigPtr && !*outOrigPtr) *outOrigPtr = installedOriginal;
            patchedAny = true;
        }
    }
    return patchedAny || alreadyPatched;
}

bool PatchClassInterfaceSlot(Il2CppClass* implClass, Il2CppClass* ifaceClass, uint32_t slotIndex,
    void* newPtr, void** outOrigPtr, const MethodInfo* expectedMethod) {
    if (!implClass || !ifaceClass || !newPtr || slotIndex >= 256) return false;
    if (!expectedMethod) {
        static std::atomic<bool> reported{false};
        if (!reported.exchange(true))
            diagnostics::Log("Interface slot left unchanged: expected implementation metadata was not supplied");
        return false;
    }
    void* expectedOriginal = outOrigPtr && *outOrigPtr ? *outOrigPtr : GetMethodPointer(expectedMethod);
    if (!expectedOriginal || expectedOriginal == newPtr) return false;

    uint16_t ifaceCount = 0;
    Il2CppRuntimeInterfaceOffsetPair* pairs = nullptr;
    const bool headerReadable =
        SafeRead<uint16_t>(implClass, offsets::il2cpp::Class_InterfaceOffsetsCount, &ifaceCount) &&
        SafeReadPtr(reinterpret_cast<const uint8_t*>(implClass) + offsets::il2cpp::Class_InterfaceOffsets, reinterpret_cast<void**>(&pairs)) &&
        pairs && ifaceCount > 0 && ifaceCount <= 256;

    if (headerReadable) {
        for (uint16_t i = 0; i < ifaceCount; ++i) {
            Il2CppClass* entryIface = nullptr;
            int32_t offset = 0;
            if (!SafeReadPtr(&pairs[i].interfaceType, reinterpret_cast<void**>(&entryIface))) break;
            if (entryIface == ifaceClass) {
                if (!SafeRead<int32_t>(&pairs[i], offsetof(Il2CppRuntimeInterfaceOffsetPair, offset), &offset))
                    return false;
                if (offset < 0 || offset > 4096) return false;

                auto vtable = reinterpret_cast<VirtualInvokeData*>(
                    reinterpret_cast<uintptr_t>(implClass) + offsets::il2cpp::Class_Vtable);
                VirtualInvokeData* slot = &vtable[static_cast<uint32_t>(offset) + slotIndex];

                void* oldPtr = nullptr;
                const MethodInfo* slotMethod = nullptr;
                if (!SafeRead<const MethodInfo*>(slot, offsetof(VirtualInvokeData, method), &slotMethod) ||
                    !SafeReadPtr(&slot->methodPtr, &oldPtr)) return false;
                if (oldPtr == newPtr && slotMethod == expectedMethod) {
                    return false;
                }
                // A readable address is insufficient: shifted class layouts can put
                // MethodInfo pointers where an older build placed native entry points.
                if (slotMethod != expectedMethod || oldPtr != expectedOriginal) {
                    uint8_t inited = 0;
                    const bool classReady = SafeRead<uint8_t>(implClass, offsets::il2cpp::Class_Initialized, &inited) && inited != 0;
                    if (classReady) {
                        static std::atomic<bool> reported{false};
                        if (!reported.exchange(true))
                            diagnostics::Log("Interface slot left unchanged: implementation descriptor or native entry point did not match");
                    }
                    return false;
                }
                void* installedOriginal = nullptr;
                if (!hooks::InstallPointerHook(&slot->methodPtr, newPtr, &installedOriginal)) return false;
                if (outOrigPtr && !*outOrigPtr) *outOrigPtr = installedOriginal;
                return true;
            }
        }
    }

    // Unity 6000.3.18f1 (Metadata v39) shifts Il2CppClass header offsets relative
    // to older layouts; when the fixed header table does not match, locate the
    // exact {methodPtr, MethodInfo*} vtable entry on the class heap directly.
    return PatchClassVirtualSlot(implClass, expectedMethod, newPtr, outOrigPtr);
}

void UpdateGamePointersOnMainThread(void* unityEntryHint) {
    g_status.mainTickCount++;

    // Stage all resolved pointers locally first and commit on completion so
    // the render thread never observes half-zeroed session state mid-frame.
    void* unityEntry = unityEntryHint;
    void* game = nullptr;
    void* gameModel = nullptr;
    void* battleModel = nullptr;
    void* entitiesModel = nullptr;
    void* physicsSceneModel = nullptr;
    void* safeDoorModel = nullptr;
    void* playerEntity = nullptr;
    void* playerRotInput = nullptr;
    void* clientChar = nullptr;
    void* serverChar = nullptr;
    void* mainCamera = nullptr;
    bool safeDoorUnlocked = false;

    auto clearFailed = [&]() {
        g_status.hasLocalPlayer = false;
        g_status.playerEntityId = 0;
        g_status.playerBodyValue = -1;
        g_status.playerBodyType = 0;
        g_status.playerPos = {};
        g_status.safeDoorUnlockedState = safeDoorUnlocked;
        g_status.mainCamera = nullptr;
        g_status.unityEntry = unityEntry;
        g_status.game = game;
        g_status.gameModel = gameModel;
        g_status.battleModel = battleModel;
        g_status.battleEntities = entitiesModel;
        g_status.locationSafeDoorModel = safeDoorModel;
        g_status.playerRotationInput = playerRotInput;
        g_status.physicsSceneModel = physicsSceneModel;
        g_status.playerEntity = playerEntity;
        g_status.clientCharacter = clientChar;
        g_status.battleCharacter = serverChar;
    };

    if (!g_api.initialized) {
        clearFailed();
        ReportPlayerBinding("Waiting for runtime model metadata.");
        return;
    }
    if (!g_api.object_get_class || !g_api.class_get_field_from_name || !g_api.field_get_offset) {
        clearFailed();
        ReportPlayerBinding("Runtime instance-field metadata APIs are unavailable.");
        return;
    }

    if (!unityEntry) {
        if (g_cfg.protectedLaunch) {
            static void* s_cachedEntry = nullptr;
            static unsigned long long s_lastResolve = 0;
            const unsigned long long now = GetTickCount64();
            if (s_cachedEntry && !CheckedObjectClass(s_cachedEntry)) {
                s_cachedEntry = nullptr;
            }
            if (!s_cachedEntry && now - s_lastResolve >= 2000) {
                s_lastResolve = now;
                Il2CppClass* entryCls = FindClass(RR_S("Game.dll"), RR_S("Start"), RR_S("UnityEntry"));
                if (entryCls) {
                    RunGuarded([&]() { s_cachedEntry = FindFirstObjectOfClass(entryCls); });
                }
            }
            unityEntry = s_cachedEntry;
        } else {
            Il2CppClass* entryCls = FindClass(RR_S("Game.dll"), RR_S("Start"), RR_S("UnityEntry"));
            if (entryCls) {
                RunGuarded([&]() { unityEntry = FindFirstObjectOfClass(entryCls); });
            }
        }
    }
    if (!unityEntry) {
        clearFailed();
        ReportPlayerBinding("Waiting for UnityEntry.");
        return;
    }

    if (!RequiredModelPointer(unityEntry, RR_S("_game"), &game, "Waiting for UnityEntry game field.")) {
        clearFailed();
        return;
    }
    if (!RequiredModelPointer(game, RR_S("<GameModel>k__BackingField"), &gameModel, "Waiting for game model field.")) {
        clearFailed();
        return;
    }
    if (!RequiredModelPointer(gameModel, RR_S("_battleModel"), &battleModel, "Waiting for battle model field.")) {
        clearFailed();
        return;
    }
    if (!RequiredModelPointer(battleModel, RR_S("<BattleEntitiesModel>k__BackingField"), &entitiesModel,
            "Waiting for battle entities field.")) {
        clearFailed();
        return;
    }
    ReadInstancePointer(battleModel, RR_S("LocationSafeDoorModel"), &safeDoorModel);
    ReadInstancePointer(battleModel, RR_S("<PlayerRotationInput>k__BackingField"), &playerRotInput);

    if (safeDoorModel && g_api.base) {
        using fnGetUnlocked = bool (*)(void*, const void*);
        Il2CppClass* klass = nullptr;
        SafeReadPtr(safeDoorModel, reinterpret_cast<void**>(&klass));
        const MethodInfo* getter = FindMethod(klass, RR_S("get_IsUnlocked"), 0);
        auto fn = reinterpret_cast<fnGetUnlocked>(GetMethodPointer(getter));
        if (fn) {
            RunGuarded([&]() { safeDoorUnlocked = fn(safeDoorModel, getter); });
        }
    }

    ReadInstancePointer(entitiesModel, RR_S("_physicsSceneModel"), &physicsSceneModel);
    if (!RequiredModelPointer(entitiesModel, RR_S("<Player>k__BackingField"), &playerEntity,
            "Waiting for local actor entity field.")) {
        clearFailed();
        return;
    }

    ReadInstancePointer(playerEntity, RR_S("<ClientModel>k__BackingField"), &clientChar);
    if (!RequiredModelPointer(playerEntity, RR_S("<ServerModel>k__BackingField"), &serverChar,
            "Waiting for local character model field.")) {
        clearFailed();
        return;
    }

    int32_t playerEntityId = 0;
    int32_t playerBodyValue = -1;
    uint8_t playerBodyType = 0;
    if (!ReadInstanceField<int32_t>(serverChar, RR_S("<Id>k__BackingField"), &playerEntityId)) {
        clearFailed();
        ReportPlayerBinding("Local character identity field is unavailable.");
        return;
    }

    void* bodyIdModel = nullptr;
    if (ReadInstancePointer(serverChar, RR_S("<BodyIdModel>k__BackingField"), &bodyIdModel) && bodyIdModel) {
        int32_t bodyValue = -1;
        uint8_t bodyType = 0;
        uint32_t bodyOffset = 0;
        if (ResolveInstanceFieldOffset(bodyIdModel, RR_S("<Value>k__BackingField"), &bodyOffset) &&
            SafeRead<int32_t>(bodyIdModel, bodyOffset, &bodyValue) && bodyValue >= 0 &&
            SafeRead<uint8_t>(bodyIdModel, bodyOffset + sizeof(int32_t), &bodyType)) {
            playerBodyValue = bodyValue;
            playerBodyType = bodyType;
        }
    }

    void* transformModel = nullptr;
    if (!RequiredModelPointer(serverChar, RR_S("<Transform>k__BackingField"), &transformModel,
            "Waiting for local character transform field.")) {
        clearFailed();
        return;
    }
    Vec3 position{};
    if (!ReadTransformPos(transformModel, position)) {
        clearFailed();
        ReportPlayerBinding("Local character transform is unreadable.");
        return;
    }

    if (g_api.base) {
        using fnCamMain = void* (*)(const void*);
        static uintptr_t cameraBase = 0;
        static const MethodInfo* cameraMain = nullptr;
        if (cameraBase != g_api.base) {
            cameraBase = g_api.base;
            cameraMain = nullptr;
        }
        if (!cameraMain) cameraMain = FindMethod(
            FindClass(RR_S("UnityEngine.CoreModule.dll"), RR_S("UnityEngine"), RR_S("Camera")), RR_S("get_main"), 0);
        auto fnCam = reinterpret_cast<fnCamMain>(GetMethodPointer(cameraMain));
        if (fnCam) {
            RunGuarded([&]() { mainCamera = fnCam(cameraMain); });
        }
    }

    // Commit complete snapshot without transient null windows.
    g_status.unityEntry = unityEntry;
    g_status.game = game;
    g_status.gameModel = gameModel;
    g_status.battleModel = battleModel;
    g_status.battleEntities = entitiesModel;
    g_status.locationSafeDoorModel = safeDoorModel;
    g_status.safeDoorUnlockedState = safeDoorUnlocked;
    g_status.playerRotationInput = playerRotInput;
    g_status.physicsSceneModel = physicsSceneModel;
    g_status.playerEntity = playerEntity;
    g_status.clientCharacter = clientChar;
    g_status.battleCharacter = serverChar;
    g_status.playerEntityId = playerEntityId;
    g_status.playerBodyValue = playerBodyValue;
    g_status.playerBodyType = playerBodyType;
    g_status.playerPos = position;
    g_status.mainCamera = mainCamera;
    g_status.hasLocalPlayer = true;

    ReportPlayerBinding(g_status.mainCamera ? "Local actor and view resolved." : "Local actor resolved; waiting for view.");
}

void ForceCursorMenuState(bool menuOpen) {
    if (!g_api.initialized || !g_api.base) return;
    static uintptr_t s_base = 0;
    static const MethodInfo* s_setVisible = nullptr;
    static const MethodInfo* s_setLockState = nullptr;
    if (s_base != g_api.base) {
        s_base = g_api.base;
        s_setVisible = nullptr;
        s_setLockState = nullptr;
    }
    if (!s_setVisible || !s_setLockState) {
        Il2CppClass* cursorCls = FindClass(RR_S("UnityEngine.CoreModule.dll"), RR_S("UnityEngine"), RR_S("Cursor"));
        if (cursorCls) {
            if (!s_setVisible) s_setVisible = FindMethod(cursorCls, RR_S("set_visible"), 1);
            if (!s_setLockState) s_setLockState = FindMethod(cursorCls, RR_S("set_lockState"), 1);
        }
    }

    using fnSetBool = void (*)(bool, const void*);
    using fnSetInt = void (*)(int32_t, const void*);

    void* pVis = s_setVisible ? GetMethodPointer(s_setVisible) : reinterpret_cast<void*>(g_api.base + offsets::rva::Cursor_set_visible);
    void* pLock = s_setLockState ? GetMethodPointer(s_setLockState) : reinterpret_cast<void*>(g_api.base + offsets::rva::Cursor_set_lockState);

    RunGuarded([&]() {
        if (menuOpen) {
            if (pLock) reinterpret_cast<fnSetInt>(pLock)(0, s_setLockState);
            if (pVis) reinterpret_cast<fnSetBool>(pVis)(true, s_setVisible);
        } else {
            if (pLock) reinterpret_cast<fnSetInt>(pLock)(1, s_setLockState);
            if (pVis) reinterpret_cast<fnSetBool>(pVis)(false, s_setVisible);
        }
    });
}

bool GetMainCameraBasis(Vec3& outForward, Vec3& outRight, Vec3& outUp, Vec3& outCamPos) {
    outForward = outRight = outUp = outCamPos = {};
    void* cam = g_status.mainCamera;
    if (!g_api.initialized || !g_api.base || !cam) return false;

    static uintptr_t s_base = 0;
    static const MethodInfo* s_getTransform = nullptr;
    static const MethodInfo* s_getForward = nullptr;
    static const MethodInfo* s_getRight = nullptr;
    static const MethodInfo* s_getPosition = nullptr;
    if (s_base != g_api.base) {
        s_base = g_api.base;
        s_getTransform = s_getForward = s_getRight = s_getPosition = nullptr;
    }
    if (!s_getTransform || !s_getForward || !s_getRight || !s_getPosition) {
        Il2CppClass* compCls = FindClass(RR_S("UnityEngine.CoreModule.dll"), RR_S("UnityEngine"), RR_S("Component"));
        Il2CppClass* trCls = FindClass(RR_S("UnityEngine.CoreModule.dll"), RR_S("UnityEngine"), RR_S("Transform"));
        if (compCls && !s_getTransform) s_getTransform = FindMethod(compCls, RR_S("get_transform"), 0);
        if (trCls) {
            if (!s_getForward) s_getForward = FindMethod(trCls, RR_S("get_forward"), 0);
            if (!s_getRight) s_getRight = FindMethod(trCls, RR_S("get_right"), 0);
            if (!s_getPosition) s_getPosition = FindMethod(trCls, RR_S("get_position"), 0);
        }
    }

    if (!s_getTransform) return false;
    using fnGetTr = void* (*)(void*, const void*);
    void* pGetTr = GetMethodPointer(s_getTransform);
    if (!pGetTr) return false;

    void* tr = nullptr;
    if (!RunGuarded([&]() { tr = reinterpret_cast<fnGetTr>(pGetTr)(cam, s_getTransform); }) || !tr)
        return false;

    // Transform::get_forward / get_right / get_position pass sret Vec3* in rcx and Transform* in rdx
    using fnGetVec3Sret = Vec3* (*)(Vec3*, void*, const void*);
    auto pFwd = reinterpret_cast<fnGetVec3Sret>(
        s_getForward ? GetMethodPointer(s_getForward) : reinterpret_cast<void*>(g_api.base + offsets::rva::Transform_get_forward));
    auto pRight = reinterpret_cast<fnGetVec3Sret>(
        s_getRight ? GetMethodPointer(s_getRight) : reinterpret_cast<void*>(g_api.base + offsets::rva::Transform_get_right));
    auto pPos = reinterpret_cast<fnGetVec3Sret>(
        s_getPosition ? GetMethodPointer(s_getPosition) : reinterpret_cast<void*>(g_api.base + offsets::rva::Transform_get_position));

    if (!pFwd || !pRight || !pPos) return false;

    if (!RunGuarded([&]() {
        pFwd(&outForward, tr, s_getForward);
        pRight(&outRight, tr, s_getRight);
        pPos(&outCamPos, tr, s_getPosition);
    })) {
        outForward = outRight = outUp = outCamPos = {};
        return false;
    }

    auto finite = [](const Vec3& value) {
        return std::isfinite(value.x) && std::isfinite(value.y) && std::isfinite(value.z);
    };
    if (!finite(outForward) || !finite(outRight) || !finite(outCamPos)) {
        outForward = outRight = outUp = outCamPos = {};
        return false;
    }
    outUp = Vec3{ 0.0f, 1.0f, 0.0f };
    return true;
}

void* GetInterfaceMethodPointer(void* obj, Il2CppClass* ifaceClass, uint32_t slotIndex) {
    if (!obj || !ifaceClass) return nullptr;
    Il2CppClass* implClass = nullptr;
    if (!SafeReadPtr(obj, reinterpret_cast<void**>(&implClass)) || !implClass) return nullptr;

    uint16_t ifaceCount = 0;
    Il2CppRuntimeInterfaceOffsetPair* pairs = nullptr;
    if (!SafeRead<uint16_t>(implClass, offsets::il2cpp::Class_InterfaceOffsetsCount, &ifaceCount)) return nullptr;
    if (!SafeReadPtr(reinterpret_cast<const uint8_t*>(implClass) + offsets::il2cpp::Class_InterfaceOffsets, reinterpret_cast<void**>(&pairs)))
        return nullptr;
    if (!pairs || ifaceCount == 0 || ifaceCount > 256) return nullptr;

    for (uint16_t i = 0; i < ifaceCount; ++i) {
        Il2CppClass* entryIface = nullptr;
        int32_t offset = 0;
        if (!SafeReadPtr(&pairs[i].interfaceType, reinterpret_cast<void**>(&entryIface))) break;
        if (entryIface == ifaceClass) {
            if (!SafeRead<int32_t>(&pairs[i], offsetof(Il2CppRuntimeInterfaceOffsetPair, offset), &offset)) return nullptr;
            if (offset < 0 || offset > 4096) return nullptr;
            auto vtable = reinterpret_cast<const VirtualInvokeData*>(
                reinterpret_cast<uintptr_t>(implClass) + offsets::il2cpp::Class_Vtable);
            void* fn = nullptr;
            if (SafeReadPtr(&vtable[static_cast<uint32_t>(offset) + slotIndex].methodPtr, &fn)) {
                return fn;
            }
            return nullptr;
        }
    }
    return nullptr;
}

bool GetInterfaceMethodSlot(void* obj, const char* ifaceNamePrefix, uint32_t slotIndex, void** outFn, const MethodInfo** outMethod) {
    if (outFn) *outFn = nullptr;
    if (outMethod) *outMethod = nullptr;
    if (!obj || !ifaceNamePrefix) return false;

    Il2CppClass* implClass = nullptr;
    if (!SafeReadPtr(obj, reinterpret_cast<void**>(&implClass)) || !implClass) return false;

    uint16_t ifaceCount = 0;
    Il2CppRuntimeInterfaceOffsetPair* pairs = nullptr;
    if (!SafeRead<uint16_t>(implClass, offsets::il2cpp::Class_InterfaceOffsetsCount, &ifaceCount)) return false;
    if (!SafeReadPtr(reinterpret_cast<const uint8_t*>(implClass) + offsets::il2cpp::Class_InterfaceOffsets, reinterpret_cast<void**>(&pairs)))
        return false;
    if (!pairs || ifaceCount == 0 || ifaceCount > 256) return false;

    size_t prefixLen = strlen(ifaceNamePrefix);
    for (uint16_t i = 0; i < ifaceCount; ++i) {
        Il2CppClass* entryIface = nullptr;
        if (!SafeReadPtr(&pairs[i].interfaceType, reinterpret_cast<void**>(&entryIface)) || !entryIface) break;

        const char* ifaceName = g_api.class_get_name ? g_api.class_get_name(entryIface) : nullptr;
        if (!ifaceName) continue;
        if (_strnicmp(ifaceName, ifaceNamePrefix, prefixLen) == 0 &&
            (ifaceName[prefixLen] == '\0' || ifaceName[prefixLen] == '`')) {
            int32_t offset = 0;
            if (!SafeRead<int32_t>(&pairs[i], offsetof(Il2CppRuntimeInterfaceOffsetPair, offset), &offset)) return false;
            if (offset < 0 || offset > 4096) return false;

            auto vtable = reinterpret_cast<const VirtualInvokeData*>(
                reinterpret_cast<uintptr_t>(implClass) + offsets::il2cpp::Class_Vtable);
            void* fn = nullptr;
            const MethodInfo* m = nullptr;
            if (SafeReadPtr(&vtable[static_cast<uint32_t>(offset) + slotIndex].methodPtr, &fn) && fn) {
                SafeRead<const MethodInfo*>(&vtable[static_cast<uint32_t>(offset) + slotIndex],
                    static_cast<uint32_t>(offsetof(VirtualInvokeData, method)), &m);
                if (outFn) *outFn = fn;
                if (outMethod) *outMethod = m;
                return true;
            }
            return false;
        }
    }
    return false;
}

bool ReadTransformPos(void* transformObj, Vec3& outPos) {
    outPos = {};
    if (!transformObj || !g_api.initialized) return false;

    Vec3 pos{};
    if (ReadInstanceField<float>(transformObj, RR_S("<X>k__BackingField"), &pos.x) &&
        ReadInstanceField<float>(transformObj, RR_S("<Y>k__BackingField"), &pos.y) &&
        ReadInstanceField<float>(transformObj, RR_S("<Z>k__BackingField"), &pos.z)) {
        if (!std::isfinite(pos.x) || !std::isfinite(pos.y) || !std::isfinite(pos.z)) return false;
        outPos = pos;
        return true;
    }

    Il2CppClass* klass = CheckedObjectClass(transformObj);
    if (!klass) return false;
    const MethodInfo* mX = FindMethod(klass, RR_S("get_X"), 0);
    const MethodInfo* mY = FindMethod(klass, RR_S("get_Y"), 0);
    const MethodInfo* mZ = FindMethod(klass, RR_S("get_Z"), 0);
    void* fnX = mX ? GetMethodPointer(mX) : nullptr;
    void* fnY = mY ? GetMethodPointer(mY) : nullptr;
    void* fnZ = mZ ? GetMethodPointer(mZ) : nullptr;

    if (!fnX || !fnY || !fnZ) return false;

    using fnGetCoord = float (*)(void*, const void*);
    if (!RunGuarded([&]() {
        pos.x = reinterpret_cast<fnGetCoord>(fnX)(transformObj, mX);
        pos.y = reinterpret_cast<fnGetCoord>(fnY)(transformObj, mY);
        pos.z = reinterpret_cast<fnGetCoord>(fnZ)(transformObj, mZ);
    })) {
        return false;
    }
    if (!std::isfinite(pos.x) || !std::isfinite(pos.y) || !std::isfinite(pos.z)) return false;
    outPos = pos;
    return true;
}

bool WriteTransformPos(void* transformObj, const Vec3& pos) {
    if (!transformObj || !g_api.initialized) return false;
    if (!std::isfinite(pos.x) || !std::isfinite(pos.y) || !std::isfinite(pos.z)) return false;

    static uintptr_t s_base = 0;
    static Il2CppClass* s_charTrCls = nullptr;
    static Il2CppClass* s_trCls = nullptr;
    if (s_base != g_api.base) {
        s_base = g_api.base;
        s_charTrCls = nullptr;
        s_trCls = nullptr;
    }
    if (!s_charTrCls) s_charTrCls = FindClass(RR_S("Models.dll"), RR_S("Models.Models.TransformModel"), RR_S("CharacterTransformModel"));
    if (!s_trCls) s_trCls = FindClass(RR_S("Models.dll"), RR_S("Models.Models.TransformModel"), RR_S("TransformModel"));

    Il2CppClass* klass = nullptr;
    if (!SafeReadPtr(transformObj, reinterpret_cast<void**>(&klass)) || !klass) return false;

    using fnSetPosXYZ = void (*)(void*, float, float, float, const void*);
    const MethodInfo* mSet = FindMethod(klass, RR_S("SetPosition"), 3);
    void* pSet = mSet ? GetMethodPointer(mSet) : nullptr;
    if (pSet) {
        return RunGuarded([&]() {
            reinterpret_cast<fnSetPosXYZ>(pSet)(transformObj, pos.x, pos.y, pos.z, mSet);
        });
    }
    if (s_charTrCls && klass == s_charTrCls && g_api.base) {
        auto fallbackSet = reinterpret_cast<fnSetPosXYZ>(g_api.base + offsets::rva::CharacterTransformModel_SetPosition_XYZ);
        return RunGuarded([&]() {
            fallbackSet(transformObj, pos.x, pos.y, pos.z, nullptr);
        });
    }

    if (s_trCls && klass == s_trCls && g_api.base) {
        auto fallbackSet = reinterpret_cast<fnSetPosXYZ>(g_api.base + offsets::rva::TransformModel_SetPosition_XYZ);
        return RunGuarded([&]() {
            fallbackSet(transformObj, pos.x, pos.y, pos.z, nullptr);
        });
    }

    void* fn = nullptr;
    const MethodInfo* m = nullptr;
    if (GetInterfaceMethodSlot(transformObj, RR_S("ITransformModel"), 0, &fn, &m) && fn) {
        return RunGuarded([&]() {
            reinterpret_cast<fnSetPosXYZ>(fn)(transformObj, pos.x, pos.y, pos.z, m);
        });
    }

    return false;
}

bool SetMainCameraFov(float fovDeg) {
    return SetCameraFov(g_status.mainCamera, fovDeg);
}

bool SetCameraFov(void* camera, float fovDeg) {
    if (!g_api.initialized || !g_api.base || !camera) return false;
    if (!std::isfinite(fovDeg) || fovDeg <= 0.0f || fovDeg >= 180.0f) return false;
    if (!UnityObjectAlive(camera)) return false;
    using fnSetFov = void (*)(void*, float, const void*);
    static uintptr_t s_base = 0;
    static const MethodInfo* setter = nullptr;
    if (s_base != g_api.base) { s_base = g_api.base; setter = nullptr; }
    if (!setter) setter = FindMethod(
        FindClass(RR_S("UnityEngine.CoreModule.dll"), RR_S("UnityEngine"), RR_S("Camera")), RR_S("set_fieldOfView"), 1);
    void* resolved = GetMethodPointer(setter);
    auto pSet = reinterpret_cast<fnSetFov>(resolved ? resolved :
        reinterpret_cast<void*>(g_api.base + offsets::rva::Camera_set_fieldOfView));
    return RunGuarded([&]() { pSet(camera, fovDeg, setter); });
}

bool GetMainCameraFov(float& outFov) {
    return GetCameraFov(g_status.mainCamera, outFov);
}

bool GetCameraFov(void* camera, float& outFov) {
    outFov = 0.0f;
    if (!g_api.initialized || !g_api.base || !camera) return false;
    if (!UnityObjectAlive(camera)) return false;
    static uintptr_t s_base = 0;
    static const MethodInfo* getter = nullptr;
    if (s_base != g_api.base) { s_base = g_api.base; getter = nullptr; }
    if (!getter) getter = FindMethod(
        FindClass(RR_S("UnityEngine.CoreModule.dll"), RR_S("UnityEngine"), RR_S("Camera")), RR_S("get_fieldOfView"), 0);
    void* resolved = GetMethodPointer(getter);
    using fnGetFov = float (*)(void*, const void*);
    auto pGet = reinterpret_cast<fnGetFov>(resolved ? resolved :
        reinterpret_cast<void*>(g_api.base + offsets::rva::Camera_get_fieldOfView));
    float value = 0.0f;
    if (!RunGuarded([&]() { value = pGet(camera, getter); })) return false;
    if (!std::isfinite(value) || value <= 0.0f || value >= 180.0f) return false;
    outFov = value;
    return true;
}

namespace {
enum class CamOp : uint8_t { ResetProj, GetProj, SetProj, SetNonJitterProj };
const MethodInfo* CameraMethod(CamOp op) {
    static uintptr_t s_base = 0;
    static const MethodInfo* s_reset = nullptr;
    static const MethodInfo* s_getProjection = nullptr;
    static const MethodInfo* s_setProjection = nullptr;
    static const MethodInfo* s_setNonJitteredProjection = nullptr;
    if (s_base != g_api.base) {
        s_base = g_api.base;
        s_reset = s_getProjection = s_setProjection = s_setNonJitteredProjection = nullptr;
    }
    const MethodInfo** slot = nullptr;
    switch (op) {
        case CamOp::ResetProj: slot = &s_reset; break;
        case CamOp::GetProj: slot = &s_getProjection; break;
        case CamOp::SetProj: slot = &s_setProjection; break;
        case CamOp::SetNonJitterProj: slot = &s_setNonJitteredProjection; break;
    }
    if (!slot) return nullptr;
    if (!*slot) {
        Il2CppClass* klass = FindClass(RR_S("UnityEngine.CoreModule.dll"), RR_S("UnityEngine"), RR_S("Camera"));
        if (klass) {
            switch (op) {
                case CamOp::ResetProj: *slot = FindMethod(klass, RR_S("ResetProjectionMatrix"), 0); break;
                case CamOp::GetProj: *slot = FindMethod(klass, RR_S("get_projectionMatrix"), 0); break;
                case CamOp::SetProj: *slot = FindMethod(klass, RR_S("set_projectionMatrix"), 1); break;
                case CamOp::SetNonJitterProj: *slot = FindMethod(klass, RR_S("set_nonJitteredProjectionMatrix"), 1); break;
            }
        }
    }
    return *slot;
}
} // namespace

bool ResetCameraProjectionMatrix(void* camera) {
    if (!g_api.initialized || !g_api.base || !camera) return false;
    if (!UnityObjectAlive(camera)) return false;
    const MethodInfo* method = CameraMethod(CamOp::ResetProj);
    void* fn = GetMethodPointer(method);
    if (!fn) return false;
    return RunGuarded([&]() { reinterpret_cast<void (*)(void*, const void*)>(fn)(camera, method); });
}

bool GetCameraProjectionMatrix(void* camera, Matrix4x4f& outMatrix) {
    outMatrix = {};
    if (!g_api.initialized || !g_api.base || !camera) return false;
    if (!UnityObjectAlive(camera)) return false;
    const MethodInfo* method = CameraMethod(CamOp::GetProj);
    void* fn = GetMethodPointer(method);
    if (!fn) return false;
    Matrix4x4f value{};
    if (!RunGuarded([&]() { value = reinterpret_cast<Matrix4x4f (*)(void*, const void*)>(fn)(camera, method); }))
        return false;
    const float* values = &value.m00;
    for (int i = 0; i < 16; ++i) {
        if (!std::isfinite(values[i])) return false;
    }
    outMatrix = value;
    return true;
}

bool SetCameraProjectionMatrix(void* camera, const Matrix4x4f& matrix) {
    if (!g_api.initialized || !g_api.base || !camera) return false;
    if (!UnityObjectAlive(camera)) return false;
    const MethodInfo* method = CameraMethod(CamOp::SetProj);
    void* fn = GetMethodPointer(method);
    if (!fn) return false;
    const bool ok = RunGuarded([&]() {
        reinterpret_cast<void (*)(void*, Matrix4x4f, const void*)>(fn)(camera, matrix, method);
    });
    if (!ok) return false;
    const MethodInfo* jitterMethod = CameraMethod(CamOp::SetNonJitterProj);
    void* jitterFn = GetMethodPointer(jitterMethod);
    if (jitterFn) {
        RunGuarded([&]() {
            reinterpret_cast<void (*)(void*, Matrix4x4f, const void*)>(jitterFn)(camera, matrix, jitterMethod);
        });
    }
    return true;
}

} // namespace rr::il2cpp

