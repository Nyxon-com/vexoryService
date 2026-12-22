#include "tools.h"
#include "config.h"
#include "hook_engine.h"
#include "il2cpp.h"
#include "offsets.h"
#include "renderer.h"
#include "world_esp.h"
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

namespace {
using rr::Vec3;
using rr::il2cpp::Il2CppClass;
using rr::il2cpp::MethodInfo;
using UpdaterFn = void (*)(void*, const void*);

struct Method {
    void* pointer = nullptr;
    const MethodInfo* ptr() const { return reinterpret_cast<const MethodInfo*>(this); }
};

struct Object {
    Il2CppClass* klass = nullptr;
    void* monitor = nullptr;
    std::array<unsigned char, 0x200> data{};
    void* ptr() { return this; }
    template <class T> void Set(size_t off, const T& val) {
        std::memcpy(reinterpret_cast<unsigned char*>(this) + off, &val, sizeof(val));
    }
    template <class T> T Get(size_t off) const {
        T val{};
        std::memcpy(&val, reinterpret_cast<const unsigned char*>(this) + off, sizeof(val));
        return val;
    }
};

struct DrawnBadge { float x, y, w, h; std::string text; };
struct DrawnIcon { std::string id; float x, y, w, h; };

int checks = 0;
int originalRevealCalls = 0;
int originalItemCalls = 0;
int behaviourCalls = 0;
bool lastBehaviourEnabled = true;
int lastUsedDur = -1;
bool exposeMetadata = false;
void* revealVtableSlot = nullptr;
void* itemVtableSlot = nullptr;

std::vector<DrawnBadge> g_badges;
std::vector<DrawnIcon> g_icons;
std::array<Vec3, 4> g_revealCorners{};
std::array<Vec3, 4> g_itemCorners{};

int revealClassToken = 0, itemClassToken = 0;
int behaviourClassToken = 0, rectClassToken = 0, screenClassToken = 0, realmClassToken = 0;
int contentClassToken = 0, slotClassToken = 0, stackClassToken = 0;

Method mRevealUpdate, mItemUpdate, mSetEnabled, mGetWorldCorners, mScreenW, mScreenH, mGetAssetsVal;
Method mContentGetVal, mSlotGetStack, mStackGetVal;

Object itemIdStr{}, itemDescObj{}, revealBgObj{}, revealRtObj{}, revealContentObj{}, revealViewObj{}, revealUpdaterObj{};
Object itemRtObj{}, itemDispContentObj{}, itemViewObj{}, itemSlotModelObj{}, stackModelObj{}, itemUpdaterObj{};

void Check(bool condition, const char* description) {
    ++checks;
    if (!condition) {
        std::fprintf(stderr, "FAIL: %s\n", description);
        std::exit(1);
    }
}

void SetManagedString(Object& obj, const char* text) {
    obj = {};
    const size_t n = std::strlen(text);
    obj.Set<int32_t>(0x10, static_cast<int32_t>(n));
    for (size_t i = 0; i < n; ++i) {
        obj.Set<uint16_t>(0x14 + i * 2, static_cast<uint16_t>(text[i]));
    }
}

void OriginalRevealOnUpdate(void* self, const void*) {
    ++originalRevealCalls;
    // Simulate original updater state without mutating externally.
    (void)self;
}

void OriginalItemOnUpdate(void* self, const void*) {
    ++originalItemCalls;
    (void)self;
}

void MockBehaviourSetEnabled(void*, bool enabled, const void*) {
    ++behaviourCalls;
    lastBehaviourEnabled = enabled;
}

void MockGetWorldCorners(void* rt, void* outArr, const void*) {
    auto* dst = reinterpret_cast<Vec3*>(reinterpret_cast<unsigned char*>(outArr) + rr::offsets::field::Array_Data);
    const auto& src = (rt == &revealRtObj) ? g_revealCorners : g_itemCorners;
    std::memcpy(dst, src.data(), sizeof(Vec3) * 4);
}

int32_t MockScreenW(const void*) { return 1920; }
int32_t MockScreenH(const void*) { return 1080; }

int32_t MockGetInvAssetsValue(void* desc, int32_t count, int32_t, int32_t usedDur, const void*) {
    lastUsedDur = usedDur;
    int32_t base = 1250 * count;
    if (desc == &itemDescObj && itemDescObj.Get<uint8_t>(rr::offsets::field::InventoryItemDesc_HasDurability)) {
        const int32_t maxDur = itemDescObj.Get<int32_t>(rr::offsets::field::InventoryItemDesc_Durability);
        if (maxDur > 0) {
            base = ((std::max)(0, maxDur - usedDur) * base) / maxDur;
        }
    }
    return base;
}

void* MockContentGetValue(void* wrapper, const void*) {
    if (wrapper == &revealContentObj) return &revealViewObj;
    if (wrapper == &itemDispContentObj) return &itemViewObj;
    return nullptr;
}

void* MockSlotGetStack(void*, const void*) { return &stackModelObj; }
int32_t MockStackGetVal(void*, const void*) { return 3; }

} // namespace

namespace rr::il2cpp {
Il2CppClass* FindClass(const char* image, const char* ns, const char* name) {
    if (!exposeMetadata) return nullptr;
    if (std::strcmp(image, "Battle.dll") == 0) {
        if (std::strcmp(ns, "Game.Battle.Inventory.Reveal") == 0 &&
            std::strcmp(name, "InventoryCellsRevealSlotUpdater") == 0)
            return reinterpret_cast<Il2CppClass*>(&revealClassToken);
        if (std::strcmp(ns, "Game.Battle.Inventory") == 0 &&
            std::strcmp(name, "InventoryCellsSlotUpdater") == 0)
            return reinterpret_cast<Il2CppClass*>(&itemClassToken);
    }
    if (std::strcmp(image, "UnityEngine.CoreModule.dll") == 0 && std::strcmp(ns, "UnityEngine") == 0) {
        if (std::strcmp(name, "Behaviour") == 0) return reinterpret_cast<Il2CppClass*>(&behaviourClassToken);
        if (std::strcmp(name, "RectTransform") == 0) return reinterpret_cast<Il2CppClass*>(&rectClassToken);
        if (std::strcmp(name, "Screen") == 0) return reinterpret_cast<Il2CppClass*>(&screenClassToken);
    }
    if (std::strcmp(image, "Models.dll") == 0 && std::strcmp(ns, "Models.Utils.Extensions") == 0 &&
        std::strcmp(name, "RealmAssetsValueExtensions") == 0) {
        return reinterpret_cast<Il2CppClass*>(&realmClassToken);
    }
    return nullptr;
}

const MethodInfo* FindMethod(Il2CppClass* klass, const char* name, int args) {
    if (!klass || !name) return nullptr;
    if (klass == reinterpret_cast<Il2CppClass*>(&revealClassToken) && std::strcmp(name, "OnUpdate") == 0 && args == 0)
        return mRevealUpdate.ptr();
    if (klass == reinterpret_cast<Il2CppClass*>(&itemClassToken) && std::strcmp(name, "OnUpdate") == 0 && args == 0)
        return mItemUpdate.ptr();
    if (klass == reinterpret_cast<Il2CppClass*>(&behaviourClassToken) && std::strcmp(name, "set_enabled") == 0 && args == 1)
        return mSetEnabled.ptr();
    if (klass == reinterpret_cast<Il2CppClass*>(&rectClassToken) && std::strcmp(name, "GetWorldCorners") == 0 && args == 1)
        return mGetWorldCorners.ptr();
    if (klass == reinterpret_cast<Il2CppClass*>(&screenClassToken)) {
        if (std::strcmp(name, "get_width") == 0 && args == 0) return mScreenW.ptr();
        if (std::strcmp(name, "get_height") == 0 && args == 0) return mScreenH.ptr();
    }
    if (klass == reinterpret_cast<Il2CppClass*>(&realmClassToken) && std::strcmp(name, "GetInventoryItemAssetsValue") == 0 && args == 4)
        return mGetAssetsVal.ptr();
    if (klass == reinterpret_cast<Il2CppClass*>(&contentClassToken) && std::strcmp(name, "get_Value") == 0 && args == 0)
        return mContentGetVal.ptr();
    if (klass == reinterpret_cast<Il2CppClass*>(&slotClassToken) && std::strcmp(name, "get_StackModel") == 0 && args == 0)
        return mSlotGetStack.ptr();
    if (klass == reinterpret_cast<Il2CppClass*>(&stackClassToken) && std::strcmp(name, "get_Value") == 0 && args == 0)
        return mStackGetVal.ptr();
    return nullptr;
}

void* GetMethodPointer(const MethodInfo* method) {
    return method ? *reinterpret_cast<void* const*>(method) : nullptr;
}
bool UnityObjectAlive(void* object) { return object != nullptr; }
void* GetExportByName(HMODULE, const char*) { return nullptr; }

bool SetMethodPointer(const MethodInfo* method, void* replacement, void** original) {
    if (g_cfg.protectedLaunch || !method || !replacement) return false;
    auto* m = const_cast<Method*>(reinterpret_cast<const Method*>(method));
    if (original && !*original) *original = m->pointer;
    m->pointer = replacement;
    return true;
}

bool PatchClassVirtualSlot(Il2CppClass* klass, const MethodInfo* method, void* replacement, void** original) {
    if (klass == reinterpret_cast<Il2CppClass*>(&revealClassToken) && method == mRevealUpdate.ptr() && revealVtableSlot)
        return rr::hooks::InstallPointerHook(&revealVtableSlot, replacement, original);
    if (klass == reinterpret_cast<Il2CppClass*>(&itemClassToken) && method == mItemUpdate.ptr() && itemVtableSlot)
        return rr::hooks::InstallPointerHook(&itemVtableSlot, replacement, original);
    return false;
}
} // namespace rr::il2cpp

namespace rr::renderer {
int GetScreenWidth() { return 1920; }
int GetScreenHeight() { return 1080; }
uint32_t PackColor(uint8_t r, uint8_t g, uint8_t b, uint8_t a) {
    return static_cast<uint32_t>(r) | (static_cast<uint32_t>(g) << 8) |
           (static_cast<uint32_t>(b) << 16) | (static_cast<uint32_t>(a) << 24);
}
void DrawRoundedRectFilled(float x, float y, float w, float h, float, uint32_t) {
    g_badges.push_back({x, y, w, h, ""});
}
void DrawTextShadowed(float, float, uint32_t, const char* text, float) {
    if (!g_badges.empty() && text) g_badges.back().text = text;
}
float MeasureTextWidth(const char* text, float scale) {
    return text ? static_cast<float>(std::strlen(text)) * 8.0f * scale : 0.0f;
}
float GetTextHeight(float scale) { return 14.0f * scale; }
} // namespace rr::renderer

namespace rr::world_esp {
bool DrawItemIconById(const char* itemId, float x, float y, float w, float h, uint32_t) {
    if (!itemId || !*itemId) return false;
    g_icons.push_back({itemId, x, y, w, h});
    return true;
}
void FormatCurrency(int64_t amount, char* out, size_t capacity) {
    std::snprintf(out, capacity, "$%lld", static_cast<long long>(amount));
}
} // namespace rr::world_esp

int main(int argc, char** argv) {
    using namespace rr;
    using namespace rr::tools;
    const bool vtableOnly = (argc == 2 && std::strcmp(argv[1], "--vtable") == 0);

    mRevealUpdate.pointer = reinterpret_cast<void*>(&OriginalRevealOnUpdate);
    mItemUpdate.pointer = reinterpret_cast<void*>(&OriginalItemOnUpdate);
    mSetEnabled.pointer = reinterpret_cast<void*>(&MockBehaviourSetEnabled);
    mGetWorldCorners.pointer = reinterpret_cast<void*>(&MockGetWorldCorners);
    mScreenW.pointer = reinterpret_cast<void*>(&MockScreenW);
    mScreenH.pointer = reinterpret_cast<void*>(&MockScreenH);
    mGetAssetsVal.pointer = reinterpret_cast<void*>(&MockGetInvAssetsValue);
    mContentGetVal.pointer = reinterpret_cast<void*>(&MockContentGetValue);
    mSlotGetStack.pointer = reinterpret_cast<void*>(&MockSlotGetStack);
    mStackGetVal.pointer = reinterpret_cast<void*>(&MockStackGetVal);

    revealVtableSlot = reinterpret_cast<void*>(&OriginalRevealOnUpdate);
    itemVtableSlot = reinterpret_cast<void*>(&OriginalItemOnUpdate);

    SetManagedString(itemIdStr, "Rc556M1");
    itemDescObj.Set<void*>(offsets::field::EnumItem_Id, &itemIdStr);
    itemDescObj.Set<int32_t>(offsets::field::InventoryItemDesc_Durability, 100);
    itemDescObj.Set<uint8_t>(offsets::field::InventoryItemDesc_HasDurability, 1);

    revealContentObj.klass = reinterpret_cast<Il2CppClass*>(&contentClassToken);
    revealViewObj.Set<void*>(offsets::field::RevealView_SelfRectTransform, &revealRtObj);
    revealViewObj.Set<void*>(offsets::field::RevealView_Background, &revealBgObj);
    revealUpdaterObj.Set<void*>(offsets::field::RevealSlotUpdater_Content, &revealContentObj);
    revealUpdaterObj.Set<void*>(offsets::field::RevealSlotUpdater_CurrentItem, &itemDescObj);
    revealUpdaterObj.Set<int32_t>(offsets::field::RevealSlotUpdater_State, 1);

    itemDispContentObj.klass = reinterpret_cast<Il2CppClass*>(&contentClassToken);
    itemViewObj.Set<void*>(offsets::field::CellsItemView_Transform, &itemRtObj);
    itemSlotModelObj.klass = reinterpret_cast<Il2CppClass*>(&slotClassToken);
    stackModelObj.klass = reinterpret_cast<Il2CppClass*>(&stackClassToken);
    itemUpdaterObj.Set<void*>(offsets::field::CellsSlotUpdater_SlotModel, &itemSlotModelObj);
    itemUpdaterObj.Set<void*>(offsets::field::CellsSlotUpdater_CurrentItem, &itemDescObj);
    itemUpdaterObj.Set<void*>(offsets::field::CellsSlotUpdater_DisposableContent, &itemDispContentObj);

    // Bottom-up UI corners: left=100, right=180 (w=80), Unity bottom=700 top=780 -> DXGI top=300..380
    g_revealCorners = {{{100.f, 700.f, 0.f}, {100.f, 780.f, 0.f}, {180.f, 780.f, 0.f}, {180.f, 700.f, 0.f}}};
    // Revealed item slot at (300, 300) size 80x80 DXGI coords -> Unity bottom=700 top=780
    g_itemCorners = {{{300.f, 700.f, 0.f}, {300.f, 780.f, 0.f}, {380.f, 780.f, 0.f}, {380.f, 700.f, 0.f}}};

    g_cfg.protectedLaunch = vtableOnly;
    g_cfg.preferDataHooksOnly = true;
    g_cfg.allowInlineFallbacks = !vtableOnly;
    g_cfg.instantLootReveal = true;
    g_cfg.revealShowItemValue = true;

    Check(!Initialize() && GetDiagnostics().state == State::WaitingRuntime,
        "runtime uninitialized stays waiting without modifying metadata");

    il2cpp::g_api.initialized = true;
    Check(!Initialize() && GetDiagnostics().state == State::Unsupported,
        "missing UI updater metadata fails safely without guessing RVAs");

    exposeMetadata = true;
    Check(Initialize() && GetDiagnostics().hooked && GetDiagnostics().state == State::Ready,
        "installs safe OnUpdate vtable/updater hooks");

    // 1. Fire unrevealed slot update
    reinterpret_cast<UpdaterFn>(revealVtableSlot)(&revealUpdaterObj, mRevealUpdate.ptr());
    Check(originalRevealCalls == 1 && behaviourCalls == 1 && !lastBehaviourEnabled,
        "unrevealed slot disables visual background cover cleanly");
    Check(revealUpdaterObj.Get<int32_t>(offsets::field::RevealSlotUpdater_State) == 1,
        "reveal state and server timers remain completely untouched");

    // 2. Fire revealed item slot update (different cell, count=3 -> $3750)
    reinterpret_cast<UpdaterFn>(itemVtableSlot)(&itemUpdaterObj, mItemUpdate.ptr());
    Check(originalItemCalls == 1, "item slot updater runs original Update unchanged");

    g_badges.clear();
    g_icons.clear();
    RenderOverlay();
    Check(g_icons.size() == 1 && g_icons[0].id == "Rc556M1",
        "unrevealed slot draws item icon while visually revealed");
    Check(g_badges.size() == 2 && g_badges[0].text == "$1250" && g_badges[1].text == "$3750",
        "top-left $value badges appear on both unrevealed and revealed items");
    Check(g_badges[0].x >= 100.f && g_badges[0].x <= 106.f && g_badges[0].y >= 300.f && g_badges[0].y <= 306.f,
        "item value badge is anchored strictly in the top-left corner of the slot");

    // 3. Deduplication check: overlapping itemSlot beats revealSlot price
    g_itemCorners = g_revealCorners;
    reinterpret_cast<UpdaterFn>(itemVtableSlot)(&itemUpdaterObj, mItemUpdate.ptr());
    g_badges.clear();
    RenderOverlay();
    Check(g_badges.size() == 1 && g_badges[0].text == "$3750",
        "overlapping reveal and item slots deduplicate to a single stacked price badge");

    // 4. Toggling instantLootReveal off restores background cover while preserving item value if still enabled
    g_cfg.instantLootReveal = false;
    reinterpret_cast<UpdaterFn>(revealVtableSlot)(&revealUpdaterObj, mRevealUpdate.ptr());
    Check(lastBehaviourEnabled, "disabling visual reveal restores dark background cover");
    g_badges.clear();
    g_icons.clear();
    RenderOverlay();
    Check(g_icons.empty() && g_badges.size() == 1,
        "disabling instant reveal hides icon overlay while keeping top-left item price");

    // 5. Compact 1x1 slot (46x46) adapts badge text scale instead of dropping the price,
    //    and durability items default to 0 used durability when DurabilityModel is absent.
    g_cfg.instantLootReveal = true;
    g_itemCorners = {{{300.f, 700.f, 0.f}, {300.f, 746.f, 0.f}, {346.f, 746.f, 0.f}, {346.f, 700.f, 0.f}}};
    reinterpret_cast<UpdaterFn>(itemVtableSlot)(&itemUpdaterObj, mItemUpdate.ptr());
    Check(lastUsedDur == 0, "durability item without DurabilityModel defaults to 0 used durability");
    g_badges.clear();
    RenderOverlay();
    Check(g_badges.size() == 2 && g_badges[1].text == "$3750",
        "compact 1x1 slot renders top-left price badge cleanly");

    ShutdownOnMainThread();
    hooks::RemoveAllHooks();
    Check(revealVtableSlot == reinterpret_cast<void*>(&OriginalRevealOnUpdate) &&
          itemVtableSlot == reinterpret_cast<void*>(&OriginalItemOnUpdate),
        "hook removal restores both slot updater vtable slots cleanly");

    std::printf("PASS: %d safe reveal + top-left value checks (%s)\n",
        checks, vtableOnly ? "vtable" : "direct");
    return 0;
}
