#include "skin_changer.h"
#include "skin_icons.inl"
#include "config.h"
#include "il2cpp.h"
#include "hook_engine.h"
#include "offsets.h"
#include "obf_str.h"
#include "third_party/stb_image.h"

#include <windows.h>
#include <algorithm>
#include <array>
#include <atomic>
#include <cctype>
#include <cstdint>
#include <cstring>
#include <string>
#include <string_view>
#include <vector>

namespace rr::skinchanger {
namespace {

using fnGetMethods = const il2cpp::MethodInfo* (*)(il2cpp::Il2CppClass*, void**);
using fnGetMethodName = const char* (*)(const il2cpp::MethodInfo*);
using fnGetParamCount = uint32_t (*)(const il2cpp::MethodInfo*);
using fnGetFields = il2cpp::FieldInfo* (*)(il2cpp::Il2CppClass*, void**);
using fnGetFieldName = const char* (*)(il2cpp::FieldInfo*);
using fnRuntimeClassInit = void (*)(il2cpp::Il2CppClass*);

struct Il2CppExports {
    uintptr_t base = 0;
    fnGetMethods classGetMethods = nullptr;
    fnGetMethodName methodGetName = nullptr;
    fnGetParamCount methodGetParamCount = nullptr;
    fnGetFields classGetFields = nullptr;
    fnGetFieldName fieldGetName = nullptr;
    fnRuntimeClassInit runtimeClassInit = nullptr;
};

SRWLOCK g_catalogLock = SRWLOCK_INIT;
std::atomic<bool> g_catalogReady{false};
std::array<char, sizeof(kSkinStringsEnc)> g_stringPool{};
std::array<ItemInfo, kSkinItemCount> g_items{};
std::array<std::vector<int>, 4> g_categoryIndices{};

SRWLOCK g_atlasLock = SRWLOCK_INIT;
std::atomic<bool> g_atlasReady{false};
constexpr size_t kAtlasPixelCount = static_cast<size_t>(kSkinAtlasWidth) * kSkinAtlasHeight;
std::array<uint32_t, kAtlasPixelCount> g_atlasPixels{};
std::atomic<ULONGLONG> g_atlasRetryAt{0};

// Runtime IL2CPP state (main thread + hook callbacks).
Il2CppExports g_exports{};
uintptr_t g_resolvedBase = 0;
ULONGLONG g_lastResolveAttemptMs = 0;
uint32_t g_resolveAttempts = 0;
std::array<void*, kSkinItemCount> g_resolvedDescPtrs{};
std::array<uint32_t, 4> g_resolvedCounts{};
bool g_descriptionsComplete = false;

std::atomic<bool> g_hooksInstalled{false};
std::atomic<bool> g_shuttingDown{false};
std::atomic<int32_t> g_versionBump{0};
std::atomic<uint64_t> g_hookHits{0};

std::atomic<void*> g_localBattleCust{nullptr};
std::atomic<void*> g_localGlobalCust{nullptr};
std::atomic<void*> g_localTempCust{nullptr};
std::atomic<void*> g_localTempCust2{nullptr};
std::atomic<void*> g_localBattleCustData{nullptr};
std::atomic<void*> g_localGlobalCustData{nullptr};
std::atomic<void*> g_localBattleVer{nullptr};
std::atomic<void*> g_localGlobalVer{nullptr};
std::atomic<void*> g_localTempVer{nullptr};
std::atomic<void*> g_localTempVer2{nullptr};
std::atomic<void*> g_localBattleCharCust{nullptr};

constexpr uint32_t kStringLenOffset = 0x10;
constexpr uint32_t kStringCharsOffset = 0x14;
constexpr uint32_t kCharCustModelBagVisible = 0x10;
constexpr uint32_t kCharCustModelStrapVisible = 0x11;
constexpr uint32_t kCharCustModelMaskVisible = 0x12;

enum class HookSlot : size_t {
    GetMask = 0,
    GetFMask = 1,
    GetBody = 2,
    GetFBody = 3,
    GetBag = 4,
    GetFBag = 5,
    GetShowMask = 6,
    GetVersion = 7,
    GetInfo = 8,
    MaleSet = 9,
    FemaleSet = 10,
    VisibleUpdate = 11,
    TempGetMask = 12,
    TempGetFMask = 13,
    TempGetBody = 14,
    TempGetFBody = 15,
    TempGetBag = 16,
    TempGetFBag = 17,
    TempGetShowMask = 18,
    TempGetInfo = 19,
    TempGetVersion = 20,
    Count = 21,
};

struct SlotMeta {
    Category category = Category::Masks;
    int Config::* configField = nullptr;
    void* original = nullptr;
};

std::array<SlotMeta, static_cast<size_t>(HookSlot::Count)> g_slots{};

class ScopedExclusiveLock {
public:
    explicit ScopedExclusiveLock(SRWLOCK& lock) : lock_(lock) { AcquireSRWLockExclusive(&lock_); }
    ~ScopedExclusiveLock() { ReleaseSRWLockExclusive(&lock_); }
    ScopedExclusiveLock(const ScopedExclusiveLock&) = delete;
    ScopedExclusiveLock& operator=(const ScopedExclusiveLock&) = delete;
private:
    SRWLOCK& lock_;
};

uint32_t ColorRgba(int r, int g, int b, int a = 255) {
    return static_cast<uint32_t>((a & 0xFF) << 24 | (b & 0xFF) << 16 | (g & 0xFF) << 8 | (r & 0xFF));
}

void EnsureCatalog() {
    if (g_catalogReady.load(std::memory_order_acquire)) return;
    ScopedExclusiveLock lock(g_catalogLock);
    if (g_catalogReady.load(std::memory_order_relaxed)) return;

    const size_t strBytes = g_stringPool.size();
    const uint8_t zero = static_cast<uint8_t>(obf::g_runtimeZeroMask);
    for (size_t i = 0; i < strBytes; ++i) {
        const uint8_t key = static_cast<uint8_t>(0x5D ^ ((i * 29) & 0xFF));
        g_stringPool[i] = static_cast<char>(kSkinStringsEnc[i] ^ key ^ zero);
    }

    for (auto& vec : g_categoryIndices) vec.clear();
    size_t cursor = 0;
    const float invW = 1.0f / static_cast<float>(kSkinAtlasWidth);
    const float invH = 1.0f / static_cast<float>(kSkinAtlasHeight);

    for (size_t i = 0; i < kSkinItemCount; ++i) {
        const auto& meta = kPackedSkins[i];
        const char* id = (cursor < strBytes) ? &g_stringPool[cursor] : "";
        while (cursor < strBytes && g_stringPool[cursor] != '\0') ++cursor;
        if (cursor < strBytes) ++cursor;
        const char* name = (cursor < strBytes) ? &g_stringPool[cursor] : "";
        while (cursor < strBytes && g_stringPool[cursor] != '\0') ++cursor;
        if (cursor < strBytes) ++cursor;

        const uint8_t catIdx = meta.category < 4 ? meta.category : 0;
        const uint16_t localCatIdx = static_cast<uint16_t>(g_categoryIndices[catIdx].size());
        g_categoryIndices[catIdx].push_back(static_cast<int>(i));

        ItemInfo info{};
        info.index = static_cast<uint16_t>(i);
        info.categoryIndex = localCatIdx;
        info.category = static_cast<Category>(catIdx);
        info.gender = meta.gender;
        info.rarity = meta.rarity;
        info.id = id;
        info.name = name;
        info.u0 = static_cast<float>(meta.x) * invW;
        info.v0 = static_cast<float>(meta.y) * invH;
        info.u1 = static_cast<float>(meta.x + meta.width) * invW;
        info.v1 = static_cast<float>(meta.y + meta.height) * invH;
        info.width = meta.width;
        info.height = meta.height;
        g_items[i] = info;
    }

    g_catalogReady.store(true, std::memory_order_release);
}

bool HasAnySelection() {
    return g_cfg.skinMaskIndex >= 0 || g_cfg.skinBodyIndex >= 0 ||
           g_cfg.skinFBodyIndex >= 0 || g_cfg.skinBagIndex >= 0;
}

bool IsLocalCustModel(void* ptr) {
    if (!ptr) return false;
    if (ptr == g_localBattleCust.load(std::memory_order_acquire) ||
        ptr == g_localGlobalCust.load(std::memory_order_acquire) ||
        ptr == g_localTempCust.load(std::memory_order_acquire) ||
        ptr == g_localTempCust2.load(std::memory_order_acquire)) {
        return true;
    }
    void* data = nullptr;
    if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(ptr) + 0x10, &data) && data) {
        if (data == g_localBattleCustData.load(std::memory_order_acquire) ||
            data == g_localGlobalCustData.load(std::memory_order_acquire)) {
            return true;
        }
    }
    return false;
}

bool IsLocalVerModel(void* ptr) {
    if (!ptr) return false;
    return ptr == g_localBattleVer.load(std::memory_order_acquire) ||
           ptr == g_localGlobalVer.load(std::memory_order_acquire) ||
           ptr == g_localTempVer.load(std::memory_order_acquire) ||
           ptr == g_localTempVer2.load(std::memory_order_acquire);
}

void* LookupResolvedItem(Category category, int categoryIndex) {
    if (categoryIndex < 0) return nullptr;
    const size_t catIdx = static_cast<size_t>(category);
    if (catIdx >= g_categoryIndices.size()) return nullptr;
    const auto& list = g_categoryIndices[catIdx];
    if (static_cast<size_t>(categoryIndex) >= list.size()) return nullptr;
    const int globalIndex = list[static_cast<size_t>(categoryIndex)];
    if (globalIndex < 0 || static_cast<size_t>(globalIndex) >= g_resolvedDescPtrs.size()) return nullptr;
    return g_resolvedDescPtrs[static_cast<size_t>(globalIndex)];
}

template <size_t Slot>
void* HookItemGetter(void* self, const void* method) {
    constexpr size_t idx = Slot;
    using fnOrig = void* (*)(void*, const void*);
    auto orig = reinterpret_cast<fnOrig>(g_slots[idx].original);
    void* origRet = orig ? orig(self, method) : nullptr;

    if (g_shuttingDown.load(std::memory_order_acquire) || !g_cfg.skinChangerEnabled) return origRet;
    if (!IsLocalCustModel(self)) return origRet;

    const int selectedIdx = g_cfg.*(g_slots[idx].configField);
    if (selectedIdx < 0) return origRet;

    void* replacement = LookupResolvedItem(g_slots[idx].category, selectedIdx);
    if (!replacement) return origRet;

    g_hookHits.fetch_add(1, std::memory_order_relaxed);
    return replacement;
}

void ApplyInfoOverrides(void* infoObj) {
    if (!infoObj) return;
    auto patchInfoField = [&](const char* propName, Category cat, int selectedIdx) {
        if (selectedIdx < 0) return;
        void* replacement = LookupResolvedItem(cat, selectedIdx);
        if (!replacement) return;
        uint32_t off = 0;
        if (il2cpp::ResolveInstanceFieldOffset(infoObj, propName, &off) &&
            il2cpp::SafeWrite<void*>(infoObj, off, replacement)) {
            g_hookHits.fetch_add(1, std::memory_order_relaxed);
        }
    };
    patchInfoField(RR_S("<Mask>k__BackingField"), Category::Masks, g_cfg.skinMaskIndex);
    patchInfoField(RR_S("<FMask>k__BackingField"), Category::Masks, g_cfg.skinMaskIndex);
    patchInfoField(RR_S("<Body>k__BackingField"), Category::CostumesMale, g_cfg.skinBodyIndex);
    patchInfoField(RR_S("<FBody>k__BackingField"), Category::CostumesFemale, g_cfg.skinFBodyIndex);
    patchInfoField(RR_S("<Bag>k__BackingField"), Category::Bags, g_cfg.skinBagIndex);
    patchInfoField(RR_S("<FBag>k__BackingField"), Category::Bags, g_cfg.skinBagIndex);
}

template <HookSlot Slot>
void* HookGetInfo(void* self, const void* method) {
    using fnOrig = void* (*)(void*, const void*);
    auto orig = reinterpret_cast<fnOrig>(g_slots[static_cast<size_t>(Slot)].original);
    void* info = orig ? orig(self, method) : nullptr;
    if (info && !g_shuttingDown.load(std::memory_order_acquire) && g_cfg.skinChangerEnabled &&
        IsLocalCustModel(self)) {
        ApplyInfoOverrides(info);
    }
    return info;
}

template <HookSlot Slot>
bool HookGetIsShowMaskEnabled(void* self, const void* method) {
    using fnOrig = bool (*)(void*, const void*);
    auto orig = reinterpret_cast<fnOrig>(g_slots[static_cast<size_t>(Slot)].original);
    const bool origRet = orig ? orig(self, method) : false;

    if (g_shuttingDown.load(std::memory_order_acquire) || !g_cfg.skinChangerEnabled) return origRet;
    if (!IsLocalCustModel(self)) return origRet;

    if (g_cfg.skinForceShowMask && g_cfg.skinMaskIndex >= 0 &&
        LookupResolvedItem(Category::Masks, g_cfg.skinMaskIndex) != nullptr) {
        return true;
    }
    return origRet;
}

template <HookSlot Slot>
int32_t HookGetVersion(void* self, const void* method) {
    using fnOrig = int32_t (*)(void*, const void*);
    auto orig = reinterpret_cast<fnOrig>(g_slots[static_cast<size_t>(Slot)].original);
    const int32_t origVer = orig ? orig(self, method) : 0;
    if (!IsLocalVerModel(self)) return origVer;
    return origVer + g_versionBump.load(std::memory_order_acquire);
}

void ApplyCharVisibilityOverrides(void* customizationModel, void* charCustModel) {
    if (!charCustModel) return;
    if (!g_cfg.skinForceShowMask && !g_cfg.skinForceShowBag) return;
    const bool matchedCust = customizationModel ? IsLocalCustModel(customizationModel) : false;
    const bool matchedChar = charCustModel == g_localBattleCharCust.load(std::memory_order_acquire);
    if (!matchedCust && !matchedChar) return;
    if (g_shuttingDown.load(std::memory_order_acquire) || !g_cfg.skinChangerEnabled) return;

    auto setBoolField = [&](const char* propField, uint32_t fallbackOffset, bool value) {
        uint32_t offset = 0;
        if (!il2cpp::ResolveInstanceFieldOffset(charCustModel, propField, &offset)) {
            offset = fallbackOffset;
        }
        il2cpp::SafeWrite<uint8_t>(charCustModel, offset, value ? 1u : 0u);
    };

    if (g_cfg.skinForceShowMask && g_cfg.skinMaskIndex >= 0 &&
        LookupResolvedItem(Category::Masks, g_cfg.skinMaskIndex) != nullptr) {
        setBoolField(RR_S("<IsMaskVisible>k__BackingField"), kCharCustModelMaskVisible, true);
    }
    if (g_cfg.skinForceShowBag && g_cfg.skinBagIndex >= 0 &&
        LookupResolvedItem(Category::Bags, g_cfg.skinBagIndex) != nullptr) {
        setBoolField(RR_S("<IsBagVisible>k__BackingField"), kCharCustModelBagVisible, true);
        setBoolField(RR_S("<IsBagStrapVisible>k__BackingField"), kCharCustModelStrapVisible, true);
    }
}

void ApplySnapshotFieldOverrides(void* snapshotObj, bool female) {
    if (!snapshotObj || g_shuttingDown.load(std::memory_order_acquire) || !g_cfg.skinChangerEnabled) return;
    auto patchSnap = [&](const char* fieldName, Category cat, int selectedIdx) {
        if (selectedIdx < 0) return;
        void* replacement = LookupResolvedItem(cat, selectedIdx);
        if (!replacement) return;
        uint32_t off = 0;
        if (il2cpp::ResolveInstanceFieldOffset(snapshotObj, fieldName, &off)) {
            il2cpp::SafeWrite<void*>(snapshotObj, off, replacement);
        }
    };
    if (female) {
        patchSnap(RR_S("_fBody"), Category::CostumesFemale, g_cfg.skinFBodyIndex);
        patchSnap(RR_S("_fMask"), Category::Masks, g_cfg.skinMaskIndex);
        patchSnap(RR_S("_fBag"), Category::Bags, g_cfg.skinBagIndex);
    } else {
        patchSnap(RR_S("_body"), Category::CostumesMale, g_cfg.skinBodyIndex);
        patchSnap(RR_S("_mask"), Category::Masks, g_cfg.skinMaskIndex);
        patchSnap(RR_S("_bag"), Category::Bags, g_cfg.skinBagIndex);
    }
}

template <HookSlot Slot, bool Female>
void HookSnapshotSet(void* self, void* customizationModel, int32_t version, void* charCustModel, const void* method) {
    ApplyCharVisibilityOverrides(customizationModel, charCustModel);
    using fnOrig = void (*)(void*, void*, int32_t, void*, const void*);
    auto orig = reinterpret_cast<fnOrig>(g_slots[static_cast<size_t>(Slot)].original);
    if (orig) orig(self, customizationModel, version, charCustModel, method);
    if (IsLocalCustModel(customizationModel)) {
        ApplySnapshotFieldOverrides(self, Female);
        ApplyCharVisibilityOverrides(customizationModel, charCustModel);
    }
}

void HookVisibleUpdaterUpdate(void* self, const void* method) {
    using fnOrig = void (*)(void*, const void*);
    auto orig = reinterpret_cast<fnOrig>(g_slots[static_cast<size_t>(HookSlot::VisibleUpdate)].original);
    if (orig) orig(self, method);
    if (!self || g_shuttingDown.load(std::memory_order_acquire) || !g_cfg.skinChangerEnabled) return;
    if (!g_cfg.skinForceShowMask && !g_cfg.skinForceShowBag) return;
    void* charCust = nullptr;
    void* custModel = nullptr;
    if (il2cpp::ReadInstancePointer(self, RR_S("_characterCustomizationModel"), &charCust) && charCust) {
        il2cpp::ReadInstancePointer(self, RR_S("_customizationModel"), &custModel);
        ApplyCharVisibilityOverrides(custModel, charCust);
    }
}

void EnsureExports() {
    if (g_exports.base == il2cpp::g_api.base && il2cpp::g_api.base != 0) return;
    g_exports = {};
    g_exports.base = il2cpp::g_api.base;
    if (!g_exports.base) return;
    HMODULE mod = reinterpret_cast<HMODULE>(g_exports.base);
    g_exports.classGetMethods = reinterpret_cast<fnGetMethods>(il2cpp::GetExportByName(mod, RR_S("il2cpp_class_get_methods")));
    g_exports.methodGetName = reinterpret_cast<fnGetMethodName>(il2cpp::GetExportByName(mod, RR_S("il2cpp_method_get_name")));
    g_exports.methodGetParamCount = reinterpret_cast<fnGetParamCount>(il2cpp::GetExportByName(mod, RR_S("il2cpp_method_get_param_count")));
    g_exports.classGetFields = reinterpret_cast<fnGetFields>(il2cpp::GetExportByName(mod, RR_S("il2cpp_class_get_fields")));
    g_exports.fieldGetName = reinterpret_cast<fnGetFieldName>(il2cpp::GetExportByName(mod, RR_S("il2cpp_field_get_name")));
    g_exports.runtimeClassInit = reinterpret_cast<fnRuntimeClassInit>(il2cpp::GetExportByName(mod, RR_S("il2cpp_runtime_class_init")));
}

void EnsureClassInit(il2cpp::Il2CppClass* cls) {
    if (!cls || !g_exports.runtimeClassInit) return;
    il2cpp::RunGuarded([&]() { g_exports.runtimeClassInit(cls); });
}

std::string ReadManagedString(void* managedStr) {
    if (!managedStr) return {};
    int32_t length = 0;
    if (!il2cpp::SafeRead<int32_t>(managedStr, kStringLenOffset, &length) || length <= 0 || length >= 128)
        return {};
    std::string out;
    out.reserve(static_cast<size_t>(length));
    for (int32_t i = 0; i < length; ++i) {
        wchar_t ch = 0;
        if (!il2cpp::SafeRead<wchar_t>(managedStr, kStringCharsOffset + static_cast<uint32_t>(i * sizeof(wchar_t)), &ch))
            return {};
        if (ch == 0) break;
        out.push_back(static_cast<char>(ch & 0x7Fu));
    }
    return out;
}

std::string ReadEnumItemId(void* itemPtr) {
    if (!itemPtr) return {};
    void* idStr = nullptr;
    if (il2cpp::ReadInstancePointer(itemPtr, RR_S("<Id>k__BackingField"), &idStr) && idStr) {
        std::string s = ReadManagedString(idStr);
        if (!s.empty()) return s;
    }
    if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(itemPtr) + offsets::field::EnumItem_Id, &idStr) && idStr) {
        std::string s = ReadManagedString(idStr);
        if (!s.empty()) return s;
    }
    return {};
}

void RecordResolvedItem(Category cat, void* descObj) {
    if (!descObj) return;
    const std::string id = ReadEnumItemId(descObj);
    if (id.empty()) return;
    const auto& catList = g_categoryIndices[static_cast<size_t>(cat)];
    for (const int globalIdx : catList) {
        if (id == g_items[static_cast<size_t>(globalIdx)].id) {
            if (!g_resolvedDescPtrs[static_cast<size_t>(globalIdx)]) {
                g_resolvedDescPtrs[static_cast<size_t>(globalIdx)] = descObj;
                g_resolvedCounts[static_cast<size_t>(cat)]++;
            }
            return;
        }
    }
}

void InspectEnumCollectionObject(Category cat, void* collectionObj, int depth = 0) {
    if (!collectionObj || depth > 2 || !il2cpp::g_api.object_get_class || !il2cpp::g_api.class_get_name) return;
    il2cpp::Il2CppClass* cls = nullptr;
    il2cpp::RunGuarded([&]() { cls = il2cpp::g_api.object_get_class(static_cast<il2cpp::Il2CppObject*>(collectionObj)); });
    if (!cls) return;

    const char* clsName = il2cpp::g_api.class_get_name(cls);
    if (!clsName) return;

    // Raw IL2CPP single-dimensional array T[]
    if (std::strchr(clsName, '[')) {
        size_t len = 0;
        if (!il2cpp::SafeRead<size_t>(collectionObj, offsets::field::Array_Length, &len) || len == 0 || len > 1024)
            return;
        for (size_t i = 0; i < len; ++i) {
            void* elem = nullptr;
            if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(collectionObj) +
                    offsets::field::Array_Data + i * sizeof(void*), &elem) && elem) {
                RecordResolvedItem(cat, elem);
            }
        }
        return;
    }

    // List<T> exposes _items + _size
    if (std::strncmp(clsName, "List`1", 6) == 0) {
        void* itemsArr = nullptr;
        int32_t size = 0;
        if (il2cpp::ReadInstancePointer(collectionObj, RR_S("_items"), &itemsArr) && itemsArr &&
            il2cpp::ReadInstanceField<int32_t>(collectionObj, RR_S("_size"), &size) && size > 0 && size <= 1024) {
            for (int32_t i = 0; i < size; ++i) {
                void* elem = nullptr;
                if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(itemsArr) +
                        offsets::field::Array_Data + static_cast<size_t>(i) * sizeof(void*), &elem) && elem) {
                    RecordResolvedItem(cat, elem);
                }
            }
        }
        return;
    }

    // Dictionary<string, T> exposes _entries + _count (Stride = 24 bytes: hash/next 8B, key 8B, value 8B)
    if (std::strncmp(clsName, "Dictionary`2", 12) == 0) {
        void* entries = nullptr;
        int32_t count = 0;
        if (il2cpp::ReadInstancePointer(collectionObj, RR_S("_entries"), &entries) && entries &&
            il2cpp::ReadInstanceField<int32_t>(collectionObj, RR_S("_count"), &count) && count > 0 && count <= 1024) {
            size_t capacity = 0;
            if (!il2cpp::SafeRead<size_t>(entries, offsets::field::Array_Length, &capacity)) return;
            const size_t limit = (std::min)(capacity, static_cast<size_t>(count));
            for (size_t i = 0; i < limit; ++i) {
                const uint8_t* entry = reinterpret_cast<const uint8_t*>(entries) +
                    offsets::field::Array_Data + i * offsets::field::DictIntObj_Stride;
                int32_t hash = -1;
                if (!il2cpp::SafeRead<int32_t>(entry, offsets::field::DictIntObj_EntryHash, &hash) || hash < 0)
                    continue;
                void* val = nullptr;
                if (il2cpp::SafeReadPtr(entry + offsets::field::DictIntObj_EntryValue, &val) && val) {
                    RecordResolvedItem(cat, val);
                }
            }
        }
        return;
    }

    // Fallback: inspect instance fields of ReadOnlyEnum / Enum wrappers cleanly.
    if (!g_exports.classGetFields || !g_exports.fieldGetName || !il2cpp::g_api.field_get_offset) return;
    void* fieldIter = nullptr;
    while (il2cpp::FieldInfo* field = g_exports.classGetFields(cls, &fieldIter)) {
        const size_t off = il2cpp::g_api.field_get_offset(field);
        if (off < 0x10 || off > 0x80) continue;
        void* sub = nullptr;
        if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(collectionObj) + off, &sub) && sub && sub != collectionObj) {
            InspectEnumCollectionObject(cat, sub, depth + 1);
        }
    }
}

void ResolveDescriptionCategory(Category cat, const char* className) {
    auto* cls = il2cpp::FindClass(
        RR_S("Models.dll"),
        RR_S("Models.ReferencesProject.Descriptions.Character.Customization"),
        className);
    if (!cls) return;
    EnsureClassInit(cls);

    // Step 1: Invoke get_Enum() so .cctor has run and inspect ReadOnlyEnum collections.
    const il2cpp::MethodInfo* mEnum = il2cpp::FindMethod(cls, RR_S("get_Enum"), 0);
    if (mEnum) {
        using fnGetEnum = void* (*)(const void*);
        auto fn = reinterpret_cast<fnGetEnum>(il2cpp::GetMethodPointer(mEnum));
        if (fn) {
            void* enumObj = nullptr;
            if (il2cpp::RunGuarded([&]() { enumObj = fn(mEnum); }) && enumObj) {
                InspectEnumCollectionObject(cat, enumObj, 0);
            }
        }
    }

    // Step 2: Fallback walk across all static 0-arg get_* properties on the Descriptions class.
    const size_t catIdx = static_cast<size_t>(cat);
    if (g_resolvedCounts[catIdx] >= g_categoryIndices[catIdx].size()) return;
    if (!g_exports.classGetMethods || !g_exports.methodGetName || !g_exports.methodGetParamCount) return;

    void* iter = nullptr;
    while (const il2cpp::MethodInfo* method = g_exports.classGetMethods(cls, &iter)) {
        const char* name = g_exports.methodGetName(method);
        if (!name || std::strncmp(name, "get_", 4) != 0) continue;
        if (std::strcmp(name, RR_S("get_Enum")) == 0) continue;
        if (g_exports.methodGetParamCount(method) != 0) continue;
        using fnGetter = void* (*)(const void*);
        auto fn = reinterpret_cast<fnGetter>(il2cpp::GetMethodPointer(method));
        if (!fn) continue;
        void* descObj = nullptr;
        if (il2cpp::RunGuarded([&]() { descObj = fn(method); }) && descObj) {
            RecordResolvedItem(cat, descObj);
        }
    }
}

void ResolveAllDescriptions() {
    EnsureExports();
    if (g_resolvedBase != il2cpp::g_api.base) {
        g_resolvedBase = il2cpp::g_api.base;
        g_resolvedDescPtrs.fill(nullptr);
        g_resolvedCounts.fill(0);
        g_descriptionsComplete = false;
        g_lastResolveAttemptMs = 0;
        g_resolveAttempts = 0;
    }
    if (g_descriptionsComplete || !il2cpp::g_api.initialized) return;

    const ULONGLONG now = GetTickCount64();
    if (g_lastResolveAttemptMs != 0 && now - g_lastResolveAttemptMs < 4000) return;
    g_lastResolveAttemptMs = now;
    ++g_resolveAttempts;

    ResolveDescriptionCategory(Category::Masks, RR_S("CharacterMaskDescriptions"));
    ResolveDescriptionCategory(Category::CostumesMale, RR_S("CharacterBodyDescriptions"));
    ResolveDescriptionCategory(Category::CostumesFemale, RR_S("CharacterFBodyDescriptions"));
    ResolveDescriptionCategory(Category::Bags, RR_S("CharacterBagDescriptions"));

    const uint32_t totalResolved =
        g_resolvedCounts[0] + g_resolvedCounts[1] + g_resolvedCounts[2] + g_resolvedCounts[3];
    // Avoid re-running 150+ IL2CPP reflection calls every few seconds in-game if a
    // newer/older bundle omits 1-2 items: stop scanning once resolved or after 3 tries.
    g_descriptionsComplete =
        (totalResolved > 0) ||
        g_resolveAttempts >= 8 ||
        (g_resolvedCounts[0] == g_categoryIndices[0].size() &&
         g_resolvedCounts[1] == g_categoryIndices[1].size() &&
         g_resolvedCounts[2] == g_categoryIndices[2].size() &&
         g_resolvedCounts[3] == g_categoryIndices[3].size());
}

void RefreshLocalInstances() {
    void* battleCust = nullptr;
    void* battleVer = nullptr;
    void* battleCharCust = nullptr;
    if (g_status.battleCharacter) {
        il2cpp::ReadInstancePointer(g_status.battleCharacter, RR_S("<CustomizationModel>k__BackingField"), &battleCust);
        il2cpp::ReadInstancePointer(g_status.battleCharacter, RR_S("<CustomizationVersionModel>k__BackingField"), &battleVer);
    }
    if (g_status.clientCharacter) {
        il2cpp::ReadInstancePointer(g_status.clientCharacter, RR_S("<CharacterCustomizationModel>k__BackingField"), &battleCharCust);
    }

    void* globalCust = nullptr;
    void* globalVer = nullptr;
    void* tempCust1 = nullptr;
    void* tempVer1 = nullptr;
    void* tempCust2 = nullptr;
    void* tempVer2 = nullptr;
    auto readDialogTemp = [](void* dialogModel, void*& outChar, void*& outVer) {
        if (!dialogModel) return;
        void* sceneModel = nullptr;
        if (!il2cpp::ReadInstancePointer(dialogModel, RR_S("<SkinCenterSceneModel>k__BackingField"), &sceneModel) || !sceneModel) return;
        void* tmpModel = nullptr;
        if (!il2cpp::ReadInstancePointer(sceneModel, RR_S("<TemporaryModel>k__BackingField"), &tmpModel) || !tmpModel) return;
        il2cpp::ReadInstancePointer(tmpModel, RR_S("<Character>k__BackingField"), &outChar);
        il2cpp::ReadInstancePointer(tmpModel, RR_S("<CharacterVersion>k__BackingField"), &outVer);
    };
    if (g_status.gameModel) {
        void* globalModel = nullptr;
        if (il2cpp::ReadInstancePointer(g_status.gameModel, RR_S("<GlobalModel>k__BackingField"), &globalModel) && globalModel) {
            il2cpp::ReadInstancePointer(globalModel, RR_S("<RegionUserCustomizationVersionModel>k__BackingField"), &globalVer);
            void* regionUser = nullptr;
            if (il2cpp::ReadInstancePointer(globalModel, RR_S("<RegionUserModel>k__BackingField"), &regionUser) && regionUser) {
                il2cpp::ReadInstancePointer(regionUser, RR_S("<CustomizationModel>k__BackingField"), &globalCust);
                if (!globalVer) {
                    il2cpp::ReadInstancePointer(regionUser, RR_S("<CustomizationVersionModel>k__BackingField"), &globalVer);
                }
            }
            void* customDialog = nullptr;
            if (il2cpp::ReadInstancePointer(globalModel, RR_S("<CharacterCustomizationDialogModel>k__BackingField"), &customDialog) && customDialog) {
                readDialogTemp(customDialog, tempCust1, tempVer1);
            }
            void* skinDialog = nullptr;
            if (il2cpp::ReadInstancePointer(globalModel, RR_S("<SkinCenterDialogModel>k__BackingField"), &skinDialog) && skinDialog) {
                readDialogTemp(skinDialog, tempCust2, tempVer2);
            }
        }
    }

    void* battleCustData = nullptr;
    void* globalCustData = nullptr;
    if (battleCust) il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(battleCust) + 0x10, &battleCustData);
    if (globalCust) il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(globalCust) + 0x10, &globalCustData);

    const bool changed =
        battleCust != g_localBattleCust.load(std::memory_order_relaxed) ||
        globalCust != g_localGlobalCust.load(std::memory_order_relaxed) ||
        battleVer != g_localBattleVer.load(std::memory_order_relaxed) ||
        globalVer != g_localGlobalVer.load(std::memory_order_relaxed) ||
        tempCust1 != g_localTempCust.load(std::memory_order_relaxed) ||
        tempCust2 != g_localTempCust2.load(std::memory_order_relaxed) ||
        tempVer1 != g_localTempVer.load(std::memory_order_relaxed) ||
        tempVer2 != g_localTempVer2.load(std::memory_order_relaxed);
    g_localBattleCust.store(battleCust, std::memory_order_release);
    g_localGlobalCust.store(globalCust, std::memory_order_release);
    g_localTempCust.store(tempCust1, std::memory_order_release);
    g_localTempCust2.store(tempCust2, std::memory_order_release);
    g_localBattleCustData.store(battleCustData, std::memory_order_release);
    g_localGlobalCustData.store(globalCustData, std::memory_order_release);
    g_localBattleVer.store(battleVer, std::memory_order_release);
    g_localGlobalVer.store(globalVer, std::memory_order_release);
    g_localTempVer.store(tempVer1, std::memory_order_release);
    g_localTempVer2.store(tempVer2, std::memory_order_release);
    g_localBattleCharCust.store(battleCharCust, std::memory_order_release);

    if (changed && g_cfg.skinChangerEnabled && HasAnySelection()) {
        g_versionBump.fetch_add(1, std::memory_order_release);
    }
    if (battleCharCust && g_cfg.skinChangerEnabled && HasAnySelection()) {
        ApplyCharVisibilityOverrides(battleCust, battleCharCust);
    }
}

void InstallHooksIfNeeded() {
    if (!il2cpp::g_api.initialized) return;
    static ULONGLONG s_lastHookRetryMs = 0;
    static int s_postInstallPasses = 0;
    const bool alreadyInstalled = g_hooksInstalled.load(std::memory_order_acquire);
    const ULONGLONG now = GetTickCount64();
    if (alreadyInstalled) {
        // A couple of late-arriving optional model classes are retried once or
        // twice; after that stop rescanning every vtable on a timer.
        if (s_postInstallPasses >= 2 || now - s_lastHookRetryMs < 2000) return;
        ++s_postInstallPasses;
    }

    auto* custCls = il2cpp::FindClass(RR_S("Models.dll"), RR_S("Models.Models.CustomizationModel"), RR_S("CustomizationModel"));
    auto* verCls = il2cpp::FindClass(RR_S("Models.dll"), RR_S("Models.Models.CustomizationVersionModel"), RR_S("CustomizationVersionModel"));
    if (!custCls || !verCls) return;
    s_lastHookRetryMs = now;

    EnsureClassInit(custCls);
    EnsureClassInit(verCls);

    g_slots[static_cast<size_t>(HookSlot::GetMask)] = {Category::Masks, &Config::skinMaskIndex, g_slots[0].original};
    g_slots[static_cast<size_t>(HookSlot::GetFMask)] = {Category::Masks, &Config::skinMaskIndex, g_slots[1].original};
    g_slots[static_cast<size_t>(HookSlot::GetBody)] = {Category::CostumesMale, &Config::skinBodyIndex, g_slots[2].original};
    g_slots[static_cast<size_t>(HookSlot::GetFBody)] = {Category::CostumesFemale, &Config::skinFBodyIndex, g_slots[3].original};
    g_slots[static_cast<size_t>(HookSlot::GetBag)] = {Category::Bags, &Config::skinBagIndex, g_slots[4].original};
    g_slots[static_cast<size_t>(HookSlot::GetFBag)] = {Category::Bags, &Config::skinBagIndex, g_slots[5].original};
    g_slots[static_cast<size_t>(HookSlot::TempGetMask)] = {Category::Masks, &Config::skinMaskIndex, g_slots[12].original};
    g_slots[static_cast<size_t>(HookSlot::TempGetFMask)] = {Category::Masks, &Config::skinMaskIndex, g_slots[13].original};
    g_slots[static_cast<size_t>(HookSlot::TempGetBody)] = {Category::CostumesMale, &Config::skinBodyIndex, g_slots[14].original};
    g_slots[static_cast<size_t>(HookSlot::TempGetFBody)] = {Category::CostumesFemale, &Config::skinFBodyIndex, g_slots[15].original};
    g_slots[static_cast<size_t>(HookSlot::TempGetBag)] = {Category::Bags, &Config::skinBagIndex, g_slots[16].original};
    g_slots[static_cast<size_t>(HookSlot::TempGetFBag)] = {Category::Bags, &Config::skinBagIndex, g_slots[17].original};

    auto patchSlot = [&](il2cpp::Il2CppClass* cls, HookSlot slot, const char* name, int args, void* hookFn, il2cpp::Il2CppClass* iface = nullptr) -> bool {
        void** origOut = &g_slots[static_cast<size_t>(slot)].original;
        const auto* m = il2cpp::FindMethod(cls, name, args);
        if (!m) return false;
        bool ok = il2cpp::PatchClassVirtualSlot(cls, m, hookFn, origOut);
        if (!ok && iface) {
            for (uint32_t ifaceIdx = 0; ifaceIdx < 48; ++ifaceIdx) {
                if (il2cpp::PatchClassInterfaceSlot(cls, iface, ifaceIdx, hookFn, origOut, m)) {
                    ok = true;
                    break;
                }
            }
        }
        return ok || (*origOut != nullptr);
    };

    auto* iCust = il2cpp::FindClass(RR_S("Models.dll"), RR_S("Models.Models.CustomizationModel"), RR_S("ICustomizationModel"));
    auto* iVer = il2cpp::FindClass(RR_S("Models.dll"), RR_S("Models.Models.CustomizationVersionModel"), RR_S("ICustomizationVersionModel"));

    bool coreOk = true;
    coreOk &= patchSlot(custCls, HookSlot::GetMask, RR_S("get_Mask"), 0, reinterpret_cast<void*>(&HookItemGetter<0>), iCust);
    coreOk &= patchSlot(custCls, HookSlot::GetFMask, RR_S("get_FMask"), 0, reinterpret_cast<void*>(&HookItemGetter<1>), iCust);
    coreOk &= patchSlot(custCls, HookSlot::GetBody, RR_S("get_Body"), 0, reinterpret_cast<void*>(&HookItemGetter<2>), iCust);
    coreOk &= patchSlot(custCls, HookSlot::GetFBody, RR_S("get_FBody"), 0, reinterpret_cast<void*>(&HookItemGetter<3>), iCust);
    coreOk &= patchSlot(custCls, HookSlot::GetBag, RR_S("get_Bag"), 0, reinterpret_cast<void*>(&HookItemGetter<4>), iCust);
    coreOk &= patchSlot(custCls, HookSlot::GetFBag, RR_S("get_FBag"), 0, reinterpret_cast<void*>(&HookItemGetter<5>), iCust);
    coreOk &= patchSlot(custCls, HookSlot::GetShowMask, RR_S("get_IsShowMaskEnabled"), 0, reinterpret_cast<void*>(&HookGetIsShowMaskEnabled<HookSlot::GetShowMask>), iCust);
    coreOk &= patchSlot(verCls, HookSlot::GetVersion, RR_S("get_Version"), 0, reinterpret_cast<void*>(&HookGetVersion<HookSlot::GetVersion>), iVer);
    (void)patchSlot(custCls, HookSlot::GetInfo, RR_S("GetInfo"), 0, reinterpret_cast<void*>(&HookGetInfo<HookSlot::GetInfo>), iCust);

    if (auto* tempCustCls = il2cpp::FindClass(RR_S("Global.dll"),
            RR_S("Game.Global.SkinCenter.UI.Models"), RR_S("CharacterTemporaryModel"))) {
        EnsureClassInit(tempCustCls);
        patchSlot(tempCustCls, HookSlot::TempGetMask, RR_S("get_Mask"), 0, reinterpret_cast<void*>(&HookItemGetter<12>), iCust);
        patchSlot(tempCustCls, HookSlot::TempGetFMask, RR_S("get_FMask"), 0, reinterpret_cast<void*>(&HookItemGetter<13>), iCust);
        patchSlot(tempCustCls, HookSlot::TempGetBody, RR_S("get_Body"), 0, reinterpret_cast<void*>(&HookItemGetter<14>), iCust);
        patchSlot(tempCustCls, HookSlot::TempGetFBody, RR_S("get_FBody"), 0, reinterpret_cast<void*>(&HookItemGetter<15>), iCust);
        patchSlot(tempCustCls, HookSlot::TempGetBag, RR_S("get_Bag"), 0, reinterpret_cast<void*>(&HookItemGetter<16>), iCust);
        patchSlot(tempCustCls, HookSlot::TempGetFBag, RR_S("get_FBag"), 0, reinterpret_cast<void*>(&HookItemGetter<17>), iCust);
        patchSlot(tempCustCls, HookSlot::TempGetShowMask, RR_S("get_IsShowMaskEnabled"), 0, reinterpret_cast<void*>(&HookGetIsShowMaskEnabled<HookSlot::TempGetShowMask>), iCust);
        patchSlot(tempCustCls, HookSlot::TempGetInfo, RR_S("GetInfo"), 0, reinterpret_cast<void*>(&HookGetInfo<HookSlot::TempGetInfo>), iCust);
    }
    if (auto* tempVerCls = il2cpp::FindClass(RR_S("Global.dll"),
            RR_S("Game.Global.SkinCenter.UI.Models"), RR_S("CharacterTemporaryVersionModel"))) {
        EnsureClassInit(tempVerCls);
        patchSlot(tempVerCls, HookSlot::TempGetVersion, RR_S("get_Version"), 0, reinterpret_cast<void*>(&HookGetVersion<HookSlot::TempGetVersion>), iVer);
    }

    if (auto* maleSnapCls = il2cpp::FindClass(RR_S("Global.dll"),
            RR_S("Game.Global.SkinCenter.Customization.Models"), RR_S("CustomizationMaleSnapshotModel"))) {
        EnsureClassInit(maleSnapCls);
        patchSlot(maleSnapCls, HookSlot::MaleSet, RR_S("Set"), 3,
            reinterpret_cast<void*>(&HookSnapshotSet<HookSlot::MaleSet, false>));
    }
    if (auto* femaleSnapCls = il2cpp::FindClass(RR_S("Global.dll"),
            RR_S("Game.Global.SkinCenter.Customization.Models"), RR_S("CustomizationFemaleSnapshotModel"))) {
        EnsureClassInit(femaleSnapCls);
        patchSlot(femaleSnapCls, HookSlot::FemaleSet, RR_S("Set"), 3,
            reinterpret_cast<void*>(&HookSnapshotSet<HookSlot::FemaleSet, true>));
    }
    if (auto* visUpdCls = il2cpp::FindClass(RR_S("Battle.dll"),
            RR_S("Game.Battle.Entities.BattleCharacter.Customize.Updaters"), RR_S("CharacterBagAndMaskVisibleModelUpdater"))) {
        EnsureClassInit(visUpdCls);
        auto* iUpdater = il2cpp::FindClassAnyImage(RR_S("Core.Updater"), RR_S("IUpdater"));
        patchSlot(visUpdCls, HookSlot::VisibleUpdate, RR_S("Update"), 0,
            reinterpret_cast<void*>(&HookVisibleUpdaterUpdate), iUpdater);
    }

    if (coreOk && !alreadyInstalled) {
        g_hooksInstalled.store(true, std::memory_order_release);
        g_versionBump.fetch_add(1, std::memory_order_release);
    }
}

} // namespace

size_t GetCategoryCount(Category category) {
    EnsureCatalog();
    const size_t catIdx = static_cast<size_t>(category);
    return catIdx < g_categoryIndices.size() ? g_categoryIndices[catIdx].size() : 0;
}

const ItemInfo* GetCategoryItem(Category category, int categoryIndex) {
    EnsureCatalog();
    const size_t catIdx = static_cast<size_t>(category);
    if (catIdx >= g_categoryIndices.size() || categoryIndex < 0) return nullptr;
    const auto& list = g_categoryIndices[catIdx];
    if (static_cast<size_t>(categoryIndex) >= list.size()) return nullptr;
    return &g_items[static_cast<size_t>(list[static_cast<size_t>(categoryIndex)])];
}

const ItemInfo* FindById(Category category, const char* id, int* outCategoryIndex) {
    EnsureCatalog();
    if (!id || !*id) return nullptr;
    const size_t catIdx = static_cast<size_t>(category);
    if (catIdx >= g_categoryIndices.size()) return nullptr;
    const auto& list = g_categoryIndices[catIdx];
    for (size_t i = 0; i < list.size(); ++i) {
        const ItemInfo& info = g_items[static_cast<size_t>(list[i])];
        if (std::strcmp(info.id, id) == 0) {
            if (outCategoryIndex) *outCategoryIndex = static_cast<int>(i);
            return &info;
        }
    }
    return nullptr;
}

int FindEquivalentCostumeIndex(Category fromCategory, int fromIndex, Category toCategory) {
    const ItemInfo* src = GetCategoryItem(fromCategory, fromIndex);
    if (!src) return -1;
    if (fromCategory == toCategory) return fromIndex;

    std::string candidate;
    if (fromCategory == Category::CostumesMale && toCategory == Category::CostumesFemale) {
        candidate = std::string("f_") + src->id;
    } else if (fromCategory == Category::CostumesFemale && toCategory == Category::CostumesMale) {
        const std::string_view sv(src->id);
        candidate = sv.rfind("f_", 0) == 0 ? std::string(sv.substr(2)) : std::string(sv);
    } else {
        return -1;
    }

    int outIdx = -1;
    if (FindById(toCategory, candidate.c_str(), &outIdx)) return outIdx;

    // Fallback: match localized English display name if male/female ID stem differs.
    const size_t dstCount = GetCategoryCount(toCategory);
    for (size_t i = 0; i < dstCount; ++i) {
        const ItemInfo* dst = GetCategoryItem(toCategory, static_cast<int>(i));
        if (dst && std::strcmp(dst->name, src->name) == 0) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

bool EnsurePreviewAtlas() {
    if (g_atlasReady.load(std::memory_order_acquire)) return true;
    ScopedExclusiveLock lock(g_atlasLock);
    if (g_atlasReady.load(std::memory_order_relaxed)) return true;
    const ULONGLONG now = GetTickCount64();
    if (now < g_atlasRetryAt.load(std::memory_order_relaxed)) return false;

    // No CRT vector/allocator in this path: manual-map threads have no
    // registered CRT TLS block, and an allocation failure here used to blank
    // every preview with no diagnostic. VirtualAlloc + stb custom heap keeps
    // the decode independent of CRT thread state.
    const size_t pngBytes = sizeof(kSkinAtlasPngEnc);
    void* pngRaw = VirtualAlloc(nullptr, pngBytes, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (!pngRaw) {
        g_atlasRetryAt.store(now + 2000, std::memory_order_relaxed);
        return false;
    }
    uint8_t* png = static_cast<uint8_t*>(pngRaw);
    const uint8_t zero = static_cast<uint8_t>(obf::g_runtimeZeroMask);
    for (size_t i = 0; i < pngBytes; ++i) {
        const uint8_t key = static_cast<uint8_t>(0xA7 ^ ((i * 29) & 0xFF));
        png[i] = static_cast<uint8_t>(kSkinAtlasPngEnc[i] ^ key ^ zero);
    }

    int width = 0, height = 0, channels = 0;
    stbi_uc* decoded = stbi_load_from_memory(png, static_cast<int>(pngBytes), &width, &height, &channels, 4);
    SecureZeroMemory(png, pngBytes);
    VirtualFree(pngRaw, 0, MEM_RELEASE);

    if (!decoded || width != static_cast<int>(kSkinAtlasWidth) || height != static_cast<int>(kSkinAtlasHeight)) {
        if (decoded) stbi_image_free(decoded);
        g_atlasRetryAt.store(GetTickCount64() + 2000, std::memory_order_relaxed);
        return false;
    }

    std::memcpy(g_atlasPixels.data(), decoded, kAtlasPixelCount * sizeof(uint32_t));
    stbi_image_free(decoded);
    g_atlasRetryAt.store(0, std::memory_order_relaxed);
    g_atlasReady.store(true, std::memory_order_release);
    return true;
}

const uint32_t* GetPreviewAtlasPixels(uint32_t* outWidth, uint32_t* outHeight) {
    if (!EnsurePreviewAtlas()) return nullptr;
    if (outWidth) *outWidth = kSkinAtlasWidth;
    if (outHeight) *outHeight = kSkinAtlasHeight;
    return g_atlasPixels.data();
}

void ReleasePreviewAtlas() {
    ScopedExclusiveLock lock(g_atlasLock);
    g_atlasReady.store(false, std::memory_order_release);
    g_atlasRetryAt.store(0, std::memory_order_relaxed);
    std::memset(g_atlasPixels.data(), 0, sizeof(g_atlasPixels));
}

void NotifySelectionChanged() {
    g_versionBump.fetch_add(1, std::memory_order_release);
}

void OnMainThreadTick() {
    EnsureCatalog();
    if (g_unloadRequested.load(std::memory_order_acquire)) {
        ShutdownOnMainThread();
        return;
    }
    if (!g_cfg.skinChangerEnabled || g_cfg.presentOnly) return;

    ResolveAllDescriptions();
    InstallHooksIfNeeded();
    RefreshLocalInstances();
}

void ShutdownOnMainThread() {
    if (!g_shuttingDown.exchange(true, std::memory_order_acq_rel)) {
        g_versionBump.fetch_add(1, std::memory_order_release);
    }
}

State CurrentState() {
    EnsureCatalog();
    if (g_shuttingDown.load(std::memory_order_acquire) || !g_cfg.skinChangerEnabled)
        return State::Disabled;
    if (g_cfg.presentOnly)
        return State::Unsupported;
    if (!il2cpp::g_api.initialized)
        return State::WaitingRuntime;
    if (!g_hooksInstalled.load(std::memory_order_acquire))
        return State::WaitingRuntime;
    if (!HasAnySelection())
        return State::Ready;
    return (g_localBattleCust.load(std::memory_order_acquire) ||
            g_localGlobalCust.load(std::memory_order_acquire) ||
            g_localTempCust.load(std::memory_order_acquire) ||
            g_localTempCust2.load(std::memory_order_acquire))
        ? State::Active
        : State::Ready;
}

Diagnostics GetDiagnostics() {
    EnsureCatalog();
    Diagnostics diag{};
    diag.state = CurrentState();
    diag.hooked = g_hooksInstalled.load(std::memory_order_acquire);
    diag.catalogReady = g_catalogReady.load(std::memory_order_acquire);
    diag.atlasReady = g_atlasReady.load(std::memory_order_acquire);
    diag.masksResolved = g_resolvedCounts[0];
    diag.bodiesMaleResolved = g_resolvedCounts[1];
    diag.bodiesFemaleResolved = g_resolvedCounts[2];
    diag.bagsResolved = g_resolvedCounts[3];
    diag.hookHits = g_hookHits.load(std::memory_order_acquire);

    switch (diag.state) {
        case State::Disabled:
            diag.detail = "Enable overrides to preview mask, costume, and bag locally.";
            break;
        case State::Unsupported:
            diag.detail = "Paused while present-only runtime mode is active.";
            break;
        case State::WaitingRuntime:
            diag.detail = "Waiting for game customization classes and enum descriptions.";
            break;
        case State::Ready:
            diag.detail = HasAnySelection()
                ? "Ready. Waiting for local character customization instance."
                : "Hooked and ready. Pick any mask, costume, or bag card.";
            break;
        case State::Active:
            diag.detail = "Client-side skin overrides active with zero server messages.";
            break;
        case State::Failed:
            diag.detail = "Failed to resolve customization virtual table.";
            break;
    }
    if (!diag.atlasReady && g_atlasRetryAt.load(std::memory_order_relaxed) != 0) {
        diag.detail = "Preview atlas unavailable. Replace with the current build.";
    }
    return diag;
}

const char* StateName(State state) {
    switch (state) {
        case State::Disabled: return "DISABLED";
        case State::Ready: return "READY";
        case State::Active: return "ACTIVE";
        case State::WaitingRuntime: return "WAITING";
        case State::Unsupported: return "UNSUPPORTED";
        case State::Failed: return "FAILED";
    }
    return "UNKNOWN";
}

const char* RarityName(uint8_t rarity) {
    switch (rarity) {
        case 0: return "Starter";
        case 1: return "Common";
        case 2: return "Uncommon";
        case 3: return "Rare";
        case 4: return "Epic";
        case 5: return "Legendary";
        case 6: return "Mythic";
        default: return "Special";
    }
}

uint32_t RarityColorRgba(uint8_t rarity) {
    switch (rarity) {
        case 0: return ColorRgba(148, 156, 168);
        case 1: return ColorRgba(176, 184, 198);
        case 2: return ColorRgba(82, 224, 138);
        case 3: return ColorRgba(82, 180, 255);
        case 4: return ColorRgba(184, 108, 255);
        case 5: return ColorRgba(255, 184, 68);
        case 6: return ColorRgba(255, 84, 112);
        default: return ColorRgba(180, 186, 198);
    }
}

} // namespace rr::skinchanger
