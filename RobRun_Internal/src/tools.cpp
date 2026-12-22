#include "tools.h"
#include "appearance.h"
#include "config.h"
#include "diagnostics.h"
#include "hook_engine.h"
#include "il2cpp.h"
#include "obf_str.h"
#include "offsets.h"
#include "renderer.h"
#include "world_esp.h"
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <vector>

namespace rr::tools {
namespace {

using UpdaterOnUpdateFn = void (*)(void*, const void*);
using BehaviourSetEnabledFn = void (*)(void*, bool, const void*);
using GetWorldCornersFn = void (*)(void*, void*, const void*);
using GetComponentInParentFn = void* (*)(void*, void*, bool, const void*);
using CanvasGetRenderModeFn = int32_t (*)(void*, const void*);
using CanvasGetWorldCameraFn = void* (*)(void*, const void*);
using ScreenGetIntFn = int32_t (*)(const void*);
using CameraGetIntFn = int32_t (*)(void*, const void*);
using CameraWorldToScreenFn = Vec3 (*)(void*, Vec3, const void*);
using GetGameObjectFn = void* (*)(void*, const void*);
using GameObjectGetBoolFn = bool (*)(void*, const void*);
using GetInvItemAssetsValueFn = int32_t (*)(void*, int32_t, int32_t, int32_t, const void*);
using CountBaseSellPriceFn = int32_t (*)(void*, int32_t, int32_t, int32_t, const void*);
using ArrayNewFn = void* (*)(il2cpp::Il2CppClass*, uintptr_t);
using GcHandleNewFn = uint32_t (*)(void*, bool);
using GcHandleFreeFn = void (*)(uint32_t);

struct SlotOverlayEntry {
    uintptr_t updaterKey = 0;
    float left = 0.0f;
    float top = 0.0f;
    float right = 0.0f;
    float bottom = 0.0f;
    int32_t sellPrice = -1;
    int32_t state = 0;
    bool isRevealSlot = false;
    ULONGLONG seenMs = 0;
    std::array<char, 80> itemId{};
};

struct MethodCacheEntry {
    il2cpp::Il2CppClass* klass = nullptr;
    const il2cpp::MethodInfo* getValue = nullptr;
    const il2cpp::MethodInfo* getStack = nullptr;
    const il2cpp::MethodInfo* getAmmo = nullptr;
    const il2cpp::MethodInfo* getDurability = nullptr;
    uint8_t probed = 0;
};

constexpr size_t kMaxMethodCache = 64;
constexpr size_t kMaxTrackedSlots = 256;
constexpr ULONGLONG kSlotStaleMs = 220ULL;

std::mutex g_initMutex;
std::mutex g_slotMutex;
std::vector<SlotOverlayEntry> g_slots;
std::array<MethodCacheEntry, kMaxMethodCache> g_methodCache{};
size_t g_methodCacheNext = 0;

std::atomic<UpdaterOnUpdateFn> g_origRevealUpdate{nullptr};
std::atomic<UpdaterOnUpdateFn> g_origItemUpdate{nullptr};
std::atomic<bool> g_installing{false};
std::atomic<bool> g_revealHooked{false};
std::atomic<bool> g_itemHooked{false};
std::atomic<bool> g_stopped{false};
std::atomic<uint64_t> g_callbacks{0};
std::atomic<uint64_t> g_revealed{0};
std::atomic<uint64_t> g_failures{0};
std::atomic<State> g_state{State::WaitingRuntime};
std::atomic<uintptr_t> g_lastOverlaySlot{0};

// Resolved runtime helpers (reset cleanly if GameAssembly image base changes).
struct RuntimeApis {
    uintptr_t base = 0;
    il2cpp::Il2CppClass* revealClass = nullptr;
    il2cpp::Il2CppClass* itemSlotClass = nullptr;
    const il2cpp::MethodInfo* revealOnUpdate = nullptr;
    const il2cpp::MethodInfo* itemOnUpdate = nullptr;

    const il2cpp::MethodInfo* behaviourSetEnabled = nullptr;
    const il2cpp::MethodInfo* rectGetWorldCorners = nullptr;
    const il2cpp::MethodInfo* compGetInParent = nullptr;
    const il2cpp::MethodInfo* compGetGameObject = nullptr;
    const il2cpp::MethodInfo* goActiveInHierarchy = nullptr;
    const il2cpp::MethodInfo* canvasGetRenderMode = nullptr;
    const il2cpp::MethodInfo* canvasGetWorldCamera = nullptr;
    const il2cpp::MethodInfo* screenGetWidth = nullptr;
    const il2cpp::MethodInfo* screenGetHeight = nullptr;
    const il2cpp::MethodInfo* cameraWorldToScreen = nullptr;
    const il2cpp::MethodInfo* cameraGetPixelWidth = nullptr;
    const il2cpp::MethodInfo* cameraGetPixelHeight = nullptr;
    const il2cpp::MethodInfo* getInvItemAssetsValue = nullptr;
    const il2cpp::MethodInfo* countBaseSellPrice = nullptr;

    void* canvasSysType = nullptr;
    il2cpp::Il2CppClass* vector3Class = nullptr;
    ArrayNewFn arrayNew = nullptr;
    GcHandleNewFn gcHandleNew = nullptr;
    GcHandleFreeFn gcHandleFree = nullptr;
    void* cornerArray = nullptr;
    uint32_t cornerGcHandle = 0;
    bool apisResolved = false;
};
RuntimeApis g_rt{};

#pragma pack(push, 8)
struct FallbackVec3Array {
    void* klass = nullptr;
    void* monitor = nullptr;
    void* bounds = nullptr;
    uint32_t maxLength = 4;
    uint32_t pad = 0;
    Vec3 elements[4]{};
};
#pragma pack(pop)
FallbackVec3Array g_fallbackCornerArray{};

bool RevealVisualEnabled() {
    return g_cfg.instantLootReveal && !g_stopped.load(std::memory_order_acquire) &&
        !g_unloadRequested.load(std::memory_order_acquire);
}

bool ItemValueOverlayEnabled() {
    return g_cfg.revealShowItemValue && !g_stopped.load(std::memory_order_acquire) &&
        !g_unloadRequested.load(std::memory_order_acquire);
}

bool AnyFeatureEnabled() {
    return (g_cfg.instantLootReveal || g_cfg.revealShowItemValue) &&
        !g_stopped.load(std::memory_order_acquire) &&
        !g_unloadRequested.load(std::memory_order_acquire);
}

bool HookedReady() {
    return g_revealHooked.load(std::memory_order_acquire) ||
           g_itemHooked.load(std::memory_order_acquire);
}

void ReleaseCornerArray() {
    if (g_rt.cornerGcHandle != 0 && g_rt.gcHandleFree) {
        g_rt.gcHandleFree(g_rt.cornerGcHandle);
    }
    g_rt.cornerGcHandle = 0;
    g_rt.cornerArray = nullptr;
}

void ResetRuntimeApisIfBaseChanged() {
    if (g_rt.base == il2cpp::g_api.base) return;
    ReleaseCornerArray();
    g_rt = {};
    g_rt.base = il2cpp::g_api.base;
    g_methodCache = {};
    g_methodCacheNext = 0;
    g_revealHooked.store(false, std::memory_order_release);
    g_itemHooked.store(false, std::memory_order_release);
    g_origRevealUpdate.store(nullptr, std::memory_order_release);
    g_origItemUpdate.store(nullptr, std::memory_order_release);
}

void ResolveRuntimeApis() {
    ResetRuntimeApisIfBaseChanged();
    if (g_rt.apisResolved || !il2cpp::g_api.initialized) return;

    HMODULE gameMod = il2cpp::g_api.base ? reinterpret_cast<HMODULE>(il2cpp::g_api.base) : nullptr;
    if (gameMod && !g_rt.arrayNew) {
        g_rt.arrayNew = reinterpret_cast<ArrayNewFn>(il2cpp::GetExportByName(gameMod, RR_S("il2cpp_array_new")));
        g_rt.gcHandleNew = reinterpret_cast<GcHandleNewFn>(il2cpp::GetExportByName(gameMod, RR_S("il2cpp_gchandle_new")));
        g_rt.gcHandleFree = reinterpret_cast<GcHandleFreeFn>(il2cpp::GetExportByName(gameMod, RR_S("il2cpp_gchandle_free")));
    }

    if (!g_rt.behaviourSetEnabled) {
        if (auto* behCls = il2cpp::FindClass(RR_S("UnityEngine.CoreModule.dll"), RR_S("UnityEngine"), RR_S("Behaviour"))) {
            g_rt.behaviourSetEnabled = il2cpp::FindMethod(behCls, RR_S("set_enabled"), 1);
        }
    }
    if (!g_rt.rectGetWorldCorners) {
        if (auto* rtCls = il2cpp::FindClass(RR_S("UnityEngine.CoreModule.dll"), RR_S("UnityEngine"), RR_S("RectTransform"))) {
            g_rt.rectGetWorldCorners = il2cpp::FindMethod(rtCls, RR_S("GetWorldCorners"), 1);
        }
    }
    if (!g_rt.compGetInParent || !g_rt.compGetGameObject) {
        if (auto* compCls = il2cpp::FindClass(RR_S("UnityEngine.CoreModule.dll"), RR_S("UnityEngine"), RR_S("Component"))) {
            if (!g_rt.compGetInParent) g_rt.compGetInParent = il2cpp::FindMethod(compCls, RR_S("GetComponentInParent"), 2);
            if (!g_rt.compGetGameObject) g_rt.compGetGameObject = il2cpp::FindMethod(compCls, RR_S("get_gameObject"), 0);
        }
    }
    if (!g_rt.goActiveInHierarchy) {
        if (auto* goCls = il2cpp::FindClass(RR_S("UnityEngine.CoreModule.dll"), RR_S("UnityEngine"), RR_S("GameObject"))) {
            g_rt.goActiveInHierarchy = il2cpp::FindMethod(goCls, RR_S("get_activeInHierarchy"), 0);
        }
    }
    if (!g_rt.canvasGetRenderMode || !g_rt.canvasSysType) {
        if (auto* canvasCls = il2cpp::FindClass(RR_S("UnityEngine.UIModule.dll"), RR_S("UnityEngine"), RR_S("Canvas"))) {
            if (!g_rt.canvasGetRenderMode) g_rt.canvasGetRenderMode = il2cpp::FindMethod(canvasCls, RR_S("get_renderMode"), 0);
            if (!g_rt.canvasGetWorldCamera) g_rt.canvasGetWorldCamera = il2cpp::FindMethod(canvasCls, RR_S("get_worldCamera"), 0);
            if (!g_rt.canvasSysType && il2cpp::g_api.class_get_type && il2cpp::g_api.type_get_object) {
                if (const auto* t = il2cpp::g_api.class_get_type(canvasCls)) {
                    g_rt.canvasSysType = il2cpp::g_api.type_get_object(t);
                }
            }
        }
    }
    if (!g_rt.screenGetWidth || !g_rt.screenGetHeight) {
        if (auto* screenCls = il2cpp::FindClass(RR_S("UnityEngine.CoreModule.dll"), RR_S("UnityEngine"), RR_S("Screen"))) {
            if (!g_rt.screenGetWidth) g_rt.screenGetWidth = il2cpp::FindMethod(screenCls, RR_S("get_width"), 0);
            if (!g_rt.screenGetHeight) g_rt.screenGetHeight = il2cpp::FindMethod(screenCls, RR_S("get_height"), 0);
        }
    }
    if (!g_rt.cameraWorldToScreen) {
        if (auto* camCls = il2cpp::FindClass(RR_S("UnityEngine.CoreModule.dll"), RR_S("UnityEngine"), RR_S("Camera"))) {
            g_rt.cameraWorldToScreen = il2cpp::FindMethod(camCls, RR_S("WorldToScreenPoint"), 1);
            g_rt.cameraGetPixelWidth = il2cpp::FindMethod(camCls, RR_S("get_pixelWidth"), 0);
            g_rt.cameraGetPixelHeight = il2cpp::FindMethod(camCls, RR_S("get_pixelHeight"), 0);
        }
    }
    if (!g_rt.vector3Class) {
        g_rt.vector3Class = il2cpp::FindClass(RR_S("UnityEngine.CoreModule.dll"), RR_S("UnityEngine"), RR_S("Vector3"));
    }
    if (!g_rt.getInvItemAssetsValue) {
        if (auto* realmCls = il2cpp::FindClass(RR_S("Models.dll"), RR_S("Models.Utils.Extensions"), RR_S("RealmAssetsValueExtensions"))) {
            g_rt.getInvItemAssetsValue = il2cpp::FindMethod(realmCls, RR_S("GetInventoryItemAssetsValue"), 4);
        }
    }
    if (!g_rt.countBaseSellPrice) {
        if (auto* traderCls = il2cpp::FindClass(RR_S("Models.dll"), RR_S("Models.References"), RR_S("TraderDescription"))) {
            g_rt.countBaseSellPrice = il2cpp::FindMethod(traderCls, RR_S("CountBaseSellPrice"), 4);
        }
    }

    if (g_rt.behaviourSetEnabled && g_rt.rectGetWorldCorners && g_rt.getInvItemAssetsValue) {
        g_rt.apisResolved = true;
    }
}

void* ResolveFn(const il2cpp::MethodInfo* method, uintptr_t rvaFallback) {
    if (void* ptr = il2cpp::GetMethodPointer(method)) return ptr;
    if (il2cpp::g_api.base && rvaFallback != 0) {
        return reinterpret_cast<void*>(il2cpp::g_api.base + rvaFallback);
    }
    return nullptr;
}

void* EnsureCornerArray() {
    if (g_rt.cornerArray) return g_rt.cornerArray;
    if (il2cpp::g_api.base && g_rt.vector3Class && g_rt.arrayNew) {
        void* arr = nullptr;
        if (il2cpp::RunGuarded([&]() { arr = g_rt.arrayNew(g_rt.vector3Class, 4); }) && arr) {
            if (g_rt.gcHandleNew) {
                uint32_t handle = 0;
                if (il2cpp::RunGuarded([&]() { handle = g_rt.gcHandleNew(arr, false); })) {
                    g_rt.cornerGcHandle = handle;
                }
            }
            g_rt.cornerArray = arr;
            return g_rt.cornerArray;
        }
    }
    if (!il2cpp::g_api.base) {
        g_fallbackCornerArray.maxLength = 4;
        g_rt.cornerArray = &g_fallbackCornerArray;
        return g_rt.cornerArray;
    }
    return nullptr;
}

il2cpp::Il2CppClass* ClassOf(void* obj) {
    il2cpp::Il2CppClass* klass = nullptr;
    il2cpp::SafeReadPtr(obj, reinterpret_cast<void**>(&klass));
    return klass;
}

MethodCacheEntry& CacheFor(il2cpp::Il2CppClass* klass) {
    for (auto& e : g_methodCache) {
        if (e.klass == klass) return e;
    }
    auto& slot = g_methodCache[g_methodCacheNext++ % g_methodCache.size()];
    slot = {};
    slot.klass = klass;
    return slot;
}

const il2cpp::MethodInfo* FindCachedMethod(void* obj, uint8_t kind) {
    il2cpp::Il2CppClass* klass = ClassOf(obj);
    if (!klass) return nullptr;
    auto& entry = CacheFor(klass);
    const uint8_t bit = static_cast<uint8_t>(1u << kind);
    const il2cpp::MethodInfo** slot = nullptr;
    const char* name = nullptr;
    switch (kind) {
        case 0: slot = &entry.getValue; break;
        case 1: slot = &entry.getStack; break;
        case 2: slot = &entry.getAmmo; break;
        case 3: slot = &entry.getDurability; break;
        default: return nullptr;
    }
    if (!(entry.probed & bit)) {
        entry.probed |= bit;
        switch (kind) {
            case 0: {
                const auto s = RR_S("get_Value");
                *slot = il2cpp::FindMethod(klass, s.c_str(), 0);
                break;
            }
            case 1: {
                const auto s = RR_S("get_StackModel");
                *slot = il2cpp::FindMethod(klass, s.c_str(), 0);
                break;
            }
            case 2: {
                const auto s = RR_S("get_AmmoModel");
                *slot = il2cpp::FindMethod(klass, s.c_str(), 0);
                break;
            }
            case 3: {
                const auto s = RR_S("get_DurabilityModel");
                *slot = il2cpp::FindMethod(klass, s.c_str(), 0);
                break;
            }
            default: break;
        }
    }
    (void)name;
    return *slot;
}

void* CallGetValuePtr(void* wrapperObj) {
    if (!wrapperObj) return nullptr;
    const auto* m = FindCachedMethod(wrapperObj, 0);
    using Fn = void* (*)(void*, const void*);
    auto fn = reinterpret_cast<Fn>(il2cpp::GetMethodPointer(m));
    if (!fn) return nullptr;
    void* out = nullptr;
    if (!il2cpp::RunGuarded([&]() { out = fn(wrapperObj, m); })) return nullptr;
    return out;
}

bool CallGetValueInt(void* wrapperObj, int32_t& outVal) {
    outVal = 0;
    if (!wrapperObj) return false;
    const auto* m = FindCachedMethod(wrapperObj, 0);
    using Fn = int32_t (*)(void*, const void*);
    auto fn = reinterpret_cast<Fn>(il2cpp::GetMethodPointer(m));
    if (!fn) return false;
    int32_t val = 0;
    if (!il2cpp::RunGuarded([&]() { val = fn(wrapperObj, m); })) return false;
    outVal = val;
    return true;
}

void* CallSlotSubmodel(void* slotModel, uint8_t kind) {
    if (!slotModel) return nullptr;
    const auto* m = FindCachedMethod(slotModel, kind);
    using Fn = void* (*)(void*, const void*);
    auto fn = reinterpret_cast<Fn>(il2cpp::GetMethodPointer(m));
    if (!fn) return nullptr;
    void* out = nullptr;
    if (!il2cpp::RunGuarded([&]() { out = fn(slotModel, m); })) return nullptr;
    return out;
}

bool ReadManagedAsciiId(void* enumDescObj, std::array<char, 80>& outId) {
    outId = {};
    if (!enumDescObj) return false;
    void* strObj = nullptr;
    if (!il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(enumDescObj) + offsets::field::EnumItem_Id, &strObj) || !strObj)
        return false;
    int32_t len = 0;
    if (!il2cpp::SafeRead<int32_t>(strObj, 0x10, &len) || len <= 0 || len >= static_cast<int32_t>(outId.size()))
        return false;
    std::array<uint16_t, 80> wide{};
    const auto* src = reinterpret_cast<const uint8_t*>(strObj) + 0x14;
    if (!il2cpp::RunGuarded([&]() { std::memcpy(wide.data(), src, static_cast<size_t>(len) * sizeof(uint16_t)); }))
        return false;
    for (int32_t i = 0; i < len; ++i) {
        const uint16_t ch = wide[static_cast<size_t>(i)];
        if (ch < 32 || ch > 126) { outId = {}; return false; }
        outId[static_cast<size_t>(i)] = static_cast<char>(ch);
    }
    outId[static_cast<size_t>(len)] = '\0';
    return true;
}

bool ComputeItemSellPrice(void* itemDesc, void* slotModel, int32_t& outPrice) {
    outPrice = -1;
    if (!itemDesc) return false;
    int32_t count = 1;
    int32_t ammo = 0;
    // CountBaseSellPrice takes used/lost durability (maxDurability - arg); default 0 = full value.
    int32_t durability = 0;
    if (slotModel) {
        int32_t val = 0;
        if (void* stack = CallSlotSubmodel(slotModel, 1)) {
            if (CallGetValueInt(stack, val) && val > 0) count = val;
        }
        if (void* ammoM = CallSlotSubmodel(slotModel, 2)) {
            if (CallGetValueInt(ammoM, val) && val >= 0) ammo = val;
        }
        if (void* durM = CallSlotSubmodel(slotModel, 3)) {
            if (CallGetValueInt(durM, val) && val >= 0) durability = val;
        }
    }

    if (auto fn = reinterpret_cast<GetInvItemAssetsValueFn>(
            ResolveFn(g_rt.getInvItemAssetsValue, offsets::rva::RealmAssetsValue_GetInvItemAssetsValue))) {
        int32_t price = -1;
        if (il2cpp::RunGuarded([&]() { price = fn(itemDesc, count, ammo, durability, g_rt.getInvItemAssetsValue); }) &&
            price >= 0) {
            outPrice = price;
            return true;
        }
    }
    if (auto fn = reinterpret_cast<CountBaseSellPriceFn>(
            ResolveFn(g_rt.countBaseSellPrice, offsets::rva::TraderDescription_CountBaseSellPrice))) {
        int32_t price = -1;
        if (il2cpp::RunGuarded([&]() { price = fn(itemDesc, count, ammo, durability, g_rt.countBaseSellPrice); }) &&
            price >= 0) {
            outPrice = price;
            return true;
        }
    }
    return false;
}

bool IsRectTransformActive(void* rectTransform) {
    if (!rectTransform || !il2cpp::UnityObjectAlive(rectTransform)) return false;
    auto getGo = reinterpret_cast<GetGameObjectFn>(ResolveFn(g_rt.compGetGameObject, 0));
    auto getActive = reinterpret_cast<GameObjectGetBoolFn>(ResolveFn(g_rt.goActiveInHierarchy, 0));
    if (!getGo || !getActive) return true; // test doubles without GameObject helpers remain active
    bool active = true;
    il2cpp::RunGuarded([&]() {
        if (void* go = getGo(rectTransform, g_rt.compGetGameObject)) {
            active = getActive(go, g_rt.goActiveInHierarchy);
        }
    });
    return active;
}

bool ComputeUiSlotRect(void* rectTransform, float& outLeft, float& outTop, float& outRight, float& outBottom) {
    outLeft = outTop = outRight = outBottom = 0.0f;
    if (!rectTransform) return false;
    auto getCorners = reinterpret_cast<GetWorldCornersFn>(
        ResolveFn(g_rt.rectGetWorldCorners, offsets::rva::RectTransform_GetWorldCorners));
    if (!getCorners) return false;

    void* arr = EnsureCornerArray();
    if (!arr) return false;
    if (!il2cpp::RunGuarded([&]() { getCorners(rectTransform, arr, g_rt.rectGetWorldCorners); }))
        return false;

    Vec3 corners[4]{};
    const auto* src = reinterpret_cast<const uint8_t*>(arr) + offsets::field::Array_Data;
    if (!il2cpp::RunGuarded([&]() { std::memcpy(corners, src, sizeof(corners)); }))
        return false;
    for (const auto& c : corners) {
        if (!std::isfinite(c.x) || !std::isfinite(c.y) || !std::isfinite(c.z)) return false;
    }

    const int dxgiW = renderer::GetScreenWidth();
    const int dxgiH = renderer::GetScreenHeight();
    if (dxgiW <= 0 || dxgiH <= 0) return false;

    int unityW = dxgiW;
    int unityH = dxgiH;
    if (auto getW = reinterpret_cast<ScreenGetIntFn>(ResolveFn(g_rt.screenGetWidth, offsets::rva::Screen_get_width))) {
        int32_t w = 0;
        if (il2cpp::RunGuarded([&]() { w = getW(g_rt.screenGetWidth); }) && w > 0) unityW = w;
    }
    if (auto getH = reinterpret_cast<ScreenGetIntFn>(ResolveFn(g_rt.screenGetHeight, offsets::rva::Screen_get_height))) {
        int32_t h = 0;
        if (il2cpp::RunGuarded([&]() { h = getH(g_rt.screenGetHeight); }) && h > 0) unityH = h;
    }

    int32_t renderMode = 0;
    void* worldCam = nullptr;
    if (g_rt.canvasSysType) {
        if (auto getParent = reinterpret_cast<GetComponentInParentFn>(
                ResolveFn(g_rt.compGetInParent, offsets::rva::Component_GetComponentInParent))) {
            void* canvas = nullptr;
            if (il2cpp::RunGuarded([&]() { canvas = getParent(rectTransform, g_rt.canvasSysType, true, g_rt.compGetInParent); }) &&
                canvas) {
                if (auto getMode = reinterpret_cast<CanvasGetRenderModeFn>(
                        ResolveFn(g_rt.canvasGetRenderMode, offsets::rva::Canvas_get_renderMode))) {
                    il2cpp::RunGuarded([&]() { renderMode = getMode(canvas, g_rt.canvasGetRenderMode); });
                }
                if (renderMode != 0) {
                    if (auto getCam = reinterpret_cast<CanvasGetWorldCameraFn>(
                            ResolveFn(g_rt.canvasGetWorldCamera, offsets::rva::Canvas_get_worldCamera))) {
                        il2cpp::RunGuarded([&]() { worldCam = getCam(canvas, g_rt.canvasGetWorldCamera); });
                    }
                }
            }
        }
    }

    float minX = corners[0].x, maxX = corners[0].x;
    float minY = corners[0].y, maxY = corners[0].y;
    float srcW = static_cast<float>(unityW);
    float srcH = static_cast<float>(unityH);

    if (renderMode == 0) {
        for (int i = 1; i < 4; ++i) {
            minX = (std::min)(minX, corners[i].x);
            maxX = (std::max)(maxX, corners[i].x);
            minY = (std::min)(minY, corners[i].y);
            maxY = (std::max)(maxY, corners[i].y);
        }
    } else {
        void* cam = worldCam ? worldCam : g_status.mainCamera;
        auto w2s = reinterpret_cast<CameraWorldToScreenFn>(
            ResolveFn(g_rt.cameraWorldToScreen, offsets::rva::Camera_WorldToScreenPoint));
        if (!cam || !w2s) return false;
        if (auto getCW = reinterpret_cast<CameraGetIntFn>(ResolveFn(g_rt.cameraGetPixelWidth, 0))) {
            int32_t cw = 0;
            if (il2cpp::RunGuarded([&]() { cw = getCW(cam, g_rt.cameraGetPixelWidth); }) && cw > 0)
                srcW = static_cast<float>(cw);
        }
        if (auto getCH = reinterpret_cast<CameraGetIntFn>(ResolveFn(g_rt.cameraGetPixelHeight, 0))) {
            int32_t ch = 0;
            if (il2cpp::RunGuarded([&]() { ch = getCH(cam, g_rt.cameraGetPixelHeight); }) && ch > 0)
                srcH = static_cast<float>(ch);
        }
        bool first = true;
        for (int i = 0; i < 4; ++i) {
            Vec3 pt{};
            if (!il2cpp::RunGuarded([&]() { pt = w2s(cam, corners[i], g_rt.cameraWorldToScreen); }))
                return false;
            if (!std::isfinite(pt.x) || !std::isfinite(pt.y) || !std::isfinite(pt.z) || pt.z <= 0.01f)
                return false;
            if (first) {
                minX = maxX = pt.x;
                minY = maxY = pt.y;
                first = false;
            } else {
                minX = (std::min)(minX, pt.x);
                maxX = (std::max)(maxX, pt.x);
                minY = (std::min)(minY, pt.y);
                maxY = (std::max)(maxY, pt.y);
            }
        }
    }

    const float scaleX = static_cast<float>(dxgiW) / srcW;
    const float scaleY = static_cast<float>(dxgiH) / srcH;
    outLeft = minX * scaleX;
    outRight = maxX * scaleX;
    outTop = (srcH - maxY) * scaleY;
    outBottom = (srcH - minY) * scaleY;
    if (outRight - outLeft < 8.0f || outBottom - outTop < 8.0f) return false;
    if (outRight <= 0.0f || outLeft >= static_cast<float>(dxgiW) ||
        outBottom <= 0.0f || outTop >= static_cast<float>(dxgiH)) return false;
    return true;
}

void SetRevealCoverVisual(void* backgroundBehaviour, bool hideCover) {
    if (!backgroundBehaviour) return;
    auto setEnabled = reinterpret_cast<BehaviourSetEnabledFn>(
        ResolveFn(g_rt.behaviourSetEnabled, offsets::rva::Behaviour_set_enabled));
    if (!setEnabled) return;
    const bool enableBg = !hideCover;
    il2cpp::RunGuarded([&]() { setEnabled(backgroundBehaviour, enableBg, g_rt.behaviourSetEnabled); });
}

void UpsertSlotEntry(const SlotOverlayEntry& entry) {
    std::lock_guard<std::mutex> lock(g_slotMutex);
    for (auto& existing : g_slots) {
        if (existing.updaterKey == entry.updaterKey) {
            existing = entry;
            return;
        }
    }
    if (g_slots.size() < kMaxTrackedSlots) {
        g_slots.push_back(entry);
    } else {
        auto oldest = std::min_element(g_slots.begin(), g_slots.end(),
            [](const SlotOverlayEntry& a, const SlotOverlayEntry& b) { return a.seenMs < b.seenMs; });
        *oldest = entry;
    }
}

void RemoveSlotEntry(uintptr_t key) {
    std::lock_guard<std::mutex> lock(g_slotMutex);
    g_slots.erase(
        std::remove_if(g_slots.begin(), g_slots.end(),
            [key](const SlotOverlayEntry& s) { return s.updaterKey == key; }),
        g_slots.end());
}

void* FindMatchingSlotModelForReveal(void* revealUpdater, void* currentItem) {
    void* directSlot = nullptr;
    if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(revealUpdater) + offsets::field::RevealSlotUpdater_SlotModel, &directSlot) &&
        directSlot && CallSlotSubmodel(directSlot, 1) != nullptr) {
        return directSlot;
    }
    int32_t slotIndex = -1;
    if (!g_status.battleModel ||
        !il2cpp::SafeRead<int32_t>(revealUpdater, offsets::field::RevealSlotUpdater_SlotIndex, &slotIndex) ||
        slotIndex < 0) {
        return directSlot;
    }
    void* dialog = nullptr;
    void* invModel = nullptr;
    void* slotsObj = nullptr;
    if (!il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(g_status.battleModel) + offsets::field::BattleModel_InventoryDialogModel, &dialog) || !dialog ||
        !il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(dialog) + offsets::field::InventoryDialog_CurrentInventory, &invModel) || !invModel ||
        !il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(invModel) + offsets::field::InventoryModel_Slots, &slotsObj) || !slotsObj) {
        return directSlot;
    }
    // InventoryModel._slots can be a Dictionary<int, InventorySlotModel> or List/Array.
    void* entries = nullptr;
    int32_t dictCount = 0;
    uint32_t cap = 0;
    if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(slotsObj) + offsets::field::Dict_Entries, &entries) && entries &&
        il2cpp::SafeRead<int32_t>(slotsObj, offsets::field::Dict_Count, &dictCount) && dictCount > 0 &&
        il2cpp::SafeRead<uint32_t>(entries, offsets::field::Array_Length, &cap) && cap > 0) {
        const uint32_t limit = (std::min)({static_cast<uint32_t>(dictCount), cap, 512u});
        const auto* base = reinterpret_cast<const uint8_t*>(entries) + offsets::field::Array_Data;
        for (uint32_t i = 0; i < limit; ++i) {
            const auto* entry = base + static_cast<size_t>(i) * offsets::field::DictIntObj_Stride;
            int32_t hash = -1, key = -1;
            void* val = nullptr;
            if (!il2cpp::SafeRead<int32_t>(entry, offsets::field::DictIntObj_EntryHash, &hash) || hash < 0 ||
                !il2cpp::SafeRead<int32_t>(entry, offsets::field::DictIntObj_EntryKey, &key) || key != slotIndex ||
                !il2cpp::SafeReadPtr(entry + offsets::field::DictIntObj_EntryValue, &val) || !val) {
                continue;
            }
            void* itemM = nullptr;
            if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(val) + offsets::field::InventorySlot_ItemModel, &itemM) &&
                itemM && CallGetValuePtr(itemM) == currentItem) {
                return val;
            }
        }
    }
    return directSlot;
}

void HookRevealSlotOnUpdate(void* self, const void* method) {
    while (g_installing.load(std::memory_order_acquire)) SwitchToThread();
    const auto orig = g_origRevealUpdate.load(std::memory_order_acquire);
    if (orig) orig(self, method);
    if (!self) return;
    ++g_callbacks;

    void* content = nullptr;
    void* revealView = nullptr;
    void* background = nullptr;
    if (il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(self) + offsets::field::RevealSlotUpdater_Content, &content) &&
        content) {
        revealView = CallGetValuePtr(content);
        if (revealView) {
            il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(revealView) + offsets::field::RevealView_Background, &background);
        }
    }

    int32_t state = 3;
    il2cpp::SafeRead<int32_t>(self, offsets::field::RevealSlotUpdater_State, &state);
    void* currentItem = nullptr;
    il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(self) + offsets::field::RevealSlotUpdater_CurrentItem, &currentItem);

    // Visual-only reveal: restore background cover whenever disabled or already revealed,
    // hide only while scanning/unrevealed (state < 3) without mutating RevealContainerModel or timers.
    const bool showRevealVisual = RevealVisualEnabled() && state < 3 && currentItem != nullptr;
    if (background) {
        SetRevealCoverVisual(background, showRevealVisual);
    }

    if (!AnyFeatureEnabled() || state >= 3 || !currentItem || !revealView) {
        RemoveSlotEntry(reinterpret_cast<uintptr_t>(self));
        if (!AnyFeatureEnabled()) {
            g_state.store(State::Disabled, std::memory_order_relaxed);
        }
        return;
    }

    void* rectTransform = nullptr;
    il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(revealView) + offsets::field::RevealView_SelfRectTransform, &rectTransform);
    if (!IsRectTransformActive(rectTransform)) {
        RemoveSlotEntry(reinterpret_cast<uintptr_t>(self));
        return;
    }

    float l = 0.0f, t = 0.0f, r = 0.0f, b = 0.0f;
    if (!ComputeUiSlotRect(rectTransform, l, t, r, b)) {
        ++g_failures;
        RemoveSlotEntry(reinterpret_cast<uintptr_t>(self));
        return;
    }

    SlotOverlayEntry entry{};
    entry.updaterKey = reinterpret_cast<uintptr_t>(self);
    entry.left = l;
    entry.top = t;
    entry.right = r;
    entry.bottom = b;
    entry.state = state;
    entry.isRevealSlot = true;
    entry.seenMs = GetTickCount64();
    ReadManagedAsciiId(currentItem, entry.itemId);

    void* slotModel = FindMatchingSlotModelForReveal(self, currentItem);
    ComputeItemSellPrice(currentItem, slotModel, entry.sellPrice);

    UpsertSlotEntry(entry);
    if (g_lastOverlaySlot.exchange(entry.updaterKey, std::memory_order_acq_rel) != entry.updaterKey) {
        ++g_revealed;
    }
    g_state.store(State::Active, std::memory_order_relaxed);
}

void HookItemSlotOnUpdate(void* self, const void* method) {
    while (g_installing.load(std::memory_order_acquire)) SwitchToThread();
    const auto orig = g_origItemUpdate.load(std::memory_order_acquire);
    if (orig) orig(self, method);
    if (!self) return;
    ++g_callbacks;

    if (!ItemValueOverlayEnabled()) {
        RemoveSlotEntry(reinterpret_cast<uintptr_t>(self));
        return;
    }

    void* slotModel = nullptr;
    void* currentItem = nullptr;
    void* dispContent = nullptr;
    il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(self) + offsets::field::CellsSlotUpdater_SlotModel, &slotModel);
    il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(self) + offsets::field::CellsSlotUpdater_CurrentItem, &currentItem);
    il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(self) + offsets::field::CellsSlotUpdater_DisposableContent, &dispContent);
    if (!currentItem || !dispContent) {
        RemoveSlotEntry(reinterpret_cast<uintptr_t>(self));
        return;
    }

    void* itemView = CallGetValuePtr(dispContent);
    void* rectTransform = nullptr;
    if (itemView) {
        il2cpp::SafeReadPtr(reinterpret_cast<const uint8_t*>(itemView) + offsets::field::CellsItemView_Transform, &rectTransform);
    }
    if (!IsRectTransformActive(rectTransform)) {
        RemoveSlotEntry(reinterpret_cast<uintptr_t>(self));
        return;
    }

    float l = 0.0f, t = 0.0f, r = 0.0f, b = 0.0f;
    if (!ComputeUiSlotRect(rectTransform, l, t, r, b)) {
        RemoveSlotEntry(reinterpret_cast<uintptr_t>(self));
        return;
    }

    int32_t sellPrice = -1;
    if (!ComputeItemSellPrice(currentItem, slotModel, sellPrice) || sellPrice < 0) {
        RemoveSlotEntry(reinterpret_cast<uintptr_t>(self));
        return;
    }

    SlotOverlayEntry entry{};
    entry.updaterKey = reinterpret_cast<uintptr_t>(self);
    entry.left = l;
    entry.top = t;
    entry.right = r;
    entry.bottom = b;
    entry.sellPrice = sellPrice;
    entry.state = 3;
    entry.isRevealSlot = false;
    entry.seenMs = GetTickCount64();
    ReadManagedAsciiId(currentItem, entry.itemId);
    UpsertSlotEntry(entry);
    g_state.store(State::Active, std::memory_order_relaxed);
}

bool InstallUpdaterHook(il2cpp::Il2CppClass* klass, const il2cpp::MethodInfo* method,
                        void* hookFn, void** origOut) {
    if (!klass || !method || !hookFn || !origOut) return false;
    if (*origOut) return true;
    // Prefer heap vtable slot hooks (protected-launch invariant); on direct launch
    // also update MethodInfo::methodPointer for direct non-virtual OnUpdate callers.
    bool ok = il2cpp::PatchClassVirtualSlot(klass, method, hookFn, origOut);
    if (!g_cfg.protectedLaunch) {
        ok |= il2cpp::SetMethodPointer(method, hookFn, origOut);
    }
    return ok && *origOut != nullptr;
}

void Unhook() {
    auto restore = [](il2cpp::Il2CppClass* klass, const il2cpp::MethodInfo* method, void* hookFn,
                      std::atomic<UpdaterOnUpdateFn>& origAtom, std::atomic<bool>& flag) {
        if (!flag.load(std::memory_order_acquire)) return;
        if (auto orig = origAtom.load(std::memory_order_acquire)) {
            if (method && !g_cfg.protectedLaunch) {
                void* dummy = nullptr;
                il2cpp::SetMethodPointer(method, reinterpret_cast<void*>(orig), &dummy);
            }
            if (klass && method) {
                void* slotOrig = reinterpret_cast<void*>(hookFn);
                il2cpp::PatchClassVirtualSlot(klass, method, reinterpret_cast<void*>(orig), &slotOrig);
            }
        }
        flag.store(false, std::memory_order_release);
    };
    restore(g_rt.revealClass, g_rt.revealOnUpdate, reinterpret_cast<void*>(&HookRevealSlotOnUpdate),
            g_origRevealUpdate, g_revealHooked);
    restore(g_rt.itemSlotClass, g_rt.itemOnUpdate, reinterpret_cast<void*>(&HookItemSlotOnUpdate),
            g_origItemUpdate, g_itemHooked);
    g_state.store(AnyFeatureEnabled() ? State::WaitingRuntime : State::Disabled, std::memory_order_relaxed);
}

void DrawTopLeftPriceBadge(float left, float top, float right, float bottom, int32_t sellPrice) {
    char buf[32]{};
    world_esp::FormatCurrency(sellPrice, buf, sizeof(buf));
    const float slotW = right - left;
    const float slotH = bottom - top;
    if (slotW < 18.0f || slotH < 14.0f) return;

    float scale = std::clamp(slotH / 56.0f, 0.52f, 0.74f);
    float textW = renderer::MeasureTextWidth(buf, scale);
    const float maxTextW = (std::max)(8.0f, slotW - 8.0f);
    if (textW > maxTextW && textW > 0.0f) {
        scale = (std::max)(0.40f, scale * (maxTextW / textW));
        textW = renderer::MeasureTextWidth(buf, scale);
    }
    const float textH = renderer::GetTextHeight(scale);

    const float padX = 3.0f;
    const float padY = 1.5f;
    const float bx = left + 2.0f;
    const float by = top + 2.0f;
    const float bw = (std::min)(slotW - 4.0f, textW + padX * 2.0f);
    const float bh = (std::min)(slotH - 4.0f, textH + padY * 2.0f);
    renderer::DrawRoundedRectFilled(bx, by, bw, bh, 3.0f, renderer::PackColor(10, 14, 19, 215));
    renderer::DrawTextShadowed(bx + padX, by + padY, renderer::PackColor(110, 238, 165, 255), buf, scale);
}

} // namespace

bool Initialize() {
    std::lock_guard<std::mutex> lock(g_initMutex);
    if (g_stopped.load(std::memory_order_acquire) || g_unloadRequested.load(std::memory_order_acquire))
        return false;
    if (!il2cpp::g_api.initialized) {
        g_state.store(State::WaitingRuntime, std::memory_order_relaxed);
        return false;
    }

    ResolveRuntimeApis();
    if (HookedReady()) {
        g_state.store(AnyFeatureEnabled() ? State::Ready : State::Disabled, std::memory_order_relaxed);
        return true;
    }
    if (!g_cfg.allowInlineFallbacks && !g_cfg.preferDataHooksOnly) {
        g_state.store(State::Unsupported, std::memory_order_relaxed);
        return false;
    }

    g_rt.revealClass = il2cpp::FindClass(
        RR_S("Battle.dll"), RR_S("Game.Battle.Inventory.Reveal"), RR_S("InventoryCellsRevealSlotUpdater"));
    g_rt.itemSlotClass = il2cpp::FindClass(
        RR_S("Battle.dll"), RR_S("Game.Battle.Inventory"), RR_S("InventoryCellsSlotUpdater"));
    if (g_rt.revealClass) {
        g_rt.revealOnUpdate = il2cpp::FindMethod(g_rt.revealClass, RR_S("OnUpdate"), 0);
    }
    if (g_rt.itemSlotClass) {
        g_rt.itemOnUpdate = il2cpp::FindMethod(g_rt.itemSlotClass, RR_S("OnUpdate"), 0);
    }
    if (!g_rt.revealOnUpdate && !g_rt.itemOnUpdate) {
        g_state.store(State::Unsupported, std::memory_order_relaxed);
        return false;
    }

    g_installing.store(true, std::memory_order_release);
    if (g_rt.revealClass && g_rt.revealOnUpdate) {
        void* orig = nullptr;
        if (InstallUpdaterHook(g_rt.revealClass, g_rt.revealOnUpdate,
                reinterpret_cast<void*>(&HookRevealSlotOnUpdate), &orig)) {
            g_origRevealUpdate.store(reinterpret_cast<UpdaterOnUpdateFn>(orig), std::memory_order_release);
            g_revealHooked.store(true, std::memory_order_release);
        } else {
            ++g_failures;
        }
    }
    if (g_rt.itemSlotClass && g_rt.itemOnUpdate) {
        void* orig = nullptr;
        if (InstallUpdaterHook(g_rt.itemSlotClass, g_rt.itemOnUpdate,
                reinterpret_cast<void*>(&HookItemSlotOnUpdate), &orig)) {
            g_origItemUpdate.store(reinterpret_cast<UpdaterOnUpdateFn>(orig), std::memory_order_release);
            g_itemHooked.store(true, std::memory_order_release);
        } else {
            ++g_failures;
        }
    }
    g_installing.store(false, std::memory_order_release);

    if (HookedReady()) {
        g_state.store(AnyFeatureEnabled() ? State::Ready : State::Disabled, std::memory_order_relaxed);
        return true;
    }
    g_state.store(State::Unsupported, std::memory_order_relaxed);
    return false;
}

void OnMainThreadTick() {
    if (g_stopped.load(std::memory_order_acquire) || g_unloadRequested.load(std::memory_order_acquire))
        return;

    if (AnyFeatureEnabled() && !HookedReady() && il2cpp::g_api.initialized) {
        static ULONGLONG s_lastAttempt = 0;
        const ULONGLONG now = GetTickCount64();
        if (s_lastAttempt == 0 || now - s_lastAttempt >= 1500ULL) {
            s_lastAttempt = now;
            Initialize();
        }
    } else if (!AnyFeatureEnabled()) {
        {
            std::lock_guard<std::mutex> lock(g_slotMutex);
            g_slots.clear();
        }
        if (g_cfg.protectedLaunch && HookedReady()) {
            Unhook();
        }
    }
}

void RenderOverlay() {
    if (!AnyFeatureEnabled()) return;

    std::vector<SlotOverlayEntry> frame;
    const ULONGLONG now = GetTickCount64();
    {
        std::lock_guard<std::mutex> lock(g_slotMutex);
        g_slots.erase(
            std::remove_if(g_slots.begin(), g_slots.end(),
                [now](const SlotOverlayEntry& s) { return now - s.seenMs > kSlotStaleMs; }),
            g_slots.end());
        if (g_slots.empty()) return;
        frame = g_slots;
    }

    const int screenW = renderer::GetScreenWidth();
    const int screenH = renderer::GetScreenHeight();
    if (screenW <= 0 || screenH <= 0) return;

    const bool drawIcons = RevealVisualEnabled();
    const bool drawPrices = ItemValueOverlayEnabled();

    // Draw unrevealed item thumbnails first, then prices on top. Deduplicate
    // overlapping item-slot / reveal-slot badges at the same cell coordinates
    // while preferring a stacked price from the underlying item slot if larger.
    std::vector<SlotOverlayEntry> uniquePriceSlots;
    uniquePriceSlots.reserve(frame.size());

    for (const auto& s : frame) {
        if (s.isRevealSlot && drawIcons && s.itemId[0] != '\0') {
            const float pad = (std::clamp)((s.right - s.left) * 0.10f, 3.0f, 8.0f);
            const float iw = (s.right - s.left) - pad * 2.0f;
            const float ih = (s.bottom - s.top) - pad * 2.0f;
            if (iw >= 8.0f && ih >= 8.0f) {
                world_esp::DrawItemIconById(s.itemId.data(), s.left + pad, s.top + pad, iw, ih, 0xFFFFFFFFu);
            }
        }
        if (!drawPrices || s.sellPrice < 0) continue;

        bool merged = false;
        for (auto& u : uniquePriceSlots) {
            if (std::fabs(u.left - s.left) < 4.0f && std::fabs(u.top - s.top) < 4.0f) {
                if (s.sellPrice > u.sellPrice) u.sellPrice = s.sellPrice;
                merged = true;
                break;
            }
        }
        if (!merged) uniquePriceSlots.push_back(s);
    }

    for (const auto& s : uniquePriceSlots) {
        DrawTopLeftPriceBadge(s.left, s.top, s.right, s.bottom, s.sellPrice);
    }
}

void ShutdownOnMainThread() {
    g_stopped.store(true, std::memory_order_release);
    if (g_cfg.protectedLaunch) {
        Unhook();
    }
    ReleaseCornerArray();
    {
        std::lock_guard<std::mutex> lock(g_slotMutex);
        g_slots.clear();
    }
    g_lastOverlaySlot.store(0, std::memory_order_release);
    g_state.store(State::Disabled, std::memory_order_relaxed);
}

Diagnostics GetDiagnostics() {
    return {
        HookedReady(),
        g_callbacks.load(std::memory_order_relaxed),
        g_revealed.load(std::memory_order_relaxed),
        g_failures.load(std::memory_order_relaxed),
        AnyFeatureEnabled() ? g_state.load(std::memory_order_relaxed) : State::Disabled
    };
}

const char* StateName(State state) {
    switch (state) {
        case State::Disabled: return "Disabled";
        case State::WaitingRuntime: return "Waiting for runtime";
        case State::Ready: return "Ready for inventory";
        case State::Active: return "Visual reveal active";
        case State::Unsupported: return "Overlay path unavailable";
        case State::InvalidData: return "Slot data unavailable";
    }
    return "Unknown";
}

} // namespace rr::tools
