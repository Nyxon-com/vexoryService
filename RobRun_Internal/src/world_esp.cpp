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

static_assert(std::size(kCargoCatalog) == std::size(kCargoRarity),
    "Cargo catalog and rarity table size mismatch");

constexpr size_t kMaxWorldItems = 512;
constexpr size_t kMaxWorldCargos = 512;
constexpr size_t kCollectPreSortCap = 1536;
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
    uint8_t rarity = 1;
    int32_t catalogIndex = -1;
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
    const il2cpp::MethodInfo* realmGetInvAssetsVal = nullptr;
    const il2cpp::MethodInfo* realmGetInvItemAssetsVal = nullptr;
    const il2cpp::MethodInfo* staticLootGetItem = nullptr;
    const il2cpp::MethodInfo* randomLootGetItem = nullptr;
    const il2cpp::MethodInfo* randomLootIsEmpty = nullptr;
    const il2cpp::MethodInfo* cashLootGetAmount = nullptr;
    const il2cpp::MethodInfo* colDescGetItemList = nullptr;
    il2cpp::Il2CppClass* cargoDescriptionsCls = nullptr;
    std::array<void*, 3> bushMatureDesc{};
    void* softCrystal1Desc = nullptr;
    void* hardCrystal1Desc = nullptr;
    void* reagents1Desc = nullptr;
    void* reagents2Desc = nullptr;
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
    if (auto* c = il2cpp::FindClass(RR_S("Models.dll"), RR_S("Models.Utils.Extensions"), RR_S("RealmAssetsValueExtensions"))) {
        g_rt.realmGetInvAssetsVal = il2cpp::FindMethod(c, RR_S("GetInventoryAssetsValue"), 1);
        g_rt.realmGetInvItemAssetsVal = il2cpp::FindMethod(c, RR_S("GetInventoryItemAssetsValue"), 4);
    }
    if (auto* c = il2cpp::FindClass(RR_S("Models.dll"), RR_S("Models.References.Collection"), RR_S("CollectionDescription"))) {
        g_rt.colDescGetItemList = il2cpp::FindMethod(c, RR_S("get_ItemList"), 0);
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
    g_rt.cargoDescriptionsCls = il2cpp::FindClass(
        RR_S("Models.dll"), RR_S("Models.ReferencesProject.Descriptions.Cargo"), RR_S("CargoDescriptions"));
}

void* ResolveFn(const il2cpp::MethodInfo* method, uintptr_t rvaFallback) {
    if (void* ptr = il2cpp::GetMethodPointer(method)) return ptr;
    if (il2cpp::g_api.base && rvaFallback != 0) {
        return reinterpret_cast<void*>(il2cpp::g_api.base + rvaFallback);
    }
    return nullptr;
}

il2cpp::Il2CppClass* ClassOf(void* obj) {
    if (!obj) return nullptr;
    il2cpp::Il2CppClass* k = nullptr;
    if (!il2cpp::SafeReadPtr(obj, reinterpret_cast<void**>(&k)) || !k) return nullptr;
    void* namePtr = nullptr;
    if (!il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(k) + 0x10, &namePtr) || !namePtr) return nullptr;
    return k;
}

bool SafeReadClassName(void* obj, char* out, size_t cap) {
    if (!out || cap == 0) return false;
    out[0] = '\0';
    il2cpp::Il2CppClass* k = ClassOf(obj);
    if (!k) return false;
    void* nameVoid = nullptr;
    if (!il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(k) + 0x10, &nameVoid) || !nameVoid) {
        return false;
    }
    const char* namePtr = static_cast<const char*>(nameVoid);
    size_t i = 0;
    for (; i + 1 < cap; ++i) {
        char ch = '\0';
        if (!il2cpp::SafeRead<char>(namePtr, static_cast<uint32_t>(i), &ch)) break;
        out[i] = ch;
        if (ch == '\0') return i > 0;
    }
    out[i] = '\0';
    return i > 0;
}

bool SafeClassContains(void* obj, const char* substr) {
    if (!obj || !substr || !*substr) return false;
    char clsName[128]{};
    return SafeReadClassName(obj, clsName, sizeof(clsName)) && std::strstr(clsName, substr) != nullptr;
}

bool SafeReadDataPrimInt(void* primData, int32_t& outVal) {
    outVal = 0;
    if (!primData || !ClassOf(primData)) return false;
    return il2cpp::SafeRead<int32_t>(primData, offsets::field::BasePrimitiveData_Value, &outVal);
}

bool SafeReadDataPrimBool(void* primData, bool& outVal) {
    outVal = false;
    if (!primData || !ClassOf(primData)) return false;
    uint8_t b = 0;
    if (!il2cpp::SafeRead<uint8_t>(primData, offsets::field::BasePrimitiveData_Value, &b)) return false;
    outVal = (b != 0);
    return true;
}

bool SafeReadDataPrimPtr(void* primData, void*& outPtr) {
    outPtr = nullptr;
    if (!primData || !ClassOf(primData)) return false;
    void* val = nullptr;
    if (!il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(primData) + offsets::field::BasePrimitiveData_Value, &val) || !val) {
        return false;
    }
    if (!ClassOf(val)) return false;
    outPtr = val;
    return true;
}

bool SafeReadPrimitiveInt(void* primModel, int32_t& outVal) {
    outVal = 0;
    if (!primModel || !ClassOf(primModel)) return false;
    void* data = nullptr;
    if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(primModel) + offsets::field::PrimitiveModel_Data, &data) &&
        data && SafeReadDataPrimInt(data, outVal)) {
        return true;
    }
    return il2cpp::SafeRead<int32_t>(primModel, offsets::field::BasePrimitiveData_Value, &outVal);
}

bool SafeReadPrimitiveBool(void* primModel, bool& outVal) {
    outVal = false;
    if (!primModel || !ClassOf(primModel)) return false;
    void* data = nullptr;
    if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(primModel) + offsets::field::PrimitiveModel_Data, &data) &&
        data && SafeReadDataPrimBool(data, outVal)) {
        return true;
    }
    uint8_t b = 0;
    if (il2cpp::SafeRead<uint8_t>(primModel, offsets::field::BasePrimitiveData_Value, &b)) {
        outVal = (b != 0);
        return true;
    }
    return false;
}

bool SafeReadPrimitivePtr(void* primModel, void*& outPtr) {
    outPtr = nullptr;
    if (!primModel || !ClassOf(primModel)) return false;
    void* data = nullptr;
    if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(primModel) + offsets::field::PrimitiveModel_Data, &data) &&
        data && SafeReadDataPrimPtr(data, outPtr)) {
        return true;
    }
    return SafeReadDataPrimPtr(primModel, outPtr);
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
    if (kind == 0 && SafeReadPrimitiveBool(obj, outVal)) return true;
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
    if (fn) {
        int32_t v = 0;
        if (il2cpp::RunGuarded([&]() { v = fn(obj, m); })) {
            outVal = v;
            return true;
        }
    }
    if (kind == 0 && SafeReadPrimitiveInt(obj, outVal)) return true;
    return false;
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
    if (!strObj || !ClassOf(strObj)) return false;
    int32_t len = 0;
    if (!il2cpp::SafeRead<int32_t>(strObj, 0x10, &len) || len <= 0 || len > 4096) return false;
    const int32_t copyLen = (std::min)(len, static_cast<int32_t>(N - 1));
    int32_t written = 0;
    for (int32_t i = 0; i < copyLen; ++i) {
        uint16_t c = 0;
        if (!il2cpp::SafeRead<uint16_t>(strObj, 0x14u + static_cast<uint32_t>(i) * 2u, &c)) break;
        out[static_cast<size_t>(i)] = (c >= 32 && c <= 126) ? static_cast<char>(c) : '?';
        ++written;
    }
    out[static_cast<size_t>(written)] = '\0';
    return written > 0;
}

template <size_t N>
bool SafeReadDataString(void* primData, std::array<char, N>& out) {
    out = {};
    void* strObj = nullptr;
    return SafeReadDataPrimPtr(primData, strObj) && strObj && ReadManagedString(strObj, out);
}

template <size_t N>
bool SafeReadPrimitiveString(void* primOrData, std::array<char, N>& out) {
    out = {};
    if (!primOrData) return false;
    void* strObj = nullptr;
    if (SafeReadPrimitivePtr(primOrData, strObj) && strObj && ReadManagedString(strObj, out)) {
        return true;
    }
    return SafeReadDataString(primOrData, out);
}

template <size_t N>
bool ReadEnumId(void* enumItem, std::array<char, N>& out) {
    out = {};
    if (!enumItem || !ClassOf(enumItem)) return false;
    void* strObj = nullptr;
    if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(enumItem) + offsets::field::EnumItem_Id, &strObj) &&
        strObj && ReadManagedString(strObj, out)) {
        return true;
    }
    void* fallback = CallPtrGetter(enumItem, 1);
    return fallback && ReadManagedString(fallback, out);
}

void* UnwrapDescModel(void* descModel) {
    if (!descModel || !ClassOf(descModel)) return nullptr;
    void* val = nullptr;
    if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(descModel) + 0x10, &val) && val && ClassOf(val)) {
        return val;
    }
    val = CallPtrGetter(descModel, 0);
    return (val && ClassOf(val)) ? val : nullptr;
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

bool FindKeyByValueDictIntObj(void* dict, void* wantVal, int32_t& outKey) {
    outKey = -1;
    if (!dict || !wantVal) return false;
    bool found = false;
    ForEachDictIntObj(dict, [&](int32_t k, void* v) {
        if (!found && v == wantVal) {
            outKey = k;
            found = true;
        }
    }, 4096);
    return found;
}

bool ReadStorageEntityIdsPair(void* entityIds, int32_t& outModelId, int32_t& outInvId) {
    outModelId = -1;
    outInvId = -1;
    if (!entityIds) return false;
    int32_t mid = -1, iid = -1;
    const bool gotM = il2cpp::SafeRead<int32_t>(entityIds, offsets::field::StorageEntityIds_ModelEntityId, &mid) && mid > 0;
    const bool gotI = il2cpp::SafeRead<int32_t>(entityIds, offsets::field::StorageEntityIds_InventoryEntityId, &iid) && iid > 0;
    if (gotM) outModelId = mid;
    if (gotI) outInvId = iid;
    return gotM || gotI;
}

void* UnwrapDescModel(void* descModel);

bool ResolveContainerIds(void* boxModel, bool isPlotContainer, void* masterDict, void* byInvDict,
                         int32_t& outModelId, int32_t& outInvId) {
    outModelId = -1;
    outInvId = -1;
    if (!boxModel || !ClassOf(boxModel)) return false;
    if (!isPlotContainer) {
        void* dm = nullptr;
        void* locDesc = nullptr;
        void* eIds = nullptr;
        if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(boxModel) + offsets::field::StorageBox_DescriptionModel, &dm) && dm &&
            (locDesc = UnwrapDescModel(dm)) != nullptr &&
            il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(locDesc) + offsets::field::LocStorageDesc_EntityIds, &eIds) && eIds) {
            ReadStorageEntityIdsPair(eIds, outModelId, outInvId);
        }
    } else {
        void* pcDesc = nullptr;
        void* eIds = nullptr;
        if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(boxModel) + offsets::field::PlotContainer_Description, &pcDesc) && pcDesc &&
            il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(pcDesc) + offsets::field::LocPlotContainerDesc_EntityIds, &eIds) && eIds) {
            ReadStorageEntityIdsPair(eIds, outModelId, outInvId);
        }
    }
    if (outModelId < 0) FindKeyByValueDictIntObj(masterDict, boxModel, outModelId);
    if (outInvId < 0) FindKeyByValueDictIntObj(byInvDict, boxModel, outInvId);
    if (outInvId < 0 && outModelId > 0) outInvId = outModelId + 1;
    return outModelId >= 0 || outInvId >= 0;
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
bool TryForEachCollectionPtrImpl(void* col, Fn&& cb, size_t maxItems, int depth) {
    char name[128]{};
    if (!col || !SafeReadClassName(col, name, sizeof(name))) return false;

    if (std::strchr(name, '[')) {
        uint32_t len = 0;
        if (!il2cpp::SafeRead<uint32_t>(col, offsets::field::Array_Length, &len) || len == 0 || len > 65536u) return true;
        const size_t lim = (std::min)(static_cast<size_t>(len), maxItems);
        for (size_t i = 0; i < lim; ++i) {
            void* el = nullptr;
            if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(col) +
                    offsets::field::Array_Data + i * sizeof(void*), &el) && el) {
                cb(el);
            }
        }
        return true;
    }

    if (std::strncmp(name, RR_S("List`1").c_str(), 6) == 0) {
        void* items = nullptr;
        int32_t size = 0;
        uint32_t arrCap = 0;
        if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(col) + 0x10, &items) && items &&
            il2cpp::SafeRead<int32_t>(col, 0x18, &size) && size > 0 && size <= 65536 &&
            il2cpp::SafeRead<uint32_t>(items, offsets::field::Array_Length, &arrCap) && arrCap > 0) {
            const size_t lim = (std::min)({static_cast<size_t>(size), static_cast<size_t>(arrCap), maxItems});
            for (size_t i = 0; i < lim; ++i) {
                void* el = nullptr;
                if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(items) +
                        offsets::field::Array_Data + i * sizeof(void*), &el) && el) {
                    cb(el);
                }
            }
        }
        return true;
    }

    if (std::strncmp(name, RR_S("Dictionary`2").c_str(), 12) == 0) {
        ForEachDictPtrObj(col, [&](void*, void* val) { cb(val); }, maxItems);
        return true;
    }

    // Reactive / ReadOnly collections often wrap an inner reactive/concrete container at +0x10 or +0x18.
    if (depth < 3) {
        for (uint32_t off : {uint32_t{0x10}, uint32_t{0x18}}) {
            void* inner = nullptr;
            if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(col) + off, &inner) && inner && inner != col && ClassOf(inner)) {
                if (TryForEachCollectionPtrImpl(inner, cb, maxItems, depth + 1)) return true;
            }
        }
    }
    return false;
}

template <typename Fn>
void ForEachCollectionPtr(void* col, Fn&& cb, size_t maxItems = 512) {
    TryForEachCollectionPtrImpl(col, cb, maxItems, 0);
}

size_t CollectionCount(void* col) {
    char name[128]{};
    if (!col || !SafeReadClassName(col, name, sizeof(name))) return 0;
    if (std::strchr(name, '[')) {
        uint32_t len = 0;
        if (!il2cpp::SafeRead<uint32_t>(col, offsets::field::Array_Length, &len) || len > 65536u) return 0;
        return len;
    }
    if (std::strncmp(name, RR_S("List`1").c_str(), 6) == 0) {
        int32_t sz = 0;
        if (!il2cpp::SafeRead<int32_t>(col, 0x18, &sz) || sz <= 0 || sz > 65536) return 0;
        return static_cast<size_t>(sz);
    }
    if (std::strncmp(name, RR_S("Dictionary`2").c_str(), 12) == 0) {
        int32_t sz = 0;
        if (!il2cpp::SafeRead<int32_t>(col, offsets::field::Dict_Count, &sz) || sz <= 0 || sz > 65536) return 0;
        return static_cast<size_t>(sz);
    }
    size_t count = 0;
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

bool CanPriceInventoryItemDesc(void* itemDesc) {
    if (!itemDesc || !SafeClassContains(itemDesc, RR_S("InventoryItemDescription").c_str())) return false;
    uint8_t hasDur = 0;
    int32_t maxDur = 0;
    if (il2cpp::SafeRead<uint8_t>(itemDesc, offsets::field::InventoryItemDesc_HasDurability, &hasDur) && hasDur != 0) {
        if (!il2cpp::SafeRead<int32_t>(itemDesc, offsets::field::InventoryItemDesc_Durability, &maxDur) || maxDur <= 0) {
            return false;
        }
    }
    return true;
}

int64_t ComputeSlotAssetsValue(void* slotModel, std::array<char, 80>* outId = nullptr) {
    if (!slotModel || !ClassOf(slotModel)) return 0;
    void* itemModel = nullptr;
    if (!il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(slotModel) + offsets::field::InventorySlot_ItemModel, &itemModel) ||
        !itemModel || !ClassOf(itemModel)) {
        return 0;
    }
    // Always invoke get_Value() first on slot reactive models because raw _data+0x18 stores
    // bit-packed InventorySlotData integers / enum indices rather than unpacked values or pointers.
    void* itemDesc = CallPtrGetter(itemModel, 0);
    if (!itemDesc) {
        SafeReadPrimitivePtr(itemModel, itemDesc);
    }
    if (!CanPriceInventoryItemDesc(itemDesc)) return 0;
    if (outId) ReadEnumId(itemDesc, *outId);

    int32_t count = 1;
    int32_t ammo = 0;
    // CountBaseSellPrice expects used/lost durability (0 = full condition).
    int32_t durability = 0;

    auto readSlotIntProp = [&](uint32_t fieldOff, uint8_t getterKind, int32_t& dst, int32_t minAccept) {
        void* prop = nullptr;
        if ((!il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(slotModel) + fieldOff, &prop) || !prop) &&
            (prop = CallPtrGetter(slotModel, getterKind)) == nullptr) {
            return;
        }
        int32_t val = 0;
        if (CallIntGetter(prop, 0, val) && val >= minAccept) {
            dst = val;
        }
    };
    readSlotIntProp(offsets::field::InventorySlot_StackModel, 4, count, 1);
    readSlotIntProp(offsets::field::InventorySlot_AmmoModel, 5, ammo, 0);
    readSlotIntProp(offsets::field::InventorySlot_DurabilityModel, 6, durability, 0);
    count = std::clamp(count, 1, 100000);
    ammo = std::clamp(ammo, 0, 100000);
    durability = std::clamp(durability, 0, 100000);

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
    if (!inventoryModel || !ClassOf(inventoryModel)) return;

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

    if (outTotalVal <= 0 && SafeClassContains(inventoryModel, RR_S("InventoryModel").c_str()) && slotsObj) {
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

void* SafeInvokeFuncGetter(void* obj, uint32_t funcFieldOffset, const char* getterName) {
    if (!obj || !ClassOf(obj)) return nullptr;
    void* funcObj = nullptr;
    void* methodPtr = nullptr;
    if (!il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(obj) + funcFieldOffset, &funcObj) ||
        !funcObj || !ClassOf(funcObj) ||
        !il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(funcObj) + 0x18, &methodPtr) ||
        !methodPtr) {
        return nullptr;
    }
    void* res = CallNamedPtr(obj, getterName);
    return (res && ClassOf(res)) ? res : nullptr;
}

void* LookupStaticCargoDesc(const char* getterName, void*& cacheSlot) {
    if (cacheSlot && ClassOf(cacheSlot)) return cacheSlot;
    if (!g_rt.cargoDescriptionsCls) return nullptr;
    const auto* m = il2cpp::FindMethod(g_rt.cargoDescriptionsCls, getterName, 0);
    using Fn = void* (*)(const void*);
    auto fn = reinterpret_cast<Fn>(il2cpp::GetMethodPointer(m));
    if (!fn) return nullptr;
    void* res = nullptr;
    if (il2cpp::RunGuarded([&]() { res = fn(m); }) && res && ClassOf(res)) {
        cacheSlot = res;
        return res;
    }
    return nullptr;
}

int64_t EvaluateCargoDescValue(void* cargoDesc, int depth = 0) {
    if (!cargoDesc || !ClassOf(cargoDesc) || depth > 3) return 0;

    int32_t coins = 0;
    if (il2cpp::SafeRead<int32_t>(cargoDesc, offsets::field::CargoDesc_ExchangeCoinsReward, &coins) && coins > 0) {
        return coins;
    }

    if (void* impDesc = SafeInvokeFuncGetter(cargoDesc, offsets::field::CargoDesc_ImprovedExchangeCargoFunc,
                                             RR_S("get_ImprovedExchangeCargo").c_str())) {
        if (impDesc != cargoDesc) {
            const int64_t v = EvaluateCargoDescValue(impDesc, depth + 1);
            if (v > 0) return v;
        }
    }
    if (void* exchDesc = SafeInvokeFuncGetter(cargoDesc, offsets::field::CargoDesc_ExchangeCargoFunc,
                                              RR_S("get_ExchangeCargo").c_str())) {
        if (exchDesc != cargoDesc) {
            const int64_t v = EvaluateCargoDescValue(exchDesc, depth + 1);
            if (v > 0) return v;
        }
    }

    if (void* rewardDesc = SafeInvokeFuncGetter(cargoDesc, offsets::field::CargoDesc_ChargedCollectRewardFunc,
                                                RR_S("get_ChargedCargoCollectReward").c_str())) {
        if (void* rewardItem = SafeInvokeFuncGetter(rewardDesc, offsets::field::ChargedReward_RewardItemFunc,
                                                     RR_S("get_RewardItem").c_str())) {
            int32_t minItems = 1;
            il2cpp::SafeRead<int32_t>(rewardDesc, offsets::field::ChargedReward_MinItems, &minItems);
            minItems = std::clamp(minItems, 1, 100);
            if (CanPriceInventoryItemDesc(rewardItem)) {
                using InvItemValFn = int32_t (*)(void*, int32_t, int32_t, int32_t, const void*);
                if (auto fn = reinterpret_cast<InvItemValFn>(
                        ResolveFn(g_rt.realmGetInvItemAssetsVal, offsets::rva::RealmAssetsValue_GetInvItemAssetsValue))) {
                    int32_t price = 0;
                    if (il2cpp::RunGuarded([&]() { price = fn(rewardItem, minItems, 0, 0, g_rt.realmGetInvItemAssetsVal); }) &&
                        price > 0) {
                        return price;
                    }
                }
            }
        }
        if (void* convCargo = SafeInvokeFuncGetter(rewardDesc, 0x20, RR_S("get_CargoForConversion").c_str())) {
            if (convCargo != cargoDesc) {
                const int64_t v = EvaluateCargoDescValue(convCargo, depth + 1);
                if (v > 0) return v;
            }
        }
    }

    // Growing bushes yield the matching mature bush reward once fully grown.
    std::array<char, 80> id{};
    if (ReadEnumId(cargoDesc, id) && id[0]) {
        char norm[80]{};
        NormalizedKey(id.data(), norm, sizeof(norm));
        void* mature = nullptr;
        if (std::strcmp(norm, "bushgrowing1") == 0) {
            mature = LookupStaticCargoDesc(RR_S("get_BushMature1").c_str(), g_rt.bushMatureDesc[0]);
        } else if (std::strcmp(norm, "bushgrowing2") == 0) {
            mature = LookupStaticCargoDesc(RR_S("get_BushMature2").c_str(), g_rt.bushMatureDesc[1]);
        } else if (std::strcmp(norm, "bushgrowing3") == 0) {
            mature = LookupStaticCargoDesc(RR_S("get_BushMature3").c_str(), g_rt.bushMatureDesc[2]);
        }
        if (mature && mature != cargoDesc) {
            return EvaluateCargoDescValue(mature, depth + 1);
        }
    }
    return 0;
}

int64_t EvaluateRecipeDescValue(void* recipeDesc, int32_t resultCountLeft, void*& outCargoDesc) {
    outCargoDesc = nullptr;
    if (!recipeDesc || !ClassOf(recipeDesc)) return 0;
    std::array<char, 80> id{};
    if (!ReadEnumId(recipeDesc, id) || !id[0]) return 0;
    char norm[80]{};
    NormalizedKey(id.data(), norm, sizeof(norm));
    if (std::strcmp(norm, "recipe2") == 0) {
        outCargoDesc = LookupStaticCargoDesc(RR_S("get_HardCrystal1").c_str(), g_rt.hardCrystal1Desc);
        if (!outCargoDesc) outCargoDesc = LookupStaticCargoDesc(RR_S("get_Reagents2").c_str(), g_rt.reagents2Desc);
    } else {
        outCargoDesc = LookupStaticCargoDesc(RR_S("get_SoftCrystal1").c_str(), g_rt.softCrystal1Desc);
        if (!outCargoDesc) outCargoDesc = LookupStaticCargoDesc(RR_S("get_Reagents1").c_str(), g_rt.reagents1Desc);
    }
    const int64_t unitVal = EvaluateCargoDescValue(outCargoDesc);
    const int32_t cnt = std::clamp(resultCountLeft, 1, 20);
    return unitVal * static_cast<int64_t>(cnt);
}

void CollectWorldItems(void* worldEntities, const Vec3& playerPos, std::vector<WorldItemSnapshot>& out) {
    out.clear();
    if (!g_cfg.espItems || !worldEntities) return;

    const float maxDist = (std::max)(5.0f, g_cfg.espWorldMaxDistance);
    const int64_t minVal = static_cast<int64_t>((std::max)(0.0f, g_cfg.espItemMinValue));
    void* interactDict = nullptr;
    il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(worldEntities) + offsets::field::WorldEntities_InteractEntities, &interactDict);

    auto pushInvItemSnapshot = [&](const Vec3& pos, void* invModel, const char* fallbackTitle) {
        if (out.size() >= kCollectPreSortCap || !FiniteVec(pos) || !invModel) return;
        const float dist = DistMeters(pos, playerPos);
        if (dist > maxDist) return;
        int64_t totalVal = 0;
        int32_t itemCount = 0;
        std::array<char, 80> bestId{};
        int64_t bestVal = -1;
        SummarizeInventory(invModel, totalVal, itemCount, bestId, bestVal);
        if (totalVal < minVal || (itemCount <= 0 && totalVal <= 0)) return;

        for (const auto& existing : out) {
            const float dx = existing.pos.x - pos.x;
            const float dy = existing.pos.y - pos.y;
            const float dz = existing.pos.z - pos.z;
            if ((dx * dx + dy * dy + dz * dz) < 0.0625f && existing.value == totalVal &&
                std::strcmp(existing.id.data(), bestId.data()) == 0) {
                return;
            }
        }

        WorldItemSnapshot item{};
        item.pos = pos;
        item.distanceM = dist;
        item.value = totalVal;
        item.count = (std::max)(1, itemCount);
        item.id = bestId;
        const char* baseName = bestId[0] ? LookupItemName(bestId.data()) : fallbackTitle;
        if (itemCount > 1) {
            std::snprintf(item.label.data(), item.label.size(), "%s (+%d)", baseName, itemCount - 1);
        } else {
            std::snprintf(item.label.data(), item.label.size(), "%s", baseName);
        }
        out.push_back(item);
    };

    // 1. Loot bags (_loots + _lootInventories)
    void* lootsDict = nullptr;
    void* lootInvsDict = nullptr;
    il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(worldEntities) + offsets::field::WorldEntities_Loots, &lootsDict);
    il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(worldEntities) + offsets::field::WorldEntities_LootInventories, &lootInvsDict);
    ForEachDictIntObj(lootsDict, [&](int32_t id, void* lootModel) {
        if (out.size() >= kCollectPreSortCap) return;
        Vec3 pos{};
        void* posObj = nullptr;
        if (!il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(lootModel) + offsets::field::LootModel_InteractPos, &posObj) ||
            !posObj || !il2cpp::ReadTransformPos(posObj, pos)) {
            if (!il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(lootModel) + offsets::field::LootModel_Transform, &posObj) ||
                !posObj || !il2cpp::ReadTransformPos(posObj, pos)) {
                return;
            }
        }
        if (void* lootInvEntity = LookupDictIntObj(lootInvsDict, id)) {
            void* invModel = nullptr;
            if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(lootInvEntity) + offsets::field::LootEntityInv_Inventory, &invModel) && invModel) {
                pushInvItemSnapshot(pos, invModel, "Loot Bag");
            }
        }
    }, 1024);

    // 2. Static world loot (_staticLootObjects)
    void* staticDict = nullptr;
    il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(worldEntities) + offsets::field::WorldEntities_StaticLootObjects, &staticDict);
    ForEachDictIntObj(staticDict, [&](int32_t, void* obj) {
        if (out.size() >= kCollectPreSortCap) return;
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
        if (out.size() >= kCollectPreSortCap) return;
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
        if (out.size() >= kCollectPreSortCap) return;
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

    // 5. Opened workbench slot inventories (_cargoOpenWorkbenchSlotInventories keyed by InventoryEntityId)
    void* openWbInvs = nullptr;
    void* openWbBySlot = nullptr;
    void* openSlotByInv = nullptr;
    il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(worldEntities) + offsets::field::WorldEntities_CargoOpenWBSlotInventories, &openWbInvs);
    il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(worldEntities) + offsets::field::WorldEntities_CargoOpenWBBySlot, &openWbBySlot);
    il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(worldEntities) + offsets::field::WorldEntities_CargoOpenWBSlotByInv, &openSlotByInv);
    ForEachDictIntObj(openWbInvs, [&](int32_t slotInvId, void* slotInvEntity) {
        if (out.size() >= kCollectPreSortCap) return;
        void* invModel = nullptr;
        if (!il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(slotInvEntity) + offsets::field::CargoOpenSlotInv_Inventory, &invModel) ||
            !invModel) {
            return;
        }
        Vec3 pos{};
        bool gotPos = false;
        if (void* slotModel = LookupDictIntObj(openSlotByInv, slotInvId)) {
            void* interactPosModel = nullptr;
            if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(slotModel) + offsets::field::CargoOpenSlot_InteractPos, &interactPosModel) &&
                interactPosModel &&
                il2cpp::SafeRead<Vec3>(interactPosModel, offsets::field::PositionModel_Vec3, &pos) &&
                FiniteVec(pos) && (pos.x != 0.0f || pos.y != 0.0f || pos.z != 0.0f)) {
                gotPos = true;
            }
        }
        if (!gotPos) gotPos = TryResolveInteractPos(interactDict, slotInvId, pos) && FiniteVec(pos);
        if (!gotPos && slotInvId > 1) gotPos = TryResolveInteractPos(interactDict, slotInvId - 1, pos) && FiniteVec(pos);
        if (!gotPos && openWbBySlot) {
            void* wb = LookupDictIntObj(openWbBySlot, slotInvId);
            if (!wb && slotInvId > 1) wb = LookupDictIntObj(openWbBySlot, slotInvId - 1);
            if (wb) {
                void* locDesc = nullptr;
                if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(wb) + offsets::field::CargoOpenWB_LocationDesc, &locDesc) && locDesc) {
                    gotPos = il2cpp::SafeRead<Vec3>(locDesc, 0x20, &pos) && FiniteVec(pos);
                }
            }
        }
        if (gotPos) pushInvItemSnapshot(pos, invModel, "Workbench Loot");
    }, 512);

    // 6. Furniture & Builder dropped loot containers (_furnitureLoots / _buildingLoots)
    auto readLootPagesInv = [&](void* invPagesObj, const Vec3& pos, const char* fallbackLabel) {
        if (!invPagesObj || !ClassOf(invPagesObj)) return;
        void* invList = nullptr;
        if (!il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(invPagesObj) + offsets::field::InventoryPages_Inventories, &invList) || !invList) {
            return;
        }
        ForEachCollectionPtr(invList, [&](void* invModel) {
            pushInvItemSnapshot(pos, invModel, fallbackLabel);
        }, 32);
    };

    void* furnLoots = nullptr;
    void* furnEntityInvs = nullptr;
    il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(worldEntities) + offsets::field::WorldEntities_FurnitureLoots, &furnLoots);
    il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(worldEntities) + offsets::field::WorldEntities_FurnitureLootEntityInventories, &furnEntityInvs);
    ForEachDictIntObj(furnLoots, [&](int32_t id, void* fLoot) {
        if (out.size() >= kCollectPreSortCap) return;
        Vec3 pos{};
        void* posModel = nullptr;
        bool gotPos = (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(fLoot) + offsets::field::FurnitureLoot_InteractPositionModel, &posModel) &&
                       posModel && il2cpp::SafeRead<Vec3>(posModel, offsets::field::PositionModel_Vec3, &pos) && FiniteVec(pos)) ||
                      (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(fLoot) + offsets::field::FurnitureLoot_PositionModel, &posModel) &&
                       posModel && il2cpp::SafeRead<Vec3>(posModel, offsets::field::PositionModel_Vec3, &pos) && FiniteVec(pos)) ||
                      TryResolveInteractPos(interactDict, id + 1, pos) ||
                      TryResolveInteractPos(interactDict, id, pos);
        if (!gotPos) return;
        void* invEntity = LookupDictIntObj(furnEntityInvs, id + 1);
        if (!invEntity) invEntity = LookupDictIntObj(furnEntityInvs, id);
        if (invEntity) {
            void* pages = nullptr;
            if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(invEntity) + offsets::field::FurnitureLootInv_InvPages, &pages) && pages) {
                readLootPagesInv(pages, pos, "Furniture Loot");
            }
        }
    }, 512);

    void* buildLoots = nullptr;
    void* plotLoots = nullptr;
    void* buildEntityInvs = nullptr;
    il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(worldEntities) + offsets::field::WorldEntities_BuildingLoots, &buildLoots);
    il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(worldEntities) + offsets::field::WorldEntities_PlotLoots, &plotLoots);
    il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(worldEntities) + offsets::field::WorldEntities_BuilderLootEntityInventories, &buildEntityInvs);
    auto collectBuilderLoots = [&](void* lootsDict, const char* fallbackLabel) {
        ForEachDictIntObj(lootsDict, [&](int32_t id, void* bLoot) {
            if (out.size() >= kCollectPreSortCap) return;
            Vec3 pos{};
            void* posModel = nullptr;
            bool gotPos = (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(bLoot) + offsets::field::BuildingLoot_PositionModel, &posModel) &&
                           posModel && il2cpp::SafeRead<Vec3>(posModel, offsets::field::PositionModel_Vec3, &pos) && FiniteVec(pos)) ||
                          TryResolveInteractPos(interactDict, id, pos);
            if (!gotPos) return;
            int32_t invId = id + 1;
            void* bDesc = nullptr;
            void* eIds = nullptr;
            if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(bLoot) + offsets::field::BuildingLoot_Description, &bDesc) && bDesc &&
                il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(bDesc) + offsets::field::LocStorageDesc_EntityIds, &eIds) && eIds) {
                int32_t mid = -1, iid = -1;
                if (ReadStorageEntityIdsPair(eIds, mid, iid) && iid > 0) invId = iid;
            }
            void* invEntity = LookupDictIntObj(buildEntityInvs, invId);
            if (!invEntity) invEntity = LookupDictIntObj(buildEntityInvs, id + 1);
            if (!invEntity) invEntity = LookupDictIntObj(buildEntityInvs, id);
            if (invEntity) {
                void* pages = nullptr;
                if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(invEntity) + offsets::field::BuilderLootInv_InvPages, &pages) && pages) {
                    readLootPagesInv(pages, pos, fallbackLabel);
                }
            }
        }, 512);
    };
    collectBuilderLoots(buildLoots, "Building Loot");
    collectBuilderLoots(plotLoots, "Plot Loot");

    // 7. Vehicle loot drops (_vehicleLoots + _vehicleLootInventories)
    void* vehLoots = nullptr;
    void* vehLootInvs = nullptr;
    il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(worldEntities) + offsets::field::WorldEntities_VehicleLoots, &vehLoots);
    il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(worldEntities) + offsets::field::WorldEntities_VehicleLootInventories, &vehLootInvs);
    ForEachDictIntObj(vehLoots, [&](int32_t id, void* vLoot) {
        if (out.size() >= kCollectPreSortCap) return;
        Vec3 pos{};
        void* posObj = nullptr;
        bool gotPos = (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(vLoot) + offsets::field::VehicleLoot_InteractPos, &posObj) &&
                       posObj && il2cpp::ReadTransformPos(posObj, pos) && FiniteVec(pos)) ||
                      (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(vLoot) + offsets::field::VehicleLoot_Transform, &posObj) &&
                       posObj && il2cpp::ReadTransformPos(posObj, pos) && FiniteVec(pos)) ||
                      TryResolveInteractPos(interactDict, id, pos);
        if (!gotPos) return;
        if (void* invEntity = LookupDictIntObj(vehLootInvs, id)) {
            void* invModel = nullptr;
            if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(invEntity) + offsets::field::VehicleLootInv_Inventory, &invModel) && invModel) {
                pushInvItemSnapshot(pos, invModel, "Vehicle Loot");
            }
        }
    }, 512);

    std::sort(out.begin(), out.end(), [](const WorldItemSnapshot& a, const WorldItemSnapshot& b) {
        return a.distanceM < b.distanceM;
    });
    if (out.size() > kMaxWorldItems) out.resize(kMaxWorldItems);
}

void* ReadReactiveCargoProp(void* prop) {
    if (!prop) return nullptr;
    if (void* got = CallPtrGetter(prop, 0)) return got;
    for (uint32_t off : {uint32_t{0x10}, uint32_t{0x18}}) {
        void* cand = nullptr;
        std::array<char, 80> testId{};
        if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(prop) + off, &cand) &&
            cand && ReadEnumId(cand, testId) && testId[0]) {
            return cand;
        }
    }
    return nullptr;
}

void* ResolveCargoSlotDesc(void* cargoSlot) {
    if (!cargoSlot) return nullptr;
    if (void* desc = CallNamedPtr(cargoSlot, RR_S("get_Cargo").c_str())) {
        return desc;
    }
    void* slotData = nullptr;
    if (!il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(cargoSlot) + 0x10, &slotData) || !slotData) {
        return nullptr;
    }
    void* prop = nullptr;
    if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(slotData) + offsets::field::CargoSlotData_CargoProp, &prop) && prop) {
        if (void* desc = ReadReactiveCargoProp(prop)) return desc;
    }
    void* directDesc = nullptr;
    std::array<char, 80> testId{};
    if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(slotData) + offsets::field::CargoModel_Description, &directDesc) &&
        directDesc && ReadEnumId(directDesc, testId) && testId[0]) {
        return directDesc;
    }
    return nullptr;
}

void CollectWorldCargo(void* worldEntities, const Vec3& playerPos, std::vector<WorldCargoSnapshot>& out) {
    out.clear();
    if (!g_cfg.espCargo || !worldEntities) return;

    const float maxDist = (std::max)(5.0f, g_cfg.espWorldMaxDistance);
    void* interactDict = nullptr;
    il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(worldEntities) + offsets::field::WorldEntities_InteractEntities, &interactDict);

    auto pushCargoSnapshot = [&](const Vec3& pos, void* desc, bool isEventSpawn, int64_t overrideVal = -1, int32_t stackCount = 1) {
        if (out.size() >= kCollectPreSortCap) return;
        if (!FiniteVec(pos)) return;
        const float dist = DistMeters(pos, playerPos);
        if (dist > maxDist) return;

        WorldCargoSnapshot c{};
        c.pos = pos;
        c.distanceM = dist;
        c.isEventSpawn = isEventSpawn;
        if (isEventSpawn) {
            c.value = -1;
            c.rarity = 5;
            c.catalogIndex = -1;
            std::snprintf(c.label.data(), c.label.size(), "Cargo Spawn");
        } else {
            if (!desc || !ClassOf(desc)) return;
            ReadEnumId(desc, c.id);
            const int64_t baseVal = (overrideVal >= 0) ? overrideVal : EvaluateCargoDescValue(desc);
            c.value = (std::max)(int64_t{0}, baseVal);
            int32_t rawRare = -1;
            il2cpp::SafeRead<int32_t>(desc, offsets::field::CargoDesc_Rare, &rawRare);
            c.rarity = LookupCargoRarity(c.id.data(), rawRare);
            c.catalogIndex = FindCargoCatalogIndex(c.id.data());
            std::array<char, 80> baseLabel{};
            if (c.id[0]) {
                const char* loc = LookupCargoName(c.id.data());
                if (loc && *loc && std::strcmp(loc, c.id.data()) != 0) {
                    std::snprintf(baseLabel.data(), baseLabel.size(), "%s", loc);
                } else {
                    FormatHumanizedCargoId(c.id.data(), baseLabel.data(), baseLabel.size());
                }
            } else {
                std::snprintf(baseLabel.data(), baseLabel.size(), "Cargo");
            }
            if (stackCount > 1) {
                std::snprintf(c.label.data(), c.label.size(), "%s x%d", baseLabel.data(), stackCount);
            } else {
                std::snprintf(c.label.data(), c.label.size(), "%s", baseLabel.data());
            }
        }

        if (!IsCargoFilterSelected(g_cfg, c.catalogIndex, c.isEventSpawn)) return;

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

    auto resolveBuildingCargoDesc = [](void* bCargoModel) -> void* {
        if (!bCargoModel || !ClassOf(bCargoModel)) return nullptr;
        if (SafeClassContains(bCargoModel, RR_S("BuildingStaticCargo").c_str())) {
            void* takenProp = nullptr;
            bool isTaken = false;
            if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(bCargoModel) + offsets::field::BuildingCargo_StateOrCargo, &takenProp) &&
                takenProp && CallBoolGetter(takenProp, 0, isTaken) && isTaken) {
                return nullptr;
            }
        }
        if (void* c = CallNamedPtr(bCargoModel, RR_S("get_Cargo").c_str())) {
            return c;
        }
        void* prop = nullptr;
        if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(bCargoModel) + offsets::field::BuildingCargo_StateOrCargo, &prop) && prop) {
            if (void* c = ReadReactiveCargoProp(prop)) return c;
            void* cand = nullptr;
            std::array<char, 80> testId{};
            if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(prop) + 0x18, &cand) &&
                cand && ReadEnumId(cand, testId) && testId[0]) {
                return cand;
            }
        }
        void* bDesc = nullptr;
        if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(bCargoModel) + offsets::field::BuildingCargo_Description, &bDesc) && bDesc) {
            if (void* c = SafeInvokeFuncGetter(bDesc, 0x30, RR_S("get_CargoDescription").c_str())) {
                return c;
            }
        }
        return nullptr;
    };

    // 1. Live dropped/world cargos (_cargos)
    void* cargoDict = nullptr;
    il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(worldEntities) + offsets::field::WorldEntities_Cargos, &cargoDict);
    ForEachDictIntObj(cargoDict, [&](int32_t, void* cargoModel) {
        if (out.size() >= kCollectPreSortCap) return;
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
    ForEachDictIntObj(buildingCargoDict, [&](int32_t bCargoId, void* bCargoModel) {
        if (out.size() >= kCollectPreSortCap) return;
        Vec3 pos{};
        bool gotPos = false;
        void* bDesc = nullptr;
        if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(bCargoModel) + offsets::field::BuildingCargo_Description, &bDesc) && bDesc) {
            if (il2cpp::SafeRead<Vec3>(bDesc, offsets::field::BuildingCargoDesc_Position, &pos) &&
                FiniteVec(pos) && (pos.x != 0.0f || pos.y != 0.0f || pos.z != 0.0f)) {
                gotPos = true;
            }
        }
        if (!gotPos) {
            gotPos = TryResolveInteractPos(interactDict, bCargoId, pos) && FiniteVec(pos);
        }
        if (!gotPos || DistMeters(pos, playerPos) > maxDist) return;

        if (void* cargoDesc = resolveBuildingCargoDesc(bCargoModel)) {
            pushCargoSnapshot(pos, cargoDesc, false);
        }
    }, 1024);

    // 3. Collection table reward cargos (_collections + RewardModel, plus standalone _collectionCargos)
    void* collectionsDict = nullptr;
    il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(worldEntities) + offsets::field::WorldEntities_Collections, &collectionsDict);
    ForEachDictIntObj(collectionsDict, [&](int32_t colId, void* colTable) {
        if (out.size() >= kCollectPreSortCap) return;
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
                cargoDesc = ReadReactiveCargoProp(prop);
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

    void* colCargosDict = nullptr;
    il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(worldEntities) + offsets::field::WorldEntities_CollectionCargos, &colCargosDict);
    ForEachDictIntObj(colCargosDict, [&](int32_t colCargoId, void* rewardModel) {
        if (out.size() >= kCollectPreSortCap) return;
        bool hasCargo = false;
        void* cargoDesc = nullptr;
        if (CallNamedBool(rewardModel, RR_S("get_HasCargo").c_str(), hasCargo)) {
            if (!hasCargo) return;
            cargoDesc = CallNamedPtr(rewardModel, RR_S("get_CargoDescription").c_str());
        } else {
            void* prop = nullptr;
            if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(rewardModel) + 0x10, &prop) && prop) {
                cargoDesc = ReadReactiveCargoProp(prop);
            }
        }
        if (!cargoDesc) return;
        Vec3 pos{};
        if (TryResolveInteractPos(interactDict, colCargoId, pos) && FiniteVec(pos)) {
            pushCargoSnapshot(pos, cargoDesc, false);
        }
    }, 512);

    // 3b. Placed cargos on shelving racks (_shelvings)
    void* shelvingsDict = nullptr;
    il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(worldEntities) + offsets::field::WorldEntities_Shelvings, &shelvingsDict);
    ForEachDictIntObj(shelvingsDict, [&](int32_t shelvingId, void* shelvingModel) {
        if (out.size() >= kCollectPreSortCap) return;
        Vec3 pos{};
        if (!TryResolveInteractPos(interactDict, shelvingId, pos) || !FiniteVec(pos)) return;
        if (DistMeters(pos, playerPos) > maxDist) return;
        void* cargoInv = nullptr;
        if (!il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(shelvingModel) + offsets::field::ShelvingModel_CargoInventory, &cargoInv) || !cargoInv) {
            return;
        }
        void* cargoSlots = nullptr;
        if (!il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(cargoInv) + 0x10, &cargoSlots) || !cargoSlots) {
            return;
        }
        ForEachCollectionPtr(cargoSlots, [&](void* cargoSlot) {
            if (out.size() >= kCollectPreSortCap) return;
            if (void* cargoDesc = ResolveCargoSlotDesc(cargoSlot)) {
                pushCargoSnapshot(pos, cargoDesc, false);
            }
        }, 32);
    }, 512);

    // 4a. Cargo production workbench output slots & active recipes
    void* prodSlotsDict = nullptr;
    void* wbBySlotDict = nullptr;
    il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(worldEntities) + offsets::field::WorldEntities_CargoProdResultSlots, &prodSlotsDict);
    il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(worldEntities) + offsets::field::WorldEntities_CargoProdWBByResultSlot, &wbBySlotDict);
    ForEachDictIntObj(prodSlotsDict, [&](int32_t slotId, void* slotModel) {
        if (out.size() >= kCollectPreSortCap) return;
        void* cargoProp = nullptr;
        if (!il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(slotModel) + offsets::field::CargoProdResultSlot_Cargo, &cargoProp) ||
            !cargoProp) {
            return;
        }
        void* cargoDesc = ReadReactiveCargoProp(cargoProp);
        if (!cargoDesc) return;

        Vec3 pos{};
        bool gotPos = TryResolveInteractPos(interactDict, slotId, pos) && FiniteVec(pos);
        if (!gotPos && wbBySlotDict) {
            if (void* wb = LookupDictIntObj(wbBySlotDict, slotId)) {
                void* locDesc = nullptr;
                if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(wb) + offsets::field::CargoProdWB_LocationDesc, &locDesc) && locDesc) {
                    gotPos = (il2cpp::SafeRead<Vec3>(locDesc, offsets::field::LocCargoProdWBDesc_LootSpawnPos, &pos) &&
                              FiniteVec(pos) && (pos.x != 0.0f || pos.y != 0.0f || pos.z != 0.0f)) ||
                             (il2cpp::SafeRead<Vec3>(locDesc, offsets::field::LocCargoProdWBDesc_Position, &pos) && FiniteVec(pos));
                }
            }
        }
        if (gotPos) pushCargoSnapshot(pos, cargoDesc, false);
    }, 512);

    void* prodWbDict = nullptr;
    il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(worldEntities) + offsets::field::WorldEntities_CargoProdWorkbenches, &prodWbDict);
    ForEachDictIntObj(prodWbDict, [&](int32_t wbId, void* wbModel) {
        if (out.size() >= kCollectPreSortCap) return;
        void* recipeModel = nullptr;
        if (!il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(wbModel) + offsets::field::CargoProdWB_Recipe, &recipeModel) || !recipeModel) {
            return;
        }
        void* recipeDesc = ReadReactiveCargoProp(recipeModel);
        if (!recipeDesc) return;
        int32_t countLeft = 0;
        void* cntModel = nullptr;
        if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(wbModel) + offsets::field::CargoProdWB_ResultCountLeft, &cntModel) && cntModel) {
            SafeReadPrimitiveInt(cntModel, countLeft);
        }
        if (countLeft <= 0) return;
        void* outCargoDesc = nullptr;
        const int64_t totalVal = EvaluateRecipeDescValue(recipeDesc, countLeft, outCargoDesc);
        if (!outCargoDesc) return;

        Vec3 pos{};
        bool gotPos = TryResolveInteractPos(interactDict, wbId, pos) && FiniteVec(pos);
        if (!gotPos) {
            void* locDesc = nullptr;
            if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(wbModel) + offsets::field::CargoProdWB_LocationDesc, &locDesc) && locDesc) {
                gotPos = (il2cpp::SafeRead<Vec3>(locDesc, offsets::field::LocCargoProdWBDesc_Position, &pos) && FiniteVec(pos)) ||
                         (il2cpp::SafeRead<Vec3>(locDesc, offsets::field::LocCargoProdWBDesc_LootSpawnPos, &pos) && FiniteVec(pos));
            }
        }
        if (gotPos) pushCargoSnapshot(pos, outCargoDesc, false, totalVal, countLeft);
    }, 512);

    // 4b. Grow room pots & cargo charge workbenches (_cargoChargeWorkbenches)
    void* chargeWbDict = nullptr;
    il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(worldEntities) + offsets::field::WorldEntities_CargoChargeWorkbenches, &chargeWbDict);
    ForEachDictIntObj(chargeWbDict, [&](int32_t wbId, void* wbModel) {
        if (out.size() >= kCollectPreSortCap) return;
        void* cargoInv = nullptr;
        if (!il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(wbModel) + offsets::field::CargoChargeWB_CargoInventory, &cargoInv) ||
            !cargoInv) {
            return;
        }
        Vec3 pos{};
        bool gotPos = TryResolveInteractPos(interactDict, wbId, pos) && FiniteVec(pos);
        if (!gotPos) {
            void* locDesc = nullptr;
            if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(wbModel) + offsets::field::CargoChargeWB_LocationDesc, &locDesc) && locDesc) {
                gotPos = (il2cpp::SafeRead<Vec3>(locDesc, offsets::field::LocCargoChargeWBDesc_Position, &pos) &&
                          FiniteVec(pos) && (pos.x != 0.0f || pos.y != 0.0f || pos.z != 0.0f)) ||
                         (il2cpp::SafeRead<Vec3>(locDesc, offsets::field::LocCargoChargeWBDesc_LootSpawnPos, &pos) && FiniteVec(pos));
            }
        }
        if (!gotPos || DistMeters(pos, playerPos) > maxDist) return;

        void* cargoSlots = nullptr;
        if (!il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(cargoInv) + 0x10, &cargoSlots) || !cargoSlots) return;
        ForEachCollectionPtr(cargoSlots, [&](void* cargoSlot) {
            if (out.size() >= kCollectPreSortCap) return;
            if (void* cargoDesc = ResolveCargoSlotDesc(cargoSlot)) {
                pushCargoSnapshot(pos, cargoDesc, false);
            }
        }, 16);
    }, 512);

    // 4c. Opening & exchange workbench cargo slots
    auto collectWbCargoSlots = [&](void* wbSlotsDict, bool hasInteractPosModel) {
        ForEachDictIntObj(wbSlotsDict, [&](int32_t slotId, void* slotModel) {
            if (out.size() >= kCollectPreSortCap) return;
            bool isEmpty = false;
            if (CallNamedBool(slotModel, RR_S("get_IsEmpty").c_str(), isEmpty) && isEmpty) return;
            void* cargoDesc = CallNamedPtr(slotModel, RR_S("get_CargoDescription").c_str());
            if (!cargoDesc) {
                void* slotData = nullptr;
                void* prop = nullptr;
                if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(slotModel) + offsets::field::CargoOpenSlot_Data, &slotData) && slotData &&
                    il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(slotData) + offsets::field::CargoSlotData_CargoProp, &prop) && prop) {
                    cargoDesc = ReadReactiveCargoProp(prop);
                }
            }
            if (!cargoDesc) return;

            Vec3 pos{};
            bool gotPos = false;
            if (hasInteractPosModel) {
                void* interactPosModel = nullptr;
                if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(slotModel) + offsets::field::CargoOpenSlot_InteractPos, &interactPosModel) &&
                    interactPosModel &&
                    il2cpp::SafeRead<Vec3>(interactPosModel, offsets::field::PositionModel_Vec3, &pos) &&
                    FiniteVec(pos) && (pos.x != 0.0f || pos.y != 0.0f || pos.z != 0.0f)) {
                    gotPos = true;
                }
            }
            if (!gotPos) {
                gotPos = TryResolveInteractPos(interactDict, slotId, pos) && FiniteVec(pos);
            }
            if (gotPos) pushCargoSnapshot(pos, cargoDesc, false);
        }, 512);
    };
    void* openWbSlotsDict = nullptr;
    void* exchWbSlotsDict = nullptr;
    il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(worldEntities) + offsets::field::WorldEntities_CargoOpenWBSlots, &openWbSlotsDict);
    il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(worldEntities) + offsets::field::WorldEntities_CargoExchangeWBSlots, &exchWbSlotsDict);
    collectWbCargoSlots(openWbSlotsDict, true);
    collectWbCargoSlots(exchWbSlotsDict, false);

    // 4d. Cargo pages in furniture/builder loot containers (_furnitureLoots / _buildingLoots)
    auto readCargoPagesInv = [&](void* cargoPagesObj, const Vec3& pos) {
        if (!cargoPagesObj || !ClassOf(cargoPagesObj)) return;
        void* invList = nullptr;
        if (!il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(cargoPagesObj) + offsets::field::CargoInvPages_Inventories, &invList) || !invList) {
            return;
        }
        ForEachCollectionPtr(invList, [&](void* cargoInv) {
            void* cargoSlots = nullptr;
            if (!il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(cargoInv) + 0x10, &cargoSlots) || !cargoSlots) return;
            ForEachCollectionPtr(cargoSlots, [&](void* slot) {
                if (void* cDesc = ResolveCargoSlotDesc(slot)) {
                    pushCargoSnapshot(pos, cDesc, false);
                }
            }, 32);
        }, 16);
    };

    void* furnLoots = nullptr;
    void* furnEntityInvs = nullptr;
    il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(worldEntities) + offsets::field::WorldEntities_FurnitureLoots, &furnLoots);
    il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(worldEntities) + offsets::field::WorldEntities_FurnitureLootEntityInventories, &furnEntityInvs);
    ForEachDictIntObj(furnLoots, [&](int32_t id, void* fLoot) {
        if (out.size() >= kCollectPreSortCap) return;
        Vec3 pos{};
        void* posModel = nullptr;
        bool gotPos = (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(fLoot) + offsets::field::FurnitureLoot_PositionModel, &posModel) &&
                       posModel && il2cpp::SafeRead<Vec3>(posModel, offsets::field::PositionModel_Vec3, &pos) && FiniteVec(pos)) ||
                      TryResolveInteractPos(interactDict, id + 1, pos) ||
                      TryResolveInteractPos(interactDict, id, pos);
        if (!gotPos) return;
        void* invEntity = LookupDictIntObj(furnEntityInvs, id + 1);
        if (!invEntity) invEntity = LookupDictIntObj(furnEntityInvs, id);
        if (invEntity) {
            void* cPages = nullptr;
            if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(invEntity) + offsets::field::FurnitureLootInv_CargoPages, &cPages) && cPages) {
                readCargoPagesInv(cPages, pos);
            }
        }
    }, 512);

    void* buildLoots = nullptr;
    void* plotLoots = nullptr;
    void* buildEntityInvs = nullptr;
    il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(worldEntities) + offsets::field::WorldEntities_BuildingLoots, &buildLoots);
    il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(worldEntities) + offsets::field::WorldEntities_PlotLoots, &plotLoots);
    il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(worldEntities) + offsets::field::WorldEntities_BuilderLootEntityInventories, &buildEntityInvs);
    auto collectBuilderLootCargos = [&](void* lootsDict) {
        ForEachDictIntObj(lootsDict, [&](int32_t id, void* bLoot) {
            if (out.size() >= kCollectPreSortCap) return;
            Vec3 pos{};
            void* posModel = nullptr;
            bool gotPos = (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(bLoot) + offsets::field::BuildingLoot_PositionModel, &posModel) &&
                           posModel && il2cpp::SafeRead<Vec3>(posModel, offsets::field::PositionModel_Vec3, &pos) && FiniteVec(pos)) ||
                          TryResolveInteractPos(interactDict, id, pos);
            if (!gotPos) return;
            int32_t invId = id + 1;
            void* bDesc = nullptr;
            void* eIds = nullptr;
            if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(bLoot) + offsets::field::BuildingLoot_Description, &bDesc) && bDesc &&
                il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(bDesc) + offsets::field::LocStorageDesc_EntityIds, &eIds) && eIds) {
                int32_t mid = -1, iid = -1;
                if (ReadStorageEntityIdsPair(eIds, mid, iid) && iid > 0) invId = iid;
            }
            void* invEntity = LookupDictIntObj(buildEntityInvs, invId);
            if (!invEntity) invEntity = LookupDictIntObj(buildEntityInvs, id + 1);
            if (!invEntity) invEntity = LookupDictIntObj(buildEntityInvs, id);
            if (invEntity) {
                void* cPages = nullptr;
                if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(invEntity) + offsets::field::BuilderLootInv_CargoPages, &cPages) && cPages) {
                    readCargoPagesInv(cPages, pos);
                }
            }
        }, 512);
    };
    collectBuilderLootCargos(buildLoots);
    collectBuilderLootCargos(plotLoots);

    // 4e. Vehicle loot drop cargos (_vehicleLoots + _vehicleLootInventories)
    void* vehLoots = nullptr;
    void* vehLootInvs = nullptr;
    il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(worldEntities) + offsets::field::WorldEntities_VehicleLoots, &vehLoots);
    il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(worldEntities) + offsets::field::WorldEntities_VehicleLootInventories, &vehLootInvs);
    ForEachDictIntObj(vehLoots, [&](int32_t id, void* vLoot) {
        if (out.size() >= kCollectPreSortCap) return;
        Vec3 pos{};
        void* posObj = nullptr;
        bool gotPos = (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(vLoot) + offsets::field::VehicleLoot_InteractPos, &posObj) &&
                       posObj && il2cpp::ReadTransformPos(posObj, pos) && FiniteVec(pos)) ||
                      (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(vLoot) + offsets::field::VehicleLoot_Transform, &posObj) &&
                       posObj && il2cpp::ReadTransformPos(posObj, pos) && FiniteVec(pos)) ||
                      TryResolveInteractPos(interactDict, id, pos);
        if (!gotPos) return;
        if (void* invEntity = LookupDictIntObj(vehLootInvs, id)) {
            void* cargoInvM = nullptr;
            if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(invEntity) + offsets::field::VehicleLootInv_CargoInventory, &cargoInvM) && cargoInvM) {
                void* cargoSlots = nullptr;
                if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(cargoInvM) + 0x10, &cargoSlots) && cargoSlots) {
                    ForEachCollectionPtr(cargoSlots, [&](void* slot) {
                        if (void* cDesc = ResolveCargoSlotDesc(slot)) {
                            pushCargoSnapshot(pos, cDesc, false);
                        }
                    }, 32);
                }
            }
        }
    }, 512);

    // 5. Unopened active event cargo spawn points (_locationEventCargoSpawnPoints)
    void* evtDict = nullptr;
    il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(worldEntities) + offsets::field::WorldEntities_LocationEventCargoSpawnPoints, &evtDict);
    ForEachDictIntObj(evtDict, [&](int32_t, void* spawnModel) {
        if (out.size() >= kCollectPreSortCap) return;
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
    if (out.size() > kMaxWorldCargos) out.resize(kMaxWorldCargos);
}

bool ResolvePlotVehicleSpawnAndDesc(void* plotVehicle, bool isHeli, bool& outHasVehicle, void*& outDesc) {
    outHasVehicle = false;
    outDesc = nullptr;
    if (!plotVehicle || !ClassOf(plotVehicle)) return false;

    void* vData = nullptr;
    if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(plotVehicle) + offsets::field::PlotVehicle_Data, &vData) &&
        vData && ClassOf(vData)) {
        void* spawnedData = nullptr;
        if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(vData) + offsets::field::PlotVehicleData_IsSpawned, &spawnedData) &&
            spawnedData) {
            bool spawned = false;
            if (SafeReadDataPrimBool(spawnedData, spawned)) {
                outHasVehicle = spawned;
                if (!spawned) return true;
            }
        }
        void* descData = nullptr;
        if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(vData) + offsets::field::PlotVehicleData_Description, &descData) &&
            descData) {
            SafeReadDataPrimPtr(descData, outDesc);
        }
    }

    if (!outDesc) {
        void* descModel = nullptr;
        if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(plotVehicle) + offsets::field::PlotVehicle_DescModel, &descModel) &&
            descModel) {
            outDesc = UnwrapDescModel(descModel);
        }
    }
    if (!outDesc && !isHeli) {
        void* cand = nullptr;
        std::array<char, 80> tmpId{};
        if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(plotVehicle) + 0x78, &cand) &&
            cand && ReadEnumId(cand, tmpId) && tmpId[0]) {
            outDesc = cand;
        }
    } else if (!outDesc && isHeli) {
        void* cand = nullptr;
        std::array<char, 80> tmpId{};
        if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(plotVehicle) + 0x48, &cand) &&
            cand && ReadEnumId(cand, tmpId) && tmpId[0]) {
            outDesc = cand;
        }
    }
    if (outDesc && !outHasVehicle) outHasVehicle = true;
    return outHasVehicle;
}

void AppendVehicleNameList(void* garageObj, bool isHeli, int& ioCount, char* namesBuf, size_t namesCap) {
    if (!garageObj) return;
    void* listObj = nullptr;
    if (!il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(garageObj) + 0x10, &listObj) || !listObj) return;
    ForEachCollectionPtr(listObj, [&](void* plotVehicle) {
        bool hasVehicle = false;
        void* desc = nullptr;
        if (!ResolvePlotVehicleSpawnAndDesc(plotVehicle, isHeli, hasVehicle, desc) || !hasVehicle) return;
        ++ioCount;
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

void* ResolveBuildingPlotDesc(void* buildingObj, void* plotModel, int kindHint) {
    if (kindHint == 0) {
        void* slotPrim = nullptr;
        void* bDesc = nullptr;
        if (plotModel && il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(plotModel) + offsets::field::PlotModel_MainBuildingSlot, &slotPrim) &&
            slotPrim && SafeReadPrimitivePtr(slotPrim, bDesc) && bDesc) {
            return bDesc;
        }
        void* initModel = nullptr;
        if (buildingObj && il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(buildingObj) + offsets::field::MainBuilding_InitializeModel, &initModel) &&
            initModel && il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(initModel) + offsets::field::InitializeMainBuilding_SlotModel, &slotPrim) &&
            slotPrim && SafeReadPrimitivePtr(slotPrim, bDesc) && bDesc) {
            return bDesc;
        }
    } else if (kindHint == 1) {
        void* slotPrim = nullptr;
        void* bDesc = nullptr;
        if (plotModel && il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(plotModel) + offsets::field::PlotModel_CompoundWallSlot, &slotPrim) &&
            slotPrim && SafeReadPrimitivePtr(slotPrim, bDesc) && bDesc) {
            return bDesc;
        }
        void* initModel = nullptr;
        if (buildingObj && il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(buildingObj) + offsets::field::CompoundWall_InitializeModel, &initModel) &&
            initModel && il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(initModel) + offsets::field::InitializeCompoundWall_SlotModel, &slotPrim) &&
            slotPrim && SafeReadPrimitivePtr(slotPrim, bDesc) && bDesc) {
            return bDesc;
        }
    } else {
        void* initModel = nullptr;
        void* wantKey = nullptr;
        void* outSlotsObj = nullptr;
        if (buildingObj && plotModel &&
            il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(buildingObj) + offsets::field::Outbuilding_InitializeModel, &initModel) &&
            initModel && il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(initModel) + offsets::field::InitializeOutbuilding_SlotDesc, &wantKey) &&
            wantKey && il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(plotModel) + offsets::field::PlotModel_OutbuildingSlots, &outSlotsObj) &&
            outSlotsObj) {
            void* matchedVal = nullptr;
            void* cur = outSlotsObj;
            for (int depth = 0; depth < 3 && cur && !matchedVal; ++depth) {
                char clsName[128]{};
                if (!SafeReadClassName(cur, clsName, sizeof(clsName))) break;
                if (std::strncmp(clsName, RR_S("Dictionary`2").c_str(), 12) == 0) {
                    ForEachDictPtrObj(cur, [&](void* k, void* v) {
                        if (!matchedVal && k == wantKey) matchedVal = v;
                    }, 64);
                    break;
                }
                void* next = nullptr;
                if (!il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(cur) + 0x10, &next) || next == cur) break;
                cur = next;
            }
            void* bDesc = nullptr;
            if (matchedVal && SafeReadPrimitivePtr(matchedVal, bDesc) && bDesc) {
                return bDesc;
            }
        }
    }
    return nullptr;
}

void* ResolveDefenseBlockDescFromAny(void* obj) {
    if (!obj || !ClassOf(obj)) return nullptr;
    if (SafeClassContains(obj, RR_S("DefenseBlockDescription").c_str()) &&
        !SafeClassContains(obj, RR_S("LocationDefenseBlock").c_str())) {
        return obj;
    }
    if (SafeClassContains(obj, RR_S("LocationDefenseBlockDescription").c_str())) {
        if (void* d = SafeInvokeFuncGetter(obj, 0x40, RR_S("get_Description").c_str())) {
            if (SafeClassContains(d, RR_S("DefenseBlockDescription").c_str())) return d;
        }
    }
    if (SafeClassContains(obj, RR_S("PlotDefenseBlock").c_str())) {
        if (void* settings = SafeInvokeFuncGetter(obj, 0x10, RR_S("get_DefenseSettings").c_str())) {
            if (SafeClassContains(settings, RR_S("DefenseBlockDescription").c_str()) &&
                !SafeClassContains(settings, RR_S("LocationDefenseBlock").c_str())) {
                return settings;
            }
            if (void* d = SafeInvokeFuncGetter(settings, 0x28, RR_S("get_DefenseBlock").c_str())) {
                if (SafeClassContains(d, RR_S("DefenseBlockDescription").c_str())) return d;
            }
        }
    }
    return nullptr;
}

void EvaluateBuildingDefense(void* defensePublicModel, void* buildingObj, void* resolvedBuildingDesc, int kindHint,
                             void* plotModel, void* worldEntities, int& outDef, bool& outEstimated) {
    outDef = 0;
    outEstimated = true;
    if (!defensePublicModel || !ClassOf(defensePublicModel)) return;

    void* defBlockDesc = nullptr;
    void* descModel = nullptr;
    if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(defensePublicModel) + offsets::field::DefenseBlockPublic_DescModel, &descModel) &&
        descModel) {
        if (void* rawDesc = UnwrapDescModel(descModel)) {
            defBlockDesc = ResolveDefenseBlockDescFromAny(rawDesc);
        }
    }
    if (!defBlockDesc && resolvedBuildingDesc && ClassOf(resolvedBuildingDesc)) {
        const uint32_t fieldOff = (kindHint == 1)
            ? offsets::field::CompoundWallDesc_DefenseBlock
            : (kindHint == 2 ? offsets::field::OutbuildingDesc_DefenseBlock : offsets::field::MainBuildingDesc_DefenseBlock);
        void* plotDefDesc = nullptr;
        if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(resolvedBuildingDesc) + fieldOff, &plotDefDesc) && plotDefDesc) {
            defBlockDesc = ResolveDefenseBlockDescFromAny(plotDefDesc);
        }
    }
    if (!defBlockDesc && buildingObj && ClassOf(buildingObj)) {
        void* bDescModel = nullptr;
        if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(buildingObj) + 0x10, &bDescModel) && bDescModel) {
            if (void* locDesc = UnwrapDescModel(bDescModel)) {
                const uint32_t locOff = (kindHint == 1)
                    ? offsets::field::LocCompoundWallDesc_DefenseBlock
                    : (kindHint == 2 ? offsets::field::LocOutbuildingDesc_DefenseBlock : offsets::field::LocMainBuildingDesc_DefenseBlock);
                void* locDefDesc = nullptr;
                if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(locDesc) + locOff, &locDefDesc) && locDefDesc) {
                    defBlockDesc = ResolveDefenseBlockDescFromAny(locDefDesc);
                }
            }
        }
    }

    if (defBlockDesc && SafeClassContains(defBlockDesc, RR_S("DefenseBlockDescription").c_str()) &&
        !SafeClassContains(defBlockDesc, RR_S("LocationDefenseBlock").c_str())) {
        int32_t basePts = 0;
        if (il2cpp::SafeRead<int32_t>(defBlockDesc, offsets::field::DefenseBlockDesc_BasePoints, &basePts) &&
            basePts >= 0 && basePts <= 10000) {
            outDef = basePts;
        }
    }

    // If DefenseBlockPrivateModel is replicated for this defense block (owned plot or after reveal),
    // compute exact defense safely without throwing inside PlotDescription lookups.
    void* privDict = nullptr;
    il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(worldEntities) + offsets::field::WorldEntities_DefenseBlockPrivateModels, &privDict);
    if (privDict) {
        void* pubDict = nullptr;
        il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(worldEntities) + offsets::field::WorldEntities_DefenseBlockPublicModels, &pubDict);
        int32_t pubId = -1;
        ForEachDictIntObj(pubDict, [&](int32_t k, void* v) {
            if (v == defensePublicModel) pubId = k;
        }, 512);
        if (pubId >= 0) {
            void* privModel = LookupDictIntObj(privDict, pubId + 1);
            if (!privModel || !SafeClassContains(privModel, RR_S("DefenseBlockPrivateModel").c_str())) {
                privModel = LookupDictIntObj(privDict, pubId - 1);
            }
            if (!privModel || !SafeClassContains(privModel, RR_S("DefenseBlockPrivateModel").c_str())) {
                privModel = LookupDictIntObj(privDict, pubId);
            }
            if (privModel && SafeClassContains(privModel, RR_S("DefenseBlockPrivateModel").c_str())) {
                int32_t privBase = 0;
                int32_t moduleDef = 0;
                il2cpp::SafeRead<int32_t>(privModel, offsets::field::DefenseBlockPrivate_BasePoints, &privBase);
                void* defPtsModel = nullptr;
                if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(privModel) + offsets::field::DefenseBlockPrivate_DefensePoints, &defPtsModel) &&
                    defPtsModel) {
                    SafeReadPrimitiveInt(defPtsModel, moduleDef);
                }
                if (privBase >= 0 && moduleDef >= 0) {
                    outDef = privBase + moduleDef;
                    outEstimated = false;
                }

                // Invoke native CalculatePlotDefensePoints only when every object dereferenced by 0x314C130 is verified.
                void* plotDesc = nullptr;
                void* col100 = nullptr;
                void* col108 = nullptr;
                void* bDescModel = nullptr;
                if (g_rt.calcPlotDef && buildingObj && ClassOf(buildingObj) &&
                    il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(buildingObj) + 0x10, &bDescModel) && ClassOf(bDescModel) &&
                    plotModel && ClassOf(plotModel) &&
                    il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(plotModel) + offsets::field::PlotModel_PlotDescription, &plotDesc) &&
                    ClassOf(plotDesc) &&
                    il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(plotDesc) + 0x100, &col100) && ClassOf(col100) &&
                    il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(plotDesc) + 0x108, &col108) && ClassOf(col108) &&
                    defPtsModel && ClassOf(defPtsModel)) {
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
}

int64_t EvaluateCollectionTableModel(void* colTableModel) {
    if (!colTableModel || !SafeClassContains(colTableModel, RR_S("CollectionTableModel").c_str())) return 0;

    void* slotModels = nullptr;
    if (!il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(colTableModel) + offsets::field::CollectionTable_SlotModels, &slotModels) ||
        !slotModels) {
        return 0;
    }

    int64_t totalVal = 0;
    ForEachCollectionPtr(slotModels, [&](void* slotModel) {
        if (!slotModel || !ClassOf(slotModel)) return;
        void* slotData = nullptr;
        if (!il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(slotModel) + offsets::field::CollectionTableSlot_Data, &slotData) ||
            !slotData || !ClassOf(slotData)) {
            return;
        }
        void* itemsMap = nullptr;
        if (!il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(slotData) + offsets::field::CollectionTableSlotData_Items, &itemsMap) ||
            !itemsMap || !ClassOf(itemsMap)) {
            return;
        }
        void* itemsDict = nullptr;
        int32_t itemCount = 0;
        if (!il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(itemsMap) + 0x18, &itemsDict) || !itemsDict ||
            !il2cpp::SafeRead<int32_t>(itemsDict, offsets::field::Dict_Count, &itemCount) || itemCount <= 0) {
            return;
        }

        // CollectionTableSlotData.<CollectionSlot> (+0x20) -> <Description> (+0x20) -> _value (+0x18)
        void* slotCol = nullptr;
        void* descPrim = nullptr;
        void* colDesc = nullptr;
        if (!il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(slotData) + 0x20, &slotCol) || !slotCol || !ClassOf(slotCol) ||
            !il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(slotCol) + 0x20, &descPrim) || !descPrim ||
            !SafeReadDataPrimPtr(descPrim, colDesc) || !SafeClassContains(colDesc, RR_S("CollectionDescription").c_str())) {
            return;
        }
        void* lazyCol = nullptr;
        if (!il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(colDesc) + 0x20, &lazyCol) || !lazyCol || !ClassOf(lazyCol)) {
            return;
        }

        using GetItemListFn = void* (*)(void*, const void*);
        void* itemList = nullptr;
        if (auto getItemList = reinterpret_cast<GetItemListFn>(ResolveFn(g_rt.colDescGetItemList, 0))) {
            il2cpp::RunGuarded([&]() { itemList = getItemList(colDesc, g_rt.colDescGetItemList); });
        }
        if (!itemList) itemList = CallNamedPtr(colDesc, RR_S("get_ItemList").c_str());
        if (!itemList) return;

        char listCls[128]{};
        if (!SafeReadClassName(itemList, listCls, sizeof(listCls))) return;
        void* arrObj = nullptr;
        uint32_t arrLen = 0;
        if (std::strchr(listCls, '[')) {
            arrObj = itemList;
            if (!il2cpp::SafeRead<uint32_t>(arrObj, offsets::field::Array_Length, &arrLen)) return;
        } else if (std::strncmp(listCls, RR_S("List`1").c_str(), 6) == 0) {
            int32_t sz = 0;
            if (!il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(itemList) + 0x10, &arrObj) || !arrObj ||
                !il2cpp::SafeRead<int32_t>(itemList, 0x18, &sz) || sz <= 0) {
                return;
            }
            arrLen = static_cast<uint32_t>(sz);
        } else {
            return;
        }
        if (arrLen == 0 || arrLen > 128u) return;

        ForEachDictIntObj(itemsDict, [&](int32_t itemIdx, void* primCount) {
            if (itemIdx < 0 || static_cast<uint32_t>(itemIdx) >= arrLen) return;
            int32_t cnt = 0;
            if (!SafeReadDataPrimInt(primCount, cnt) || cnt <= 0 || cnt > 10000) return;

            // Unboxed CollectionRequiredItem element stride = 0x18 bytes; ItemDescriptionFunc is at +0x08.
            const uint8_t* elemAddr = reinterpret_cast<const uint8_t*>(arrObj) +
                offsets::field::Array_Data + static_cast<size_t>(itemIdx) * 0x18u;
            void* funcObj = nullptr;
            void* methodPtr = nullptr;
            if (!il2cpp::SafeReadPtr(elemAddr + 0x08, &funcObj) || !funcObj || !ClassOf(funcObj) ||
                !il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(funcObj) + 0x18, &methodPtr) || !methodPtr) {
                return;
            }
            void* itemDesc = CallNamedPtr(funcObj, RR_S("Invoke").c_str());
            if (!CanPriceInventoryItemDesc(itemDesc)) return;

            using InvItemValFn = int32_t (*)(void*, int32_t, int32_t, int32_t, const void*);
            if (auto fn = reinterpret_cast<InvItemValFn>(ResolveFn(g_rt.realmGetInvItemAssetsVal, offsets::rva::RealmAssetsValue_GetInvItemAssetsValue))) {
                int32_t unitPrice = 0;
                if (il2cpp::RunGuarded([&]() { unitPrice = fn(itemDesc, 1, 0, 0, g_rt.realmGetInvItemAssetsVal); }) &&
                    unitPrice > 0) {
                    totalVal += static_cast<int64_t>(unitPrice) * static_cast<int64_t>(cnt);
                }
            }
        }, 64);
    }, 32);
    return totalVal;
}

void AccumulateShelvingsAndStorages(void* worldEntities, void* storagesObj, void* storageSlotsObj,
                                    void* plotContainersObj, void* shelvingsObj, void* shelvingSlotsObj,
                                    void* carGarageObj, void* heliGarageObj,
                                    void* buildingObj, bool isOutbuilding,
                                    std::vector<void*>& seenInvs, BaseBuildingRow& row, BaseSnapshot& base) {
    (void)buildingObj;
    (void)isOutbuilding;
    void* storageInvs = nullptr;
    void* containerInvs = nullptr;
    void* trunkInvs = nullptr;
    void* plotCars = nullptr;
    void* plotHelis = nullptr;
    void* plotTrunks = nullptr;
    void* storagesMaster = nullptr;
    void* containersMaster = nullptr;
    void* shelvingsMaster = nullptr;
    void* storageByInv = nullptr;
    void* containerByInv = nullptr;
    il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(worldEntities) + offsets::field::WorldEntities_StorageInventories, &storageInvs);
    il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(worldEntities) + offsets::field::WorldEntities_PlotContainerInventories, &containerInvs);
    il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(worldEntities) + offsets::field::WorldEntities_VehicleTrunkInventories, &trunkInvs);
    il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(worldEntities) + offsets::field::WorldEntities_PlotCars, &plotCars);
    il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(worldEntities) + offsets::field::WorldEntities_PlotHelicopters, &plotHelis);
    il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(worldEntities) + offsets::field::WorldEntities_PlotVehicleTrunks, &plotTrunks);
    il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(worldEntities) + offsets::field::WorldEntities_Storages, &storagesMaster);
    il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(worldEntities) + offsets::field::WorldEntities_PlotContainers, &containersMaster);
    il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(worldEntities) + offsets::field::WorldEntities_Shelvings, &shelvingsMaster);
    il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(worldEntities) + offsets::field::WorldEntities_StorageByInventory, &storageByInv);
    il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(worldEntities) + offsets::field::WorldEntities_PlotContainerByInventory, &containerByInv);

    auto markSeenInv = [&](void* ptr) -> bool {
        if (!ptr) return false;
        if (std::find(seenInvs.begin(), seenInvs.end(), ptr) != seenInvs.end()) return false;
        seenInvs.push_back(ptr);
        return true;
    };

    // 1. Storage boxes & plot containers: verify built status (StorageSlots / world registry),
    //    BreachStateEntityModel.get_IsActive(), and IsEmpty before marking awaiting contents.
    auto isStorageBreached = [](void* boxModel) -> bool {
        void* breachModel = nullptr;
        void* breachData = nullptr;
        if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(boxModel) + offsets::field::StorageBox_BreachState, &breachModel) &&
            breachModel && ClassOf(breachModel) &&
            il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(breachModel) + offsets::field::BreachState_Data, &breachData) &&
            breachData && ClassOf(breachData)) {
            bool active = false;
            if (CallNamedBool(breachModel, RR_S("get_IsActive").c_str(), active)) {
                return active;
            }
        }
        return false;
    };

    auto countBuiltSlots = [](void* slotsDict) -> int {
        if (!slotsDict) return 0;
        int built = 0;
        ForEachCollectionPtr(slotsDict, [&](void* slotModel) {
            void* desc = CallPtrGetter(slotModel, 0);
            if (!desc) SafeReadPrimitivePtr(slotModel, desc);
            if (desc && ClassOf(desc)) ++built;
        }, 64);
        return built;
    };

    const int builtStorageFromSlots = countBuiltSlots(storageSlotsObj);
    const int builtShelvingFromSlots = countBuiltSlots(shelvingSlotsObj);

    auto processContainerDict = [&](void* col, void* invDict, void* masterDict, void* byInvDict, bool countAsStorage) {
        ForEachCollectionPtr(col, [&](void* boxModel) {
            if (!boxModel || !ClassOf(boxModel)) return;
            int32_t modelId = -1;
            int32_t invId = -1;
            ResolveContainerIds(boxModel, !countAsStorage, masterDict, byInvDict, modelId, invId);

            // Verify this container actually exists in the world / building rather than being an unbuilt ctor slot.
            bool activeInBuilding = false;
            if (countAsStorage) {
                activeInBuilding = (modelId >= 0 || invId >= 0);
                if (!activeInBuilding) {
                    void* dm = nullptr;
                    if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(boxModel) + offsets::field::StorageBox_DescriptionModel, &dm) && dm) {
                        activeInBuilding = (UnwrapDescModel(dm) != nullptr);
                    }
                }
            } else {
                // PlotContainerModel..ctor always sets Description (+0x10); verify world registration or replicated inventory.
                int32_t tmpId = -1;
                activeInBuilding = FindKeyByValueDictIntObj(masterDict, boxModel, tmpId) ||
                                   FindKeyByValueDictIntObj(byInvDict, boxModel, tmpId) ||
                                   (invId > 0 && LookupDictIntObj(invDict, invId) != nullptr) ||
                                   (modelId > 0 && LookupDictIntObj(invDict, modelId + 1) != nullptr);
            }
            if (!activeInBuilding) return;

            if (countAsStorage) {
                ++row.totalStorage;
            }

            void* invEntity = (invId > 0) ? LookupDictIntObj(invDict, invId) : nullptr;
            if (!invEntity && modelId > 0) invEntity = LookupDictIntObj(invDict, modelId + 1);
            if (!invEntity && modelId > 0) invEntity = LookupDictIntObj(invDict, modelId);
            const bool breached = countAsStorage && isStorageBreached(boxModel);
            if (breached) {
                ++row.breachedStorage;
            }
            if (invEntity) {
                void* invModel = nullptr;
                il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(invEntity) + 0x18, &invModel);
                int64_t totalVal = 0;
                int32_t cnt = 0;
                std::array<char, 80> bestId{};
                int64_t bestVal = -1;
                if (invModel && SafeClassContains(invModel, RR_S("InventoryModel").c_str()) && markSeenInv(invModel)) {
                    SummarizeInventory(invModel, totalVal, cnt, bestId, bestVal);
                    base.itemsValue += totalVal;
                }
                ++base.stockedX;
                ++base.stockedY;
            } else {
                // Check IsEmpty (+0x38 on StorageBoxModel, +0x40 on PlotContainerModel):
                // confirmed-empty boxes are not waiting on contents.
                bool knownEmpty = false;
                void* emptyProp = nullptr;
                const uint32_t emptyOff = countAsStorage ? 0x38u : 0x40u;
                if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(boxModel) + emptyOff, &emptyProp) && emptyProp) {
                    bool tmpEmpty = false;
                    if (SafeReadPrimitiveBool(emptyProp, tmpEmpty) || CallBoolGetter(emptyProp, 0, tmpEmpty)) {
                        knownEmpty = tmpEmpty;
                    }
                }
                if (knownEmpty) {
                    ++base.stockedX;
                    ++base.stockedY;
                } else {
                    ++base.awaitingInventories;
                    ++base.stockedY;
                }
            }
        }, 128);
    };

    processContainerDict(storagesObj, storageInvs, storagesMaster, storageByInv, true);
    processContainerDict(plotContainersObj, containerInvs, containersMaster, containerByInv, false);

    // 2. Cargo shelving racks (filter out unbuilt pre-allocated shelving placeholders)
    int liveRackCount = 0;
    ForEachCollectionPtr(shelvingsObj, [&](void* shelving) {
        if (!shelving || !ClassOf(shelving)) return;
        bool activeShelving = false;
        ForEachDictIntObj(shelvingsMaster, [&](int32_t, void* v) {
            if (v == shelving) activeShelving = true;
        }, 512);
        if (!activeShelving) {
            void* dm = nullptr;
            if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(shelving) + offsets::field::ShelvingModel_DescriptionModel, &dm) && dm) {
                activeShelving = (UnwrapDescModel(dm) != nullptr);
            }
        }
        if (!activeShelving) return;

        ++liveRackCount;
        void* cargoInv = nullptr;
        il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(shelving) + offsets::field::ShelvingModel_CargoInventory, &cargoInv);
        if (!cargoInv) {
            ++base.awaitingInventories;
            return;
        }
        markSeenInv(cargoInv);
        void* cargoSlots = nullptr;
        il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(cargoInv) + 0x10, &cargoSlots);
        int slotCap = 0;
        ForEachCollectionPtr(cargoSlots, [&](void* cargoSlot) {
            ++slotCap;
            if (void* cDesc = ResolveCargoSlotDesc(cargoSlot)) {
                ++row.filledRacks;
                base.cargoValue += EvaluateCargoDescValue(cDesc);
            }
        }, 64);
        row.totalRacks += (slotCap > 0) ? slotCap : 6;
    }, 64);

    // If Storages/Shelvings lacked initialized models (e.g. unstreamed), use actually built slot models
    // rather than inflating empty buildings with unbuilt Location*Description template points.
    if (row.totalStorage == 0 && builtStorageFromSlots > 0) {
        row.totalStorage = builtStorageFromSlots;
    }
    if (liveRackCount == 0 && builtShelvingFromSlots > 0) {
        row.totalRacks += builtShelvingFromSlots * 6;
    }

    // 3. Vehicles & trunks (PlotVehicleTrunkModel uses +0x20/+0x38; VehicleLootEntityInventoryModel uses +0x18/+0x28!)
    AppendVehicleNameList(carGarageObj, false, row.vehicleCount, row.vehicleNames.data(), row.vehicleNames.size());
    AppendVehicleNameList(heliGarageObj, true, row.vehicleCount, row.vehicleNames.data(), row.vehicleNames.size());

    auto inspectVehicleGarageTrunks = [&](void* garageObj, bool isHeli) {
        if (!garageObj) return;
        void* listObj = nullptr;
        if (!il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(garageObj) + 0x10, &listObj) || !listObj) return;
        ForEachCollectionPtr(listObj, [&](void* veh) {
            bool hasVeh = false;
            void* vehDesc = nullptr;
            if (!ResolvePlotVehicleSpawnAndDesc(veh, isHeli, hasVeh, vehDesc) || !hasVeh) return;

            int32_t vehId = -1;
            void* dict = isHeli ? plotHelis : plotCars;
            ForEachDictIntObj(dict, [&](int32_t k, void* v) {
                if (v == veh) vehId = k;
            }, 256);
            if (vehId < 0) return;

            void* trunkModel = LookupDictIntObj(plotTrunks, vehId + 1);
            if (!trunkModel) trunkModel = LookupDictIntObj(plotTrunks, vehId);
            void* trunkInv = LookupDictIntObj(trunkInvs, vehId + 1);
            if (!trunkInv) trunkInv = LookupDictIntObj(trunkInvs, vehId);
            if (trunkModel || trunkInv) {
                void* invM = nullptr;
                if (trunkModel && ClassOf(trunkModel)) {
                    il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(trunkModel) + offsets::field::PlotVehicleTrunk_Inventory, &invM);
                }
                if ((!invM || !SafeClassContains(invM, RR_S("InventoryModel").c_str())) && trunkInv && ClassOf(trunkInv)) {
                    invM = nullptr;
                    il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(trunkInv) + offsets::field::VehicleLootInv_Inventory, &invM);
                }
                if (invM && SafeClassContains(invM, RR_S("InventoryModel").c_str()) && markSeenInv(invM)) {
                    int64_t val = 0; int32_t cnt = 0; std::array<char, 80> best{}; int64_t bv = -1;
                    SummarizeInventory(invM, val, cnt, best, bv);
                    base.itemsValue += val;
                }

                void* cargoInvM = nullptr;
                if (trunkModel && ClassOf(trunkModel)) {
                    il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(trunkModel) + offsets::field::PlotVehicleTrunk_CargoInventory, &cargoInvM);
                }
                if (!cargoInvM && trunkInv && ClassOf(trunkInv)) {
                    il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(trunkInv) + offsets::field::VehicleLootInv_CargoInventory, &cargoInvM);
                }
                if (cargoInvM && ClassOf(cargoInvM) && markSeenInv(cargoInvM)) {
                    void* cargoSlots = nullptr;
                    il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(cargoInvM) + 0x10, &cargoSlots);
                    ForEachCollectionPtr(cargoSlots, [&](void* cargoSlot) {
                        if (void* cDesc = ResolveCargoSlotDesc(cargoSlot)) {
                            base.cargoValue += EvaluateCargoDescValue(cDesc);
                        }
                    }, 32);
                }
            } else {
                bool hasTrunk = true;
                if (!vehDesc || !ClassOf(vehDesc) || !CallNamedBool(vehDesc, RR_S("get_HasTrunk").c_str(), hasTrunk) || hasTrunk) {
                    ++base.awaitingInventories;
                }
            }
        }, 16);
    };
    inspectVehicleGarageTrunks(carGarageObj, false);
    inspectVehicleGarageTrunks(heliGarageObj, true);
}

struct PlotAabb {
    Vec3 min{};
    Vec3 max{};
    bool valid = false;
};

bool PointInPlotAabb(const PlotAabb& box, const Vec3& pt, float padXZ = 1.5f) {
    if (!box.valid || !FiniteVec(box.min) || !FiniteVec(box.max) || !FiniteVec(pt)) return false;
    return pt.x >= box.min.x - padXZ && pt.x <= box.max.x + padXZ &&
           pt.y >= box.min.y - 4.0f && pt.y <= box.max.y + 8.0f &&
           pt.z >= box.min.z - padXZ && pt.z <= box.max.z + padXZ;
}

void AccumulateSingleOpenWb(void* wb, void* openSlotsMaster, void* openSlotByInv, void* openSlotInvs,
                            std::vector<void*>& seenWbs, std::vector<void*>& seenInvs, BaseSnapshot& base) {
    if (!wb || !ClassOf(wb)) return;
    if (std::find(seenWbs.begin(), seenWbs.end(), wb) != seenWbs.end()) return;
    seenWbs.push_back(wb);
    void* slotsCol = nullptr;
    if (!il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(wb) + offsets::field::CargoOpenWB_Slots, &slotsCol) || !slotsCol) return;
    ForEachCollectionPtr(slotsCol, [&](void* slotModel) {
        bool isEmpty = false;
        if (!CallNamedBool(slotModel, RR_S("get_IsEmpty").c_str(), isEmpty) || !isEmpty) {
            void* cargoDesc = CallNamedPtr(slotModel, RR_S("get_CargoDescription").c_str());
            if (!cargoDesc) {
                void* slotData = nullptr;
                void* prop = nullptr;
                if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(slotModel) + offsets::field::CargoOpenSlot_Data, &slotData) && slotData &&
                    il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(slotData) + offsets::field::CargoSlotData_CargoProp, &prop) && prop) {
                    cargoDesc = ReadReactiveCargoProp(prop);
                }
            }
            if (cargoDesc) base.cargoValue += EvaluateCargoDescValue(cargoDesc);
        }
        if (openSlotInvs && (openSlotByInv || openSlotsMaster)) {
            int32_t slotInvId = -1;
            int32_t slotId = -1;
            FindKeyByValueDictIntObj(openSlotByInv, slotModel, slotInvId);
            if (slotInvId < 0 && FindKeyByValueDictIntObj(openSlotsMaster, slotModel, slotId) && slotId > 0) {
                slotInvId = slotId + 1;
            }
            void* slotInvEntity = (slotInvId > 0) ? LookupDictIntObj(openSlotInvs, slotInvId) : nullptr;
            if (!slotInvEntity && slotId > 0) slotInvEntity = LookupDictIntObj(openSlotInvs, slotId);
            if (slotInvEntity) {
                void* invModel = nullptr;
                if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(slotInvEntity) + offsets::field::CargoOpenSlotInv_Inventory, &invModel) &&
                    invModel && std::find(seenInvs.begin(), seenInvs.end(), invModel) == seenInvs.end()) {
                    seenInvs.push_back(invModel);
                    int64_t val = 0; int32_t cnt = 0; std::array<char, 80> best{}; int64_t bv = -1;
                    SummarizeInventory(invModel, val, cnt, best, bv);
                    base.itemsValue += val;
                }
            }
        }
    }, 16);
}

void AccumulateSingleExchangeWb(void* wb, std::vector<void*>& seenWbs, BaseSnapshot& base) {
    if (!wb || !ClassOf(wb)) return;
    if (std::find(seenWbs.begin(), seenWbs.end(), wb) != seenWbs.end()) return;
    seenWbs.push_back(wb);
    void* slotsCol = nullptr;
    if (!il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(wb) + offsets::field::CargoExchangeWB_Slots, &slotsCol) || !slotsCol) return;
    ForEachCollectionPtr(slotsCol, [&](void* slotModel) {
        bool isEmpty = false;
        if (CallNamedBool(slotModel, RR_S("get_IsEmpty").c_str(), isEmpty) && isEmpty) return;
        void* cargoDesc = CallNamedPtr(slotModel, RR_S("get_CargoDescription").c_str());
        if (!cargoDesc) {
            void* slotData = nullptr;
            void* prop = nullptr;
            if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(slotModel) + offsets::field::CargoExchangeSlot_Data, &slotData) && slotData &&
                il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(slotData) + offsets::field::CargoExchangeSlotData_Cargo, &prop) && prop) {
                cargoDesc = ReadReactiveCargoProp(prop);
            }
        }
        if (cargoDesc) base.cargoValue += EvaluateCargoDescValue(cargoDesc);
    }, 16);
}

void AccumulateSingleProdWb(void* wb, std::vector<void*>& seenWbs, BaseSnapshot& base) {
    if (!wb || !ClassOf(wb)) return;
    if (std::find(seenWbs.begin(), seenWbs.end(), wb) != seenWbs.end()) return;
    seenWbs.push_back(wb);
    void* resSlots = nullptr;
    if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(wb) + offsets::field::CargoProdWB_ResultSlots, &resSlots) && resSlots) {
        ForEachCollectionPtr(resSlots, [&](void* slotModel) {
            void* cargoProp = nullptr;
            if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(slotModel) + offsets::field::CargoProdResultSlot_Cargo, &cargoProp) &&
                cargoProp) {
                if (void* cDesc = ReadReactiveCargoProp(cargoProp)) {
                    base.cargoValue += EvaluateCargoDescValue(cDesc);
                }
            }
        }, 16);
    }
    void* recipeModel = nullptr;
    if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(wb) + offsets::field::CargoProdWB_Recipe, &recipeModel) && recipeModel) {
        if (void* recipeDesc = ReadReactiveCargoProp(recipeModel)) {
            int32_t countLeft = 0;
            void* cntModel = nullptr;
            if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(wb) + offsets::field::CargoProdWB_ResultCountLeft, &cntModel) && cntModel) {
                SafeReadPrimitiveInt(cntModel, countLeft);
            }
            if (countLeft > 0) {
                void* outDesc = nullptr;
                base.cargoValue += EvaluateRecipeDescValue(recipeDesc, countLeft, outDesc);
            }
        }
    }
}

void AccumulateSingleChargeWb(void* wb, std::vector<void*>& seenWbs, BaseSnapshot& base) {
    if (!wb || !ClassOf(wb)) return;
    if (std::find(seenWbs.begin(), seenWbs.end(), wb) != seenWbs.end()) return;
    seenWbs.push_back(wb);
    void* cargoInv = nullptr;
    if (!il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(wb) + offsets::field::CargoChargeWB_CargoInventory, &cargoInv) ||
        !cargoInv) {
        return;
    }
    void* cargoSlots = nullptr;
    if (!il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(cargoInv) + 0x10, &cargoSlots) || !cargoSlots) return;
    ForEachCollectionPtr(cargoSlots, [&](void* cargoSlot) {
        if (void* cDesc = ResolveCargoSlotDesc(cargoSlot)) {
            base.cargoValue += EvaluateCargoDescValue(cDesc);
        }
    }, 16);
}

void AccumulateBuildingWorkbenches(void* worldEntities, void* buildingObj, bool isOutbuilding,
                                  std::vector<void*>& seenWbs, std::vector<void*>& seenInvs, BaseSnapshot& base) {
    if (!worldEntities || !buildingObj || !ClassOf(buildingObj)) return;

    auto forEachWbModels = [&](void* wbGroup, auto&& fn) {
        if (!wbGroup || !ClassOf(wbGroup)) return;
        void* col = nullptr;
        if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(wbGroup) + 0x18, &col) && col && ClassOf(col)) {
            ForEachCollectionPtr(col, fn, 32);
            return;
        }
        if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(wbGroup) + 0x10, &col) && col && ClassOf(col)) {
            ForEachCollectionPtr(col, fn, 32);
        }
    };

    void* openWbGroup = nullptr;
    void* exchWbGroup = nullptr;
    il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(buildingObj) +
        (isOutbuilding ? offsets::field::Outbuilding_CargoOpenWB : offsets::field::MainBuilding_CargoOpenWB), &openWbGroup);
    il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(buildingObj) +
        (isOutbuilding ? offsets::field::Outbuilding_CargoExchangeWB : offsets::field::MainBuilding_CargoExchangeWB), &exchWbGroup);

    void* openSlotsMaster = nullptr;
    void* openSlotByInv = nullptr;
    void* openSlotInvs = nullptr;
    il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(worldEntities) + offsets::field::WorldEntities_CargoOpenWBSlots, &openSlotsMaster);
    il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(worldEntities) + offsets::field::WorldEntities_CargoOpenWBSlotByInv, &openSlotByInv);
    il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(worldEntities) + offsets::field::WorldEntities_CargoOpenWBSlotInventories, &openSlotInvs);

    forEachWbModels(openWbGroup, [&](void* wb) {
        AccumulateSingleOpenWb(wb, openSlotsMaster, openSlotByInv, openSlotInvs, seenWbs, seenInvs, base);
    });
    forEachWbModels(exchWbGroup, [&](void* wb) {
        AccumulateSingleExchangeWb(wb, seenWbs, base);
    });

    if (!isOutbuilding) return;

    void* prodWbGroup = nullptr;
    void* chargeWbGroup = nullptr;
    il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(buildingObj) + offsets::field::Outbuilding_CargoProdWB, &prodWbGroup);
    il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(buildingObj) + offsets::field::Outbuilding_CargoChargeWB, &chargeWbGroup);

    forEachWbModels(prodWbGroup, [&](void* wb) {
        AccumulateSingleProdWb(wb, seenWbs, base);
    });
    forEachWbModels(chargeWbGroup, [&](void* wb) {
        AccumulateSingleChargeWb(wb, seenWbs, base);
    });
}

void ReadBuildingName(void* buildingModel, void* resolvedDesc, int kindHint, std::array<char, 64>& outName) {
    outName = {};
    void* desc = resolvedDesc;
    std::array<char, 80> id{};
    if (!desc || !ReadEnumId(desc, id) || !id[0]) {
        id = {};
        void* descModel = nullptr;
        if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(buildingModel) + 0x10, &descModel) && descModel) {
            desc = UnwrapDescModel(descModel);
            if (desc) ReadEnumId(desc, id);
        }
    }
    if (id[0]) {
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
    void* interactDict = nullptr;
    il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(worldEntities) + offsets::field::WorldEntities_InteractEntities, &interactDict);
    std::vector<void*> seenWbsGlobal;
    seenWbsGlobal.reserve(128);
    std::vector<void*> seenCargosGlobal;
    seenCargosGlobal.reserve(128);
    std::vector<void*> seenBuildingCargosGlobal;
    seenBuildingCargosGlobal.reserve(128);
    std::vector<void*> seenCollectionsGlobal;
    seenCollectionsGlobal.reserve(64);
    std::vector<int32_t> seenSpotIndices;
    seenSpotIndices.reserve(32);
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
                        void* cData = nullptr;
                        void* idxProp = nullptr;
                        int32_t gotIdx = -1;
                        if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(s) + offsets::field::PlotSlot_CommonPartData, &cData) && cData &&
                            il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(cData) + offsets::field::PlotCommon_SpotIndex, &idxProp) && idxProp &&
                            SafeReadDataPrimInt(idxProp, gotIdx) && gotIdx == wantSlotIdx) {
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

        if (matchingSlot) {
            void* commonData = nullptr;
            if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(matchingSlot) + offsets::field::PlotSlot_CommonPartData, &commonData) &&
                commonData && ClassOf(commonData)) {
                void* idxProp = nullptr;
                if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(commonData) + offsets::field::PlotCommon_SpotIndex, &idxProp) && idxProp) {
                    int32_t pIdx = 0;
                    if (SafeReadDataPrimInt(idxProp, pIdx)) base.spotIndex = pIdx;
                }
                void* pubProp = nullptr;
                std::array<char, 64> tmpPub{};
                if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(commonData) + offsets::field::PlotCommon_OwnerPublicId, &pubProp) &&
                    SafeReadDataString(pubProp, tmpPub) && tmpPub[0] != '\0') {
                    base.occupied = true;
                }
                void* nickProp = nullptr;
                if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(commonData) + offsets::field::PlotCommon_OwnerNickname, &nickProp)) {
                    SafeReadDataString(nickProp, base.ownerNickname);
                }
                void* tagProp = nullptr;
                if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(commonData) + offsets::field::PlotCommon_OwnerClanTag, &tagProp)) {
                    SafeReadDataString(tagProp, base.ownerClanTag);
                }
            }
            if (base.spotIndex <= 0) {
                void* sd = nullptr;
                if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(matchingSlot) + offsets::field::PlotSlot_SlotDescription, &sd) && sd) {
                    il2cpp::SafeRead<int32_t>(sd, offsets::field::EnumItem_Index, &base.spotIndex);
                }
            }
        } else if (slotDesc) {
            int32_t idx = 0;
            if (il2cpp::SafeRead<int32_t>(slotDesc, offsets::field::EnumItem_Index, &idx)) {
                base.spotIndex = idx;
            }
        }

        // Secondary occupied verification via PlotData._ownerPublicId
        if (!base.occupied) {
            void* plotData = nullptr;
            void* ownerProp = nullptr;
            std::array<char, 64> ownerId{};
            if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(plotModel) + offsets::field::PlotModel_Data, &plotData) && plotData &&
                il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(plotData) + offsets::field::PlotData_OwnerPublicId, &ownerProp) &&
                SafeReadDataString(ownerProp, ownerId) && ownerId[0] != '\0') {
                base.occupied = true;
            }
        }
        if (!base.occupied && base.ownerNickname[0] != '\0') {
            base.occupied = true;
        }
        if (base.spotIndex == 0 && !matchingSlot && !slotDesc) {
            base.spotIndex = plotId;
        }

        if (g_cfg.espBasesHideEmpty && !base.occupied) continue;

        std::vector<void*> plotBuildings;
        plotBuildings.reserve(16);
        std::vector<void*> seenInvsForBase;
        seenInvsForBase.reserve(64);
        std::vector<PlotAabb> plotBoxes;
        plotBoxes.reserve(16);
        auto tryPushAabb = [&](void* baseObj, uint32_t aabbOff) {
            if (!baseObj || !ClassOf(baseObj)) return;
            PlotAabb b{};
            if (il2cpp::SafeRead<Vec3>(baseObj, aabbOff, &b.min) &&
                il2cpp::SafeRead<Vec3>(baseObj, aabbOff + 12u, &b.max) &&
                FiniteVec(b.min) && FiniteVec(b.max) &&
                b.max.x >= b.min.x && b.max.z >= b.min.z &&
                (b.max.x - b.min.x) > 0.25f) {
                b.valid = true;
                plotBoxes.push_back(b);
            }
        };
        auto tryPushBuildingBox = [&](void* bObj, int kindHint) {
            if (!bObj || !ClassOf(bObj)) return;
            void* dm = nullptr;
            if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(bObj) + 0x10, &dm) && dm) {
                if (void* locDesc = UnwrapDescModel(dm)) {
                    const uint32_t off = (kindHint == 1)
                        ? offsets::field::LocCompoundWallDesc_Aabb
                        : (kindHint == 2 ? offsets::field::LocOutbuildingDesc_Aabb : offsets::field::LocMainBuildingDesc_Aabb);
                    tryPushAabb(locDesc, off);
                }
            }
        };
        tryPushAabb(plotDesc, offsets::field::PlotDesc_Aabb);

        // 1. Main Building
        void* mainB = nullptr;
        il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(plotModel) + offsets::field::PlotModel_MainBuilding, &mainB);
        if (mainB && ClassOf(mainB)) {
            plotBuildings.push_back(mainB);
            tryPushBuildingBox(mainB, 0);
            BaseBuildingRow row{};
            void* mainDesc = ResolveBuildingPlotDesc(mainB, plotModel, 0);
            ReadBuildingName(mainB, mainDesc, 0, row.name);
            void* defPub = nullptr;
            il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(mainB) + offsets::field::MainBuilding_DefenseBlockPublic, &defPub);
            EvaluateBuildingDefense(defPub, mainB, mainDesc, 0, plotModel, worldEntities, row.defPoints, row.defEstimated);

            void* colTable = nullptr;
            il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(mainB) + offsets::field::MainBuilding_CollectionTable, &colTable);
            if (colTable) {
                base.tablesValue += EvaluateCollectionTableModel(colTable);
            }

            // Money workbench (dirty & clean cash) read directly via MoneyWorkbenchData._dirtyAmount/_cleanAmount
            void* wb = nullptr;
            il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(mainB) + offsets::field::MainBuilding_MoneyWorkbench, &wb);
            if (wb && ClassOf(wb)) {
                void* wbData = nullptr;
                if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(wb) + offsets::field::MoneyWorkbench_Data, &wbData) &&
                    wbData && ClassOf(wbData)) {
                    int32_t dirtyAmt = 0;
                    int32_t cleanAmt = 0;
                    void* dirtyProp = nullptr;
                    void* cleanProp = nullptr;
                    if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(wbData) + offsets::field::MoneyWorkbenchData_DirtyAmount, &dirtyProp) &&
                        dirtyProp && SafeReadDataPrimInt(dirtyProp, dirtyAmt) && dirtyAmt > 0) {
                        base.dirtyCash += dirtyAmt;
                    }
                    if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(wbData) + offsets::field::MoneyWorkbenchData_CleanAmount, &cleanProp) &&
                        cleanProp && SafeReadDataPrimInt(cleanProp, cleanAmt) && cleanAmt > 0) {
                        base.cleanCash += cleanAmt;
                    }
                }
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
                shelvings, shelvingSlots, carGarage, nullptr, mainB, false, seenInvsForBase, row, base);
            AccumulateBuildingWorkbenches(worldEntities, mainB, false, seenWbsGlobal, seenInvsForBase, base);
            base.buildings.push_back(row);
        }

        // 2. Compound Wall
        void* wall = nullptr;
        il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(plotModel) + offsets::field::PlotModel_CompoundWall, &wall);
        if (wall && ClassOf(wall)) {
            plotBuildings.push_back(wall);
            tryPushBuildingBox(wall, 1);
            BaseBuildingRow row{};
            row.isWall = true;
            void* wallDesc = ResolveBuildingPlotDesc(wall, plotModel, 1);
            ReadBuildingName(wall, wallDesc, 1, row.name);
            void* defPub = nullptr;
            il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(wall) + offsets::field::CompoundWall_DefenseBlockPublic, &defPub);
            EvaluateBuildingDefense(defPub, wall, wallDesc, 1, plotModel, worldEntities, row.defPoints, row.defEstimated);
            base.buildings.push_back(row);
        }

        // 3. Outbuildings
        void* outList = nullptr;
        il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(plotModel) + offsets::field::PlotModel_OutbuildingList, &outList);
        if (!outList) il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(plotModel) + offsets::field::PlotModel_Outbuildings, &outList);
        ForEachCollectionPtr(outList, [&](void* outb) {
            if (!outb || !ClassOf(outb)) return;
            plotBuildings.push_back(outb);
            tryPushBuildingBox(outb, 2);
            BaseBuildingRow row{};
            void* outbDesc = ResolveBuildingPlotDesc(outb, plotModel, 2);
            ReadBuildingName(outb, outbDesc, 2, row.name);
            void* defPub = nullptr;
            il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(outb) + offsets::field::Outbuilding_DefenseBlockPublic, &defPub);
            EvaluateBuildingDefense(defPub, outb, outbDesc, 2, plotModel, worldEntities, row.defPoints, row.defEstimated);

            void* colTable = nullptr;
            il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(outb) + offsets::field::Outbuilding_CollectionTable, &colTable);
            if (colTable) {
                base.tablesValue += EvaluateCollectionTableModel(colTable);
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
                shelvings, shelvingSlots, carGarage, heliGarage, outb, true, seenInvsForBase, row, base);
            AccumulateBuildingWorkbenches(worldEntities, outb, true, seenWbsGlobal, seenInvsForBase, base);
            base.buildings.push_back(row);
        }, 32);

        auto pointBelongsToPlot = [&](const Vec3& pt) -> bool {
            if (!FiniteVec(pt)) return false;
            for (const auto& box : plotBoxes) {
                if (PointInPlotAabb(box, pt)) return true;
            }
            if (plotBoxes.empty()) {
                const float dx = pt.x - pos.x;
                const float dz = pt.z - pos.z;
                return (dx * dx + dz * dz) <= (24.0f * 24.0f);
            }
            return false;
        };

        // 3b. WorldEntities workbenches (CargoChargeWorkbenches grow plants aren't added to Outbuilding.CargoChargeWorkbenchesModel!)
        {
            auto resolveWbPos = [&](int32_t wbId, void* wb, uint32_t locFieldOff, uint32_t posOff, uint32_t lootPosOff, Vec3& outPos) -> bool {
                if (TryResolveInteractPos(interactDict, wbId, outPos) && FiniteVec(outPos)) return true;
                void* locDesc = nullptr;
                if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(wb) + locFieldOff, &locDesc) && locDesc) {
                    if (il2cpp::SafeRead<Vec3>(locDesc, posOff, &outPos) && FiniteVec(outPos) &&
                        (outPos.x != 0.0f || outPos.y != 0.0f || outPos.z != 0.0f)) {
                        return true;
                    }
                    if (lootPosOff != 0 && il2cpp::SafeRead<Vec3>(locDesc, lootPosOff, &outPos) && FiniteVec(outPos)) {
                        return true;
                    }
                }
                return false;
            };

            void* chargeWbDict = nullptr;
            il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(worldEntities) + offsets::field::WorldEntities_CargoChargeWorkbenches, &chargeWbDict);
            ForEachDictIntObj(chargeWbDict, [&](int32_t wbId, void* wb) {
                if (std::find(seenWbsGlobal.begin(), seenWbsGlobal.end(), wb) != seenWbsGlobal.end()) return;
                Vec3 wbPos{};
                bool inPlot = resolveWbPos(wbId, wb, offsets::field::CargoChargeWB_LocationDesc,
                                           offsets::field::LocCargoChargeWBDesc_Position, offsets::field::LocCargoChargeWBDesc_LootSpawnPos, wbPos) &&
                              pointBelongsToPlot(wbPos);
                if (!inPlot) {
                    void* locDesc = nullptr;
                    if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(wb) + offsets::field::CargoChargeWB_LocationDesc, &locDesc) && locDesc) {
                        Vec3 interactPt{};
                        if (il2cpp::SafeRead<Vec3>(locDesc, 0x3Cu, &interactPt) && pointBelongsToPlot(interactPt)) {
                            inPlot = true;
                        } else {
                            Vec3 bMin{}, bMax{};
                            if (il2cpp::SafeRead<Vec3>(locDesc, 0x68u, &bMin) && il2cpp::SafeRead<Vec3>(locDesc, 0x74u, &bMax) &&
                                FiniteVec(bMin) && FiniteVec(bMax)) {
                                Vec3 center{(bMin.x + bMax.x) * 0.5f, (bMin.y + bMax.y) * 0.5f, (bMin.z + bMax.z) * 0.5f};
                                inPlot = pointBelongsToPlot(center);
                            }
                        }
                    }
                }
                if (inPlot) {
                    AccumulateSingleChargeWb(wb, seenWbsGlobal, base);
                }
            }, 512);

            void* prodWbDict = nullptr;
            void* outbByProd = nullptr;
            il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(worldEntities) + offsets::field::WorldEntities_CargoProdWorkbenches, &prodWbDict);
            il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(worldEntities) + offsets::field::WorldEntities_OutbuildingByCargoProdWB, &outbByProd);
            ForEachDictIntObj(prodWbDict, [&](int32_t wbId, void* wb) {
                if (std::find(seenWbsGlobal.begin(), seenWbsGlobal.end(), wb) != seenWbsGlobal.end()) return;
                bool match = false;
                if (outbByProd) {
                    if (void* ownerOutb = LookupDictIntObj(outbByProd, wbId)) {
                        match = std::find(plotBuildings.begin(), plotBuildings.end(), ownerOutb) != plotBuildings.end();
                    }
                }
                if (!match) {
                    Vec3 wbPos{};
                    if (resolveWbPos(wbId, wb, offsets::field::CargoProdWB_LocationDesc,
                                     offsets::field::LocCargoProdWBDesc_Position, offsets::field::LocCargoProdWBDesc_LootSpawnPos, wbPos)) {
                        match = pointBelongsToPlot(wbPos);
                    }
                }
                if (match) AccumulateSingleProdWb(wb, seenWbsGlobal, base);
            }, 512);

            void* openWbDict = nullptr;
            void* openSlotsMaster = nullptr;
            void* openSlotByInv = nullptr;
            void* openSlotInvs = nullptr;
            il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(worldEntities) + offsets::field::WorldEntities_CargoOpenWorkbenches, &openWbDict);
            il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(worldEntities) + offsets::field::WorldEntities_CargoOpenWBSlots, &openSlotsMaster);
            il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(worldEntities) + offsets::field::WorldEntities_CargoOpenWBSlotByInv, &openSlotByInv);
            il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(worldEntities) + offsets::field::WorldEntities_CargoOpenWBSlotInventories, &openSlotInvs);
            ForEachDictIntObj(openWbDict, [&](int32_t wbId, void* wb) {
                if (std::find(seenWbsGlobal.begin(), seenWbsGlobal.end(), wb) != seenWbsGlobal.end()) return;
                Vec3 wbPos{};
                if (resolveWbPos(wbId, wb, offsets::field::CargoOpenWB_LocationDesc, 0x20, 0x50, wbPos) &&
                    pointBelongsToPlot(wbPos)) {
                    AccumulateSingleOpenWb(wb, openSlotsMaster, openSlotByInv, openSlotInvs, seenWbsGlobal, seenInvsForBase, base);
                }
            }, 512);

            void* exchWbDict = nullptr;
            il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(worldEntities) + offsets::field::WorldEntities_CargoExchangeWorkbenches, &exchWbDict);
            ForEachDictIntObj(exchWbDict, [&](int32_t wbId, void* wb) {
                if (std::find(seenWbsGlobal.begin(), seenWbsGlobal.end(), wb) != seenWbsGlobal.end()) return;
                Vec3 wbPos{};
                if (resolveWbPos(wbId, wb, offsets::field::CargoExchangeWB_LocationDesc, 0x20, 0x50, wbPos) &&
                    pointBelongsToPlot(wbPos)) {
                    AccumulateSingleExchangeWb(wb, seenWbsGlobal, base);
                }
            }, 512);
        }

        // 3c. Plot building/plot/furniture loots (_builderLootEntityInventories / _furnitureLootEntityInventories inside plot AABB)
        {
            auto accumEntityInvPages = [&](void* invPagesObj, void* cargoPagesObj) {
                if (invPagesObj && ClassOf(invPagesObj)) {
                    void* invList = nullptr;
                    if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(invPagesObj) + offsets::field::InventoryPages_Inventories, &invList) && invList) {
                        ForEachCollectionPtr(invList, [&](void* invModel) {
                            if (!invModel || !SafeClassContains(invModel, RR_S("InventoryModel").c_str())) return;
                            if (std::find(seenInvsForBase.begin(), seenInvsForBase.end(), invModel) != seenInvsForBase.end()) return;
                            seenInvsForBase.push_back(invModel);
                            int64_t val = 0; int32_t cnt = 0; std::array<char, 80> best{}; int64_t bv = -1;
                            SummarizeInventory(invModel, val, cnt, best, bv);
                            base.itemsValue += val;
                        }, 32);
                    }
                }
                if (cargoPagesObj && ClassOf(cargoPagesObj)) {
                    void* invList = nullptr;
                    if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(cargoPagesObj) + offsets::field::CargoInvPages_Inventories, &invList) && invList) {
                        ForEachCollectionPtr(invList, [&](void* cargoInv) {
                            if (!cargoInv || std::find(seenInvsForBase.begin(), seenInvsForBase.end(), cargoInv) != seenInvsForBase.end()) return;
                            seenInvsForBase.push_back(cargoInv);
                            void* cargoSlots = nullptr;
                            if (!il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(cargoInv) + 0x10, &cargoSlots) || !cargoSlots) return;
                            ForEachCollectionPtr(cargoSlots, [&](void* slot) {
                                if (void* cDesc = ResolveCargoSlotDesc(slot)) {
                                    base.cargoValue += EvaluateCargoDescValue(cDesc);
                                }
                            }, 32);
                        }, 16);
                    }
                }
            };

            void* furnLoots = nullptr;
            void* furnEntityInvs = nullptr;
            il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(worldEntities) + offsets::field::WorldEntities_FurnitureLoots, &furnLoots);
            il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(worldEntities) + offsets::field::WorldEntities_FurnitureLootEntityInventories, &furnEntityInvs);
            ForEachDictIntObj(furnLoots, [&](int32_t id, void* fLoot) {
                Vec3 pt{};
                void* posModel = nullptr;
                const bool gotPos = (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(fLoot) + offsets::field::FurnitureLoot_PositionModel, &posModel) &&
                                     posModel && il2cpp::SafeRead<Vec3>(posModel, offsets::field::PositionModel_Vec3, &pt) && FiniteVec(pt)) ||
                                    TryResolveInteractPos(interactDict, id + 1, pt) ||
                                    TryResolveInteractPos(interactDict, id, pt);
                if (!gotPos || !pointBelongsToPlot(pt)) return;
                void* invEntity = LookupDictIntObj(furnEntityInvs, id + 1);
                if (!invEntity) invEntity = LookupDictIntObj(furnEntityInvs, id);
                if (invEntity) {
                    void* iPages = nullptr;
                    void* cPages = nullptr;
                    il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(invEntity) + offsets::field::FurnitureLootInv_InvPages, &iPages);
                    il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(invEntity) + offsets::field::FurnitureLootInv_CargoPages, &cPages);
                    accumEntityInvPages(iPages, cPages);
                }
            }, 512);

            void* buildLoots = nullptr;
            void* plotLoots = nullptr;
            void* buildEntityInvs = nullptr;
            il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(worldEntities) + offsets::field::WorldEntities_BuildingLoots, &buildLoots);
            il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(worldEntities) + offsets::field::WorldEntities_PlotLoots, &plotLoots);
            il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(worldEntities) + offsets::field::WorldEntities_BuilderLootEntityInventories, &buildEntityInvs);
            auto accumBuilderDict = [&](void* lootsDict) {
                ForEachDictIntObj(lootsDict, [&](int32_t id, void* bLoot) {
                    Vec3 pt{};
                    void* posModel = nullptr;
                    const bool gotPos = (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(bLoot) + offsets::field::BuildingLoot_PositionModel, &posModel) &&
                                         posModel && il2cpp::SafeRead<Vec3>(posModel, offsets::field::PositionModel_Vec3, &pt) && FiniteVec(pt)) ||
                                        TryResolveInteractPos(interactDict, id, pt);
                    if (!gotPos || !pointBelongsToPlot(pt)) return;
                    int32_t invId = id + 1;
                    void* bDesc = nullptr;
                    void* eIds = nullptr;
                    if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(bLoot) + offsets::field::BuildingLoot_Description, &bDesc) && bDesc &&
                        il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(bDesc) + offsets::field::LocStorageDesc_EntityIds, &eIds) && eIds) {
                        int32_t mid = -1, iid = -1;
                        if (ReadStorageEntityIdsPair(eIds, mid, iid) && iid > 0) invId = iid;
                    }
                    void* invEntity = LookupDictIntObj(buildEntityInvs, invId);
                    if (!invEntity) invEntity = LookupDictIntObj(buildEntityInvs, id + 1);
                    if (!invEntity) invEntity = LookupDictIntObj(buildEntityInvs, id);
                    if (invEntity) {
                        void* iPages = nullptr;
                        void* cPages = nullptr;
                        il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(invEntity) + offsets::field::BuilderLootInv_InvPages, &iPages);
                        il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(invEntity) + offsets::field::BuilderLootInv_CargoPages, &cPages);
                        accumEntityInvPages(iPages, cPages);
                    }
                }, 512);
            };
            accumBuilderDict(buildLoots);
            accumBuilderDict(plotLoots);
        }

        // 3d. Replicated storage/container/trunk/openWB inventories & dropped player/vehicle loot bags inside plot AABB
        {
            auto accumInvModelIfUnseen = [&](void* invModel) {
                if (!invModel || !SafeClassContains(invModel, RR_S("InventoryModel").c_str())) return;
                if (std::find(seenInvsForBase.begin(), seenInvsForBase.end(), invModel) != seenInvsForBase.end()) return;
                seenInvsForBase.push_back(invModel);
                int64_t val = 0;
                int32_t cnt = 0;
                std::array<char, 80> best{};
                int64_t bv = -1;
                SummarizeInventory(invModel, val, cnt, best, bv);
                base.itemsValue += val;
            };
            auto accumCargoInvIfUnseen = [&](void* cargoInv) {
                if (!cargoInv || !ClassOf(cargoInv)) return;
                if (std::find(seenInvsForBase.begin(), seenInvsForBase.end(), cargoInv) != seenInvsForBase.end()) return;
                seenInvsForBase.push_back(cargoInv);
                void* cargoSlots = nullptr;
                if (!il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(cargoInv) + 0x10, &cargoSlots) || !cargoSlots) return;
                ForEachCollectionPtr(cargoSlots, [&](void* slot) {
                    if (void* cDesc = ResolveCargoSlotDesc(slot)) {
                        base.cargoValue += EvaluateCargoDescValue(cDesc);
                    }
                }, 64);
            };
            auto scanInvDictByPos = [&](uint32_t worldDictOff, uint32_t invModelOff) {
                void* dict = nullptr;
                il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(worldEntities) + worldDictOff, &dict);
                ForEachDictIntObj(dict, [&](int32_t invId, void* invEntity) {
                    Vec3 pt{};
                    if (!TryResolveInteractPos(interactDict, invId, pt) || !pointBelongsToPlot(pt)) return;
                    void* invModel = nullptr;
                    if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(invEntity) + invModelOff, &invModel) && invModel) {
                        accumInvModelIfUnseen(invModel);
                    }
                }, 1024);
            };
            scanInvDictByPos(offsets::field::WorldEntities_StorageInventories, 0x18u);
            scanInvDictByPos(offsets::field::WorldEntities_PlotContainerInventories, 0x18u);
            scanInvDictByPos(offsets::field::WorldEntities_CargoOpenWBSlotInventories, offsets::field::CargoOpenSlotInv_Inventory);

            void* trunkInvs = nullptr;
            il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(worldEntities) + offsets::field::WorldEntities_VehicleTrunkInventories, &trunkInvs);
            ForEachDictIntObj(trunkInvs, [&](int32_t invId, void* trunkInv) {
                Vec3 pt{};
                if (!TryResolveInteractPos(interactDict, invId, pt) || !pointBelongsToPlot(pt)) return;
                void* invModel = nullptr;
                if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(trunkInv) + offsets::field::VehicleLootInv_Inventory, &invModel) && invModel) {
                    accumInvModelIfUnseen(invModel);
                }
                void* cargoInv = nullptr;
                if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(trunkInv) + offsets::field::VehicleLootInv_CargoInventory, &cargoInv) && cargoInv) {
                    accumCargoInvIfUnseen(cargoInv);
                }
            }, 512);

            void* lootsDict = nullptr;
            void* lootInvsDict = nullptr;
            il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(worldEntities) + offsets::field::WorldEntities_Loots, &lootsDict);
            il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(worldEntities) + offsets::field::WorldEntities_LootInventories, &lootInvsDict);
            ForEachDictIntObj(lootsDict, [&](int32_t lootId, void* lootModel) {
                Vec3 pt{};
                void* posObj = nullptr;
                const bool gotPos = (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(lootModel) + offsets::field::LootModel_InteractPos, &posObj) &&
                                     posObj && il2cpp::ReadTransformPos(posObj, pt) && FiniteVec(pt)) ||
                                    (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(lootModel) + offsets::field::LootModel_Transform, &posObj) &&
                                     posObj && il2cpp::ReadTransformPos(posObj, pt) && FiniteVec(pt)) ||
                                    TryResolveInteractPos(interactDict, lootId, pt);
                if (!gotPos || !pointBelongsToPlot(pt)) return;
                void* invEntity = LookupDictIntObj(lootInvsDict, lootId);
                if (!invEntity) invEntity = LookupDictIntObj(lootInvsDict, lootId + 1);
                if (invEntity) {
                    void* invModel = nullptr;
                    if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(invEntity) + offsets::field::LootEntityInv_Inventory, &invModel) && invModel) {
                        accumInvModelIfUnseen(invModel);
                    }
                }
            }, 512);

            void* vehLootsDict = nullptr;
            void* vehLootInvsDict = nullptr;
            il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(worldEntities) + offsets::field::WorldEntities_VehicleLoots, &vehLootsDict);
            il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(worldEntities) + offsets::field::WorldEntities_VehicleLootInventories, &vehLootInvsDict);
            ForEachDictIntObj(vehLootsDict, [&](int32_t vId, void* vLoot) {
                Vec3 pt{};
                void* posObj = nullptr;
                const bool gotPos = (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(vLoot) + offsets::field::VehicleLoot_InteractPos, &posObj) &&
                                     posObj && il2cpp::ReadTransformPos(posObj, pt) && FiniteVec(pt)) ||
                                    (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(vLoot) + offsets::field::VehicleLoot_Transform, &posObj) &&
                                     posObj && il2cpp::ReadTransformPos(posObj, pt) && FiniteVec(pt)) ||
                                    TryResolveInteractPos(interactDict, vId, pt);
                if (!gotPos || !pointBelongsToPlot(pt)) return;
                void* invEntity = LookupDictIntObj(vehLootInvsDict, vId);
                if (!invEntity) invEntity = LookupDictIntObj(vehLootInvsDict, vId + 1);
                if (invEntity) {
                    void* invModel = nullptr;
                    if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(invEntity) + offsets::field::VehicleLootInv_Inventory, &invModel) && invModel) {
                        accumInvModelIfUnseen(invModel);
                    }
                    void* cargoInv = nullptr;
                    if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(invEntity) + offsets::field::VehicleLootInv_CargoInventory, &cargoInv) && cargoInv) {
                        accumCargoInvIfUnseen(cargoInv);
                    }
                }
            }, 512);

            // Fallback shelving check via WorldEntities_Shelvings within plot AABB
            void* shelvingsDict = nullptr;
            il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(worldEntities) + offsets::field::WorldEntities_Shelvings, &shelvingsDict);
            ForEachDictIntObj(shelvingsDict, [&](int32_t shelvingId, void* shelving) {
                Vec3 pt{};
                if (!TryResolveInteractPos(interactDict, shelvingId, pt) || !pointBelongsToPlot(pt)) return;
                void* cargoInv = nullptr;
                if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(shelving) + offsets::field::ShelvingModel_CargoInventory, &cargoInv) && cargoInv) {
                    accumCargoInvIfUnseen(cargoInv);
                }
            }, 512);
        }

        // 4. Loose/static/random building cargos placed inside any building on this plot
        auto extractBuildingCargoDesc = [&](void* bCargoModel) -> void* {
            if (!bCargoModel || !ClassOf(bCargoModel)) return nullptr;
            if (SafeClassContains(bCargoModel, RR_S("BuildingStaticCargo").c_str())) {
                void* takenProp = nullptr;
                bool isTaken = false;
                if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(bCargoModel) + offsets::field::BuildingCargo_StateOrCargo, &takenProp) &&
                    takenProp && CallBoolGetter(takenProp, 0, isTaken) && isTaken) {
                    return nullptr;
                }
            }
            void* cargoDesc = CallNamedPtr(bCargoModel, RR_S("get_Cargo").c_str());
            if (!cargoDesc) {
                void* prop = nullptr;
                if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(bCargoModel) + offsets::field::BuildingCargo_StateOrCargo, &prop) && prop) {
                    cargoDesc = ReadReactiveCargoProp(prop);
                    if (!cargoDesc) {
                        void* cand = nullptr;
                        std::array<char, 80> testId{};
                        if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(prop) + 0x18, &cand) &&
                            cand && ReadEnumId(cand, testId) && testId[0]) {
                            cargoDesc = cand;
                        }
                    }
                }
            }
            if (!cargoDesc) {
                void* bDesc = nullptr;
                if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(bCargoModel) + offsets::field::BuildingCargo_Description, &bDesc) && bDesc) {
                    cargoDesc = SafeInvokeFuncGetter(bDesc, 0x30, RR_S("get_CargoDescription").c_str());
                }
            }
            return cargoDesc;
        };

        if (!plotBuildings.empty()) {
            void* cargoBuildingsDict = nullptr;
            void* buildingCargosDict = nullptr;
            il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(worldEntities) + offsets::field::WorldEntities_CargoBuildings, &cargoBuildingsDict);
            il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(worldEntities) + offsets::field::WorldEntities_BuildingCargos, &buildingCargosDict);
            if (cargoBuildingsDict && buildingCargosDict) {
                ForEachDictIntObj(cargoBuildingsDict, [&](int32_t bCargoId, void* ownerBuilding) {
                    if (std::find(plotBuildings.begin(), plotBuildings.end(), ownerBuilding) == plotBuildings.end()) return;
                    void* bCargoModel = LookupDictIntObj(buildingCargosDict, bCargoId);
                    if (!bCargoModel || std::find(seenBuildingCargosGlobal.begin(), seenBuildingCargosGlobal.end(), bCargoModel) != seenBuildingCargosGlobal.end()) return;
                    seenBuildingCargosGlobal.push_back(bCargoModel);
                    if (void* cargoDesc = extractBuildingCargoDesc(bCargoModel)) {
                        base.cargoValue += EvaluateCargoDescValue(cargoDesc);
                    }
                }, 1024);
            }
        }

        // 4b. World/harvested/dropped CargoModels (_cargos), fallback _buildingCargos, and collection reward cargos inside plot AABB
        {
            void* cargoDict = nullptr;
            il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(worldEntities) + offsets::field::WorldEntities_Cargos, &cargoDict);
            ForEachDictIntObj(cargoDict, [&](int32_t cargoId, void* cargoModel) {
                if (!cargoModel || !ClassOf(cargoModel)) return;
                if (std::find(seenCargosGlobal.begin(), seenCargosGlobal.end(), cargoModel) != seenCargosGlobal.end()) return;
                Vec3 pt{};
                void* posObj = nullptr;
                const bool gotPos = (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(cargoModel) + offsets::field::CargoModel_Transform, &posObj) &&
                                     posObj && il2cpp::ReadTransformPos(posObj, pt) && FiniteVec(pt)) ||
                                    (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(cargoModel) + offsets::field::CargoModel_InteractPos, &posObj) &&
                                     posObj && il2cpp::ReadTransformPos(posObj, pt) && FiniteVec(pt)) ||
                                    TryResolveInteractPos(interactDict, cargoId, pt);
                if (!gotPos || !pointBelongsToPlot(pt)) return;
                seenCargosGlobal.push_back(cargoModel);
                void* desc = nullptr;
                il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(cargoModel) + offsets::field::CargoModel_Description, &desc);
                if (desc) {
                    base.cargoValue += EvaluateCargoDescValue(desc);
                }
            }, 512);

            void* buildingCargoDict = nullptr;
            il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(worldEntities) + offsets::field::WorldEntities_BuildingCargos, &buildingCargoDict);
            ForEachDictIntObj(buildingCargoDict, [&](int32_t bCargoId, void* bCargoModel) {
                if (!bCargoModel || std::find(seenBuildingCargosGlobal.begin(), seenBuildingCargosGlobal.end(), bCargoModel) != seenBuildingCargosGlobal.end()) return;
                Vec3 pt{};
                bool gotPos = false;
                void* bDesc = nullptr;
                if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(bCargoModel) + offsets::field::BuildingCargo_Description, &bDesc) && bDesc &&
                    il2cpp::SafeRead<Vec3>(bDesc, offsets::field::BuildingCargoDesc_Position, &pt) &&
                    FiniteVec(pt) && (pt.x != 0.0f || pt.y != 0.0f || pt.z != 0.0f)) {
                    gotPos = true;
                }
                if (!gotPos) gotPos = TryResolveInteractPos(interactDict, bCargoId, pt) && FiniteVec(pt);
                if (!gotPos || !pointBelongsToPlot(pt)) return;
                seenBuildingCargosGlobal.push_back(bCargoModel);
                if (void* cargoDesc = extractBuildingCargoDesc(bCargoModel)) {
                    base.cargoValue += EvaluateCargoDescValue(cargoDesc);
                }
            }, 1024);

            auto resolveRewardDesc = [&](void* rewardModel) -> void* {
                if (!rewardModel) return nullptr;
                bool hasCargo = false;
                if (CallNamedBool(rewardModel, RR_S("get_HasCargo").c_str(), hasCargo)) {
                    return hasCargo ? CallNamedPtr(rewardModel, RR_S("get_CargoDescription").c_str()) : nullptr;
                }
                void* prop = nullptr;
                if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(rewardModel) + 0x10, &prop) && prop) {
                    return ReadReactiveCargoProp(prop);
                }
                return nullptr;
            };
            void* collectionsDict = nullptr;
            il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(worldEntities) + offsets::field::WorldEntities_Collections, &collectionsDict);
            ForEachDictIntObj(collectionsDict, [&](int32_t colId, void* colTable) {
                void* rewardModel = nullptr;
                if (!il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(colTable) + offsets::field::CollectionTable_RewardModel, &rewardModel) || !rewardModel) return;
                if (std::find(seenCollectionsGlobal.begin(), seenCollectionsGlobal.end(), rewardModel) != seenCollectionsGlobal.end()) return;
                void* cargoDesc = resolveRewardDesc(rewardModel);
                if (!cargoDesc) return;
                Vec3 pt{};
                bool gotPos = TryResolveInteractPos(interactDict, colId, pt) && FiniteVec(pt);
                if (!gotPos) {
                    void* descModel = nullptr;
                    if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(colTable) + offsets::field::CollectionTable_DescModel, &descModel) && descModel) {
                        if (void* rawDesc = UnwrapDescModel(descModel)) {
                            if (il2cpp::SafeRead<Vec3>(rawDesc, offsets::field::CollectionTableDesc_RewardPos, &pt) &&
                                FiniteVec(pt) && (pt.x != 0.0f || pt.y != 0.0f || pt.z != 0.0f)) {
                                gotPos = true;
                            } else if (il2cpp::SafeRead<Vec3>(rawDesc, offsets::field::CollectionTableDesc_Position, &pt) && FiniteVec(pt)) {
                                gotPos = true;
                            }
                        }
                    }
                }
                if (!gotPos || !pointBelongsToPlot(pt)) return;
                seenCollectionsGlobal.push_back(rewardModel);
                base.cargoValue += EvaluateCargoDescValue(cargoDesc);
            }, 512);

            void* colCargosDict = nullptr;
            il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(worldEntities) + offsets::field::WorldEntities_CollectionCargos, &colCargosDict);
            ForEachDictIntObj(colCargosDict, [&](int32_t colCargoId, void* rewardModel) {
                if (!rewardModel || std::find(seenCollectionsGlobal.begin(), seenCollectionsGlobal.end(), rewardModel) != seenCollectionsGlobal.end()) return;
                void* cargoDesc = resolveRewardDesc(rewardModel);
                if (!cargoDesc) return;
                Vec3 pt{};
                if (!TryResolveInteractPos(interactDict, colCargoId, pt) || !pointBelongsToPlot(pt)) return;
                seenCollectionsGlobal.push_back(rewardModel);
                base.cargoValue += EvaluateCargoDescValue(cargoDesc);
            }, 512);
        }

        base.knownTotal = base.itemsValue + base.cargoValue + base.tablesValue + base.dirtyCash + base.cleanCash;
        if (base.spotIndex > 0) {
            seenSpotIndices.push_back(base.spotIndex);
        }
        if (g_cfg.espBasesHideEmpty && !base.occupied && base.knownTotal == 0 && base.buildings.empty()) {
            continue;
        }
        out.push_back(std::move(base));
    }

    // Fallback for unclaimed plot spots when "Hide empty plots" is disabled (LocationPlotSpotsPreset + SettlementModel.Slots).
    if (!g_cfg.espBasesHideEmpty && !plotSlots.empty()) {
        void* locSpots = nullptr;
        il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(battleEntities) + offsets::field::BattleEntities_LocationPlotSpots, &locSpots);
        void* spotsList = nullptr;
        if (locSpots) {
            void* preset = nullptr;
            if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(locSpots) + offsets::field::LocPlotSpots_Preset, &preset) && preset) {
                il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(preset) + 0x10, &spotsList);
            }
        }
        auto resolveSpotPos = [&](int32_t spotIdx, Vec3& outPos) -> bool {
            void* spotOriented = nullptr;
            if (spotsList) {
                ForEachCollectionPtr(spotsList, [&](void* item) {
                    if (spotOriented) return;
                    int32_t itemIdx = -1;
                    if (il2cpp::SafeRead<int32_t>(item, 0x18, &itemIdx) && itemIdx == spotIdx) {
                        spotOriented = item;
                    }
                }, 64);
            }
            if (!spotOriented) return false;
            void* orientedPt = nullptr;
            if (!il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(spotOriented) + 0x10, &orientedPt) || !orientedPt) {
                return false;
            }
            return il2cpp::SafeRead<Vec3>(orientedPt, 0x10, &outPos) && FiniteVec(outPos);
        };

        for (void* slot : plotSlots) {
            if (out.size() >= kMaxBaseSnapshots) break;
            if (!slot || !ClassOf(slot)) continue;
            int32_t spotIdx = 0;
            bool hasOwner = false;
            std::array<char, 64> nick{};
            std::array<char, 32> tag{};

            void* commonData = nullptr;
            if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(slot) + offsets::field::PlotSlot_CommonPartData, &commonData) &&
                commonData && ClassOf(commonData)) {
                void* idxProp = nullptr;
                if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(commonData) + offsets::field::PlotCommon_SpotIndex, &idxProp) && idxProp) {
                    SafeReadDataPrimInt(idxProp, spotIdx);
                }
                void* pubProp = nullptr;
                std::array<char, 64> pubId{};
                if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(commonData) + offsets::field::PlotCommon_OwnerPublicId, &pubProp) &&
                    SafeReadDataString(pubProp, pubId) && pubId[0] != '\0') {
                    hasOwner = true;
                }
                void* nickProp = nullptr;
                if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(commonData) + offsets::field::PlotCommon_OwnerNickname, &nickProp)) {
                    SafeReadDataString(nickProp, nick);
                }
                void* tagProp = nullptr;
                if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(commonData) + offsets::field::PlotCommon_OwnerClanTag, &tagProp)) {
                    SafeReadDataString(tagProp, tag);
                }
            }
            if (spotIdx <= 0) {
                void* sd = nullptr;
                if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(slot) + offsets::field::PlotSlot_SlotDescription, &sd) && sd) {
                    il2cpp::SafeRead<int32_t>(sd, offsets::field::EnumItem_Index, &spotIdx);
                }
            }
            if (spotIdx <= 0) continue;
            if (std::find(seenSpotIndices.begin(), seenSpotIndices.end(), spotIdx) != seenSpotIndices.end()) continue;

            Vec3 pos{};
            if (!resolveSpotPos(spotIdx, pos)) continue;
            const float dist = DistMeters(pos, playerPos);
            if (dist > maxDist) continue;

            BaseSnapshot emptyBase{};
            emptyBase.spotIndex = spotIdx;
            emptyBase.pos = {pos.x, pos.y + 3.0f, pos.z};
            emptyBase.distanceM = dist;
            emptyBase.occupied = hasOwner || nick[0] != '\0';
            emptyBase.ownerNickname = nick;
            emptyBase.ownerClanTag = tag;
            if (g_cfg.espBasesHideEmpty && !emptyBase.occupied) continue;
            seenSpotIndices.push_back(spotIdx);
            out.push_back(std::move(emptyBase));
        }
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
    void* nativePtr = nullptr;
    if (!il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(cam) + 0x10, &nativePtr) || !nativePtr) return;
    if (!SafeClassContains(cam, RR_S("Camera").c_str())) return;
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

size_t GetCargoCatalogCount() {
    return std::size(kCargoCatalog);
}

const char* GetCargoCatalogId(size_t index) {
    if (index >= std::size(kCargoCatalog)) return "";
    EnsureStrings();
    return PoolStr(kCargoCatalog[index].idOff);
}

const char* GetCargoCatalogName(size_t index) {
    if (index >= std::size(kCargoCatalog)) return "";
    EnsureStrings();
    const char* s = PoolStr(kCargoCatalog[index].nameOff);
    return (s && *s) ? s : PoolStr(kCargoCatalog[index].idOff);
}

uint8_t GetCargoCatalogRarity(size_t index) {
    if (index >= std::size(kCargoRarity)) return 1;
    return kCargoRarity[index];
}

int FindCargoCatalogIndex(const char* cargoId) {
    if (!cargoId || !*cargoId) return -1;
    const auto* e = FindCargoCatalogEntry(cargoId);
    if (!e) return -1;
    return static_cast<int>(e - kCargoCatalog);
}

uint8_t LookupCargoRarity(const char* cargoId, int32_t runtimeRare) {
    if (runtimeRare >= 0 && runtimeRare <= 6) {
        return static_cast<uint8_t>(runtimeRare);
    }
    const int idx = FindCargoCatalogIndex(cargoId);
    if (idx >= 0) {
        return GetCargoCatalogRarity(static_cast<size_t>(idx));
    }
    return 1;
}

const char* CargoRarityName(uint8_t rarity) {
    switch (rarity) {
        case 0: return "No Rare";
        case 1: return "Common";
        case 2: return "Uncommon";
        case 3: return "Rare";
        case 4: return "Epic";
        case 5: return "Legendary";
        case 6: return "Exotic";
        default: return "Common";
    }
}

uint32_t CargoRarityColorRgba(uint8_t rarity) {
    switch (rarity) {
        case 0: return renderer::PackColor(237, 233, 228, 255);
        case 1: return renderer::PackColor(154, 152, 148, 255);
        case 2: return renderer::PackColor(103, 248, 53, 255);
        case 3: return renderer::PackColor(0, 166, 236, 255);
        case 4: return renderer::PackColor(227, 117, 255, 255);
        case 5: return renderer::PackColor(255, 213, 0, 255);
        case 6: return renderer::PackColor(232, 48, 48, 255);
        default: return renderer::PackColor(154, 152, 148, 255);
    }
}

bool DrawCargoIconByIndex(size_t index, float x, float y, float maxW, float maxH, uint32_t color) {
    if (index >= std::size(kCargoCatalog) || !EnsureCargoAtlas()) return false;
    return DrawSpriteAtlasEntry(g_cargoAtlasPixels.data(), kCargoAtlasWidth, kCargoAtlasHeight,
        kCargoCatalog[index], x, y, maxW, maxH, color);
}

bool IsCargoCatalogSelected(const Config& cfg, size_t index) {
    if (index >= std::size(kCargoCatalog)) return true;
    const uint32_t mask = (index < 30)
        ? static_cast<uint32_t>(cfg.espCargoFilterMask0)
        : (index < 60 ? static_cast<uint32_t>(cfg.espCargoFilterMask1)
                      : static_cast<uint32_t>(cfg.espCargoFilterMask2));
    return (mask & (1u << (index % 30))) != 0u;
}

void SetCargoCatalogSelected(Config& cfg, size_t index, bool enabled) {
    if (index >= std::size(kCargoCatalog)) return;
    int* target = (index < 30) ? &cfg.espCargoFilterMask0
                               : (index < 60 ? &cfg.espCargoFilterMask1 : &cfg.espCargoFilterMask2);
    const uint32_t bit = 1u << (index % 30);
    uint32_t val = static_cast<uint32_t>(*target);
    if (enabled) val |= bit;
    else val &= ~bit;
    *target = static_cast<int>(val & 0x3FFFFFFFu);
}

bool IsCargoFilterSelected(const Config& cfg, int catalogIndex, bool isEventSpawn) {
    if (isEventSpawn) return cfg.espCargoShowEventSpawns;
    if (catalogIndex < 0) return true;
    return IsCargoCatalogSelected(cfg, static_cast<size_t>(catalogIndex));
}

void SetAllCargoFilters(Config& cfg, bool enabled) {
    const int full = enabled ? 0x3FFFFFFF : 0;
    cfg.espCargoFilterMask0 = full;
    cfg.espCargoFilterMask1 = full;
    cfg.espCargoFilterMask2 = full;
    cfg.espCargoShowEventSpawns = enabled;
}

bool HasAllRarityCargoSelected(const Config& cfg, uint8_t rarity) {
    bool foundAny = false;
    for (size_t i = 0; i < std::size(kCargoRarity); ++i) {
        if (kCargoRarity[i] != rarity) continue;
        foundAny = true;
        if (!IsCargoCatalogSelected(cfg, i)) return false;
    }
    return foundAny;
}

void ToggleRarityCargoFilters(Config& cfg, uint8_t rarity) {
    const bool turnOn = !HasAllRarityCargoSelected(cfg, rarity);
    for (size_t i = 0; i < std::size(kCargoRarity); ++i) {
        if (kCargoRarity[i] == rarity) {
            SetCargoCatalogSelected(cfg, i, turnOn);
        }
    }
}

size_t CountSelectedCargoFilters(const Config& cfg) {
    size_t count = 0;
    for (size_t i = 0; i < std::size(kCargoCatalog); ++i) {
        if (IsCargoCatalogSelected(cfg, i)) ++count;
    }
    return count;
}

bool UnpackSlotIntForTest(void* slotIntModel, int32_t& outVal) {
    return CallIntGetter(slotIntModel, 0, outVal);
}

bool ResolveStorageInventoryIdForTest(void* boxModel, bool isPlotContainer,
                                      void* masterDict, void* byInvDict,
                                      int32_t& outModelId, int32_t& outInvId) {
    return ResolveContainerIds(boxModel, isPlotContainer, masterDict, byInvDict, outModelId, outInvId);
}

bool EvaluatePlotForTest(void* battleEntities, void* worldEntities,
                         const Vec3& playerPos, PlotEvalTestSummary& outSummary) {
    outSummary = {};
    EnsureRuntimeApis();
    std::vector<BaseSnapshot> bases;
    CollectBases(battleEntities, worldEntities, playerPos, bases);
    if (bases.empty()) return false;
    const auto& b = bases.front();
    outSummary.found = true;
    outSummary.occupied = b.occupied;
    outSummary.spotIndex = b.spotIndex;
    outSummary.knownTotal = b.knownTotal;
    outSummary.itemsValue = b.itemsValue;
    outSummary.cargoValue = b.cargoValue;
    outSummary.tablesValue = b.tablesValue;
    outSummary.dirtyCash = b.dirtyCash;
    outSummary.cleanCash = b.cleanCash;
    outSummary.stockedX = b.stockedX;
    outSummary.stockedY = b.stockedY;
    outSummary.awaitingInventories = b.awaitingInventories;
    outSummary.buildingCount = static_cast<int>(b.buildings.size());
    for (const auto& row : b.buildings) {
        outSummary.totalStorage += row.totalStorage;
        outSummary.breachedStorage += row.breachedStorage;
        outSummary.totalRacks += row.totalRacks;
        outSummary.filledRacks += row.filledRacks;
    }
    return true;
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

    // 2. World Cargo (image thumbnails + title + rarity color & tag + value/distance)
    if (g_cfg.espCargo) {
        for (size_t i = frame.cargos.size(); i > 0; --i) {
            const auto& cargo = frame.cargos[i - 1];
            if (!IsCargoFilterSelected(g_cfg, cargo.catalogIndex, cargo.isEventSpawn)) continue;
            esp::Point pt{};
            if (!esp::Project(proj.viewProjection, proj.viewport, cargo.pos, viewW, viewH, pt)) continue;
            if (pt.x < -100.0f || pt.x > static_cast<float>(viewW) + 100.0f ||
                pt.y < -80.0f || pt.y > static_cast<float>(viewH) + 80.0f) continue;

            const uint32_t rarityCol = cargo.isEventSpawn
                ? renderer::PackColor(250, 198, 72, 255)
                : CargoRarityColorRgba(cargo.rarity);
            const char* rarityName = cargo.isEventSpawn ? "Event" : CargoRarityName(cargo.rarity);

            char valDistBuf[64]{};
            if (cargo.isEventSpawn || cargo.value < 0) {
                std::snprintf(valDistBuf, sizeof(valDistBuf), "%.0f m", cargo.distanceM);
            } else {
                char valBuf[32]{};
                FormatCurrency(cargo.value, valBuf, sizeof(valBuf));
                std::snprintf(valDistBuf, sizeof(valDistBuf), "%s  |  %.0f m", valBuf, cargo.distanceM);
            }

            const bool wantIcon = g_cfg.espCargoIcons && cargo.id[0] && EnsureCargoAtlas();
            const float iconSize = wantIcon ? 28.0f : 0.0f;
            const float titleW = renderer::MeasureTextWidth(cargo.label.data(), 0.74f);
            const float rareW = renderer::MeasureTextWidth(rarityName, 0.64f);
            const float sepW = renderer::MeasureTextWidth("  |  ", 0.64f);
            const float vdW = renderer::MeasureTextWidth(valDistBuf, 0.64f);
            const float textW = (std::max)(titleW, rareW + sepW + vdW);
            const float pillW = 10.0f + (iconSize > 0.0f ? iconSize + 7.0f : 0.0f) + textW + 8.0f;
            const float pillH = (std::max)(34.0f, iconSize + 8.0f);
            const float x = std::clamp(pt.x - pillW * 0.5f, 4.0f, (std::max)(4.0f, static_cast<float>(viewW) - pillW - 4.0f));
            const float y = std::clamp(pt.y - pillH * 0.5f, 4.0f, (std::max)(4.0f, static_cast<float>(viewH) - pillH - 4.0f));

            renderer::DrawRoundedRectFilled(x, y, pillW, pillH, 5.0f, renderer::PackColor(14, 17, 23, 224));
            renderer::DrawRoundedRectOutline(x, y, pillW, pillH, 5.0f, 1.0f, appearance::WithAlpha(rarityCol, 185));
            renderer::DrawRectFilled(x, y + 4.0f, 2.5f, pillH - 8.0f, rarityCol);

            float cx = x + 7.0f;
            if (iconSize > 0.0f) {
                if (DrawCargoIconById(cargo.id.data(), cx, y + (pillH - iconSize) * 0.5f, iconSize, iconSize)) {
                    cx += iconSize + 7.0f;
                }
            }
            renderer::DrawTextShadowed(cx, y + 4.0f, renderer::PackColor(240, 244, 248, 255), cargo.label.data(), 0.74f);
            renderer::DrawTextShadowed(cx, y + 19.0f, rarityCol, rarityName, 0.64f);
            renderer::DrawText(cx + rareW, y + 19.0f, renderer::PackColor(150, 158, 172, 235), "  |  ", 0.64f);
            renderer::DrawText(cx + rareW + sepW, y + 19.0f,
                cargo.isEventSpawn ? renderer::PackColor(250, 205, 92, 255) : renderer::PackColor(94, 216, 150, 255),
                valDistBuf, 0.64f);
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
