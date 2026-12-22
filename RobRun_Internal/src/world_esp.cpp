#include "world_esp.h"
#include "appearance.h"
#include "config.h"
#include "esp_geometry.h"
#include "il2cpp.h"
#include "obf_str.h"
#include "offsets.h"
#include "renderer.h"
#include "third_party/stb_image.h"
#include <windows.h>
#include <algorithm>
#include <array>
#include <atomic>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <string>
#include <vector>

namespace rr::world_esp {
namespace {

#include "world_catalog.inl"

constexpr size_t kMaxWorldItems = 240;
constexpr size_t kMaxWorldCargos = 128;
constexpr size_t kMaxBaseSnapshots = 32;
constexpr ULONGLONG kCollectIntervalMs = 110ULL;

struct WorldItemSnapshot {
    Vec3 pos{};
    float distanceM = 0.0f;
    int64_t value = 0;
    int32_t count = 1;
    std::array<char, 80> id{};
    std::array<char, 80> label{};
};

struct WorldCargoSnapshot {
    Vec3 pos{};
    float distanceM = 0.0f;
    int64_t value = 0;
    bool isEventSpawn = false;
    std::array<char, 80> id{};
    std::array<char, 80> label{};
};

struct BaseBuildingRow {
    std::array<char, 64> name{};
    int defPoints = 0;
    bool defEstimated = true;
    bool isWall = false;
    int breachedStorage = 0;
    int totalStorage = 0;
    int filledRacks = 0;
    int totalRacks = 0;
    int vehicleCount = 0;
    std::array<char, 96> vehicleNames{};
};

struct BaseSnapshot {
    Vec3 pos{};
    float distanceM = 0.0f;
    int spotIndex = 0;
    bool occupied = false;
    std::array<char, 32> ownerClanTag{};
    std::array<char, 64> ownerNickname{};
    int64_t knownTotal = 0;
    int64_t itemsValue = 0;
    int64_t cargoValue = 0;
    int64_t tablesValue = 0;
    int64_t dirtyCash = 0;
    int64_t cleanCash = 0;
    int stockedX = 0;
    int stockedY = 0;
    int awaitingInventories = 0;
    std::vector<BaseBuildingRow> buildings;
};

struct WorldFrameData {
    std::vector<WorldItemSnapshot> items;
    std::vector<WorldCargoSnapshot> cargos;
    std::vector<BaseSnapshot> bases;
    ULONGLONG capturedMs = 0;
};

struct MethodCache {
    il2cpp::Il2CppClass* klass = nullptr;
    const il2cpp::MethodInfo* getValue = nullptr;
    const il2cpp::MethodInfo* getId = nullptr;
    const il2cpp::MethodInfo* getItem = nullptr;
    const il2cpp::MethodInfo* getIsEmpty = nullptr;
    const il2cpp::MethodInfo* getStack = nullptr;
    const il2cpp::MethodInfo* getAmmo = nullptr;
    const il2cpp::MethodInfo* getDurability = nullptr;
    uint32_t probed = 0;
};

SRWLOCK g_catalogLock = SRWLOCK_INIT;
std::atomic<bool> g_stringsReady{false};
std::vector<char> g_strPool;

SRWLOCK g_atlasLock = SRWLOCK_INIT;
std::atomic<bool> g_itemAtlasReady{false};
std::atomic<bool> g_cargoAtlasReady{false};
std::vector<uint32_t> g_itemAtlasPixels;
std::vector<uint32_t> g_cargoAtlasPixels;

SRWLOCK g_snapLock = SRWLOCK_INIT;
WorldFrameData g_published;
WorldFrameData g_scratch;
ULONGLONG g_lastCollectMs = 0;
uintptr_t g_cachedWorldBase = 0;

std::array<MethodCache, 96> g_mcache{};
size_t g_mcacheNext = 0;

struct RuntimePtrs {
    uintptr_t base = 0;
    const il2cpp::MethodInfo* calcPlotDef = nullptr;
    const il2cpp::MethodInfo* collectionTableAssetsVal = nullptr;
    const il2cpp::MethodInfo* realmGetInvAssetsVal = nullptr;
    const il2cpp::MethodInfo* realmGetInvItemAssetsVal = nullptr;
    const il2cpp::MethodInfo* wbDirtyAmount = nullptr;
    const il2cpp::MethodInfo* wbCleanAmount = nullptr;
    const il2cpp::MethodInfo* mainExtStorages = nullptr;
    const il2cpp::MethodInfo* outExtStorages = nullptr;
    const il2cpp::MethodInfo* staticLootGetItem = nullptr;
    const il2cpp::MethodInfo* randomLootGetItem = nullptr;
    const il2cpp::MethodInfo* randomLootIsEmpty = nullptr;
    const il2cpp::MethodInfo* cashLootGetAmount = nullptr;
    bool resolved = false;
} g_rt;

void EnsureStrings() {
    if (g_stringsReady.load(std::memory_order_acquire)) return;
    AcquireSRWLockExclusive(&g_catalogLock);
    if (!g_stringsReady.load(std::memory_order_relaxed)) {
        const size_t n = sizeof(kWorldStringsEnc);
        g_strPool.resize(n + 1, '\0');
        const uint8_t zero = static_cast<uint8_t>(obf::g_runtimeZeroMask);
        for (size_t i = 0; i < n; ++i) {
            const uint8_t key = static_cast<uint8_t>((kWorldStrXorBase + i * kWorldStrXorStep) & 0xFFu);
            g_strPool[i] = static_cast<char>(kWorldStringsEnc[i] ^ key ^ zero);
        }
        g_strPool[n] = '\0';
        g_stringsReady.store(true, std::memory_order_release);
    }
    ReleaseSRWLockExclusive(&g_catalogLock);
}

const char* PoolStr(uint32_t offset) {
    EnsureStrings();
    if (offset >= g_strPool.size()) return "";
    return &g_strPool[offset];
}

void NormalizedKey(const char* src, char* dst, size_t cap) {
    if (!dst || cap == 0) return;
    dst[0] = '\0';
    if (!src) return;
    size_t out = 0;
    for (size_t i = 0; src[i] != '\0' && out + 1 < cap; ++i) {
        const unsigned char c = static_cast<unsigned char>(src[i]);
        if (std::isalnum(c)) {
            dst[out++] = static_cast<char>(std::tolower(c));
        }
    }
    dst[out] = '\0';
}

const CatalogItemEntry* FindItemCatalogEntry(const char* itemId) {
    if (!itemId || !*itemId) return nullptr;
    EnsureStrings();
    for (const auto& e : kItemCatalog) {
        if (std::strcmp(PoolStr(e.idOff), itemId) == 0) return &e;
    }
    char want[96]{};
    char have[96]{};
    NormalizedKey(itemId, want, sizeof(want));
    if (!want[0]) return nullptr;
    for (const auto& e : kItemCatalog) {
        NormalizedKey(PoolStr(e.idOff), have, sizeof(have));
        if (std::strcmp(have, want) == 0) return &e;
    }
    return nullptr;
}

const CatalogItemEntry* FindCargoCatalogEntry(const char* cargoId) {
    if (!cargoId || !*cargoId) return nullptr;
    EnsureStrings();
    for (const auto& e : kCargoCatalog) {
        if (std::strcmp(PoolStr(e.idOff), cargoId) == 0) return &e;
    }
    char want[96]{};
    char have[96]{};
    NormalizedKey(cargoId, want, sizeof(want));
    if (!want[0]) return nullptr;
    for (const auto& e : kCargoCatalog) {
        NormalizedKey(PoolStr(e.idOff), have, sizeof(have));
        if (std::strcmp(have, want) == 0) return &e;
    }
    return nullptr;
}

bool DecodeAtlasPng(const uint8_t* enc, size_t encSize, uint32_t expectedW, uint32_t expectedH,
                    std::vector<uint32_t>& outPixels, std::atomic<bool>& readyFlag) {
    if (readyFlag.load(std::memory_order_acquire)) return !outPixels.empty();
    AcquireSRWLockExclusive(&g_atlasLock);
    if (readyFlag.load(std::memory_order_relaxed)) {
        ReleaseSRWLockExclusive(&g_atlasLock);
        return !outPixels.empty();
    }

    std::vector<uint8_t> png(encSize);
    const uint8_t zero = static_cast<uint8_t>(obf::g_runtimeZeroMask);
    for (size_t i = 0; i < encSize; ++i) {
        const uint8_t key = static_cast<uint8_t>((kWorldPngXorBase + i * kWorldPngXorStep) & 0xFFu);
        png[i] = static_cast<uint8_t>(enc[i] ^ key ^ zero);
    }

    int w = 0, h = 0, ch = 0;
    stbi_uc* decoded = stbi_load_from_memory(png.data(), static_cast<int>(encSize), &w, &h, &ch, 4);
    SecureZeroMemory(png.data(), png.size());

    bool ok = false;
    if (decoded && w == static_cast<int>(expectedW) && h == static_cast<int>(expectedH)) {
        const size_t pixelCount = static_cast<size_t>(expectedW) * static_cast<size_t>(expectedH);
        outPixels.resize(pixelCount);
        std::memcpy(outPixels.data(), decoded, pixelCount * sizeof(uint32_t));
        ok = true;
    }
    if (decoded) stbi_image_free(decoded);
    readyFlag.store(ok, std::memory_order_release);
    ReleaseSRWLockExclusive(&g_atlasLock);
    return ok;
}

bool EnsureItemAtlas() {
    return DecodeAtlasPng(kItemAtlasPngEnc, sizeof(kItemAtlasPngEnc),
        kItemAtlasWidth, kItemAtlasHeight, g_itemAtlasPixels, g_itemAtlasReady);
}

bool EnsureCargoAtlas() {
    return DecodeAtlasPng(kCargoAtlasPngEnc, sizeof(kCargoAtlasPngEnc),
        kCargoAtlasWidth, kCargoAtlasHeight, g_cargoAtlasPixels, g_cargoAtlasReady);
}

void ResetRuntimeIfNeeded() {
    if (g_rt.base == il2cpp::g_api.base) return;
    g_rt = {};
    g_rt.base = il2cpp::g_api.base;
    g_mcache = {};
    g_mcacheNext = 0;
}

void EnsureRuntimeApis() {
    ResetRuntimeIfNeeded();
    if (g_rt.resolved || !il2cpp::g_api.initialized) return;
    g_rt.resolved = true;

    if (auto* c = il2cpp::FindClass(RR_S("Models.dll"), RR_S("Models.Utils.Extensions"), RR_S("DefenseBlockExtensions"))) {
        g_rt.calcPlotDef = il2cpp::FindMethod(c, RR_S("CalculatePlotDefensePoints"), 3);
    }
    if (auto* c = il2cpp::FindClass(RR_S("Models.dll"), RR_S("Models.Utils.Extensions"), RR_S("CollectionTableExtensions"))) {
        g_rt.collectionTableAssetsVal = il2cpp::FindMethod(c, RR_S("GetAssetsValue"), 1);
    }
    if (auto* c = il2cpp::FindClass(RR_S("Models.dll"), RR_S("Models.Utils.Extensions"), RR_S("RealmAssetsValueExtensions"))) {
        g_rt.realmGetInvAssetsVal = il2cpp::FindMethod(c, RR_S("GetInventoryAssetsValue"), 1);
        g_rt.realmGetInvItemAssetsVal = il2cpp::FindMethod(c, RR_S("GetInventoryItemAssetsValue"), 4);
    }
    if (auto* c = il2cpp::FindClass(RR_S("Models.dll"), RR_S("Models.Models.MoneyWorkbenchModel"), RR_S("MoneyWorkbenchModel"))) {
        g_rt.wbDirtyAmount = il2cpp::FindMethod(c, RR_S("get_DirtyAmount"), 0);
        g_rt.wbCleanAmount = il2cpp::FindMethod(c, RR_S("get_CleanAmount"), 0);
    }
    if (auto* c = il2cpp::FindClass(RR_S("Models.dll"), RR_S("Models.Utils.Extensions.Builder"), RR_S("MainBuildingExtensions"))) {
        g_rt.mainExtStorages = il2cpp::FindMethod(c, RR_S("GetBreachedAndTotalStoragesCounts"), 1);
    }
    if (auto* c = il2cpp::FindClass(RR_S("Models.dll"), RR_S("Models.Utils.Extensions.Builder"), RR_S("OutbuildingExtensions"))) {
        g_rt.outExtStorages = il2cpp::FindMethod(c, RR_S("GetBreachedAndTotalStoragesCounts"), 1);
    }
    if (auto* c = il2cpp::FindClass(RR_S("Models.dll"), RR_S("Models.Models.LootObjectModel.Static"), RR_S("StaticLootObjectModel"))) {
        g_rt.staticLootGetItem = il2cpp::FindMethod(c, RR_S("get_Item"), 0);
    }
    if (auto* c = il2cpp::FindClass(RR_S("Models.dll"), RR_S("Models.Models.LootObjectModel.Random"), RR_S("RandomLootObjectModel"))) {
        g_rt.randomLootGetItem = il2cpp::FindMethod(c, RR_S("get_Item"), 0);
        g_rt.randomLootIsEmpty = il2cpp::FindMethod(c, RR_S("get_IsEmpty"), 0);
    }
    if (auto* c = il2cpp::FindClass(RR_S("Models.dll"), RR_S("Models.Models.CashLootNode"), RR_S("CashLootNodeModel"))) {
        g_rt.cashLootGetAmount = il2cpp::FindMethod(c, RR_S("get_CashAmount"), 0);
    }
}

void* ResolveFn(const il2cpp::MethodInfo* method, uintptr_t rvaFallback) {
    if (void* ptr = il2cpp::GetMethodPointer(method)) return ptr;
    if (il2cpp::g_api.base && rvaFallback != 0) {
        return reinterpret_cast<void*>(il2cpp::g_api.base + rvaFallback);
    }
    return nullptr;
}

il2cpp::Il2CppClass* ClassOf(void* obj) {
    il2cpp::Il2CppClass* k = nullptr;
    il2cpp::SafeReadPtr(obj, reinterpret_cast<void**>(&k));
    return k;
}

MethodCache& CacheFor(il2cpp::Il2CppClass* klass) {
    for (auto& entry : g_mcache) {
        if (entry.klass == klass) return entry;
    }
    auto& entry = g_mcache[g_mcacheNext++ % g_mcache.size()];
    entry = {};
    entry.klass = klass;
    return entry;
}

const il2cpp::MethodInfo* GetCachedMethod(void* obj, uint8_t kind) {
    auto* klass = ClassOf(obj);
    if (!klass) return nullptr;
    auto& c = CacheFor(klass);
    const uint32_t bit = uint32_t{1} << kind;
    const il2cpp::MethodInfo** slot = nullptr;
    switch (kind) {
        case 0: slot = &c.getValue; break;
        case 1: slot = &c.getId; break;
        case 2: slot = &c.getItem; break;
        case 3: slot = &c.getIsEmpty; break;
        case 4: slot = &c.getStack; break;
        case 5: slot = &c.getAmmo; break;
        case 6: slot = &c.getDurability; break;
        default: return nullptr;
    }
    if (!(c.probed & bit)) {
        c.probed |= bit;
        switch (kind) {
            case 0: { auto s = RR_S("get_Value"); *slot = il2cpp::FindMethod(klass, s.c_str(), 0); break; }
            case 1: { auto s = RR_S("get_Id"); *slot = il2cpp::FindMethod(klass, s.c_str(), 0); break; }
            case 2: { auto s = RR_S("get_Item"); *slot = il2cpp::FindMethod(klass, s.c_str(), 0); break; }
            case 3: { auto s = RR_S("get_IsEmpty"); *slot = il2cpp::FindMethod(klass, s.c_str(), 0); break; }
            case 4: { auto s = RR_S("get_StackModel"); *slot = il2cpp::FindMethod(klass, s.c_str(), 0); break; }
            case 5: { auto s = RR_S("get_AmmoModel"); *slot = il2cpp::FindMethod(klass, s.c_str(), 0); break; }
            case 6: { auto s = RR_S("get_DurabilityModel"); *slot = il2cpp::FindMethod(klass, s.c_str(), 0); break; }
            default: break;
        }
    }
    return *slot;
}

void* CallPtrGetter(void* obj, uint8_t kind) {
    if (!obj) return nullptr;
    const auto* m = GetCachedMethod(obj, kind);
    using Fn = void* (*)(void*, const void*);
    auto fn = reinterpret_cast<Fn>(il2cpp::GetMethodPointer(m));
    if (!fn) return nullptr;
    void* out = nullptr;
    if (!il2cpp::RunGuarded([&]() { out = fn(obj, m); })) return nullptr;
    return out;
}

bool CallBoolGetter(void* obj, uint8_t kind, bool& outVal) {
    outVal = false;
    if (!obj) return false;
    const auto* m = GetCachedMethod(obj, kind);
    using Fn = bool (*)(void*, const void*);
    auto fn = reinterpret_cast<Fn>(il2cpp::GetMethodPointer(m));
    if (!fn) return false;
    bool v = false;
    if (!il2cpp::RunGuarded([&]() { v = fn(obj, m); })) return false;
    outVal = v;
    return true;
}

bool CallIntGetter(void* obj, uint8_t kind, int32_t& outVal) {
    outVal = 0;
    if (!obj) return false;
    const auto* m = GetCachedMethod(obj, kind);
    using Fn = int32_t (*)(void*, const void*);
    auto fn = reinterpret_cast<Fn>(il2cpp::GetMethodPointer(m));
    if (!fn) return false;
    int32_t v = 0;
    if (!il2cpp::RunGuarded([&]() { v = fn(obj, m); })) return false;
    outVal = v;
    return true;
}

bool CallNamedBool(void* obj, const char* methodName, bool& outVal) {
    outVal = false;
    auto* klass = ClassOf(obj);
    if (!klass) return false;
    const auto* m = il2cpp::FindMethod(klass, methodName, 0);
    using Fn = bool (*)(void*, const void*);
    auto fn = reinterpret_cast<Fn>(il2cpp::GetMethodPointer(m));
    if (!fn) return false;
    bool v = false;
    if (!il2cpp::RunGuarded([&]() { v = fn(obj, m); })) return false;
    outVal = v;
    return true;
}

bool CallNamedInt(void* obj, const char* methodName, int32_t& outVal) {
    outVal = 0;
    auto* klass = ClassOf(obj);
    if (!klass) return false;
    const auto* m = il2cpp::FindMethod(klass, methodName, 0);
    using Fn = int32_t (*)(void*, const void*);
    auto fn = reinterpret_cast<Fn>(il2cpp::GetMethodPointer(m));
    if (!fn) return false;
    int32_t v = 0;
    if (!il2cpp::RunGuarded([&]() { v = fn(obj, m); })) return false;
    outVal = v;
    return true;
}

void* CallNamedPtr(void* obj, const char* methodName) {
    auto* klass = ClassOf(obj);
    if (!klass) return nullptr;
    const auto* m = il2cpp::FindMethod(klass, methodName, 0);
    using Fn = void* (*)(void*, const void*);
    auto fn = reinterpret_cast<Fn>(il2cpp::GetMethodPointer(m));
    if (!fn) return nullptr;
    void* v = nullptr;
    if (!il2cpp::RunGuarded([&]() { v = fn(obj, m); })) return nullptr;
    return v;
}

template <size_t N>
bool ReadManagedString(void* strObj, std::array<char, N>& out) {
    out = {};
    if (!strObj) return false;
    int32_t len = 0;
    if (!il2cpp::SafeRead<int32_t>(strObj, 0x10, &len) || len <= 0) return false;
    const int32_t copyLen = (std::min)(len, static_cast<int32_t>(N - 1));
    std::array<uint16_t, N> wide{};
    const auto* src = reinterpret_cast<const uint8_t*>(strObj) + 0x14;
    if (!il2cpp::RunGuarded([&]() { std::memcpy(wide.data(), src, static_cast<size_t>(copyLen) * sizeof(uint16_t)); }))
        return false;
    for (int32_t i = 0; i < copyLen; ++i) {
        const uint16_t c = wide[static_cast<size_t>(i)];
        out[static_cast<size_t>(i)] = (c >= 32 && c <= 126) ? static_cast<char>(c) : '?';
    }
    out[static_cast<size_t>(copyLen)] = '\0';
    return copyLen > 0;
}

template <size_t N>
bool ReadEnumId(void* enumItem, std::array<char, N>& out) {
    out = {};
    if (!enumItem) return false;
    void* strObj = nullptr;
    if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(enumItem) + offsets::field::EnumItem_Id, &strObj) &&
        strObj && ReadManagedString(strObj, out)) {
        return true;
    }
    void* fallback = CallPtrGetter(enumItem, 1);
    return fallback && ReadManagedString(fallback, out);
}

void* UnwrapDescModel(void* descModel) {
    if (!descModel) return nullptr;
    void* val = CallPtrGetter(descModel, 0);
    if (val) return val;
    if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(descModel) + 0x10, &val) && val) {
        return val;
    }
    return nullptr;
}

template <typename Fn>
void ForEachDictIntObj(void* dict, Fn&& cb, size_t maxItems = 4096) {
    if (!dict) return;
    void* entries = nullptr;
    int32_t count = 0;
    uint32_t cap = 0;
    if (!il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(dict) + offsets::field::Dict_Entries, &entries) || !entries ||
        !il2cpp::SafeRead<int32_t>(dict, offsets::field::Dict_Count, &count) || count <= 0 ||
        !il2cpp::SafeRead<uint32_t>(entries, offsets::field::Array_Length, &cap) || cap == 0) {
        return;
    }
    const size_t limit = (std::min)({static_cast<size_t>(count), static_cast<size_t>(cap), maxItems});
    const auto* base = reinterpret_cast<const uint8_t*>(entries) + offsets::field::Array_Data;
    for (size_t i = 0; i < limit; ++i) {
        const auto* entry = base + i * offsets::field::DictIntObj_Stride;
        int32_t hash = -1;
        int32_t key = 0;
        void* val = nullptr;
        if (!il2cpp::SafeRead<int32_t>(entry, offsets::field::DictIntObj_EntryHash, &hash) || hash < 0) continue;
        il2cpp::SafeRead<int32_t>(entry, offsets::field::DictIntObj_EntryKey, &key);
        if (!il2cpp::SafeReadPtr(entry + offsets::field::DictIntObj_EntryValue, &val) || !val) continue;
        cb(key, val);
    }
}

void* LookupDictIntObj(void* dict, int32_t wantKey) {
    void* found = nullptr;
    if (!dict) return nullptr;
    void* entries = nullptr;
    int32_t count = 0;
    uint32_t cap = 0;
    if (!il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(dict) + offsets::field::Dict_Entries, &entries) || !entries ||
        !il2cpp::SafeRead<int32_t>(dict, offsets::field::Dict_Count, &count) || count <= 0 ||
        !il2cpp::SafeRead<uint32_t>(entries, offsets::field::Array_Length, &cap) || cap == 0) {
        return nullptr;
    }
    const size_t limit = (std::min)({static_cast<size_t>(count), static_cast<size_t>(cap), size_t{8192}});
    const auto* base = reinterpret_cast<const uint8_t*>(entries) + offsets::field::Array_Data;
    for (size_t i = 0; i < limit; ++i) {
        const auto* entry = base + i * offsets::field::DictIntObj_Stride;
        int32_t hash = -1;
        int32_t key = 0;
        if (!il2cpp::SafeRead<int32_t>(entry, offsets::field::DictIntObj_EntryHash, &hash) || hash < 0) continue;
        if (!il2cpp::SafeRead<int32_t>(entry, offsets::field::DictIntObj_EntryKey, &key) || key != wantKey) continue;
        il2cpp::SafeReadPtr(entry + offsets::field::DictIntObj_EntryValue, &found);
        return found;
    }
    return nullptr;
}

template <typename Fn>
void ForEachDictPtrObj(void* dict, Fn&& cb, size_t maxItems = 4096) {
    if (!dict) return;
    void* entries = nullptr;
    int32_t count = 0;
    uint32_t cap = 0;
    if (!il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(dict) + offsets::field::Dict_Entries, &entries) || !entries ||
        !il2cpp::SafeRead<int32_t>(dict, offsets::field::Dict_Count, &count) || count <= 0 ||
        !il2cpp::SafeRead<uint32_t>(entries, offsets::field::Array_Length, &cap) || cap == 0) {
        return;
    }
    const size_t limit = (std::min)({static_cast<size_t>(count), static_cast<size_t>(cap), maxItems});
    const auto* base = reinterpret_cast<const uint8_t*>(entries) + offsets::field::Array_Data;
    for (size_t i = 0; i < limit; ++i) {
        const auto* entry = base + i * offsets::field::DictIntObj_Stride;
        int32_t hash = -1;
        void* key = nullptr;
        void* val = nullptr;
        if (!il2cpp::SafeRead<int32_t>(entry, offsets::field::DictIntObj_EntryHash, &hash) || hash < 0) continue;
        il2cpp::SafeReadPtr(entry + offsets::field::DictIntObj_EntryKey, &key);
        if (!il2cpp::SafeReadPtr(entry + offsets::field::DictIntObj_EntryValue, &val) || !val) continue;
        cb(key, val);
    }
}

bool TryResolveInteractPos(void* interactDict, int32_t entityId, Vec3& outPos) {
    if (!interactDict || entityId == 0) return false;
    void* interactModel = LookupDictIntObj(interactDict, entityId);
    if (!interactModel) return false;
    void* posModel = nullptr;
    if (!il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(interactModel) + offsets::field::InteractEntity_Position, &posModel) ||
        !posModel) {
        return false;
    }
    return il2cpp::SafeRead<Vec3>(posModel, offsets::field::PositionModel_Vec3, &outPos);
}

void FormatHumanizedCargoId(const char* rawId, char* out, size_t cap) {
    if (!out || cap == 0) return;
    out[0] = '\0';
    if (!rawId || !*rawId) {
        std::snprintf(out, cap, "Cargo");
        return;
    }
    size_t n = 0;
    bool newWord = true;
    for (size_t i = 0; rawId[i] != '\0' && n + 1 < cap; ++i) {
        const unsigned char ch = static_cast<unsigned char>(rawId[i]);
        if (ch == '_' || ch == '-') {
            if (n > 0 && out[n - 1] != ' ') {
                out[n++] = ' ';
                newWord = true;
            }
            continue;
        }
        if (newWord && std::isdigit(ch) && rawId[i + 1] == '\0' && n > 1 && out[n - 1] == ' ') {
            // Drop trailing tier digit like "_1" cleanly so "bush_growing_1" renders "Bush Growing".
            --n;
            break;
        }
        out[n++] = newWord
            ? static_cast<char>(std::toupper(ch))
            : static_cast<char>(std::tolower(ch));
        newWord = false;
    }
    while (n > 0 && out[n - 1] == ' ') --n;
    out[n] = '\0';
    if (n == 0) std::snprintf(out, cap, "%s", rawId);
}

template <typename Fn>
void ForEachCollectionPtr(void* col, Fn&& cb, size_t maxItems = 512) {
    if (!col || !il2cpp::g_api.object_get_class || !il2cpp::g_api.class_get_name) return;
    il2cpp::Il2CppClass* cls = ClassOf(col);
    if (!cls) return;
    const char* name = il2cpp::g_api.class_get_name(cls);
    if (!name) return;

    if (std::strchr(name, '[')) {
        uint32_t len = 0;
        if (!il2cpp::SafeRead<uint32_t>(col, offsets::field::Array_Length, &len) || len == 0) return;
        const size_t lim = (std::min)(static_cast<size_t>(len), maxItems);
        for (size_t i = 0; i < lim; ++i) {
            void* el = nullptr;
            if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(col) +
                    offsets::field::Array_Data + i * sizeof(void*), &el) && el) {
                cb(el);
            }
        }
        return;
    }

    if (std::strncmp(name, RR_S("List`1").c_str(), 6) == 0) {
        void* items = nullptr;
        int32_t size = 0;
        if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(col) + 0x10, &items) && items &&
            il2cpp::SafeRead<int32_t>(col, 0x18, &size) && size > 0) {
            const size_t lim = (std::min)(static_cast<size_t>(size), maxItems);
            for (size_t i = 0; i < lim; ++i) {
                void* el = nullptr;
                if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(items) +
                        offsets::field::Array_Data + i * sizeof(void*), &el) && el) {
                    cb(el);
                }
            }
        }
        return;
    }

    if (std::strncmp(name, RR_S("Dictionary`2").c_str(), 12) == 0) {
        ForEachDictIntObj(col, [&](int32_t, void* val) { cb(val); }, maxItems);
        return;
    }

    // Reactive / ReadOnly collections often wrap an inner dictionary or array at +0x10.
    void* inner = nullptr;
    if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(col) + 0x10, &inner) && inner && inner != col) {
        il2cpp::Il2CppClass* innerCls = ClassOf(inner);
        const char* innerName = innerCls ? il2cpp::g_api.class_get_name(innerCls) : nullptr;
        if (innerName && (std::strchr(innerName, '[') ||
                std::strncmp(innerName, RR_S("List`1").c_str(), 6) == 0 ||
                std::strncmp(innerName, RR_S("Dictionary`2").c_str(), 12) == 0)) {
            ForEachCollectionPtr(inner, cb, maxItems);
        }
    }
}

size_t CollectionCount(void* col) {
    size_t count = 0;
    if (!col) return 0;
    il2cpp::Il2CppClass* cls = ClassOf(col);
    const char* name = (cls && il2cpp::g_api.class_get_name) ? il2cpp::g_api.class_get_name(cls) : nullptr;
    if (!name) return 0;
    if (std::strchr(name, '[')) {
        uint32_t len = 0;
        il2cpp::SafeRead<uint32_t>(col, offsets::field::Array_Length, &len);
        return len;
    }
    if (std::strncmp(name, RR_S("List`1").c_str(), 6) == 0) {
        int32_t sz = 0;
        il2cpp::SafeRead<int32_t>(col, 0x18, &sz);
        return sz > 0 ? static_cast<size_t>(sz) : 0;
    }
    if (std::strncmp(name, RR_S("Dictionary`2").c_str(), 12) == 0) {
        int32_t sz = 0;
        il2cpp::SafeRead<int32_t>(col, offsets::field::Dict_Count, &sz);
        return sz > 0 ? static_cast<size_t>(sz) : 0;
    }
    ForEachCollectionPtr(col, [&](void*) { ++count; }, 256);
    return count;
}

bool FiniteVec(const Vec3& v) {
    return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z);
}

float DistMeters(const Vec3& a, const Vec3& b) {
    const float dx = a.x - b.x;
    const float dy = a.y - b.y;
    const float dz = a.z - b.z;
    return std::sqrt(dx * dx + dy * dy + dz * dz);
}

int64_t ComputeSlotAssetsValue(void* slotModel, std::array<char, 80>* outId = nullptr) {
    if (!slotModel) return 0;
    void* itemModel = nullptr;
    if (!il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(slotModel) + offsets::field::InventorySlot_ItemModel, &itemModel) ||
        !itemModel) {
        return 0;
    }
    void* itemDesc = CallPtrGetter(itemModel, 0);
    if (!itemDesc) return 0;
    if (outId) ReadEnumId(itemDesc, *outId);

    int32_t count = 1;
    int32_t ammo = 0;
    // CountBaseSellPrice expects used/lost durability (0 = full condition).
    int32_t durability = 0;

    int32_t val = 0;
    if (void* stack = CallPtrGetter(slotModel, 4)) {
        if (CallIntGetter(stack, 0, val) && val > 0) count = val;
    } else if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(slotModel) + offsets::field::InventorySlot_StackModel, &stack) &&
               stack && CallIntGetter(stack, 0, val) && val > 0) {
        count = val;
    }
    if (void* ammoM = CallPtrGetter(slotModel, 5)) {
        if (CallIntGetter(ammoM, 0, val) && val >= 0) ammo = val;
    } else if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(slotModel) + offsets::field::InventorySlot_AmmoModel, &ammoM) &&
               ammoM && CallIntGetter(ammoM, 0, val) && val >= 0) {
        ammo = val;
    }
    if (void* durM = CallPtrGetter(slotModel, 6)) {
        if (CallIntGetter(durM, 0, val) && val >= 0) durability = val;
    } else if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(slotModel) + offsets::field::InventorySlot_DurabilityModel, &durM) &&
               durM && CallIntGetter(durM, 0, val) && val >= 0) {
        durability = val;
    }

    using Fn = int32_t (*)(void*, int32_t, int32_t, int32_t, const void*);
    if (auto fn = reinterpret_cast<Fn>(ResolveFn(g_rt.realmGetInvItemAssetsVal, offsets::rva::RealmAssetsValue_GetInvItemAssetsValue))) {
        int32_t price = 0;
        if (il2cpp::RunGuarded([&]() { price = fn(itemDesc, count, ammo, durability, g_rt.realmGetInvItemAssetsVal); }) &&
            price > 0) {
            return price;
        }
    }
    return 0;
}

void SummarizeInventory(void* inventoryModel, int64_t& outTotalVal, int32_t& outItemCount,
                        std::array<char, 80>& outBestId, int64_t& outBestVal) {
    outTotalVal = 0;
    outItemCount = 0;
    outBestId = {};
    outBestVal = -1;
    if (!inventoryModel) return;

    // Fast path: native total assets value when details aren't needed; still inspect slots to extract top item ID.
    void* slotsObj = nullptr;
    il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(inventoryModel) + offsets::field::InventoryModel_Slots, &slotsObj);
    ForEachCollectionPtr(slotsObj, [&](void* slotModel) {
        std::array<char, 80> id{};
        const int64_t val = ComputeSlotAssetsValue(slotModel, &id);
        if (id[0] != '\0' || val > 0) {
            ++outItemCount;
            outTotalVal += val;
            if (val > outBestVal || outBestId[0] == '\0') {
                outBestVal = val;
                outBestId = id;
            }
        }
    }, 512);

    if (outTotalVal <= 0) {
        using InvValFn = int32_t (*)(void*, const void*);
        if (auto fn = reinterpret_cast<InvValFn>(ResolveFn(g_rt.realmGetInvAssetsVal, offsets::rva::RealmAssetsValue_GetInvAssetsValue))) {
            int32_t nativeTotal = 0;
            if (il2cpp::RunGuarded([&]() { nativeTotal = fn(inventoryModel, g_rt.realmGetInvAssetsVal); }) &&
                nativeTotal > 0) {
                outTotalVal = nativeTotal;
            }
        }
    }
}

int64_t EvaluateLootObjectItem(void* itemDescObj, std::array<char, 80>& outId, int32_t& outCount) {
    outId = {};
    outCount = 1;
    if (!itemDescObj) return 0;

    void* realItemDesc = CallNamedPtr(itemDescObj, RR_S("get_ItemDescription").c_str());
    if (!realItemDesc) {
        void* func = nullptr;
        if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(itemDescObj) + 0x20, &func) && func) {
            realItemDesc = CallNamedPtr(func, RR_S("Invoke").c_str());
        }
    }
    if (!realItemDesc) return 0;

    ReadEnumId(realItemDesc, outId);

    int32_t count = 1;
    int32_t dur = 0;
    il2cpp::SafeRead<int32_t>(itemDescObj, 0x28, &count);
    il2cpp::SafeRead<int32_t>(itemDescObj, 0x2C, &dur);
    if (count <= 0) count = 1;
    outCount = count;

    using Fn = int32_t (*)(void*, int32_t, int32_t, int32_t, const void*);
    if (auto fn = reinterpret_cast<Fn>(ResolveFn(g_rt.realmGetInvItemAssetsVal, offsets::rva::RealmAssetsValue_GetInvItemAssetsValue))) {
        int32_t val = 0;
        if (il2cpp::RunGuarded([&]() { val = fn(realItemDesc, count, 0, dur, g_rt.realmGetInvItemAssetsVal); }) &&
            val > 0) {
            return val;
        }
    }
    return 0;
}

void CollectWorldItems(void* worldEntities, const Vec3& playerPos, std::vector<WorldItemSnapshot>& out) {
    out.clear();
    if (!g_cfg.espItems || !worldEntities) return;

    const float maxDist = (std::max)(5.0f, g_cfg.espWorldMaxDistance);
    const int64_t minVal = static_cast<int64_t>((std::max)(0.0f, g_cfg.espItemMinValue));

    // 1. Loot bags (_loots + _lootInventories)
    void* lootsDict = nullptr;
    void* lootInvsDict = nullptr;
    il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(worldEntities) + offsets::field::WorldEntities_Loots, &lootsDict);
    il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(worldEntities) + offsets::field::WorldEntities_LootInventories, &lootInvsDict);
    ForEachDictIntObj(lootsDict, [&](int32_t id, void* lootModel) {
        if (out.size() >= kMaxWorldItems) return;
        Vec3 pos{};
        void* posObj = nullptr;
        if (!il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(lootModel) + offsets::field::LootModel_InteractPos, &posObj) ||
            !posObj || !il2cpp::ReadTransformPos(posObj, pos)) {
            if (!il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(lootModel) + offsets::field::LootModel_Transform, &posObj) ||
                !posObj || !il2cpp::ReadTransformPos(posObj, pos)) {
                return;
            }
        }
        if (!FiniteVec(pos)) return;
        const float dist = DistMeters(pos, playerPos);
        if (dist > maxDist) return;

        int64_t totalVal = 0;
        int32_t itemCount = 0;
        std::array<char, 80> bestId{};
        int64_t bestVal = -1;
        if (void* lootInvEntity = LookupDictIntObj(lootInvsDict, id)) {
            void* invModel = nullptr;
            if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(lootInvEntity) + offsets::field::LootEntityInv_Inventory, &invModel) && invModel) {
                SummarizeInventory(invModel, totalVal, itemCount, bestId, bestVal);
            }
        }
        if (totalVal < minVal) return;

        WorldItemSnapshot item{};
        item.pos = pos;
        item.distanceM = dist;
        item.value = totalVal;
        item.count = (std::max)(1, itemCount);
        item.id = bestId;
        const char* baseName = bestId[0] ? LookupItemName(bestId.data()) : "Loot Bag";
        if (itemCount > 1) {
            std::snprintf(item.label.data(), item.label.size(), "%s (+%d)", baseName, itemCount - 1);
        } else {
            std::snprintf(item.label.data(), item.label.size(), "%s", baseName);
        }
        out.push_back(item);
    }, 1024);

    // 2. Static world loot (_staticLootObjects)
    void* staticDict = nullptr;
    il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(worldEntities) + offsets::field::WorldEntities_StaticLootObjects, &staticDict);
    ForEachDictIntObj(staticDict, [&](int32_t, void* obj) {
        if (out.size() >= kMaxWorldItems) return;
        void* takenProp = nullptr;
        if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(obj) + offsets::field::StaticLoot_IsTaken, &takenProp) && takenProp) {
            bool isTaken = false;
            if (CallBoolGetter(takenProp, 0, isTaken) && isTaken) return;
        }
        void* desc = nullptr;
        if (!il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(obj) + offsets::field::StaticLoot_Desc, &desc) || !desc)
            return;
        Vec3 pos{};
        if (!il2cpp::SafeRead<Vec3>(desc, offsets::field::StaticLootDesc_Position, &pos) || !FiniteVec(pos)) return;
        const float dist = DistMeters(pos, playerPos);
        if (dist > maxDist) return;

        using GetItemFn = void* (*)(void*, const void*);
        auto getItem = reinterpret_cast<GetItemFn>(ResolveFn(g_rt.staticLootGetItem, offsets::rva::StaticLootObject_get_Item));
        if (!getItem) return;
        void* lootItemDesc = nullptr;
        if (!il2cpp::RunGuarded([&]() { lootItemDesc = getItem(obj, g_rt.staticLootGetItem); }) || !lootItemDesc)
            return;

        std::array<char, 80> itemId{};
        int32_t count = 1;
        const int64_t val = EvaluateLootObjectItem(lootItemDesc, itemId, count);
        if (itemId[0] == '\0' || val < minVal) return;

        WorldItemSnapshot item{};
        item.pos = pos;
        item.distanceM = dist;
        item.value = val;
        item.count = count;
        item.id = itemId;
        const char* disp = LookupItemName(itemId.data());
        if (count > 1) {
            std::snprintf(item.label.data(), item.label.size(), "%s x%d", disp, count);
        } else {
            std::snprintf(item.label.data(), item.label.size(), "%s", disp);
        }
        out.push_back(item);
    }, 2048);

    // 3. Random world loot (_randomLootObjects)
    void* randomDict = nullptr;
    il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(worldEntities) + offsets::field::WorldEntities_RandomLootObjects, &randomDict);
    ForEachDictIntObj(randomDict, [&](int32_t, void* obj) {
        if (out.size() >= kMaxWorldItems) return;
        using IsEmptyFn = bool (*)(void*, const void*);
        auto isEmptyFn = reinterpret_cast<IsEmptyFn>(ResolveFn(g_rt.randomLootIsEmpty, offsets::rva::RandomLootObject_get_IsEmpty));
        if (isEmptyFn) {
            bool empty = true;
            if (!il2cpp::RunGuarded([&]() { empty = isEmptyFn(obj, g_rt.randomLootIsEmpty); }) || empty) return;
        }
        void* desc = nullptr;
        if (!il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(obj) + offsets::field::RandomLoot_Desc, &desc) || !desc)
            return;
        Vec3 pos{};
        if (!il2cpp::SafeRead<Vec3>(desc, offsets::field::RandomLootDesc_Position, &pos) || !FiniteVec(pos)) return;
        const float dist = DistMeters(pos, playerPos);
        if (dist > maxDist) return;

        using GetItemFn = void* (*)(void*, const void*);
        auto getItem = reinterpret_cast<GetItemFn>(ResolveFn(g_rt.randomLootGetItem, offsets::rva::RandomLootObject_get_Item));
        if (!getItem) return;
        void* lootItemDesc = nullptr;
        if (!il2cpp::RunGuarded([&]() { lootItemDesc = getItem(obj, g_rt.randomLootGetItem); }) || !lootItemDesc)
            return;

        std::array<char, 80> itemId{};
        int32_t count = 1;
        const int64_t val = EvaluateLootObjectItem(lootItemDesc, itemId, count);
        if (itemId[0] == '\0' || val < minVal) return;

        WorldItemSnapshot item{};
        item.pos = pos;
        item.distanceM = dist;
        item.value = val;
        item.count = count;
        item.id = itemId;
        const char* disp = LookupItemName(itemId.data());
        if (count > 1) {
            std::snprintf(item.label.data(), item.label.size(), "%s x%d", disp, count);
        } else {
            std::snprintf(item.label.data(), item.label.size(), "%s", disp);
        }
        out.push_back(item);
    }, 2048);

    // 4. Cash loot nodes (_cashLootNodes)
    void* cashDict = nullptr;
    il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(worldEntities) + offsets::field::WorldEntities_CashLootNodes, &cashDict);
    ForEachDictIntObj(cashDict, [&](int32_t, void* cashNode) {
        if (out.size() >= kMaxWorldItems) return;
        using GetAmountFn = int32_t (*)(void*, const void*);
        auto getAmount = reinterpret_cast<GetAmountFn>(ResolveFn(g_rt.cashLootGetAmount, 0x4227FF0));
        if (!getAmount) return;
        int32_t amount = 0;
        if (!il2cpp::RunGuarded([&]() { amount = getAmount(cashNode, g_rt.cashLootGetAmount); }) ||
            amount <= 0 || amount < minVal) {
            return;
        }
        void* desc = nullptr;
        if (!il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(cashNode) + 0x18, &desc) || !desc) return;
        Vec3 pos{};
        if (!il2cpp::ReadInstanceField<Vec3>(desc, RR_S("<Position>k__BackingField"), &pos) || !FiniteVec(pos)) {
            if (!il2cpp::SafeRead<Vec3>(desc, 0x24, &pos) || !FiniteVec(pos)) return;
        }
        const float dist = DistMeters(pos, playerPos);
        if (dist > maxDist) return;

        WorldItemSnapshot item{};
        item.pos = pos;
        item.distanceM = dist;
        item.value = amount;
        item.count = 1;
        std::snprintf(item.id.data(), item.id.size(), "Cash");
        std::snprintf(item.label.data(), item.label.size(), "%s", LookupItemName("Cash"));
        out.push_back(item);
    }, 512);

    std::sort(out.begin(), out.end(), [](const WorldItemSnapshot& a, const WorldItemSnapshot& b) {
        return a.distanceM < b.distanceM;
    });
}

void CollectWorldCargo(void* worldEntities, const Vec3& playerPos, std::vector<WorldCargoSnapshot>& out) {
    out.clear();
    if (!g_cfg.espCargo || !worldEntities) return;

    const float maxDist = (std::max)(5.0f, g_cfg.espWorldMaxDistance);
    void* interactDict = nullptr;
    il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(worldEntities) + offsets::field::WorldEntities_InteractEntities, &interactDict);

    auto pushCargoSnapshot = [&](const Vec3& pos, void* desc, bool isEventSpawn) {
        if (out.size() >= kMaxWorldCargos) return;
        if (!FiniteVec(pos)) return;
        const float dist = DistMeters(pos, playerPos);
        if (dist > maxDist) return;

        WorldCargoSnapshot c{};
        c.pos = pos;
        c.distanceM = dist;
        c.isEventSpawn = isEventSpawn;
        if (isEventSpawn) {
            c.value = -1;
            std::snprintf(c.label.data(), c.label.size(), "Cargo Spawn");
        } else {
            if (!desc) return;
            ReadEnumId(desc, c.id);
            int32_t coins = 0;
            il2cpp::SafeRead<int32_t>(desc, offsets::field::CargoDesc_ExchangeCoinsReward, &coins);
            c.value = (std::max)(0, coins);
            if (c.id[0]) {
                const char* loc = LookupCargoName(c.id.data());
                if (loc && *loc && std::strcmp(loc, c.id.data()) != 0) {
                    std::snprintf(c.label.data(), c.label.size(), "%s", loc);
                } else {
                    FormatHumanizedCargoId(c.id.data(), c.label.data(), c.label.size());
                }
            } else {
                std::snprintf(c.label.data(), c.label.size(), "Cargo");
            }
        }

        // Deduplicate entries representing the same world/slot cargo at identical coordinates.
        for (const auto& existing : out) {
            if (existing.isEventSpawn != c.isEventSpawn) continue;
            const float dx = existing.pos.x - c.pos.x;
            const float dy = existing.pos.y - c.pos.y;
            const float dz = existing.pos.z - c.pos.z;
            if ((dx * dx + dy * dy + dz * dz) < 0.0625f &&
                std::strcmp(existing.id.data(), c.id.data()) == 0) {
                return;
            }
        }
        out.push_back(c);
    };

    // 1. Live dropped/world cargos (_cargos) - Transform first matches TakeCargoModel.TryGetTargetPosition.
    void* cargoDict = nullptr;
    il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(worldEntities) + offsets::field::WorldEntities_Cargos, &cargoDict);
    ForEachDictIntObj(cargoDict, [&](int32_t, void* cargoModel) {
        if (out.size() >= kMaxWorldCargos) return;
        Vec3 pos{};
        void* posObj = nullptr;
        if (!il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(cargoModel) + offsets::field::CargoModel_Transform, &posObj) ||
            !posObj || !il2cpp::ReadTransformPos(posObj, pos)) {
            if (!il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(cargoModel) + offsets::field::CargoModel_InteractPos, &posObj) ||
                !posObj || !il2cpp::ReadTransformPos(posObj, pos)) {
                return;
            }
        }
        void* desc = nullptr;
        il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(cargoModel) + offsets::field::CargoModel_Description, &desc);
        pushCargoSnapshot(pos, desc, false);
    }, 512);

    // 2. Building / grow-room cargos (_buildingCargos: BuildingStaticCargoModel & BuildingRandomCargoModel)
    void* buildingCargoDict = nullptr;
    il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(worldEntities) + offsets::field::WorldEntities_BuildingCargos, &buildingCargoDict);
    ForEachDictIntObj(buildingCargoDict, [&](int32_t, void* bCargoModel) {
        if (out.size() >= kMaxWorldCargos) return;
        void* bDesc = nullptr;
        Vec3 pos{};
        if (!il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(bCargoModel) + offsets::field::BuildingCargo_Description, &bDesc) ||
            !bDesc || !il2cpp::SafeRead<Vec3>(bDesc, offsets::field::BuildingCargoDesc_Position, &pos) || !FiniteVec(pos)) {
            return;
        }
        if (DistMeters(pos, playerPos) > maxDist) return;

        bool canTake = true;
        const bool calledCanTake = CallNamedBool(bCargoModel, RR_S("get_CanTake").c_str(), canTake);
        if (calledCanTake && !canTake) return;

        void* cargoDesc = CallNamedPtr(bCargoModel, RR_S("get_Cargo").c_str());
        if (!cargoDesc && !calledCanTake) {
            void* prop = nullptr;
            if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(bCargoModel) + offsets::field::BuildingCargo_StateOrCargo, &prop) && prop) {
                void* cand = CallPtrGetter(prop, 0);
                if (!cand) il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(prop) + 0x18, &cand);
                std::array<char, 80> testId{};
                if (cand && ReadEnumId(cand, testId) && testId[0]) {
                    cargoDesc = cand;
                }
            }
        }
        pushCargoSnapshot(pos, cargoDesc, false);
    }, 1024);

    // 3. Collection table reward cargos (_collections + RewardModel)
    void* collectionsDict = nullptr;
    il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(worldEntities) + offsets::field::WorldEntities_Collections, &collectionsDict);
    ForEachDictIntObj(collectionsDict, [&](int32_t colId, void* colTable) {
        if (out.size() >= kMaxWorldCargos) return;
        void* rewardModel = nullptr;
        if (!il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(colTable) + offsets::field::CollectionTable_RewardModel, &rewardModel) ||
            !rewardModel) {
            return;
        }
        bool hasCargo = false;
        void* cargoDesc = nullptr;
        if (CallNamedBool(rewardModel, RR_S("get_HasCargo").c_str(), hasCargo)) {
            if (!hasCargo) return;
            cargoDesc = CallNamedPtr(rewardModel, RR_S("get_CargoDescription").c_str());
        } else {
            void* prop = nullptr;
            if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(rewardModel) + 0x10, &prop) && prop) {
                void* cand = CallPtrGetter(prop, 0);
                if (!cand) il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(prop) + 0x18, &cand);
                std::array<char, 80> testId{};
                if (cand && ReadEnumId(cand, testId) && testId[0]) {
                    cargoDesc = cand;
                }
            }
        }
        if (!cargoDesc) return;

        Vec3 pos{};
        bool gotPos = TryResolveInteractPos(interactDict, colId, pos) && FiniteVec(pos);
        if (!gotPos) {
            void* descModel = nullptr;
            if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(colTable) + offsets::field::CollectionTable_DescModel, &descModel) && descModel) {
                if (void* rawDesc = UnwrapDescModel(descModel)) {
                    if (il2cpp::SafeRead<Vec3>(rawDesc, offsets::field::CollectionTableDesc_RewardPos, &pos) &&
                        FiniteVec(pos) && (pos.x != 0.0f || pos.y != 0.0f || pos.z != 0.0f)) {
                        gotPos = true;
                    } else if (il2cpp::SafeRead<Vec3>(rawDesc, offsets::field::CollectionTableDesc_Position, &pos) && FiniteVec(pos)) {
                        gotPos = true;
                    }
                }
            }
        }
        if (gotPos) pushCargoSnapshot(pos, cargoDesc, false);
    }, 512);

    // 4. Cargo production workbench output slots (_cargoProductionWorkbenchResultCargoSlots)
    void* prodSlotsDict = nullptr;
    void* wbBySlotDict = nullptr;
    il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(worldEntities) + offsets::field::WorldEntities_CargoProdResultSlots, &prodSlotsDict);
    il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(worldEntities) + offsets::field::WorldEntities_CargoProdWBByResultSlot, &wbBySlotDict);
    ForEachDictIntObj(prodSlotsDict, [&](int32_t slotId, void* slotModel) {
        if (out.size() >= kMaxWorldCargos) return;
        void* cargoProp = nullptr;
        if (!il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(slotModel) + offsets::field::CargoProdResultSlot_Cargo, &cargoProp) ||
            !cargoProp) {
            return;
        }
        void* cargoDesc = CallPtrGetter(cargoProp, 0);
        if (!cargoDesc) {
            il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(cargoProp) + 0x18, &cargoDesc);
        }
        if (!cargoDesc) return;

        Vec3 pos{};
        bool gotPos = TryResolveInteractPos(interactDict, slotId, pos) && FiniteVec(pos);
        if (!gotPos && wbBySlotDict) {
            if (void* wb = LookupDictIntObj(wbBySlotDict, slotId)) {
                void* wbDesc = nullptr;
                if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(wb) + offsets::field::CargoProdWB_Description, &wbDesc) && wbDesc) {
                    gotPos = il2cpp::SafeRead<Vec3>(wbDesc, offsets::field::CargoProdWBDesc_SpawnLootPoint, &pos) && FiniteVec(pos);
                }
            }
        }
        if (gotPos) pushCargoSnapshot(pos, cargoDesc, false);
    }, 512);

    // 5. Unopened active event cargo spawn points (_locationEventCargoSpawnPoints)
    void* evtDict = nullptr;
    il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(worldEntities) + offsets::field::WorldEntities_LocationEventCargoSpawnPoints, &evtDict);
    ForEachDictIntObj(evtDict, [&](int32_t, void* spawnModel) {
        if (out.size() >= kMaxWorldCargos) return;
        void* activeProp = nullptr;
        void* openedProp = nullptr;
        bool isActive = false;
        bool isOpened = false;
        if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(spawnModel) + offsets::field::EventCargoSpawn_IsActive, &activeProp) && activeProp) {
            CallBoolGetter(activeProp, 0, isActive);
        }
        if (!isActive) return;
        if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(spawnModel) + offsets::field::EventCargoSpawn_IsOpened, &openedProp) && openedProp) {
            CallBoolGetter(openedProp, 0, isOpened);
        }
        if (isOpened) return;

        void* desc = nullptr;
        if (!il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(spawnModel) + offsets::field::EventCargoSpawn_Desc, &desc) || !desc)
            return;
        Vec3 pos{};
        if (!il2cpp::SafeRead<Vec3>(desc, offsets::field::EventCargoDesc_Position, &pos) || !FiniteVec(pos)) return;
        pushCargoSnapshot(pos, nullptr, true);
    }, 128);

    std::sort(out.begin(), out.end(), [](const WorldCargoSnapshot& a, const WorldCargoSnapshot& b) {
        return a.distanceM < b.distanceM;
    });
}

void AppendVehicleNameList(void* garageObj, bool isHeli, int& ioCount, char* namesBuf, size_t namesCap) {
    if (!garageObj) return;
    void* listObj = nullptr;
    if (!il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(garageObj) + 0x10, &listObj) || !listObj) return;
    ForEachCollectionPtr(listObj, [&](void* plotVehicle) {
        ++ioCount;
        void* desc = nullptr;
        // PlotCarModel / CarModel share Description at +0x78? Check PlotCarModel getter or Description field.
        if (!desc) desc = CallNamedPtr(plotVehicle, RR_S("get_Description").c_str());
        if (!desc && !isHeli) {
            il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(plotVehicle) + 0x78, &desc);
        } else if (!desc && isHeli) {
            il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(plotVehicle) + 0x48, &desc);
        }
        if (desc) {
            std::array<char, 80> vehId{};
            if (ReadEnumId(desc, vehId) && vehId[0]) {
                const char* loc = LookupVehicleName(vehId.data());
                std::array<char, 80> lower{};
                size_t j = 0;
                for (size_t k = 0; loc[k] && j + 1 < lower.size(); ++k) {
                    lower[j++] = static_cast<char>(std::tolower(static_cast<unsigned char>(loc[k])));
                }
                const size_t cur = std::strlen(namesBuf);
                if (cur > 0 && cur + 2 < namesCap) {
                    std::snprintf(namesBuf + cur, namesCap - cur, ", %s", lower.data());
                } else if (cur == 0) {
                    std::snprintf(namesBuf, namesCap, "%s", lower.data());
                }
            }
        }
    }, 16);
}

void EvaluateBuildingDefense(void* defensePublicModel, void* buildingObj, void* plotModel, void* worldEntities,
                             int& outDef, bool& outEstimated) {
    outDef = 0;
    outEstimated = true;
    if (!defensePublicModel) return;

    void* descModel = nullptr;
    void* defBlockDesc = nullptr;
    if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(defensePublicModel) + offsets::field::DefenseBlockPublic_DescModel, &descModel) &&
        descModel) {
        if (void* rawDesc = UnwrapDescModel(descModel)) {
            if (void* resolvedDef = CallNamedPtr(rawDesc, RR_S("get_DefenseSettings").c_str())) {
                defBlockDesc = resolvedDef;
            } else {
                void* defField = nullptr;
                if (il2cpp::ReadInstancePointer(rawDesc, RR_S("<DefenseBlock>k__BackingField"), &defField) && defField) {
                    if (void* innerDef = CallNamedPtr(defField, RR_S("get_DefenseSettings").c_str())) {
                        defBlockDesc = innerDef;
                    } else {
                        defBlockDesc = defField;
                    }
                } else {
                    defBlockDesc = rawDesc;
                }
            }
        }
    }
    if (defBlockDesc) {
        int32_t basePts = 0;
        if (il2cpp::SafeRead<int32_t>(defBlockDesc, offsets::field::DefenseBlockDesc_BasePoints, &basePts) && basePts >= 0) {
            outDef = basePts;
        }
    }

    // If DefenseBlockPrivateModel is replicated for this defense block (owned plot or after reveal),
    // compute exact defense points via DefenseBlockExtensions::CalculatePlotDefensePoints.
    void* privDict = nullptr;
    il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(worldEntities) + offsets::field::WorldEntities_DefenseBlockPrivateModels, &privDict);
    if (privDict && g_rt.calcPlotDef) {
        void* pubDict = nullptr;
        il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(worldEntities) + offsets::field::WorldEntities_DefenseBlockPublicModels, &pubDict);
        int32_t pubId = -1;
        ForEachDictIntObj(pubDict, [&](int32_t k, void* v) {
            if (v == defensePublicModel) pubId = k;
        }, 512);
        if (pubId >= 0) {
            // Private defense entity IDs commonly pair with their public block or match in _defenseBlockPrivateModels.
            void* privModel = LookupDictIntObj(privDict, pubId + 1);
            if (!privModel) privModel = LookupDictIntObj(privDict, pubId - 1);
            if (!privModel) privModel = LookupDictIntObj(privDict, pubId);
            if (privModel) {
                using CalcFn = int32_t (*)(void*, void*, void*, const void*);
                if (auto fn = reinterpret_cast<CalcFn>(ResolveFn(g_rt.calcPlotDef, offsets::rva::DefenseBlockExt_CalculatePlotDefensePoints))) {
                    int32_t exact = 0;
                    if (il2cpp::RunGuarded([&]() { exact = fn(privModel, buildingObj, plotModel, g_rt.calcPlotDef); }) && exact >= 0) {
                        outDef = exact;
                        outEstimated = false;
                    }
                }
            }
        }
    }
}

void AccumulateShelvingsAndStorages(void* worldEntities, void* storagesObj, void* storageSlotsObj,
                                    void* plotContainersObj, void* shelvingsObj, void* shelvingSlotsObj,
                                    void* carGarageObj, void* heliGarageObj,
                                    void* buildingObj, bool isOutbuilding,
                                    BaseBuildingRow& row, BaseSnapshot& base) {
    void* storageInvs = nullptr;
    void* containerInvs = nullptr;
    void* trunkInvs = nullptr;
    void* plotCars = nullptr;
    void* plotHelis = nullptr;
    void* plotTrunks = nullptr;
    il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(worldEntities) + offsets::field::WorldEntities_StorageInventories, &storageInvs);
    il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(worldEntities) + offsets::field::WorldEntities_PlotContainerInventories, &containerInvs);
    il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(worldEntities) + offsets::field::WorldEntities_VehicleTrunkInventories, &trunkInvs);
    il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(worldEntities) + offsets::field::WorldEntities_PlotCars, &plotCars);
    il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(worldEntities) + offsets::field::WorldEntities_PlotHelicopters, &plotHelis);
    il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(worldEntities) + offsets::field::WorldEntities_PlotVehicleTrunks, &plotTrunks);

    // 1. Storage boxes & plot containers: value + awaiting + breached counts
    bool gotNativeStorages = false;
    using BreachedFn = uint64_t (*)(void*, const void*);
    auto* mExt = isOutbuilding ? g_rt.outExtStorages : g_rt.mainExtStorages;
    const uintptr_t rvaExt = isOutbuilding ? offsets::rva::OutbuildingExt_GetBreachedStorages : offsets::rva::MainBuildingExt_GetBreachedStorages;
    if (auto fn = reinterpret_cast<BreachedFn>(ResolveFn(mExt, rvaExt))) {
        uint64_t packed = 0;
        if (il2cpp::RunGuarded([&]() { packed = fn(buildingObj, mExt); })) {
            row.breachedStorage = static_cast<int32_t>(packed & 0xFFFFFFFFULL);
            row.totalStorage = static_cast<int32_t>((packed >> 32) & 0xFFFFFFFFULL);
            gotNativeStorages = true;
        }
    }

    auto processContainerDict = [&](void* col, void* invDict, bool countAsStorage) {
        ForEachCollectionPtr(col, [&](void* boxModel) {
            if (countAsStorage && !gotNativeStorages) {
                ++row.totalStorage;
            }
            int32_t entityId = -1;
            if (!CallNamedInt(boxModel, RR_S("get_Id").c_str(), entityId)) {
                void* dict = countAsStorage ? nullptr : nullptr;
                (void)dict;
            }
            // Match via pointer in WorldEntities_Storages / PlotContainers when get_Id isn't directly stored on the box model
            if (entityId < 0) {
                void* masterDict = nullptr;
                il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(worldEntities) +
                    (countAsStorage ? offsets::field::WorldEntities_Storages : offsets::field::WorldEntities_PlotContainers),
                    &masterDict);
                ForEachDictIntObj(masterDict, [&](int32_t k, void* v) {
                    if (v == boxModel) entityId = k;
                }, 512);
            }
            void* invEntity = (entityId >= 0) ? LookupDictIntObj(invDict, entityId) : nullptr;
            if (invEntity) {
                void* invModel = nullptr;
                il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(invEntity) + 0x18, &invModel);
                int64_t totalVal = 0;
                int32_t cnt = 0;
                std::array<char, 80> bestId{};
                int64_t bestVal = -1;
                if (invModel) {
                    SummarizeInventory(invModel, totalVal, cnt, bestId, bestVal);
                    base.itemsValue += totalVal;
                }
                ++base.stockedX;
                ++base.stockedY;
                if (countAsStorage && !gotNativeStorages) ++row.breachedStorage;
            } else {
                ++base.awaitingInventories;
                ++base.stockedY;
            }
        }, 128);
    };

    processContainerDict(storagesObj, storageInvs, true);
    processContainerDict(plotContainersObj, containerInvs, false);
    if (!gotNativeStorages && row.totalStorage == 0 && storageSlotsObj) {
        (void)storageSlotsObj;
    }

    // 2. Cargo shelving racks (totalRacks from slot capacity / live shelvings, filled slots -> cargoValue)
    int liveRackCount = 0;
    ForEachCollectionPtr(shelvingsObj, [&](void* shelving) {
        ++liveRackCount;
        void* cargoInv = nullptr;
        il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(shelving) + 0x20, &cargoInv);
        if (!cargoInv) {
            ++base.awaitingInventories;
            return;
        }
        void* cargoSlots = nullptr;
        il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(cargoInv) + 0x10, &cargoSlots);
        int slotCap = 0;
        ForEachCollectionPtr(cargoSlots, [&](void* cargoSlot) {
            ++slotCap;
            void* cargoModel = nullptr;
            il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(cargoSlot) + 0x10, &cargoModel);
            if (!cargoModel) cargoModel = CallNamedPtr(cargoSlot, RR_S("get_Cargo").c_str());
            if (cargoModel) {
                ++row.filledRacks;
                void* cDesc = nullptr;
                il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(cargoModel) + offsets::field::CargoModel_Description, &cDesc);
                int32_t coins = 0;
                if (cDesc && il2cpp::SafeRead<int32_t>(cDesc, offsets::field::CargoDesc_ExchangeCoinsReward, &coins) && coins > 0) {
                    base.cargoValue += coins;
                }
            }
        }, 64);
        row.totalRacks += slotCap;
    }, 64);
    if (liveRackCount == 0 && shelvingSlotsObj) {
        row.totalRacks += static_cast<int>(CollectionCount(shelvingSlotsObj));
    }

    // 3. Vehicles & trunks (trunks may add item/cargo value OR count as awaiting inventories)
    AppendVehicleNameList(carGarageObj, false, row.vehicleCount, row.vehicleNames.data(), row.vehicleNames.size());
    AppendVehicleNameList(heliGarageObj, true, row.vehicleCount, row.vehicleNames.data(), row.vehicleNames.size());

    auto inspectVehicleGarageTrunks = [&](void* garageObj) {
        if (!garageObj) return;
        void* listObj = nullptr;
        if (!il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(garageObj) + 0x10, &listObj) || !listObj) return;
        ForEachCollectionPtr(listObj, [&](void* veh) {
            void* trunkInv = nullptr;
            // Vehicle may have replicated Inventory/Trunk or awaiting contents
            int32_t vehId = -1;
            il2cpp::SafeRead<int32_t>(veh, 0x10, &vehId);
            if (vehId >= 0) trunkInv = LookupDictIntObj(trunkInvs, vehId);
            if (trunkInv) {
                void* invM = nullptr;
                if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(trunkInv) + 0x20, &invM) && invM) {
                    int64_t val = 0; int32_t cnt = 0; std::array<char, 80> best{}; int64_t bv = -1;
                    SummarizeInventory(invM, val, cnt, best, bv);
                    base.itemsValue += val;
                }
                void* cargoInvM = nullptr;
                if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(trunkInv) + 0x38, &cargoInvM) && cargoInvM) {
                    void* cargoSlots = nullptr;
                    il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(cargoInvM) + 0x10, &cargoSlots);
                    ForEachCollectionPtr(cargoSlots, [&](void* cargoSlot) {
                        void* cargoModel = nullptr;
                        il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(cargoSlot) + 0x10, &cargoModel);
                        if (!cargoModel) cargoModel = CallNamedPtr(cargoSlot, RR_S("get_Cargo").c_str());
                        if (cargoModel) {
                            void* cDesc = nullptr;
                            il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(cargoModel) + offsets::field::CargoModel_Description, &cDesc);
                            int32_t coins = 0;
                            if (cDesc && il2cpp::SafeRead<int32_t>(cDesc, offsets::field::CargoDesc_ExchangeCoinsReward, &coins) && coins > 0) {
                                base.cargoValue += coins;
                            }
                        }
                    }, 32);
                }
            } else {
                ++base.awaitingInventories;
            }
        }, 16);
    };
    inspectVehicleGarageTrunks(carGarageObj);
    inspectVehicleGarageTrunks(heliGarageObj);
}

void ReadBuildingName(void* buildingModel, int kindHint, std::array<char, 64>& outName) {
    outName = {};
    void* descModel = nullptr;
    if (!il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(buildingModel) + 0x10, &descModel) || !descModel) {
        std::snprintf(outName.data(), outName.size(), "building");
        return;
    }
    void* desc = UnwrapDescModel(descModel);
    std::array<char, 80> id{};
    if (desc && ReadEnumId(desc, id) && id[0]) {
        const char* loc = LookupBuildingName(id.data(), kindHint);
        for (size_t i = 0; loc[i] && i + 1 < outName.size(); ++i) {
            outName[i] = static_cast<char>(std::tolower(static_cast<unsigned char>(loc[i])));
        }
    } else {
        std::snprintf(outName.data(), outName.size(),
            kindHint == 1 ? "compound wall" : (kindHint == 2 ? "outbuilding" : "main building"));
    }
}

void CollectBases(void* battleEntities, void* worldEntities, const Vec3& playerPos, std::vector<BaseSnapshot>& out) {
    out.clear();
    if (!g_cfg.espBases || !battleEntities || !worldEntities) return;

    // Collect PlotSlotModels from SettlementModel.<Slots> (BattleEntities+0x38 -> +0x18, fallback BattleModel+0x378 -> +0x18).
    std::vector<void*> plotSlots;
    auto gatherSlotsFromSettlement = [&](void* settlementModel) {
        if (!settlementModel) return;
        void* slotsObj = nullptr;
        if (!il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(settlementModel) + offsets::field::SettlementModel_Slots, &slotsObj) ||
            !slotsObj) {
            return;
        }
        ForEachCollectionPtr(slotsObj, [&](void* slot) { plotSlots.push_back(slot); }, 64);
        if (plotSlots.empty()) {
            ForEachDictPtrObj(slotsObj, [&](void*, void* slot) { plotSlots.push_back(slot); }, 64);
        }
        if (plotSlots.empty()) {
            void* innerCol = nullptr;
            if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(slotsObj) + 0x10, &innerCol) && innerCol) {
                ForEachCollectionPtr(innerCol, [&](void* slot) { plotSlots.push_back(slot); }, 64);
                if (plotSlots.empty()) {
                    ForEachDictPtrObj(innerCol, [&](void*, void* slot) { plotSlots.push_back(slot); }, 64);
                }
            }
        }
    };

    void* settlementModel = nullptr;
    if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(battleEntities) + offsets::field::BattleEntities_SettlementModel, &settlementModel) &&
        settlementModel) {
        gatherSlotsFromSettlement(settlementModel);
    }
    if (plotSlots.empty() && g_status.battleModel) {
        settlementModel = nullptr;
        if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(g_status.battleModel) + offsets::field::BattleModel_SettlementModel, &settlementModel) &&
            settlementModel) {
            gatherSlotsFromSettlement(settlementModel);
        }
    }

    // Gather PlotModels from BOTH WorldEntities._plots (+0x150) AND BattleEntities._plotsModels (+0x58).
    struct PlotEntry { int32_t id; void* model; };
    std::vector<PlotEntry> plotList;
    plotList.reserve(32);
    auto addPlotsFromDict = [&](void* dict) {
        ForEachDictIntObj(dict, [&](int32_t pid, void* pm) {
            for (const auto& existing : plotList) {
                if (existing.model == pm) return;
            }
            plotList.push_back({pid, pm});
        }, 128);
    };
    void* plotsDict = nullptr;
    il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(worldEntities) + offsets::field::WorldEntities_Plots, &plotsDict);
    addPlotsFromDict(plotsDict);
    void* battlePlotsDict = nullptr;
    il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(battleEntities) + offsets::field::BattleEntities_PlotsModels, &battlePlotsDict);
    addPlotsFromDict(battlePlotsDict);

    const float maxDist = (std::max)(20.0f, g_cfg.espBaseMaxDistance);
    for (const auto& entry : plotList) {
        if (out.size() >= kMaxBaseSnapshots) break;
        const int32_t plotId = entry.id;
        void* plotModel = entry.model;

        void* plotDesc = nullptr;
        il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(plotModel) + offsets::field::PlotModel_PlotDescription, &plotDesc);
        Vec3 pos{};
        if (!plotDesc || !il2cpp::SafeRead<Vec3>(plotDesc, offsets::field::PlotDesc_Position, &pos) || !FiniteVec(pos)) {
            continue;
        }
        const float dist = DistMeters(pos, playerPos);
        if (dist > maxDist) continue;

        void* slotDesc = nullptr;
        il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(plotModel) + offsets::field::PlotModel_PlotSlotDescription, &slotDesc);
        void* matchingSlot = nullptr;
        if (slotDesc) {
            for (void* s : plotSlots) {
                void* sd = nullptr;
                if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(s) + offsets::field::PlotSlot_SlotDescription, &sd) && sd == slotDesc) {
                    matchingSlot = s;
                    break;
                }
            }
            if (!matchingSlot) {
                int32_t wantSlotIdx = -1;
                if (il2cpp::SafeRead<int32_t>(slotDesc, offsets::field::EnumItem_Index, &wantSlotIdx) && wantSlotIdx >= 0) {
                    for (void* s : plotSlots) {
                        int32_t gotIdx = -1;
                        if (CallNamedInt(s, RR_S("get_SpotIndex").c_str(), gotIdx) && gotIdx == wantSlotIdx) {
                            matchingSlot = s;
                            break;
                        }
                    }
                }
            }
        }

        BaseSnapshot base{};
        base.pos = {pos.x, pos.y + 3.0f, pos.z};
        base.distanceM = dist;

        auto readPropString = [&](void* prop, auto& dstBuf) {
            if (!prop) return false;
            void* strObj = CallPtrGetter(prop, 0);
            if (!strObj) il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(prop) + 0x18, &strObj);
            return strObj && ReadManagedString(strObj, dstBuf);
        };

        if (matchingSlot) {
            int32_t idx = 0;
            bool hasOwner = false;
            if (CallNamedInt(matchingSlot, RR_S("get_SpotIndex").c_str(), idx)) {
                base.spotIndex = idx;
            }
            if (CallNamedBool(matchingSlot, RR_S("get_HasOwner").c_str(), hasOwner)) {
                base.occupied = hasOwner;
            }
            if (void* nickStr = CallNamedPtr(matchingSlot, RR_S("get_OwnerNickname").c_str())) {
                ReadManagedString(nickStr, base.ownerNickname);
            }
            if (void* tagStr = CallNamedPtr(matchingSlot, RR_S("get_OwnerClanTag").c_str())) {
                ReadManagedString(tagStr, base.ownerClanTag);
            }
            void* commonData = nullptr;
            if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(matchingSlot) + offsets::field::PlotSlot_CommonPartData, &commonData) &&
                commonData) {
                if (base.spotIndex <= 0) {
                    void* idxProp = nullptr;
                    if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(commonData) + offsets::field::PlotCommon_SpotIndex, &idxProp) && idxProp) {
                        int32_t pIdx = 0;
                        if (CallIntGetter(idxProp, 0, pIdx) || il2cpp::SafeRead<int32_t>(idxProp, 0x18, &pIdx)) {
                            base.spotIndex = pIdx;
                        }
                    }
                }
                if (!base.occupied) {
                    void* pubProp = nullptr;
                    std::array<char, 64> tmpPub{};
                    if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(commonData) + offsets::field::PlotCommon_OwnerPublicId, &pubProp) &&
                        readPropString(pubProp, tmpPub) && tmpPub[0] != '\0') {
                        base.occupied = true;
                    }
                }
                if (!base.ownerNickname[0]) {
                    void* nickProp = nullptr;
                    if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(commonData) + offsets::field::PlotCommon_OwnerNickname, &nickProp)) {
                        readPropString(nickProp, base.ownerNickname);
                    }
                }
                if (!base.ownerClanTag[0]) {
                    void* tagProp = nullptr;
                    if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(commonData) + offsets::field::PlotCommon_OwnerClanTag, &tagProp)) {
                        readPropString(tagProp, base.ownerClanTag);
                    }
                }
            }
        } else if (slotDesc) {
            int32_t idx = 0;
            if (il2cpp::SafeRead<int32_t>(slotDesc, offsets::field::EnumItem_Index, &idx)) {
                base.spotIndex = idx;
            }
        }

        // Secondary occupied verification via PlotModel.get_OwnerPublicId / PlotData._ownerPublicId
        if (!base.occupied) {
            if (void* ownerIdStr = CallNamedPtr(plotModel, RR_S("get_OwnerPublicId").c_str())) {
                std::array<char, 64> ownerId{};
                if (ReadManagedString(ownerIdStr, ownerId) && ownerId[0] != '\0') {
                    base.occupied = true;
                }
            } else {
                void* plotData = nullptr;
                void* ownerProp = nullptr;
                std::array<char, 64> ownerId{};
                if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(plotModel) + offsets::field::PlotModel_Data, &plotData) && plotData &&
                    il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(plotData) + offsets::field::PlotData_OwnerPublicId, &ownerProp) &&
                    readPropString(ownerProp, ownerId) && ownerId[0] != '\0') {
                    base.occupied = true;
                }
            }
        }
        if (!base.occupied && base.ownerNickname[0] != '\0') {
            base.occupied = true;
        }
        if (base.spotIndex == 0 && !matchingSlot && !slotDesc) {
            base.spotIndex = plotId;
        }

        if (g_cfg.espBasesHideEmpty && !base.occupied) continue;

        // 1. Main Building
        void* mainB = nullptr;
        il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(plotModel) + offsets::field::PlotModel_MainBuilding, &mainB);
        if (mainB) {
            BaseBuildingRow row{};
            ReadBuildingName(mainB, 0, row.name);
            void* defPub = nullptr;
            il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(mainB) + offsets::field::MainBuilding_DefenseBlockPublic, &defPub);
            EvaluateBuildingDefense(defPub, mainB, plotModel, worldEntities, row.defPoints, row.defEstimated);

            // Collection table assets value
            void* colTable = nullptr;
            il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(mainB) + offsets::field::MainBuilding_CollectionTable, &colTable);
            if (colTable) {
                using TableValFn = int32_t (*)(void*, const void*);
                if (auto fn = reinterpret_cast<TableValFn>(ResolveFn(g_rt.collectionTableAssetsVal, offsets::rva::CollectionTableExt_GetAssetsValue))) {
                    int32_t val = 0;
                    if (il2cpp::RunGuarded([&]() { val = fn(colTable, g_rt.collectionTableAssetsVal); }) && val > 0) {
                        base.tablesValue += val;
                    }
                }
            }

            // Money workbench (dirty & clean cash)
            void* wb = nullptr;
            il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(mainB) + offsets::field::MainBuilding_MoneyWorkbench, &wb);
            if (wb) {
                int32_t dirtyAmt = 0;
                int32_t cleanAmt = 0;
                bool gotDirty = false;
                bool gotClean = false;
                using CashFn = int32_t (*)(void*, const void*);
                if (auto fnD = reinterpret_cast<CashFn>(ResolveFn(g_rt.wbDirtyAmount, offsets::rva::MoneyWorkbench_get_DirtyAmount))) {
                    gotDirty = il2cpp::RunGuarded([&]() { dirtyAmt = fnD(wb, g_rt.wbDirtyAmount); });
                }
                if (auto fnC = reinterpret_cast<CashFn>(ResolveFn(g_rt.wbCleanAmount, offsets::rva::MoneyWorkbench_get_CleanAmount))) {
                    gotClean = il2cpp::RunGuarded([&]() { cleanAmt = fnC(wb, g_rt.wbCleanAmount); });
                }
                void* wbData = nullptr;
                if ((!gotDirty || !gotClean) &&
                    il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(wb) + offsets::field::MoneyWorkbench_Data, &wbData) && wbData) {
                    if (!gotDirty) {
                        void* prop = nullptr;
                        if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(wbData) + offsets::field::MoneyWorkbenchData_DirtyAmount, &prop) && prop) {
                            CallIntGetter(prop, 0, dirtyAmt) || il2cpp::SafeRead<int32_t>(prop, 0x18, &dirtyAmt);
                        }
                    }
                    if (!gotClean) {
                        void* prop = nullptr;
                        if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(wbData) + offsets::field::MoneyWorkbenchData_CleanAmount, &prop) && prop) {
                            CallIntGetter(prop, 0, cleanAmt) || il2cpp::SafeRead<int32_t>(prop, 0x18, &cleanAmt);
                        }
                    }
                }
                if (dirtyAmt > 0) base.dirtyCash += dirtyAmt;
                if (cleanAmt > 0) base.cleanCash += cleanAmt;
            }

            void* storages = nullptr, *storageSlots = nullptr, *plotContainers = nullptr;
            void* shelvings = nullptr, *shelvingSlots = nullptr, *carGarage = nullptr;
            il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(mainB) + offsets::field::MainBuilding_Storages, &storages);
            il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(mainB) + offsets::field::MainBuilding_StorageSlots, &storageSlots);
            il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(mainB) + offsets::field::MainBuilding_PlotContainers, &plotContainers);
            il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(mainB) + offsets::field::MainBuilding_Shelvings, &shelvings);
            il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(mainB) + offsets::field::MainBuilding_ShelvingSlots, &shelvingSlots);
            il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(mainB) + offsets::field::MainBuilding_CarGarage, &carGarage);

            AccumulateShelvingsAndStorages(worldEntities, storages, storageSlots, plotContainers,
                shelvings, shelvingSlots, carGarage, nullptr, mainB, false, row, base);
            base.buildings.push_back(row);
        }

        // 2. Compound Wall
        void* wall = nullptr;
        il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(plotModel) + offsets::field::PlotModel_CompoundWall, &wall);
        if (wall) {
            BaseBuildingRow row{};
            row.isWall = true;
            ReadBuildingName(wall, 1, row.name);
            void* defPub = nullptr;
            il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(wall) + offsets::field::CompoundWall_DefenseBlockPublic, &defPub);
            EvaluateBuildingDefense(defPub, wall, plotModel, worldEntities, row.defPoints, row.defEstimated);
            base.buildings.push_back(row);
        }

        // 3. Outbuildings
        void* outList = nullptr;
        il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(plotModel) + offsets::field::PlotModel_OutbuildingList, &outList);
        if (!outList) il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(plotModel) + offsets::field::PlotModel_Outbuildings, &outList);
        ForEachCollectionPtr(outList, [&](void* outb) {
            BaseBuildingRow row{};
            ReadBuildingName(outb, 2, row.name);
            void* defPub = nullptr;
            il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(outb) + offsets::field::Outbuilding_DefenseBlockPublic, &defPub);
            EvaluateBuildingDefense(defPub, outb, plotModel, worldEntities, row.defPoints, row.defEstimated);

            void* colTable = nullptr;
            il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(outb) + offsets::field::Outbuilding_CollectionTable, &colTable);
            if (colTable) {
                using TableValFn = int32_t (*)(void*, const void*);
                if (auto fn = reinterpret_cast<TableValFn>(ResolveFn(g_rt.collectionTableAssetsVal, offsets::rva::CollectionTableExt_GetAssetsValue))) {
                    int32_t val = 0;
                    if (il2cpp::RunGuarded([&]() { val = fn(colTable, g_rt.collectionTableAssetsVal); }) && val > 0) {
                        base.tablesValue += val;
                    }
                }
            }

            void* storages = nullptr, *storageSlots = nullptr, *shelvings = nullptr, *shelvingSlots = nullptr;
            void* carGarage = nullptr, *heliGarage = nullptr;
            il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(outb) + offsets::field::Outbuilding_Storages, &storages);
            il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(outb) + offsets::field::Outbuilding_StorageSlots, &storageSlots);
            il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(outb) + offsets::field::Outbuilding_Shelvings, &shelvings);
            il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(outb) + offsets::field::Outbuilding_ShelvingSlots, &shelvingSlots);
            il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(outb) + offsets::field::Outbuilding_CarGarage, &carGarage);
            il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(outb) + offsets::field::Outbuilding_HelicopterGarage, &heliGarage);

            AccumulateShelvingsAndStorages(worldEntities, storages, storageSlots, nullptr,
                shelvings, shelvingSlots, carGarage, heliGarage, outb, true, row, base);
            base.buildings.push_back(row);
        }, 32);

        base.knownTotal = base.itemsValue + base.cargoValue + base.tablesValue + base.dirtyCash + base.cleanCash;
        if (g_cfg.espBasesHideEmpty && !base.occupied && base.knownTotal == 0 && base.buildings.empty()) {
            continue;
        }
        out.push_back(std::move(base));
    }

    std::sort(out.begin(), out.end(), [](const BaseSnapshot& a, const BaseSnapshot& b) {
        return a.distanceM < b.distanceM;
    });
}

void PublishFallbackProjectionIfStale() {
    esp::SharedCameraProjection cur{};
    const ULONGLONG now = GetTickCount64();
    if (esp::ReadCameraProjection(cur) && cur.valid && now - cur.updatedMs < 150ULL) return;
    if (!g_status.mainCamera || !il2cpp::g_api.initialized) return;

    auto* cam = g_status.mainCamera;
    auto* camCls = ClassOf(cam);
    if (!camCls) return;
    const auto* mView = il2cpp::FindMethod(camCls, RR_S("get_worldToCameraMatrix"), 0);
    const auto* mProj = il2cpp::FindMethod(camCls, RR_S("get_projectionMatrix"), 0);
    if (!mView || !mProj) return;
    using GetMatFn = esp::Matrix (*)(void*, const void*);
    auto getView = reinterpret_cast<GetMatFn>(il2cpp::GetMethodPointer(mView));
    auto getProj = reinterpret_cast<GetMatFn>(il2cpp::GetMethodPointer(mProj));
    if (!getView || !getProj) return;

    esp::Viewport vp{};
    if (const auto* mRect = il2cpp::FindMethod(camCls, RR_S("get_rect"), 0)) {
        using GetRectFn = esp::Viewport (*)(void*, const void*);
        if (auto getRect = reinterpret_cast<GetRectFn>(il2cpp::GetMethodPointer(mRect))) {
            il2cpp::RunGuarded([&]() { vp = getRect(cam, mRect); });
        }
    }
    if (!std::isfinite(vp.width) || vp.width <= 0.0f) vp = {0.0f, 0.0f, 1.0f, 1.0f};

    esp::Matrix vpMat{};
    bool ok = false;
    il2cpp::RunGuarded([&]() {
        const auto v = getView(cam, mView);
        const auto p = getProj(cam, mProj);
        vpMat = esp::Multiply(p, v);
        ok = esp::Finite(vpMat);
    });
    if (ok) {
        const int w = (std::max)(1, renderer::GetScreenWidth());
        const int h = (std::max)(1, renderer::GetScreenHeight());
        esp::PublishCameraProjection(vpMat, vp, w, h);
    }
}

bool DrawSpriteAtlasEntry(const uint32_t* pixels, uint32_t atlasW, uint32_t atlasH,
                          const CatalogItemEntry& entry, float x, float y, float maxW, float maxH,
                          uint32_t color) {
    if (!pixels || entry.w == 0 || entry.h == 0 || maxW <= 0.0f || maxH <= 0.0f) return false;
    const float scale = (std::min)(maxW / static_cast<float>(entry.w), maxH / static_cast<float>(entry.h));
    const float w = static_cast<float>(entry.w) * scale;
    const float h = static_cast<float>(entry.h) * scale;
    const float drawX = x + (maxW - w) * 0.5f;
    const float drawY = y + (maxH - h) * 0.5f;
    const float u0 = static_cast<float>(entry.x) / static_cast<float>(atlasW);
    const float v0 = static_cast<float>(entry.y) / static_cast<float>(atlasH);
    const float u1 = static_cast<float>(entry.x + entry.w) / static_cast<float>(atlasW);
    const float v1 = static_cast<float>(entry.y + entry.h) / static_cast<float>(atlasH);
    return renderer::DrawImageRgba(pixels, atlasW, atlasH, drawX, drawY, w, h, u0, v0, u1, v1, color);
}

void FormatDecoderCount(int val, bool estimated, char suffix, char* out, size_t cap) {
    if (estimated) std::snprintf(out, cap, "%d+ %c", val, suffix);
    else std::snprintf(out, cap, "%d %c", val, suffix);
}

void RenderBaseCard(const BaseSnapshot& base, float screenX, float screenY, int viewW, int viewH,
                    std::vector<std::array<float, 4>>& placedRects) {
    constexpr float leftW = 190.0f;
    constexpr float rightW = 280.0f;
    constexpr float pad = 12.0f;
    constexpr float colGap = 16.0f;
    const float cardW = pad * 2.0f + leftW + colGap + rightW;

    const float rowScale = 0.72f;
    const float titleScale = 0.80f;
    const float bigScale = 1.32f;
    const float subScale = 0.67f;

    float rightContentH = 20.0f; // "buildings" heading
    for (const auto& b : base.buildings) {
        rightContentH += 34.0f;
        if (!b.isWall) rightContentH += 16.0f;
        rightContentH += 6.0f;
    }
    const float leftContentH = 198.0f;
    const float bodyH = (std::max)(leftContentH, rightContentH);
    const float headerH = 44.0f;
    const float cardH = 3.0f + headerH + 8.0f + bodyH + 10.0f;

    float x = std::clamp(screenX - cardW * 0.5f, 6.0f, (std::max)(6.0f, static_cast<float>(viewW) - cardW - 6.0f));
    float y = std::clamp(screenY - cardH, 6.0f, (std::max)(6.0f, static_cast<float>(viewH) - cardH - 6.0f));

    for (const auto& prev : placedRects) {
        if (x < prev[0] + prev[2] + 6.0f && x + cardW + 6.0f > prev[0] &&
            y < prev[1] + prev[3] + 6.0f && y + cardH + 6.0f > prev[1]) {
            y = prev[1] - cardH - 6.0f;
            if (y < 6.0f) y = prev[1] + prev[3] + 6.0f;
        }
    }
    y = std::clamp(y, 6.0f, (std::max)(6.0f, static_cast<float>(viewH) - cardH - 6.0f));
    placedRects.push_back({x, y, cardW, cardH});

    // Colors matching reference base ESP card
    const uint32_t bg = renderer::PackColor(14, 15, 19, 232);
    const uint32_t borderCol = renderer::PackColor(45, 48, 56, 220);
    const uint32_t dividerCol = renderer::PackColor(52, 55, 64, 210);
    const uint32_t pinkAccent = renderer::PackColor(235, 58, 152, 245);
    const uint32_t inkWhite = renderer::PackColor(236, 239, 244, 255);
    const uint32_t inkMuted = renderer::PackColor(152, 160, 174, 235);
    const uint32_t greenVal = renderer::PackColor(86, 196, 144, 255);
    const uint32_t amberVal = renderer::PackColor(225, 168, 78, 255);
    const uint32_t tealVal = renderer::PackColor(82, 190, 142, 255);
    const uint32_t violetVal = renderer::PackColor(146, 134, 236, 255);

    renderer::DrawRoundedRectFilled(x, y, cardW, cardH, 3.0f, bg);
    renderer::DrawRoundedRectOutline(x, y, cardW, cardH, 3.0f, 1.0f, borderCol);
    renderer::DrawRectFilled(x, y, cardW, 2.5f, pinkAccent);

    // Header row 1: "house N" on left, "occupied / dist m" on right
    char titleBuf[64]{};
    std::snprintf(titleBuf, sizeof(titleBuf), "house %d", base.spotIndex);
    renderer::DrawTextShadowed(x + pad, y + 8.0f, inkWhite, titleBuf, titleScale);

    char occBuf[64]{};
    std::snprintf(occBuf, sizeof(occBuf), "%s / %.0f m", base.occupied ? "occupied" : "empty", base.distanceM);
    const float occW = renderer::MeasureTextWidth(occBuf, subScale);
    renderer::DrawText(x + cardW - pad - occW, y + 9.0f, inkMuted, occBuf, subScale);

    // Header row 2: "[clan] owner"
    char ownerBuf[112]{};
    if (base.ownerClanTag[0] && base.ownerNickname[0]) {
        std::snprintf(ownerBuf, sizeof(ownerBuf), "[%s] %s", base.ownerClanTag.data(), base.ownerNickname.data());
    } else if (base.ownerNickname[0]) {
        std::snprintf(ownerBuf, sizeof(ownerBuf), "%s", base.ownerNickname.data());
    } else {
        std::snprintf(ownerBuf, sizeof(ownerBuf), "%s", base.occupied ? "unknown owner" : "unclaimed");
    }
    renderer::DrawText(x + pad, y + 26.0f, inkMuted, ownerBuf, rowScale);

    const float divY = y + headerH;
    renderer::DrawRectFilled(x + pad, divY, cardW - pad * 2.0f, 1.0f, dividerCol);

    const float bodyTop = divY + 8.0f;
    const float leftX = x + pad;
    const float sepX = leftX + leftW + colGap * 0.5f;
    const float rightX = sepX + colGap * 0.5f;

    renderer::DrawRectFilled(sepX, bodyTop, 1.0f, bodyH, dividerCol);

    // Left Column: known value + breakdown
    float ly = bodyTop;
    renderer::DrawText(leftX, ly, inkMuted, "known value", subScale);
    ly += 14.0f;

    char numBuf[48]{};
    FormatCurrency(base.knownTotal, numBuf, sizeof(numBuf));
    renderer::DrawTextShadowed(leftX, ly, greenVal, numBuf, bigScale);
    ly += 27.0f;

    auto drawBreakdownRow = [&](const char* label, int64_t val, uint32_t labelCol, uint32_t valCol) {
        renderer::DrawText(leftX, ly, labelCol, label, rowScale);
        FormatCurrency(val, numBuf, sizeof(numBuf));
        const float nw = renderer::MeasureTextWidth(numBuf, rowScale);
        renderer::DrawText(leftX + leftW - nw, ly, valCol, numBuf, rowScale);
        ly += 16.0f;
    };
    drawBreakdownRow("items", base.itemsValue, inkMuted, inkWhite);
    drawBreakdownRow("cargo", base.cargoValue, inkMuted, inkWhite);
    drawBreakdownRow("tables", base.tablesValue, inkMuted, inkWhite);
    ly += 3.0f;
    renderer::DrawRectFilled(leftX, ly, leftW, 1.0f, dividerCol);
    ly += 6.0f;
    drawBreakdownRow("dirty", base.dirtyCash, amberVal, amberVal);
    drawBreakdownRow("clean", base.cleanCash, tealVal, tealVal);
    ly += 3.0f;

    renderer::DrawText(leftX, ly, inkWhite, "stocked", rowScale);
    std::snprintf(numBuf, sizeof(numBuf), "%d / %d", base.stockedX, base.stockedY);
    renderer::DrawText(leftX + leftW - renderer::MeasureTextWidth(numBuf, rowScale), ly, inkWhite, numBuf, rowScale);
    ly += 19.0f;

    renderer::DrawRectFilled(leftX, ly, leftW, 2.0f, pinkAccent);
    ly += 8.0f;

    std::snprintf(numBuf, sizeof(numBuf), "%d inventories awaiting contents", base.awaitingInventories);
    renderer::DrawText(leftX, ly, inkMuted, numBuf, subScale);

    // Right Column: buildings
    float ry = bodyTop;
    renderer::DrawText(rightX, ry, inkMuted, "buildings", subScale);
    ry += 17.0f;

    for (const auto& b : base.buildings) {
        renderer::DrawTextShadowed(rightX, ry, inkWhite, b.name.data(), rowScale);
        char defBuf[32]{};
        if (b.defEstimated) std::snprintf(defBuf, sizeof(defBuf), "%d+ def", b.defPoints);
        else std::snprintf(defBuf, sizeof(defBuf), "%d def", b.defPoints);
        const float defW = renderer::MeasureTextWidth(defBuf, rowScale);
        renderer::DrawText(rightX + rightW - defW, ry, inkWhite, defBuf, rowScale);
        ry += 16.0f;

        // Decoders row
        renderer::DrawText(rightX, ry, inkMuted, "decoders", subScale);
        const auto est = EstimateDecoders(b.defPoints);
        float dx = rightX + 68.0f;
        char uBuf[24]{}, eBuf[24]{}, lBuf[24]{};
        FormatDecoderCount(est.uncommon, b.defEstimated, 'u', uBuf, sizeof(uBuf));
        FormatDecoderCount(est.epic, b.defEstimated, 'e', eBuf, sizeof(eBuf));
        FormatDecoderCount(est.legendary, b.defEstimated, 'l', lBuf, sizeof(lBuf));
        renderer::DrawText(dx, ry, tealVal, uBuf, subScale);
        dx += renderer::MeasureTextWidth(uBuf, subScale) + 12.0f;
        renderer::DrawText(dx, ry, violetVal, eBuf, subScale);
        dx += renderer::MeasureTextWidth(eBuf, subScale) + 12.0f;
        renderer::DrawText(dx, ry, amberVal, lBuf, subScale);
        ry += 15.0f;

        if (!b.isWall) {
            char detailBuf[160]{};
            if (b.vehicleCount > 0 && b.vehicleNames[0]) {
                std::snprintf(detailBuf, sizeof(detailBuf), "%d/%d storage / %d/%d racks / %d vehicles %s",
                    b.breachedStorage, b.totalStorage, b.filledRacks, b.totalRacks,
                    b.vehicleCount, b.vehicleNames.data());
            } else {
                std::snprintf(detailBuf, sizeof(detailBuf), "%d/%d storage / %d/%d racks / %d vehicles",
                    b.breachedStorage, b.totalStorage, b.filledRacks, b.totalRacks, b.vehicleCount);
            }
            renderer::DrawText(rightX, ry, inkMuted, detailBuf, subScale);
            ry += 16.0f;
        }
        ry += 5.0f;
    }
}

} // namespace

void FormatCurrency(int64_t amount, char* out, size_t capacity) {
    if (!out || capacity == 0) return;
    if (capacity == 1) { out[0] = '\0'; return; }

    const bool negative = amount < 0;
    uint64_t absVal = negative
        ? static_cast<uint64_t>(-(amount + 1)) + 1ULL
        : static_cast<uint64_t>(amount);

    char digits[32]{};
    size_t n = 0;
    if (absVal == 0) {
        digits[n++] = '0';
    } else {
        while (absVal > 0 && n < sizeof(digits)) {
            digits[n++] = static_cast<char>('0' + (absVal % 10ULL));
            absVal /= 10ULL;
        }
    }

    char tmp[48]{};
    size_t pos = 0;
    if (negative) tmp[pos++] = '-';
    tmp[pos++] = '$';
    for (size_t i = n; i > 0; --i) {
        tmp[pos++] = digits[i - 1];
        if (i > 1 && ((i - 1) % 3) == 0 && pos + 1 < sizeof(tmp)) {
            tmp[pos++] = ',';
        }
    }
    tmp[pos] = '\0';
    std::snprintf(out, capacity, "%s", tmp);
}

bool ShouldDisplayPlayerInventoryValue(bool espEnabled, bool featureEnabled, bool isLocalPlayer) {
    return espEnabled && featureEnabled && !isLocalPlayer;
}

bool DrawItemIconById(const char* itemId, float x, float y, float maxW, float maxH, uint32_t color) {
    const auto* e = FindItemCatalogEntry(itemId);
    if (!e || !EnsureItemAtlas()) return false;
    return DrawSpriteAtlasEntry(g_itemAtlasPixels.data(), kItemAtlasWidth, kItemAtlasHeight,
        *e, x, y, maxW, maxH, color);
}

bool DrawCargoIconById(const char* cargoId, float x, float y, float maxW, float maxH, uint32_t color) {
    const auto* e = FindCargoCatalogEntry(cargoId);
    if (!e || !EnsureCargoAtlas()) return false;
    return DrawSpriteAtlasEntry(g_cargoAtlasPixels.data(), kCargoAtlasWidth, kCargoAtlasHeight,
        *e, x, y, maxW, maxH, color);
}

const char* LookupItemName(const char* itemId) {
    if (!itemId || !*itemId) return "";
    if (const auto* e = FindItemCatalogEntry(itemId)) {
        const char* s = PoolStr(e->nameOff);
        if (s && *s) return s;
    }
    return itemId;
}

const char* LookupCargoName(const char* cargoId) {
    if (!cargoId || !*cargoId) return "";
    if (const auto* e = FindCargoCatalogEntry(cargoId)) {
        const char* s = PoolStr(e->nameOff);
        if (s && *s) return s;
    }
    return cargoId;
}

const char* LookupBuildingName(const char* buildingId, int kindHint) {
    if (!buildingId || !*buildingId) return "";
    EnsureStrings();
    char want[96]{};
    char have[96]{};
    NormalizedKey(buildingId, want, sizeof(want));

    for (int pass = 0; pass < 2; ++pass) {
        for (const auto& e : kWorldNamedCatalog) {
            if (e.kind == 3) continue;
            if (kindHint >= 0 && static_cast<int>(e.kind) != kindHint) continue;
            const char* id = PoolStr(e.idOff);
            bool match = false;
            if (pass == 0) {
                match = (std::strcmp(id, buildingId) == 0);
            } else {
                NormalizedKey(id, have, sizeof(have));
                match = (want[0] != '\0' && std::strcmp(have, want) == 0);
            }
            if (match) {
                const char* s = PoolStr(e.nameOff);
                if (s && *s) return s;
            }
        }
    }
    if (kindHint >= 0) return LookupBuildingName(buildingId, -1);
    return buildingId;
}

const char* LookupVehicleName(const char* vehicleId) {
    if (!vehicleId || !*vehicleId) return "";
    EnsureStrings();
    char want[96]{};
    char have[96]{};
    NormalizedKey(vehicleId, want, sizeof(want));

    for (int pass = 0; pass < 2; ++pass) {
        for (const auto& e : kWorldNamedCatalog) {
            if (e.kind != 3) continue;
            const char* id = PoolStr(e.idOff);
            bool match = false;
            if (pass == 0) {
                match = (std::strcmp(id, vehicleId) == 0);
            } else {
                NormalizedKey(id, have, sizeof(have));
                match = (want[0] != '\0' && std::strcmp(have, want) == 0);
            }
            if (match) {
                const char* s = PoolStr(e.nameOff);
                if (s && *s) return s;
            }
        }
    }
    return vehicleId;
}

void OnMainThreadTick() {
    EnsureStrings();
    if (g_unloadRequested.load(std::memory_order_acquire) || g_cfg.presentOnly ||
        (!g_cfg.espItems && !g_cfg.espCargo && !g_cfg.espBases)) {
        AcquireSRWLockExclusive(&g_snapLock);
        g_published.items.clear();
        g_published.cargos.clear();
        g_published.bases.clear();
        ReleaseSRWLockExclusive(&g_snapLock);
        g_status.espWorldItemCount.store(0, std::memory_order_relaxed);
        g_status.espWorldCargoCount.store(0, std::memory_order_relaxed);
        g_status.espBaseCount.store(0, std::memory_order_relaxed);
        return;
    }
    if (!il2cpp::g_api.initialized || !g_status.battleEntities || !g_status.battleModel) return;

    EnsureRuntimeApis();
    PublishFallbackProjectionIfStale();

    const ULONGLONG now = GetTickCount64();
    if (g_lastCollectMs != 0 && now - g_lastCollectMs < kCollectIntervalMs) return;
    g_lastCollectMs = now;

    void* worldEntities = nullptr;
    if (!il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(g_status.battleEntities) + offsets::field::BattleEntities_WorldEntitiesModel,
            &worldEntities) || !worldEntities) {
        return;
    }
    if (g_cachedWorldBase != reinterpret_cast<uintptr_t>(worldEntities)) {
        g_cachedWorldBase = reinterpret_cast<uintptr_t>(worldEntities);
    }

    const Vec3 playerPos = g_status.playerPos;
    CollectWorldItems(worldEntities, playerPos, g_scratch.items);
    CollectWorldCargo(worldEntities, playerPos, g_scratch.cargos);
    CollectBases(g_status.battleEntities, worldEntities, playerPos, g_scratch.bases);
    g_scratch.capturedMs = now;

    g_status.espWorldItemCount.store(static_cast<uint32_t>(g_scratch.items.size()), std::memory_order_relaxed);
    g_status.espWorldCargoCount.store(static_cast<uint32_t>(g_scratch.cargos.size()), std::memory_order_relaxed);
    g_status.espBaseCount.store(static_cast<uint32_t>(g_scratch.bases.size()), std::memory_order_relaxed);

    AcquireSRWLockExclusive(&g_snapLock);
    g_published.items.swap(g_scratch.items);
    g_published.cargos.swap(g_scratch.cargos);
    g_published.bases.swap(g_scratch.bases);
    g_published.capturedMs = g_scratch.capturedMs;
    ReleaseSRWLockExclusive(&g_snapLock);
}

void RenderOverlay() {
    if (!g_cfg.espItems && !g_cfg.espCargo && !g_cfg.espBases) return;

    esp::SharedCameraProjection proj{};
    if (!esp::ReadCameraProjection(proj)) return;
    const int viewW = renderer::GetScreenWidth();
    const int viewH = renderer::GetScreenHeight();
    if (viewW <= 0 || viewH <= 0) return;

    static WorldFrameData frame;
    AcquireSRWLockShared(&g_snapLock);
    const bool fresh = (GetTickCount64() - g_published.capturedMs) < 1500ULL;
    if (fresh) {
        frame = g_published;
    }
    ReleaseSRWLockShared(&g_snapLock);
    if (!fresh) return;

    std::vector<std::array<float, 4>> placedRects;
    placedRects.reserve(96);

    // 1. World Items (draw furthest first)
    if (g_cfg.espItems) {
        for (size_t i = frame.items.size(); i > 0; --i) {
            const auto& item = frame.items[i - 1];
            esp::Point pt{};
            if (!esp::Project(proj.viewProjection, proj.viewport, item.pos, viewW, viewH, pt)) continue;
            if (pt.x < -80.0f || pt.x > static_cast<float>(viewW) + 80.0f ||
                pt.y < -60.0f || pt.y > static_cast<float>(viewH) + 60.0f) continue;

            char valBuf[32]{};
            FormatCurrency(item.value, valBuf, sizeof(valBuf));
            char distBuf[24]{};
            std::snprintf(distBuf, sizeof(distBuf), "%.0fm", item.distanceM);

            const float scale = 0.68f;
            const float iconSize = (g_cfg.espItemIcons && item.id[0]) ? 18.0f : 0.0f;
            const float nameW = renderer::MeasureTextWidth(item.label.data(), scale);
            const float valW = renderer::MeasureTextWidth(valBuf, scale);
            const float distW = renderer::MeasureTextWidth(distBuf, 0.62f);
            const float pillW = 8.0f + (iconSize > 0.0f ? iconSize + 5.0f : 0.0f) + nameW + 6.0f + valW + 6.0f + distW + 6.0f;
            const float pillH = (std::max)(20.0f, iconSize + 4.0f);
            const float x = std::clamp(pt.x - pillW * 0.5f, 4.0f, (std::max)(4.0f, static_cast<float>(viewW) - pillW - 4.0f));
            const float y = std::clamp(pt.y - pillH * 0.5f, 4.0f, (std::max)(4.0f, static_cast<float>(viewH) - pillH - 4.0f));

            renderer::DrawRoundedRectFilled(x, y, pillW, pillH, 4.0f, renderer::PackColor(12, 14, 19, 212));
            renderer::DrawRectFilled(x, y + 3.0f, 2.0f, pillH - 6.0f, renderer::PackColor(245, 196, 82, 240));

            float cx = x + 6.0f;
            if (iconSize > 0.0f) {
                if (DrawItemIconById(item.id.data(), cx, y + (pillH - iconSize) * 0.5f, iconSize, iconSize)) {
                    cx += iconSize + 5.0f;
                }
            }
            const float ty = y + (pillH - renderer::GetTextHeight(scale)) * 0.5f;
            renderer::DrawTextShadowed(cx, ty, renderer::PackColor(238, 240, 244, 255), item.label.data(), scale);
            cx += nameW + 6.0f;
            renderer::DrawTextShadowed(cx, ty, renderer::PackColor(94, 216, 150, 255), valBuf, scale);
            cx += valW + 6.0f;
            renderer::DrawText(cx, y + (pillH - renderer::GetTextHeight(0.62f)) * 0.5f,
                renderer::PackColor(160, 168, 180, 220), distBuf, 0.62f);
        }
    }

    // 2. World Cargo (image thumbnails + title + value/distance)
    if (g_cfg.espCargo) {
        for (size_t i = frame.cargos.size(); i > 0; --i) {
            const auto& cargo = frame.cargos[i - 1];
            esp::Point pt{};
            if (!esp::Project(proj.viewProjection, proj.viewport, cargo.pos, viewW, viewH, pt)) continue;
            if (pt.x < -100.0f || pt.x > static_cast<float>(viewW) + 100.0f ||
                pt.y < -80.0f || pt.y > static_cast<float>(viewH) + 80.0f) continue;

            char subBuf[64]{};
            if (cargo.isEventSpawn || cargo.value < 0) {
                std::snprintf(subBuf, sizeof(subBuf), "EVENT  |  %.0f m", cargo.distanceM);
            } else {
                char valBuf[32]{};
                FormatCurrency(cargo.value, valBuf, sizeof(valBuf));
                std::snprintf(subBuf, sizeof(subBuf), "%s  |  %.0f m", valBuf, cargo.distanceM);
            }

            const bool wantIcon = g_cfg.espCargoIcons && cargo.id[0] && EnsureCargoAtlas();
            const float iconSize = wantIcon ? 28.0f : 0.0f;
            const float titleW = renderer::MeasureTextWidth(cargo.label.data(), 0.74f);
            const float subW = renderer::MeasureTextWidth(subBuf, 0.64f);
            const float textW = (std::max)(titleW, subW);
            const float pillW = 10.0f + (iconSize > 0.0f ? iconSize + 7.0f : 0.0f) + textW + 8.0f;
            const float pillH = (std::max)(34.0f, iconSize + 8.0f);
            const float x = std::clamp(pt.x - pillW * 0.5f, 4.0f, (std::max)(4.0f, static_cast<float>(viewW) - pillW - 4.0f));
            const float y = std::clamp(pt.y - pillH * 0.5f, 4.0f, (std::max)(4.0f, static_cast<float>(viewH) - pillH - 4.0f));

            const uint32_t accent = cargo.isEventSpawn
                ? renderer::PackColor(250, 198, 72, 245)
                : renderer::PackColor(56, 206, 212, 245);
            renderer::DrawRoundedRectFilled(x, y, pillW, pillH, 5.0f, renderer::PackColor(14, 17, 23, 224));
            renderer::DrawRoundedRectOutline(x, y, pillW, pillH, 5.0f, 1.0f, appearance::WithAlpha(accent, 145));
            renderer::DrawRectFilled(x, y + 4.0f, 2.5f, pillH - 8.0f, accent);

            float cx = x + 7.0f;
            if (iconSize > 0.0f) {
                if (DrawCargoIconById(cargo.id.data(), cx, y + (pillH - iconSize) * 0.5f, iconSize, iconSize)) {
                    cx += iconSize + 7.0f;
                }
            }
            renderer::DrawTextShadowed(cx, y + 4.0f, renderer::PackColor(240, 244, 248, 255), cargo.label.data(), 0.74f);
            renderer::DrawText(cx, y + 19.0f,
                cargo.isEventSpawn ? renderer::PackColor(250, 205, 92, 255) : renderer::PackColor(94, 216, 150, 255),
                subBuf, 0.64f);
        }
    }

    // 3. Base Value ESP cards (furthest first)
    if (g_cfg.espBases) {
        for (size_t i = frame.bases.size(); i > 0; --i) {
            const auto& base = frame.bases[i - 1];
            esp::Point pt{};
            if (!esp::Project(proj.viewProjection, proj.viewport, base.pos, viewW, viewH, pt)) continue;
            RenderBaseCard(base, pt.x, pt.y, viewW, viewH, placedRects);
        }
    }
}

void ShutdownOnMainThread() {
    AcquireSRWLockExclusive(&g_snapLock);
    g_published.items.clear();
    g_published.cargos.clear();
    g_published.bases.clear();
    g_scratch.items.clear();
    g_scratch.cargos.clear();
    g_scratch.bases.clear();
    ReleaseSRWLockExclusive(&g_snapLock);

    AcquireSRWLockExclusive(&g_atlasLock);
    g_itemAtlasReady.store(false, std::memory_order_release);
    g_cargoAtlasReady.store(false, std::memory_order_release);
    g_itemAtlasPixels.clear();
    g_itemAtlasPixels.shrink_to_fit();
    g_cargoAtlasPixels.clear();
    g_cargoAtlasPixels.shrink_to_fit();
    ReleaseSRWLockExclusive(&g_atlasLock);
    g_lastCollectMs = 0;
}

} // namespace rr::world_esp
