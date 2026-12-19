#pragma once
#include "config.h"
#include "offsets.h"
#include <windows.h>
#include <array>
#include <atomic>
#include <cstdint>
#include <cstring>

namespace rr::il2cpp {

struct Il2CppDomain;
struct Il2CppAssembly;
struct Il2CppImage;
struct Il2CppClass;
struct MethodInfo;
struct FieldInfo;
struct Il2CppType;
struct Il2CppObject;
struct Il2CppThread;
struct Il2CppArray;

#pragma pack(push, 8)
struct Il2CppRuntimeInterfaceOffsetPair {
    Il2CppClass* interfaceType;
    int32_t offset;
    int32_t pad;
};

struct VirtualInvokeData {
    void* methodPtr;
    const MethodInfo* method;
};
#pragma pack(pop)

// Stack-live fault guard dispatcher. When il2cpp.cpp initializes the vectored
// exception handler, it publishes its stack-live invoker here so header-inline
// helpers (RunGuarded, SafeRead, SafeWrite) recover cleanly even in manually
// mapped builds that have no registered SEH unwind table.
using GuardInvokeFn = bool (*)(void (*fn)(void*), void* ctx);
inline std::atomic<GuardInvokeFn> g_guardInvokeFn{nullptr};

// True once this image is known NOT to be in the loader's module list (no
// registered .pdata, so __try is inert). Set at DllMain attach. All VEH-vs-SEH
// selection keys off this, never off protectedLaunch (which is policy, not
// unwind availability): Safe* helpers previously fell into dead __try in
// manually-mapped DIRECT launches.
inline std::atomic<bool> g_manualMapped{false};
inline bool UseVehGuard() {
    return g_manualMapped.load(std::memory_order_acquire) || rr::g_cfg.protectedLaunch;
}
inline bool DetectManualMapped(const void* self) {
    HMODULE h = nullptr;
    return !GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                               reinterpret_cast<LPCWSTR>(self), &h) || h == nullptr;
}

namespace detail {

constexpr uintptr_t kMinUserAddress = 0x10000ULL;
constexpr uintptr_t kMaxUserAddress = 0x00007FFFFFFEFFFFULL;

inline bool IsCanonicalUserRange(uintptr_t address, size_t bytes) {
    if (bytes == 0 || address < kMinUserAddress || address > kMaxUserAddress) return false;
    return bytes - 1 <= kMaxUserAddress - address;
}

struct PagePermSlot {
    uintptr_t page = 0;
    uint64_t epoch = 0;
    uint8_t perms = 0;
};

constexpr size_t kPageCacheSlots = 128;
inline SRWLOCK g_pageCacheLock = SRWLOCK_INIT;
inline std::array<PagePermSlot, kPageCacheSlots> g_pageCache{};
inline std::atomic<uint64_t> g_memEpoch{0};

inline uint8_t QueryPagePerms(uintptr_t pageBase) {
    MEMORY_BASIC_INFORMATION mbi{};
    if (VirtualQuery(reinterpret_cast<LPCVOID>(pageBase), &mbi, sizeof(mbi)) != sizeof(mbi))
        return 0;
    if (mbi.State != MEM_COMMIT) return 0;
    const DWORD p = mbi.Protect;
    if (p == 0 || (p & (PAGE_NOACCESS | PAGE_GUARD))) return 0;
    const DWORD base = p & 0xFFu;
    uint8_t perms = 0;
    if (base == PAGE_READONLY || base == PAGE_READWRITE || base == PAGE_WRITECOPY ||
        base == PAGE_EXECUTE_READ || base == PAGE_EXECUTE_READWRITE || base == PAGE_EXECUTE_WRITECOPY) {
        perms |= 1u;
    }
    if (base == PAGE_READWRITE || base == PAGE_WRITECOPY ||
        base == PAGE_EXECUTE_READWRITE || base == PAGE_EXECUTE_WRITECOPY) {
        perms |= 2u;
    }
    return perms;
}

inline void BeginMemoryAccessEpoch() {
    g_memEpoch.fetch_add(1, std::memory_order_release);
}

inline bool IsAccessibleMemory(uintptr_t address, size_t bytes, bool write) {
    if (!IsCanonicalUserRange(address, bytes)) return false;
    const uintptr_t firstPage = address & ~uintptr_t{0xFFF};
    const uintptr_t lastPage = (address + bytes - 1) & ~uintptr_t{0xFFF};
    const uint64_t epoch = g_memEpoch.load(std::memory_order_acquire);
    const uint8_t need = write ? 3u : 1u;

    for (uintptr_t page = firstPage;; page += 0x1000) {
        uint8_t perms = 0;
        if (epoch > 0) {
            const size_t idx = ((page >> 12) * 0x9E3779B97F4A7C15ULL) & (kPageCacheSlots - 1);
            AcquireSRWLockShared(&g_pageCacheLock);
            const PagePermSlot slot = g_pageCache[idx];
            ReleaseSRWLockShared(&g_pageCacheLock);
            if (slot.epoch == epoch && slot.page == page && slot.perms != 0) {
                perms = slot.perms;
            } else {
                perms = QueryPagePerms(page);
                if (perms != 0) {
                    AcquireSRWLockExclusive(&g_pageCacheLock);
                    g_pageCache[idx] = {page, epoch, perms};
                    ReleaseSRWLockExclusive(&g_pageCacheLock);
                }
            }
        } else {
            perms = QueryPagePerms(page);
        }
        if ((perms & need) != need) return false;
        if (page == lastPage) break;
    }
    return true;
}

inline bool SehInvoke(void (*fn)(void*), void* ctx) {
    __try {
        fn(ctx);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

} // namespace detail

// Execute a callable with stack-live fault recovery.
// IMPORTANT: Keep mutex lock_guards and non-trivial destructors OUTSIDE the
// guarded callable; a caught fault resumes directly in the guard frame.
template <typename Fn>
inline bool RunGuarded(Fn&& fn) {
    auto thunk = [](void* raw) {
        (*static_cast<Fn*>(raw))();
    };
    if (const auto invoker = g_guardInvokeFn.load(std::memory_order_acquire)) {
        return invoker(thunk, const_cast<void*>(static_cast<const void*>(&fn)));
    }
    if (rr::g_cfg.protectedLaunch) {
        (*static_cast<Fn*>(const_cast<void*>(static_cast<const void*>(&fn))))();
        return true;
    }
    if (g_manualMapped.load(std::memory_order_acquire)) return false; // fail closed: SEH inert manual-mapped
    return detail::SehInvoke(thunk, const_cast<void*>(static_cast<const void*>(&fn)));
}

// Safe memory access helpers that survive transient scene transitions and work
// in both loader-mapped (SEH), manually mapped non-protected (VEH stack-live),
// and protected (VirtualQuery-validated, zero-VEH) builds.
inline bool SafeReadPtr(const void* addr, void** outVal) {
    if (!outVal) return false;
    *outVal = nullptr;
    const uintptr_t address = reinterpret_cast<uintptr_t>(addr);
    if (!detail::IsCanonicalUserRange(address, sizeof(void*))) return false;
    if (!detail::IsAccessibleMemory(address, sizeof(void*), false)) return false;
    if (const auto invoker = g_guardInvokeFn.load(std::memory_order_acquire)) {
        struct CopyCtx { const void* src; void* dst; } ctx{addr, nullptr};
        const bool ok = invoker([](void* raw) {
            auto* c = static_cast<CopyCtx*>(raw);
            c->dst = *reinterpret_cast<void* const*>(c->src);
        }, &ctx);
        *outVal = ok ? ctx.dst : nullptr;
        return ok;
    }
    if (rr::g_cfg.protectedLaunch) {
        *outVal = *reinterpret_cast<void* const*>(addr);
        return true;
    }
    if (g_manualMapped.load(std::memory_order_acquire)) return false;
    __try {
        *outVal = *reinterpret_cast<void* const*>(addr);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        *outVal = nullptr;
        return false;
    }
}

template <typename T>
inline bool SafeRead(const void* base, uint32_t offset, T* outVal) {
    if (!outVal) return false;
    *outVal = T{};
    const uintptr_t baseAddr = reinterpret_cast<uintptr_t>(base);
    if (baseAddr < detail::kMinUserAddress || baseAddr > UINTPTR_MAX - offset) return false;
    const uintptr_t address = baseAddr + offset;
    if (!detail::IsCanonicalUserRange(address, sizeof(T))) return false;
    if (!detail::IsAccessibleMemory(address, sizeof(T), false)) return false;
    if (const auto invoker = g_guardInvokeFn.load(std::memory_order_acquire)) {
        struct ReadCtx { uintptr_t addr; T value{}; } ctx{address};
        const bool ok = invoker([](void* raw) {
            auto* c = static_cast<ReadCtx*>(raw);
            std::memcpy(&c->value, reinterpret_cast<const void*>(c->addr), sizeof(T));
        }, &ctx);
        *outVal = ok ? ctx.value : T{};
        return ok;
    }
    if (rr::g_cfg.protectedLaunch) {
        std::memcpy(outVal, reinterpret_cast<const void*>(address), sizeof(T));
        return true;
    }
    if (g_manualMapped.load(std::memory_order_acquire)) return false;
    __try {
        std::memcpy(outVal, reinterpret_cast<const void*>(address), sizeof(T));
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        *outVal = T{};
        return false;
    }
}

template <typename T>
inline bool SafeWrite(void* base, uint32_t offset, const T& val) {
    const uintptr_t baseAddr = reinterpret_cast<uintptr_t>(base);
    if (baseAddr < detail::kMinUserAddress || baseAddr > UINTPTR_MAX - offset) return false;
    const uintptr_t address = baseAddr + offset;
    if (!detail::IsCanonicalUserRange(address, sizeof(T))) return false;
    if (!detail::IsAccessibleMemory(address, sizeof(T), true)) return false;
    if (const auto invoker = g_guardInvokeFn.load(std::memory_order_acquire)) {
        struct WriteCtx { uintptr_t addr; const T* value; } ctx{address, &val};
        return invoker([](void* raw) {
            auto* c = static_cast<WriteCtx*>(raw);
            std::memcpy(reinterpret_cast<void*>(c->addr), c->value, sizeof(T));
        }, &ctx);
    }
    if (rr::g_cfg.protectedLaunch) {
        std::memcpy(reinterpret_cast<void*>(address), &val, sizeof(T));
        return true;
    }
    if (g_manualMapped.load(std::memory_order_acquire)) return false;
    __try {
        std::memcpy(reinterpret_cast<void*>(address), &val, sizeof(T));
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

struct Api {
    using fn_domain_get = Il2CppDomain* (*)();
    using fn_domain_get_assemblies = const Il2CppAssembly** (*)(const Il2CppDomain*, size_t*);
    using fn_assembly_get_image = const Il2CppImage* (*)(const Il2CppAssembly*);
    using fn_image_get_name = const char* (*)(const Il2CppImage*);
    using fn_class_from_name = Il2CppClass* (*)(const Il2CppImage*, const char*, const char*);
    using fn_class_get_method_from_name = const MethodInfo* (*)(Il2CppClass*, const char*, int);
    using fn_class_get_field_from_name = FieldInfo* (*)(Il2CppClass*, const char*);
    using fn_field_get_offset = size_t (*)(FieldInfo*);
    using fn_runtime_invoke = Il2CppObject* (*)(const MethodInfo*, void*, void**, Il2CppObject**);
    using fn_thread_attach = Il2CppThread* (*)(Il2CppDomain*);
    using fn_thread_current = Il2CppThread* (*)();
    using fn_thread_detach = void (*)(Il2CppThread*);
    using fn_class_get_type = const Il2CppType* (*)(Il2CppClass*);
    using fn_type_get_object = Il2CppObject* (*)(const Il2CppType*);
    using fn_resolve_icall = void* (*)(const char*);
    using fn_object_get_class = Il2CppClass* (*)(Il2CppObject*);
    using fn_class_get_name = const char* (*)(Il2CppClass*);
    using fn_class_get_namespace = const char* (*)(Il2CppClass*);

    fn_domain_get domain_get = nullptr;
    fn_domain_get_assemblies domain_get_assemblies = nullptr;
    fn_assembly_get_image assembly_get_image = nullptr;
    fn_image_get_name image_get_name = nullptr;
    fn_class_from_name class_from_name = nullptr;
    fn_class_get_method_from_name class_get_method_from_name = nullptr;
    fn_class_get_field_from_name class_get_field_from_name = nullptr;
    fn_field_get_offset field_get_offset = nullptr;
    fn_runtime_invoke runtime_invoke = nullptr;
    fn_thread_attach thread_attach = nullptr;
    fn_thread_current thread_current = nullptr;
    fn_thread_detach thread_detach = nullptr;
    fn_class_get_type class_get_type = nullptr;
    fn_type_get_object type_get_object = nullptr;
    fn_resolve_icall resolve_icall = nullptr;
    fn_object_get_class object_get_class = nullptr;
    fn_class_get_name class_get_name = nullptr;
    fn_class_get_namespace class_get_namespace = nullptr;

    uintptr_t base = 0;
    bool initialized = false;
};

inline Api g_api;

bool Initialize();
void DetachWorkerThread();
const Il2CppImage* FindImage(const char* nameOrStem);
Il2CppClass* FindClass(const char* imageName, const char* ns, const char* className);
Il2CppClass* FindClassAnyImage(const char* ns, const char* className);
const MethodInfo* FindMethod(Il2CppClass* klass, const char* name, int argCount = -1);
void* GetMethodPointer(const MethodInfo* method);
bool UnityObjectAlive(void* object);
bool SetMethodPointer(const MethodInfo* method, void* newPtr, void** outOrigPtr = nullptr);
bool PatchClassInterfaceSlot(Il2CppClass* implClass, Il2CppClass* ifaceClass, uint32_t slotIndex,
    void* newPtr, void** outOrigPtr = nullptr, const MethodInfo* expectedMethod = nullptr);
bool PatchClassVirtualSlot(Il2CppClass* implClass, const MethodInfo* expectedMethod,
    void* newPtr, void** outOrigPtr = nullptr);
void* GetExportByName(HMODULE mod, const char* name);

// Resolve instance fields from the loaded runtime, never from a previous build's layout.
bool ResolveInstanceFieldOffset(void* object, const char* fieldName, uint32_t* outOffset);
bool ReadInstancePointer(void* object, const char* fieldName, void** outValue);
template <typename T>
inline bool ReadInstanceField(void* object, const char* fieldName, T* outValue) {
    if (!outValue) return false;
    *outValue = T{};
    uint32_t offset = 0;
    return ResolveInstanceFieldOffset(object, fieldName, &offset) &&
        SafeRead<T>(object, offset, outValue);
}

// Safe wrapper around main-thread Unity lookup / pointer updates
void UpdateGamePointersOnMainThread(void* unityEntryHint = nullptr);
// Initializes the stack-live VEH fault guard and publishes g_guardInvokeFn.
void EnsureFaultGuard();
// Legacy compatibility wrappers (no longer perform stack-unsafe context capture;
// callers should use RunGuarded instead).
bool GuardEnter();
void GuardLeave();
void ShutdownFaultGuard();
void ForceCursorMenuState(bool menuOpen);
bool GetMainCameraBasis(Vec3& outForward, Vec3& outRight, Vec3& outUp, Vec3& outCamPos);
void* GetInterfaceMethodPointer(void* obj, Il2CppClass* ifaceClass, uint32_t slotIndex);
bool GetInterfaceMethodSlot(void* obj, const char* ifaceNamePrefix, uint32_t slotIndex, void** outFn, const MethodInfo** outMethod);
bool ReadTransformPos(void* transformObj, Vec3& outPos);
bool WriteTransformPos(void* transformObj, const Vec3& pos);
bool SetMainCameraFov(float fovDeg);
bool GetMainCameraFov(float& outFov);
bool SetCameraFov(void* camera, float fovDeg);
bool GetCameraFov(void* camera, float& outFov);
bool ResetCameraProjectionMatrix(void* camera);
bool GetCameraProjectionMatrix(void* camera, struct Matrix4x4f& outMatrix);
bool SetCameraProjectionMatrix(void* camera, const struct Matrix4x4f& matrix);

// Unity Matrix4x4 layout (m00, m10, ... column-major float fields).
struct Matrix4x4f {
    float m00, m10, m20, m30;
    float m01, m11, m21, m31;
    float m02, m12, m22, m32;
    float m03, m13, m23, m33;
};

} // namespace rr::il2cpp
