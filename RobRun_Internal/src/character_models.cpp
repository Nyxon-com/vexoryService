#include "character_models.h"
#include "character_models_data.inl"
#include "config.h"
#include "diagnostics.h"
#include "entity_pose.h"
#include "il2cpp.h"
#include "obf_str.h"
#include "third_party/stb_image.h"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <iterator>
#include <utility>

namespace rr::models {
namespace {

using il2cpp::Il2CppClass;
using il2cpp::MethodInfo;

constexpr uint32_t kArrayDataOffset = 0x20;   // Il2CppArray elements start here (verified in entity_pose.cpp)
constexpr uint32_t kListItems = 0x10;
constexpr uint32_t kListSize = 0x18;
constexpr uint32_t kMaxParts = 4;
constexpr uint32_t kMaxRenderers = 512;
constexpr ULONGLONG kHideReassertMs = 250;
constexpr ULONGLONG kResolveRetryMs = 2000;
constexpr ULONGLONG kFaultBackoffMs = 500;
constexpr float kPi = 3.14159265358979f;

struct Vector3f { float x, y, z; };
struct Vector2f { float x, y; };
struct Quaternionf { float x, y, z, w; };
struct Colorf { float r, g, b, a; };

// ---------------------------------------------------------------------------
// IL2CPP bindings. Everything is resolved from the loaded Unity assemblies at
// runtime; nothing here writes game memory or hooks game code.
// ---------------------------------------------------------------------------
struct Runtime {
    uintptr_t base = 0;
    bool resolved = false;
    ULONGLONG nextResolveMs = 0;

    void* (*objectNew)(Il2CppClass*) = nullptr;
    void* (*arrayNew)(Il2CppClass*, size_t) = nullptr;
    Il2CppClass* (*arrayClassGet)(Il2CppClass*, uint32_t) = nullptr;
    void* (*stringNew)(const char*) = nullptr;
    uint32_t (*handleNew)(void*, bool) = nullptr;
    void* (*handleGet)(uint32_t) = nullptr;
    void (*handleFree)(uint32_t) = nullptr;
    const MethodInfo* (*classGetMethods)(Il2CppClass*, void**) = nullptr;
    const char* (*methodGetName)(const MethodInfo*) = nullptr;
    uint32_t (*methodGetParamCount)(const MethodInfo*) = nullptr;
    const void* (*methodGetParam)(const MethodInfo*, uint32_t) = nullptr;
    Il2CppClass* (*classFromType)(const void*) = nullptr;

    Il2CppClass* stringClass = nullptr;
    Il2CppClass* int32Class = nullptr;
    Il2CppClass* singleClass = nullptr;
    Il2CppClass* byteClass = nullptr;
    Il2CppClass* booleanClass = nullptr;
    Il2CppClass* systemTypeClass = nullptr;

    Il2CppClass* gameObjectClass = nullptr;
    Il2CppClass* transformClass = nullptr;
    Il2CppClass* meshClass = nullptr;
    Il2CppClass* meshFilterClass = nullptr;
    Il2CppClass* meshRendererClass = nullptr;
    Il2CppClass* rendererClass = nullptr;
    Il2CppClass* materialClass = nullptr;
    Il2CppClass* shaderClass = nullptr;
    Il2CppClass* textureClass = nullptr;
    Il2CppClass* texture2dClass = nullptr;
    Il2CppClass* textureFormatClass = nullptr;
    Il2CppClass* unityObjectClass = nullptr;
    Il2CppClass* vector3Class = nullptr;
    Il2CppClass* vector2Class = nullptr;
    Il2CppClass* quaternionClass = nullptr;
    Il2CppClass* colorClass = nullptr;
    Il2CppClass* indexFormatClass = nullptr;
    Il2CppClass* filterModeClass = nullptr;
    Il2CppClass* textureWrapModeClass = nullptr;

    Il2CppClass* vector3Array = nullptr;
    Il2CppClass* vector2Array = nullptr;
    Il2CppClass* intArray = nullptr;
    Il2CppClass* byteArray = nullptr;

    const MethodInfo* goCtor = nullptr;
    const MethodInfo* goAddComponent = nullptr;
    const MethodInfo* goGetTransform = nullptr;
    const MethodInfo* goSetActive = nullptr;
    const MethodInfo* trSetPosition = nullptr;
    const MethodInfo* trSetRotation = nullptr;
    const MethodInfo* trSetLocalScale = nullptr;
    const MethodInfo* trGetRotation = nullptr;
    const MethodInfo* meshCtor = nullptr;
    const MethodInfo* meshSetVertices = nullptr;
    const MethodInfo* meshSetNormals = nullptr;
    const MethodInfo* meshSetUv = nullptr;
    const MethodInfo* meshSetTriangles = nullptr;
    const MethodInfo* meshRecalcBounds = nullptr;
    const MethodInfo* meshSetIndexFormat = nullptr;
    const MethodInfo* filterSetSharedMesh = nullptr;
    const MethodInfo* rendererSetSharedMaterial = nullptr;
    const MethodInfo* rendererGetSharedMaterial = nullptr;
    const MethodInfo* rendererSetForceRenderingOff = nullptr;
    const MethodInfo* materialCtor = nullptr;
    const MethodInfo* materialHasProperty = nullptr;
    const MethodInfo* materialSetTexture = nullptr;
    const MethodInfo* materialSetColor = nullptr;
    const MethodInfo* materialSetFloat = nullptr;
    const MethodInfo* materialGetShader = nullptr;
    const MethodInfo* shaderFind = nullptr;
    const MethodInfo* texture2dCtor = nullptr;
    const MethodInfo* textureLoadRaw = nullptr;
    const MethodInfo* textureApply = nullptr;
    const MethodInfo* textureSetFilterMode = nullptr;
    const MethodInfo* textureSetWrapMode = nullptr;
    const MethodInfo* objectDestroy = nullptr;
    const MethodInfo* objectDontDestroy = nullptr;
};
Runtime g_rt;

struct PartAsset {
    void* gameObject = nullptr;
    void* transform = nullptr;
    void* mesh = nullptr;
    void* material = nullptr;
    void* texture = nullptr;
    uint32_t gameObjectHandle = 0;
    uint32_t meshHandle = 0;
    uint32_t materialHandle = 0;
    uint32_t textureHandle = 0;
    bool built = false;
    bool shown = false;
};

struct ModelAsset {
    const generated::Model* def = nullptr;
    PartAsset parts[kMaxParts];
    uint32_t partCount = 0;
    bool built = false;
    bool buildFailed = false;
    ULONGLONG failedAtMs = 0;
};
ModelAsset g_models[2];   // slot 0 = selection 1 (Garamaraman), slot 1 = selection 2 (Sahur)

struct RendererMethodEntry {
    Il2CppClass* klass = nullptr;
    const MethodInfo* method = nullptr;
};
RendererMethodEntry g_rendererMethods[8];
size_t g_rendererMethodCount = 0;

// Main-thread state. Only touched from OnMainThreadTick / ShutdownOnMainThread.
DWORD g_ownerThread = 0;
bool g_hiddenApplied = false;             // we set forceRenderingOff=true and have not restored yet
void* g_hiddenCustomization = nullptr;    // comparison only; never dereferenced across frames
ULONGLONG g_lastHideMs = 0;
ULONGLONG g_nextTickMs = 0;
bool g_shutdownDone = true;
float g_spinAngle = 0.0f;
ULONGLONG g_lastSpinMs = 0;
bool g_spinWasActive = false;

// Render-thread readable diagnostics.
std::atomic<int> g_state{static_cast<int>(State::Disabled)};
std::atomic<int> g_selection{0};
std::atomic<uint32_t> g_partsShown{0};
std::atomic<uint32_t> g_renderersHidden{0};
std::atomic<bool> g_assetsReady{false};
std::atomic<const char*> g_detail{"Own character model."};

void SetState(State state, const char* detail) {
    g_state.store(static_cast<int>(state), std::memory_order_relaxed);
    g_detail.store(detail, std::memory_order_relaxed);
}

int ClampSelection(int value) {
    return value < 0 ? 0 : value >= kSelectionCount ? kSelectionCount - 1 : value;
}

template <typename T>
T ExportFn(const char* name) {
    return reinterpret_cast<T>(il2cpp::GetExportByName(
        reinterpret_cast<HMODULE>(il2cpp::g_api.base), name));
}

Il2CppClass* UnityClass(const char* name) {
    return il2cpp::FindClass(RR_S("UnityEngine.CoreModule.dll"), RR_S("UnityEngine"), name);
}

Il2CppClass* SystemClass(const char* name) {
    return il2cpp::FindClass(RR_S("mscorlib.dll"), RR_S("System"), name);
}

char g_missingMethod[96] = {};
bool g_missingMethodSet = false;

void NoteMissing(Il2CppClass* klass, const char* name) {
    if (g_missingMethodSet) return;
    g_missingMethodSet = true;
    const char* cls = klass && il2cpp::g_api.class_get_name ? il2cpp::g_api.class_get_name(klass) : nullptr;
    std::snprintf(g_missingMethod, sizeof(g_missingMethod), "%s.%s", cls ? cls : "?", name);
}

const MethodInfo* FindExact(Il2CppClass* klass, const char* name, uint32_t argc,
                            std::initializer_list<Il2CppClass*> params) {
    auto& r = g_rt;
    if (!klass || !r.classGetMethods || !r.methodGetName || !r.methodGetParamCount ||
        !r.methodGetParam || !r.classFromType) return nullptr;
    const MethodInfo* best = nullptr;
    uint32_t bestScore = 0;
    uint32_t candidates = 0;
    void* iter = nullptr;
    while (const MethodInfo* method = r.classGetMethods(klass, &iter)) {
        if (std::strcmp(r.methodGetName(method), name) != 0) continue;
        if (r.methodGetParamCount(method) != argc) continue;
        ++candidates;
        uint32_t score = 0;
        uint32_t index = 0;
        for (Il2CppClass* expected : params) {
            const void* type = r.methodGetParam(method, index++);
            Il2CppClass* actual = type ? r.classFromType(type) : nullptr;
            if (actual == expected) ++score;
        }
        if (score == argc) return method;
        if (!best || score > bestScore) { best = method; bestScore = score; }
    }
    // Accept a same-name/same-arity method when the lookup was unambiguous, or
    // when most value/reference argument classes already matched. This keeps
    // binding alive if class identity differs for an array/enum parameter.
    if (best && (candidates == 1 || (argc > 0 && bestScore * 2 >= argc))) return best;
    NoteMissing(klass, name);
    return nullptr;
}

const char* g_resolveFailure = nullptr;
char g_resolveDetail[192] = "Unity API bindings unavailable.";

bool ResolveFail(const char* stage) {
    g_resolveFailure = stage;
    if (g_missingMethodSet)
        std::snprintf(g_resolveDetail, sizeof(g_resolveDetail),
                      "Unity API bindings unavailable: missing %s", g_missingMethod);
    else
        std::snprintf(g_resolveDetail, sizeof(g_resolveDetail),
                      "Unity API bindings unavailable: %s", stage);
    return false;
}

bool ResolveRuntime() {
    auto& r = g_rt;
    r = {};
    g_resolveFailure = nullptr;
    g_missingMethodSet = false;
    g_missingMethod[0] = '\0';
    r.base = il2cpp::g_api.base;
    if (!r.base) return ResolveFail("GameAssembly base");

    r.objectNew = ExportFn<decltype(r.objectNew)>(RR_S("il2cpp_object_new"));
    r.arrayNew = ExportFn<decltype(r.arrayNew)>(RR_S("il2cpp_array_new"));
    r.arrayClassGet = ExportFn<decltype(r.arrayClassGet)>(RR_S("il2cpp_array_class_get"));
    r.stringNew = ExportFn<decltype(r.stringNew)>(RR_S("il2cpp_string_new"));
    r.handleNew = ExportFn<decltype(r.handleNew)>(RR_S("il2cpp_gchandle_new"));
    r.handleGet = ExportFn<decltype(r.handleGet)>(RR_S("il2cpp_gchandle_get_target"));
    r.handleFree = ExportFn<decltype(r.handleFree)>(RR_S("il2cpp_gchandle_free"));
    r.classGetMethods = ExportFn<decltype(r.classGetMethods)>(RR_S("il2cpp_class_get_methods"));
    r.methodGetName = ExportFn<decltype(r.methodGetName)>(RR_S("il2cpp_method_get_name"));
    r.methodGetParamCount = ExportFn<decltype(r.methodGetParamCount)>(RR_S("il2cpp_method_get_param_count"));
    r.methodGetParam = ExportFn<decltype(r.methodGetParam)>(RR_S("il2cpp_method_get_param"));
    r.classFromType = ExportFn<decltype(r.classFromType)>(RR_S("il2cpp_class_from_type"));
    if (!r.objectNew || !r.arrayNew || !r.arrayClassGet || !r.stringNew || !r.handleNew ||
        !r.handleGet || !r.handleFree || !r.classGetMethods || !r.methodGetName ||
        !r.methodGetParamCount || !r.methodGetParam || !r.classFromType) return ResolveFail(RR_S("il2cpp exports"));

    r.stringClass = SystemClass("String");
    r.int32Class = SystemClass("Int32");
    r.singleClass = SystemClass("Single");
    r.byteClass = SystemClass("Byte");
    r.booleanClass = SystemClass("Boolean");
    r.systemTypeClass = SystemClass("Type");

    r.gameObjectClass = UnityClass("GameObject");
    r.transformClass = UnityClass("Transform");
    r.meshClass = UnityClass("Mesh");
    r.meshFilterClass = UnityClass("MeshFilter");
    r.meshRendererClass = UnityClass("MeshRenderer");
    r.rendererClass = UnityClass("Renderer");
    r.materialClass = UnityClass(RR_S("Material"));
    r.shaderClass = UnityClass(RR_S("Shader"));
    r.textureClass = UnityClass(RR_S("Texture"));
    r.texture2dClass = UnityClass(RR_S("Texture2D"));
    r.textureFormatClass = UnityClass(RR_S("TextureFormat"));
    r.unityObjectClass = UnityClass(RR_S("Object"));
    r.vector3Class = UnityClass(RR_S("Vector3"));
    r.vector2Class = UnityClass(RR_S("Vector2"));
    r.quaternionClass = UnityClass(RR_S("Quaternion"));
    r.colorClass = UnityClass(RR_S("Color"));
    r.indexFormatClass = il2cpp::FindClass(RR_S("UnityEngine.CoreModule.dll"), RR_S("UnityEngine.Rendering"), RR_S("IndexFormat"));
    r.filterModeClass = UnityClass(RR_S("FilterMode"));
    r.textureWrapModeClass = UnityClass(RR_S("TextureWrapMode"));

    const std::pair<Il2CppClass*, const char*> classes[] = {
        {r.stringClass, RR_S("class System.String")}, {r.int32Class, RR_S("class System.Int32")},
        {r.singleClass, RR_S("class System.Single")}, {r.byteClass, RR_S("class System.Byte")},
        {r.booleanClass, RR_S("class System.Boolean")}, {r.systemTypeClass, RR_S("class System.Type")},
        {r.gameObjectClass, RR_S("class UnityEngine.GameObject")}, {r.transformClass, RR_S("class UnityEngine.Transform")},
        {r.meshClass, RR_S("class UnityEngine.Mesh")}, {r.meshFilterClass, RR_S("class UnityEngine.MeshFilter")},
        {r.meshRendererClass, RR_S("class UnityEngine.MeshRenderer")}, {r.rendererClass, RR_S("class UnityEngine.Renderer")},
        {r.materialClass, RR_S("class UnityEngine.Material")}, {r.shaderClass, RR_S("class UnityEngine.Shader")},
        {r.textureClass, RR_S("class UnityEngine.Texture")}, {r.texture2dClass, RR_S("class UnityEngine.Texture2D")},
        {r.textureFormatClass, RR_S("class UnityEngine.TextureFormat")}, {r.unityObjectClass, RR_S("class UnityEngine.Object")},
        {r.vector3Class, RR_S("class UnityEngine.Vector3")}, {r.vector2Class, RR_S("class UnityEngine.Vector2")},
        {r.quaternionClass, RR_S("class UnityEngine.Quaternion")}, {r.colorClass, RR_S("class UnityEngine.Color")},
        {r.indexFormatClass, RR_S("class UnityEngine.Rendering.IndexFormat")},
        {r.filterModeClass, RR_S("class UnityEngine.FilterMode")},
        {r.textureWrapModeClass, RR_S("class UnityEngine.TextureWrapMode")},
    };
    for (const auto& entry : classes) {
        if (!entry.first) return ResolveFail(entry.second);
    }

    r.vector3Array = r.arrayClassGet(r.vector3Class, 1);
    r.vector2Array = r.arrayClassGet(r.vector2Class, 1);
    r.intArray = r.arrayClassGet(r.int32Class, 1);
    r.byteArray = r.arrayClassGet(r.byteClass, 1);
    if (!r.vector3Array || !r.vector2Array || !r.intArray || !r.byteArray) return ResolveFail("array classes");

    r.goCtor = FindExact(r.gameObjectClass, RR_S(".ctor").c_str(), 1, {r.stringClass});
    r.goAddComponent = FindExact(r.gameObjectClass, RR_S("AddComponent").c_str(), 1, {r.systemTypeClass});
    r.goGetTransform = FindExact(r.gameObjectClass, RR_S("get_transform").c_str(), 0, {});
    r.goSetActive = FindExact(r.gameObjectClass, RR_S("SetActive").c_str(), 1, {r.booleanClass});
    r.trSetPosition = FindExact(r.transformClass, RR_S("set_position").c_str(), 1, {r.vector3Class});
    r.trSetRotation = FindExact(r.transformClass, RR_S("set_rotation").c_str(), 1, {r.quaternionClass});
    r.trSetLocalScale = FindExact(r.transformClass, RR_S("set_localScale").c_str(), 1, {r.vector3Class});
    r.trGetRotation = FindExact(r.transformClass, RR_S("get_rotation").c_str(), 0, {});
    r.meshCtor = FindExact(r.meshClass, RR_S(".ctor").c_str(), 0, {});
    r.meshSetVertices = FindExact(r.meshClass, RR_S("set_vertices").c_str(), 1, {r.vector3Array});
    r.meshSetNormals = FindExact(r.meshClass, RR_S("set_normals").c_str(), 1, {r.vector3Array});
    r.meshSetUv = FindExact(r.meshClass, RR_S("set_uv").c_str(), 1, {r.vector2Array});
    r.meshSetTriangles = FindExact(r.meshClass, RR_S("set_triangles").c_str(), 1, {r.intArray});
    r.meshRecalcBounds = FindExact(r.meshClass, RR_S("RecalculateBounds").c_str(), 0, {});
    r.meshSetIndexFormat = FindExact(r.meshClass, RR_S("set_indexFormat").c_str(), 1, {r.indexFormatClass});
    r.filterSetSharedMesh = FindExact(r.meshFilterClass, RR_S("set_sharedMesh").c_str(), 1, {r.meshClass});
    r.rendererSetSharedMaterial = FindExact(r.rendererClass, RR_S("set_sharedMaterial").c_str(), 1, {r.materialClass});
    r.rendererGetSharedMaterial = FindExact(r.rendererClass, RR_S("get_sharedMaterial").c_str(), 0, {});
    r.rendererSetForceRenderingOff = FindExact(r.rendererClass, RR_S("set_forceRenderingOff").c_str(), 1, {r.booleanClass});
    r.materialCtor = FindExact(r.materialClass, RR_S(".ctor").c_str(), 1, {r.shaderClass});
    r.materialHasProperty = FindExact(r.materialClass, RR_S("HasProperty").c_str(), 1, {r.stringClass});
    r.materialSetTexture = FindExact(r.materialClass, RR_S("SetTexture").c_str(), 2, {r.stringClass, r.textureClass});
    r.materialSetColor = FindExact(r.materialClass, RR_S("SetColor").c_str(), 2, {r.stringClass, r.colorClass});
    r.materialSetFloat = FindExact(r.materialClass, RR_S("SetFloat").c_str(), 2, {r.stringClass, r.singleClass});
    r.materialGetShader = FindExact(r.materialClass, RR_S("get_shader").c_str(), 0, {});
    r.shaderFind = FindExact(r.shaderClass, RR_S("Find").c_str(), 1, {r.stringClass});
    // LoadImage comes from UnityEngine.ImageConversionModule, which the shipped
    // metadata does not include (only EncodeToJPG survived stripping). The
    // baked JPEG bytes are decoded with stb_image and uploaded as raw RGBA32.
    r.texture2dCtor = FindExact(r.texture2dClass, RR_S(".ctor").c_str(), 4, {r.int32Class, r.int32Class, r.textureFormatClass, r.booleanClass});
    r.textureLoadRaw = FindExact(r.texture2dClass, RR_S("LoadRawTextureData").c_str(), 1, {r.byteArray});
    r.textureApply = FindExact(r.texture2dClass, RR_S("Apply").c_str(), 2, {r.booleanClass, r.booleanClass});
    // Declared on UnityEngine.Texture (base of Texture2D). Explicit Bilinear + Repeat.
    r.textureSetFilterMode = FindExact(r.textureClass, RR_S("set_filterMode").c_str(), 1, {r.filterModeClass});
    r.textureSetWrapMode = FindExact(r.textureClass, RR_S("set_wrapMode").c_str(), 1, {r.textureWrapModeClass});
    r.objectDestroy = FindExact(r.unityObjectClass, RR_S("Destroy").c_str(), 1, {r.unityObjectClass});
    r.objectDontDestroy = FindExact(r.unityObjectClass, RR_S("DontDestroyOnLoad").c_str(), 1, {r.unityObjectClass});

    const MethodInfo* required[] = {
        r.goCtor, r.goAddComponent, r.goGetTransform, r.goSetActive, r.trSetPosition,
        r.trSetRotation, r.trSetLocalScale, r.meshCtor, r.meshSetVertices, r.meshSetNormals,
        r.meshSetUv, r.meshSetTriangles, r.meshRecalcBounds, r.meshSetIndexFormat,
        r.filterSetSharedMesh, r.rendererSetSharedMaterial, r.rendererSetForceRenderingOff,
        r.materialCtor, r.materialHasProperty, r.materialSetTexture, r.materialSetColor,
        r.shaderFind, r.texture2dCtor, r.textureLoadRaw, r.textureApply,
        r.textureSetFilterMode, r.textureSetWrapMode, r.objectDestroy, r.objectDontDestroy
    };
    for (const MethodInfo* method : required) {
        if (!method || !il2cpp::GetMethodPointer(method)) return ResolveFail("required Unity method");
    }
    return true;
}

// ---------------------------------------------------------------------------
// Renderer hiding / restoring
// ---------------------------------------------------------------------------
// Applies forceRenderingOff to every renderer in the character customization
// view. Caller holds the fault guard. Returns the number of renderers touched.
uint32_t ApplyRendererFlag(void* customization, bool off) {
    auto& r = g_rt;
    Il2CppClass* klass = nullptr;
    if (!customization || !il2cpp::SafeReadPtr(customization, reinterpret_cast<void**>(&klass)) || !klass)
        return 0;
    const MethodInfo* getRenderers = nullptr;
    for (size_t i = 0; i < g_rendererMethodCount; ++i) {
        if (g_rendererMethods[i].klass == klass) { getRenderers = g_rendererMethods[i].method; break; }
    }
    if (!getRenderers) {
        getRenderers = il2cpp::FindMethod(klass, "GetRenderers", 0);
        if (!getRenderers) return 0;
        if (g_rendererMethodCount < std::size(g_rendererMethods))
            g_rendererMethods[g_rendererMethodCount++] = {klass, getRenderers};
    }
    auto getFn = reinterpret_cast<void* (*)(void*, const void*)>(il2cpp::GetMethodPointer(getRenderers));
    auto setFn = reinterpret_cast<void (*)(void*, bool, const void*)>(
        il2cpp::GetMethodPointer(r.rendererSetForceRenderingOff));
    if (!getFn || !setFn) return 0;

    void* list = nullptr;
    if (!il2cpp::RunGuarded([&]() { list = getFn(customization, getRenderers); }) || !list) return 0;
    void* items = nullptr;
    int32_t count = 0;
    if (!il2cpp::SafeRead<void*>(list, kListItems, &items) || !items) return 0;
    if (!il2cpp::SafeRead<int32_t>(list, kListSize, &count) || count <= 0) return 0;
    if (static_cast<uint32_t>(count) > kMaxRenderers) count = static_cast<int32_t>(kMaxRenderers);

    uint32_t applied = 0;
    const bool ok = il2cpp::RunGuarded([&]() {
        for (int32_t i = 0; i < count; ++i) {
            void* renderer = nullptr;
            if (!il2cpp::SafeRead<void*>(items, kArrayDataOffset + static_cast<uint32_t>(i) * sizeof(void*), &renderer) ||
                !renderer) continue;
            setFn(renderer, off, r.rendererSetForceRenderingOff);
            ++applied;
        }
    });
    return ok ? applied : 0;
}

void* SampleRendererMaterial(void* customization) {
    auto& r = g_rt;
    Il2CppClass* klass = nullptr;
    if (!customization || !il2cpp::SafeReadPtr(customization, reinterpret_cast<void**>(&klass)) || !klass)
        return nullptr;
    const MethodInfo* getRenderers = il2cpp::FindMethod(klass, "GetRenderers", 0);
    if (!getRenderers) return nullptr;
    auto getFn = reinterpret_cast<void* (*)(void*, const void*)>(il2cpp::GetMethodPointer(getRenderers));
    auto getMat = reinterpret_cast<void* (*)(void*, const void*)>(il2cpp::GetMethodPointer(r.rendererGetSharedMaterial));
    if (!getFn || !getMat) return nullptr;
    void* list = nullptr;
    if (!il2cpp::RunGuarded([&]() { list = getFn(customization, getRenderers); }) || !list) return nullptr;
    void* items = nullptr;
    int32_t count = 0;
    if (!il2cpp::SafeRead<void*>(list, kListItems, &items) || !items) return nullptr;
    if (!il2cpp::SafeRead<int32_t>(list, kListSize, &count) || count <= 0) return nullptr;
    if (count > 64) count = 64;
    for (int32_t i = 0; i < count; ++i) {
        void* renderer = nullptr;
        if (!il2cpp::SafeRead<void*>(items, kArrayDataOffset + static_cast<uint32_t>(i) * sizeof(void*), &renderer) ||
            !renderer) continue;
        void* material = nullptr;
        if (il2cpp::RunGuarded([&]() { material = getMat(renderer, r.rendererGetSharedMaterial); }) && material)
            return material;
    }
    return nullptr;
}

// ---------------------------------------------------------------------------
// Asset construction (all calls on the Unity main thread)
// ---------------------------------------------------------------------------
void* MakeString(const char* text) {
    return g_rt.stringNew ? g_rt.stringNew(text) : nullptr;
}

void* TypeObjectFor(Il2CppClass* klass) {
    if (!klass || !il2cpp::g_api.class_get_type || !il2cpp::g_api.type_get_object) return nullptr;
    const il2cpp::Il2CppType* type = il2cpp::g_api.class_get_type(klass);
    return type ? il2cpp::g_api.type_get_object(type) : nullptr;
}

void ReleasePart(PartAsset& part, bool destroyObjects) {
    auto& r = g_rt;
    if (destroyObjects && part.gameObject && r.objectDestroy) {
        auto destroy = reinterpret_cast<void (*)(void*, const void*)>(il2cpp::GetMethodPointer(r.objectDestroy));
        if (destroy) il2cpp::RunGuarded([&]() { destroy(part.gameObject, r.objectDestroy); });
    }
    if (r.handleFree) {
        for (uint32_t handle : {part.gameObjectHandle, part.meshHandle, part.materialHandle, part.textureHandle}) {
            if (handle) il2cpp::RunGuarded([&]() { r.handleFree(handle); });
        }
    }
    part = {};
}

void ReleaseModelAsset(int slot, bool destroyObjects) {
    ModelAsset& asset = g_models[slot];
    for (uint32_t i = 0; i < asset.partCount && i < kMaxParts; ++i) ReleasePart(asset.parts[i], destroyObjects);
    asset = {};
}

bool SetMaterialTextureIfPresent(void* material, const char* property, void* texture) {
    auto& r = g_rt;
    void* name = MakeString(property);
    if (!name) return false;
    auto has = reinterpret_cast<bool (*)(void*, void*, const void*)>(il2cpp::GetMethodPointer(r.materialHasProperty));
    auto set = reinterpret_cast<void (*)(void*, void*, void*, const void*)>(
        il2cpp::GetMethodPointer(r.materialSetTexture));
    if (!has || !set || !has(material, name, r.materialHasProperty)) return false;
    set(material, name, texture, r.materialSetTexture);
    return true;
}

bool SetMaterialColorIfPresent(void* material, const char* property, const Colorf& color) {
    auto& r = g_rt;
    void* name = MakeString(property);
    if (!name) return false;
    auto has = reinterpret_cast<bool (*)(void*, void*, const void*)>(il2cpp::GetMethodPointer(r.materialHasProperty));
    auto set = reinterpret_cast<void (*)(void*, void*, Colorf, const void*)>(
        il2cpp::GetMethodPointer(r.materialSetColor));
    if (!has || !set || !has(material, name, r.materialHasProperty)) return false;
    set(material, name, color, r.materialSetColor);
    return true;
}

void SetMaterialFloatIfPresent(void* material, const char* property, float value) {
    auto& r = g_rt;
    if (!material || !property || !r.materialSetFloat) return;
    il2cpp::RunGuarded([&]() {
        void* name = MakeString(property);
        if (!name) return;
        auto has = reinterpret_cast<bool (*)(void*, void*, const void*)>(il2cpp::GetMethodPointer(r.materialHasProperty));
        auto set = reinterpret_cast<void (*)(void*, void*, float, const void*)>(
            il2cpp::GetMethodPointer(r.materialSetFloat));
        if (!has || !set || !has(material, name, r.materialHasProperty)) return;
        set(material, name, value, r.materialSetFloat);
    });
}

void* FindModelShader(void* sampleMaterial) {
    auto& r = g_rt;
    auto find = reinterpret_cast<void* (*)(void*, const void*)>(il2cpp::GetMethodPointer(r.shaderFind));
    if (find) {
        auto tryShader = [&](const char* candidate) -> void* {
            void* name = MakeString(candidate);
            void* shader = nullptr;
            return (name && il2cpp::RunGuarded([&]() { shader = find(name, r.shaderFind); }) && shader) ? shader : nullptr;
        };
        if (void* s = tryShader(RR_S("Universal Render Pipeline/Lit"))) return s;
        if (void* s = tryShader(RR_S("Universal Render Pipeline/Simple Lit"))) return s;
        if (void* s = tryShader(RR_S("Universal Render Pipeline/Unlit"))) return s;
        if (void* s = tryShader(RR_S("Sprites/Default"))) return s;
        if (void* s = tryShader(RR_S("Standard"))) return s;
        if (void* s = tryShader(RR_S("Unlit/Texture"))) return s;
    }
    if (sampleMaterial && r.materialGetShader) {
        auto getShader = reinterpret_cast<void* (*)(void*, const void*)>(
            il2cpp::GetMethodPointer(r.materialGetShader));
        void* shader = nullptr;
        if (getShader && il2cpp::RunGuarded([&]() { shader = getShader(sampleMaterial, r.materialGetShader); }))
            return shader;
    }
    return nullptr;
}

const char* g_buildStage = "start";
char g_buildDetail[160] = "Model build failed.";

bool BuildPart(const generated::Part& def, PartAsset& out, void* sampleMaterial, bool clampWrap, float smoothness) {
    auto& r = g_rt;
    g_buildStage = "validate part";
    if (!def.vertices || !def.indices || !def.texture || def.vertexCount == 0 || def.indexCount < 3 ||
        def.vertexCount > 200000 || def.indexCount > 600000 || def.textureSize == 0 ||
        def.textureWidth == 0 || def.textureHeight == 0) return false;

    // --- vertex / index arrays -------------------------------------------------
    g_buildStage = "vertex arrays";
    // il2cpp_array_new takes the ELEMENT class (the array class is only used for method signatures).
    void* positions = r.arrayNew(r.vector3Class, def.vertexCount);
    void* normals = r.arrayNew(r.vector3Class, def.vertexCount);
    void* uvs = r.arrayNew(r.vector2Class, def.vertexCount);
    void* indices = r.arrayNew(r.int32Class, def.indexCount);
    if (!positions || !normals || !uvs || !indices) return false;
    auto* pDst = reinterpret_cast<Vector3f*>(reinterpret_cast<uint8_t*>(positions) + kArrayDataOffset);
    auto* nDst = reinterpret_cast<Vector3f*>(reinterpret_cast<uint8_t*>(normals) + kArrayDataOffset);
    auto* uDst = reinterpret_cast<Vector2f*>(reinterpret_cast<uint8_t*>(uvs) + kArrayDataOffset);
    auto* iDst = reinterpret_cast<int32_t*>(reinterpret_cast<uint8_t*>(indices) + kArrayDataOffset);
    for (uint32_t i = 0; i < def.vertexCount; ++i) {
        const float* src = def.vertices + static_cast<size_t>(i) * 8;
        pDst[i] = {src[0], src[1], src[2]};
        nDst[i] = {src[3], src[4], src[5]};
        uDst[i] = {src[6], src[7]};
    }
    for (uint32_t i = 0; i < def.indexCount; ++i) iDst[i] = static_cast<int32_t>(def.indices[i]);

    // --- mesh ------------------------------------------------------------------
    g_buildStage = "mesh create";
    void* mesh = r.objectNew(r.meshClass);
    if (!mesh) return false;
    out.mesh = mesh;
    out.meshHandle = r.handleNew(mesh, true);
    if (!out.meshHandle) return false;
    auto meshCtor = reinterpret_cast<void (*)(void*, const void*)>(il2cpp::GetMethodPointer(r.meshCtor));
    auto setIndexFormat = reinterpret_cast<void (*)(void*, int, const void*)>(
        il2cpp::GetMethodPointer(r.meshSetIndexFormat));
    auto setVertices = reinterpret_cast<void (*)(void*, void*, const void*)>(
        il2cpp::GetMethodPointer(r.meshSetVertices));
    auto setNormals = reinterpret_cast<void (*)(void*, void*, const void*)>(
        il2cpp::GetMethodPointer(r.meshSetNormals));
    auto setUvs = reinterpret_cast<void (*)(void*, void*, const void*)>(il2cpp::GetMethodPointer(r.meshSetUv));
    auto setTriangles = reinterpret_cast<void (*)(void*, void*, const void*)>(
        il2cpp::GetMethodPointer(r.meshSetTriangles));
    auto recalcBounds = reinterpret_cast<void (*)(void*, const void*)>(
        il2cpp::GetMethodPointer(r.meshRecalcBounds));
    bool meshOk = false;
    il2cpp::RunGuarded([&]() {
        meshCtor(mesh, r.meshCtor);
        if (setIndexFormat && def.vertexCount > 65535u) {
            setIndexFormat(mesh, 1, r.meshSetIndexFormat);   // IndexFormat.UInt32 when vertices > 65k
        }
        setVertices(mesh, positions, r.meshSetVertices);
        setNormals(mesh, normals, r.meshSetNormals);
        setUvs(mesh, uvs, r.meshSetUv);
        setTriangles(mesh, indices, r.meshSetTriangles);
        recalcBounds(mesh, r.meshRecalcBounds);
        meshOk = true;
    });
    if (!meshOk) return false;

    // --- texture ---------------------------------------------------------------
    // The shipped IL2CPP metadata has no ImageConversion.LoadImage, so decode the
    // baked JPEG here and upload raw RGBA32 pixels through Texture2D.
    g_buildStage = "texture decode";
    void* texture = r.objectNew(r.texture2dClass);
    if (!texture) return false;
    out.texture = texture;
    out.textureHandle = r.handleNew(texture, true);
    if (!out.textureHandle) return false;
    auto texCtor = reinterpret_cast<void (*)(void*, int, int, int, bool, const void*)>(
        il2cpp::GetMethodPointer(r.texture2dCtor));
    auto loadRaw = reinterpret_cast<void (*)(void*, void*, const void*)>(
        il2cpp::GetMethodPointer(r.textureLoadRaw));
    auto apply = reinterpret_cast<void (*)(void*, bool, bool, const void*)>(
        il2cpp::GetMethodPointer(r.textureApply));

    int width = 0, height = 0, sourceChannels = 0;
    unsigned char* decoded = stbi_load_from_memory(def.texture, static_cast<int>(def.textureSize),
                                                   &width, &height, &sourceChannels, 4);
    if (!decoded) return false;
    const size_t pixelBytes = static_cast<size_t>(width) * static_cast<size_t>(height) * 4u;
    bool textureOk = false;
    g_buildStage = "texture upload";
    if (width > 0 && height > 0 &&
        static_cast<uint32_t>(width) == def.textureWidth &&
        static_cast<uint32_t>(height) == def.textureHeight &&
        width <= 4096 && height <= 4096) {
        void* bytes = r.arrayNew(r.byteClass, pixelBytes);
        if (bytes) {
            auto* dst = reinterpret_cast<uint8_t*>(bytes) + kArrayDataOffset;
            // stb returns top-down rows; Texture2D raw data is bottom-up (UV v=0 at row 0).
            const size_t rowBytes = static_cast<size_t>(width) * 4u;
            for (int y = 0; y < height; ++y)
                std::memcpy(dst + static_cast<size_t>(height - 1 - y) * rowBytes,
                            decoded + static_cast<size_t>(y) * rowBytes, rowBytes);
            il2cpp::RunGuarded([&]() {
                // LoadRawTextureData only provides mip 0 bytes; disable mipChain and
                // mip regeneration so Unity never reads past the 1-mip buffer on Apply.
                texCtor(texture, width, height, 4 /* TextureFormat.RGBA32 */, false /* mipChain */, r.texture2dCtor);
                auto setFilterMode = reinterpret_cast<void (*)(void*, int, const void*)>(
                    il2cpp::GetMethodPointer(r.textureSetFilterMode));
                auto setWrapMode = reinterpret_cast<void (*)(void*, int, const void*)>(
                    il2cpp::GetMethodPointer(r.textureSetWrapMode));
                if (setFilterMode) setFilterMode(texture, 1 /* FilterMode.Bilinear */, r.textureSetFilterMode);
                if (setWrapMode) setWrapMode(texture, clampWrap ? 1 /* Clamp */ : 0 /* Repeat */, r.textureSetWrapMode);
                loadRaw(texture, bytes, r.textureLoadRaw);
                apply(texture, false /* updateMipmaps */, false, r.textureApply);
                textureOk = true;
            });
        }
    }
    stbi_image_free(decoded);
    if (!textureOk) return false;

    // --- material --------------------------------------------------------------
    static char stageBuf[48]{};
    const auto setStage = [&](const char* s) {
        std::snprintf(stageBuf, sizeof(stageBuf), "%s", s);
        g_buildStage = stageBuf;
    };
    setStage(RR_S("shader lookup"));
    void* shader = FindModelShader(sampleMaterial);
    if (!shader) return false;
    setStage(RR_S("material create"));
    void* material = r.objectNew(r.materialClass);
    if (!material) return false;
    out.material = material;
    out.materialHandle = r.handleNew(material, true);
    if (!out.materialHandle) return false;
    auto materialCtor = reinterpret_cast<void (*)(void*, void*, const void*)>(
        il2cpp::GetMethodPointer(r.materialCtor));
    materialCtor(material, shader, r.materialCtor);
    if (!SetMaterialTextureIfPresent(material, RR_S("_BaseMap"), texture))
        SetMaterialTextureIfPresent(material, RR_S("_MainTex"), texture);
    const Colorf white{1.0f, 1.0f, 1.0f, 1.0f};
    if (!SetMaterialColorIfPresent(material, RR_S("_BaseColor"), white))
        SetMaterialColorIfPresent(material, RR_S("_Color"), white);
    SetMaterialFloatIfPresent(material, RR_S("_Smoothness"), smoothness);
    SetMaterialFloatIfPresent(material, RR_S("_Glossiness"), smoothness);
    SetMaterialFloatIfPresent(material, RR_S("_Metallic"), 0.0f);
    SetMaterialFloatIfPresent(material, RR_S("_SpecularHighlights"), 0.25f);
    SetMaterialFloatIfPresent(material, RR_S("_EnvironmentReflections"), 0.0f);

    // --- game object -----------------------------------------------------------
    setStage(RR_S("game object create"));
    void* go = r.objectNew(r.gameObjectClass);
    if (!go) return false;
    out.gameObject = go;
    out.gameObjectHandle = r.handleNew(go, true);
    if (!out.gameObjectHandle) return false;
    auto goCtor = reinterpret_cast<void (*)(void*, void*, const void*)>(il2cpp::GetMethodPointer(r.goCtor));
    void* objectName = MakeString("RR_ModelSwap");
    if (!objectName) return false;
    goCtor(go, objectName, r.goCtor);
    // Root-level objects die with their scene on map/lobby transitions unless marked persistent.
    auto dontDestroy = reinterpret_cast<void (*)(void*, const void*)>(
        il2cpp::GetMethodPointer(r.objectDontDestroy));
    dontDestroy(go, r.objectDontDestroy);

    auto addComponent = reinterpret_cast<void* (*)(void*, void*, const void*)>(
        il2cpp::GetMethodPointer(r.goAddComponent));
    auto filterSetMesh = reinterpret_cast<void (*)(void*, void*, const void*)>(
        il2cpp::GetMethodPointer(r.filterSetSharedMesh));
    auto rendererSetMaterial = reinterpret_cast<void (*)(void*, void*, const void*)>(
        il2cpp::GetMethodPointer(r.rendererSetSharedMaterial));
    auto getTransform = reinterpret_cast<void* (*)(void*, const void*)>(
        il2cpp::GetMethodPointer(r.goGetTransform));
    auto setActive = reinterpret_cast<void (*)(void*, bool, const void*)>(
        il2cpp::GetMethodPointer(r.goSetActive));
    auto setLocalScale = reinterpret_cast<void (*)(void*, Vector3f, const void*)>(
        il2cpp::GetMethodPointer(r.trSetLocalScale));

    g_buildStage = "components";
    void* filterType = TypeObjectFor(r.meshFilterClass);
    if (!filterType) return false;
    void* filter = addComponent(go, filterType, r.goAddComponent);
    if (!filter) return false;
    filterSetMesh(filter, mesh, r.filterSetSharedMesh);

    void* rendererType = TypeObjectFor(r.meshRendererClass);
    if (!rendererType) return false;
    void* renderer = addComponent(go, rendererType, r.goAddComponent);
    if (!renderer) return false;
    rendererSetMaterial(renderer, material, r.rendererSetSharedMaterial);

    out.transform = getTransform(go, r.goGetTransform);
    if (!out.transform) return false;
    setLocalScale(out.transform, {1.0f, 1.0f, 1.0f}, r.trSetLocalScale);
    setActive(go, false, r.goSetActive);
    out.built = true;
    return true;
}

void BuildModelAsset(int slot, void* sampleMaterial) {
    ModelAsset& asset = g_models[slot];
    if (asset.built) return;
    asset = {};
    asset.def = slot == 0 ? &generated::kGaram : &generated::kSahur;
    asset.partCount = (std::min)(asset.def->partCount, kMaxParts);
    bool ok = true;
    const bool clampWrap = (slot == 1);
    const float smoothness = (slot == 1) ? 0.06f : 0.25f;
    if (!il2cpp::RunGuarded([&]() {
        for (uint32_t i = 0; i < asset.partCount; ++i) {
            if (!BuildPart(asset.def->parts[i], asset.parts[i], sampleMaterial, clampWrap, smoothness)) { ok = false; break; }
        }
    })) ok = false;
    if (ok && asset.partCount > 0) {
        asset.built = true;
        diagnostics::Log("Models: built %s (%u parts)", asset.def->name, asset.partCount);
    } else {
        std::snprintf(g_buildDetail, sizeof(g_buildDetail), "Model build failed: %s at %s",
                      asset.def ? asset.def->name : "model", g_buildStage);
        for (uint32_t i = 0; i < asset.partCount && i < kMaxParts; ++i) ReleasePart(asset.parts[i], true);
        asset.buildFailed = true;
        asset.failedAtMs = GetTickCount64();
        asset.partCount = 0;
        diagnostics::Log("Models: %s", g_buildDetail);
    }
}

// ---------------------------------------------------------------------------
// Per-frame application
// ---------------------------------------------------------------------------
void SetPartsShown(int selection, uint32_t& shownOut) {
    auto& r = g_rt;
    shownOut = 0;
    if (selection <= 0) {
        for (int slot = 0; slot < 2; ++slot) {
            ModelAsset& asset = g_models[slot];
            for (uint32_t i = 0; i < asset.partCount && i < kMaxParts; ++i) {
                PartAsset& part = asset.parts[i];
                if (part.shown && part.gameObject) {
                    auto setActive = reinterpret_cast<void (*)(void*, bool, const void*)>(
                        il2cpp::GetMethodPointer(r.goSetActive));
                    if (setActive) il2cpp::RunGuarded([&]() { setActive(part.gameObject, false, r.goSetActive); });
                }
                part.shown = false;
            }
        }
        return;
    }
    const int activeSlot = selection - 1;
    for (int slot = 0; slot < 2; ++slot) {
        ModelAsset& asset = g_models[slot];
        const bool target = slot == activeSlot;
        for (uint32_t i = 0; i < asset.partCount && i < kMaxParts; ++i) {
            PartAsset& part = asset.parts[i];
            if (!part.built || !part.gameObject) continue;
            if (target) {
                if (!part.shown) {
                    auto setActive = reinterpret_cast<void (*)(void*, bool, const void*)>(
                        il2cpp::GetMethodPointer(r.goSetActive));
                    if (setActive && il2cpp::RunGuarded([&]() { setActive(part.gameObject, true, r.goSetActive); }))
                        part.shown = true;
                }
                if (part.shown) ++shownOut;
            } else if (part.shown) {
                auto setActive = reinterpret_cast<void (*)(void*, bool, const void*)>(
                    il2cpp::GetMethodPointer(r.goSetActive));
                if (setActive) il2cpp::RunGuarded([&]() { setActive(part.gameObject, false, r.goSetActive); });
                part.shown = false;
            }
        }
    }
}

void PlaceParts(int selection, const Vector3f& position, const Quaternionf& rotation) {
    auto& r = g_rt;
    if (selection <= 0) return;
    ModelAsset& asset = g_models[selection - 1];
    auto setPosition = reinterpret_cast<void (*)(void*, Vector3f, const void*)>(
        il2cpp::GetMethodPointer(r.trSetPosition));
    auto setRotation = reinterpret_cast<void (*)(void*, Quaternionf, const void*)>(
        il2cpp::GetMethodPointer(r.trSetRotation));
    if (!setPosition || !setRotation) return;
    il2cpp::RunGuarded([&]() {
        for (uint32_t i = 0; i < asset.partCount && i < kMaxParts; ++i) {
            PartAsset& part = asset.parts[i];
            if (!part.shown || !part.transform) continue;
            setPosition(part.transform, position, r.trSetPosition);
            setRotation(part.transform, rotation, r.trSetRotation);
        }
    });
}

Quaternionf YawQuaternion(float forwardX, float forwardZ) {
    const float yaw = std::atan2(forwardX, forwardZ);
    return {0.0f, std::sin(yaw * 0.5f), 0.0f, std::cos(yaw * 0.5f)};
}

// Hamilton product a*b. With column-vector transforms R(a*b) = R(a)R(b), so
// passing a = world-Y spin and b = base yaw spins on top of the yaw.
Quaternionf MultiplyQuats(const Quaternionf& a, const Quaternionf& b) {
    return {
        a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y,
        a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
        a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w,
        a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z,
    };
}

bool QuaternionUsable(const Quaternionf& q) {
    if (!std::isfinite(q.x) || !std::isfinite(q.y) || !std::isfinite(q.z) || !std::isfinite(q.w))
        return false;
    const float n = q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w;
    return n > 0.25f && n < 4.0f;
}

// Character root facing: MovementView._transform.get_rotation() is the
// authoritative yaw the game drives the whole avatar with. Shoulder bones are
// optional in the humanoid rig, so they alone leave the model facing +Z.
bool ReadRootRotation(void* view, Quaternionf& out) {
    if (!view || !g_rt.trGetRotation) return false;
    void* movement = nullptr;
    void* transform = nullptr;
    if (!il2cpp::ReadInstancePointer(view, RR_S("<MovementView>k__BackingField"), &movement) || !movement)
        return false;
    if (!il2cpp::ReadInstancePointer(movement, "_transform", &transform) || !transform)
        return false;
    auto getRotation = reinterpret_cast<Quaternionf (*)(void*, const void*)>(
        il2cpp::GetMethodPointer(g_rt.trGetRotation));
    if (!getRotation) return false;
    Quaternionf q{};
    bool ok = false;
    il2cpp::RunGuarded([&]() { q = getRotation(transform, g_rt.trGetRotation); ok = true; });
    if (!ok || !QuaternionUsable(q)) return false;
    out = q;
    return true;
}

// The movement transform may be the capsule centre rather than the soles.
// When foot joints are readable and sit well below the root, anchor the baked
// mesh (feet at local y=0) to the ground instead of floating a metre up.
float AnchorFeetY(const pose::Pose& pose, float rootY) {
    const uint32_t feet = pose::Bit(pose::Joint::LeftFoot) | pose::Bit(pose::Joint::RightFoot);
    if ((pose.validMask & feet) == 0) return rootY;
    float lowest = rootY;
    bool have = false;
    for (pose::Joint joint : {pose::Joint::LeftFoot, pose::Joint::RightFoot}) {
        if (!(pose.validMask & pose::Bit(joint))) continue;
        const Vec3& foot = pose.joints[static_cast<size_t>(joint)];
        if (!std::isfinite(foot.x) || !std::isfinite(foot.y) || !std::isfinite(foot.z)) continue;
        const float dx = foot.x - pose.root.x;
        const float dz = foot.z - pose.root.z;
        if (dx * dx + dz * dz > 1.0f) continue;
        if (!have || foot.y < lowest) { lowest = foot.y; have = true; }
    }
    if (!have) return rootY;
    const float drop = rootY - lowest;
    if (drop > 0.35f && drop < 1.5f) return lowest - 0.06f;   // ankle bone sits just above the sole
    return rootY;
}

void TickBody() {
    const int selection = ClampSelection(g_cfg.characterModel);
    g_selection.store(selection, std::memory_order_relaxed);

    if (selection == 0 && !g_hiddenApplied) {
        // Make sure nothing of ours is left visible before reporting Disabled.
        uint32_t shown = 0;
        if (il2cpp::RunGuarded([&]() { SetPartsShown(0, shown); })) {
            g_partsShown.store(0, std::memory_order_relaxed);
            // Asset build failures are retried the next time a model tab is picked.
            for (auto& asset : g_models) asset.buildFailed = false;
        }
        g_spinWasActive = false;
        g_spinAngle = 0.0f;
        SetState(State::Disabled, "Own character model.");
        return;
    }

    // Locate the local character's customization view for this frame.
    pose::Frame frame;
    void* view = nullptr;
    if (g_status.hasLocalPlayer && g_status.game && g_status.playerEntity && pose::BeginFrame(frame)) {
        for (size_t i = 0; i < frame.viewCount; ++i) {
            if (frame.views[i].entityId == g_status.playerEntityId) { view = frame.views[i].view; break; }
        }
    }
    void* customization = nullptr;
    if (view) {
        il2cpp::ReadInstancePointer(view, RR_S("<CustomizationView>k__BackingField"), &customization);
        if (!customization) {
            // Battle views also expose the wrapper component whose _view field
            // is the CharacterCustomizationView instance.
            void* battleCustomization = nullptr;
            if (il2cpp::ReadInstancePointer(view, RR_S("<BattleCustomizationView>k__BackingField"), &battleCustomization) &&
                battleCustomization) {
                il2cpp::ReadInstancePointer(battleCustomization, "_view", &customization);
            }
        }
    }

    if (selection == 0) {
        // Restore the original renderers once the character view is reachable.
        if (customization && g_hiddenApplied) {
            uint32_t restored = 0;
            if (il2cpp::RunGuarded([&]() { restored = ApplyRendererFlag(customization, false); })) {
                g_hiddenApplied = false;
                g_hiddenCustomization = nullptr;
                g_renderersHidden.store(0, std::memory_order_relaxed);
            }
            (void)restored;
        }
        uint32_t shown = 0;
        il2cpp::RunGuarded([&]() { SetPartsShown(0, shown); });
        g_partsShown.store(0, std::memory_order_relaxed);
        for (auto& asset : g_models) asset.buildFailed = false;
        g_spinWasActive = false;
        g_spinAngle = 0.0f;
        SetState(State::Disabled, "Own character model.");
        if (frame.viewCount) pose::EndFrame(frame);
        return;
    }

    if (!customization) {
        // No character in the world right now (menu, lobby, transition).
        uint32_t shown = 0;
        il2cpp::RunGuarded([&]() { SetPartsShown(0, shown); });
        g_partsShown.store(0, std::memory_order_relaxed);
        SetState(State::WaitingForCharacter, "Waiting for the local character view.");
        if (frame.viewCount) pose::EndFrame(frame);
        return;
    }

    // Build the selected model's mesh/texture/material once; transient build
    // failures retry every couple of seconds while the tab stays selected.
    ModelAsset& asset = g_models[selection - 1];
    if (asset.buildFailed && GetTickCount64() - asset.failedAtMs >= 2500) asset.buildFailed = false;
    if (!asset.built && !asset.buildFailed) {
        void* sampleMaterial = SampleRendererMaterial(customization);
        BuildModelAsset(selection - 1, sampleMaterial);
        g_assetsReady.store(asset.built, std::memory_order_relaxed);
    }
    if (!asset.built) {
        SetState(State::Failed, g_buildDetail);
        if (frame.viewCount) pose::EndFrame(frame);
        return;
    }

    // Root position and facing from the character pose.
    pose::Pose characterPose{};
    const bool havePose = pose::Read(frame, g_status.playerEntity, true, g_status.battleCharacter,
                                     characterPose, true);
    if (!havePose) {
        if (g_partsShown.load(std::memory_order_relaxed) == 0)
            SetState(State::WaitingForCharacter, "Waiting for the local character pose.");
        if (frame.viewCount) pose::EndFrame(frame);
        return;
    }
    const Vector3f position{characterPose.root.x, AnchorFeetY(characterPose, characterPose.root.y),
                            characterPose.root.z};
    Quaternionf rotation{0.0f, 0.0f, 0.0f, 1.0f};
    bool haveRotation = ReadRootRotation(view, rotation);
    const uint32_t shoulders = pose::Bit(pose::Joint::LeftShoulder) | pose::Bit(pose::Joint::RightShoulder);
    if (!haveRotation && (characterPose.validMask & shoulders) == shoulders) {
        const Vec3& left = characterPose.joints[static_cast<size_t>(pose::Joint::LeftShoulder)];
        const Vec3& right = characterPose.joints[static_cast<size_t>(pose::Joint::RightShoulder)];
        const float rx = right.x - left.x;
        const float rz = right.z - left.z;
        const float length = std::sqrt(rx * rx + rz * rz);
        if (length > 1e-3f) rotation = YawQuaternion(-rz / length, rx / length);   // forward = cross(right, up)
    }

    // Hide the original character renderers. Re-assert at 4 Hz because the
    // game's own visibility updaters toggle renderer state on state changes.
    const ULONGLONG now = GetTickCount64();
    if (g_hiddenApplied && g_hiddenCustomization != customization) g_hiddenApplied = false;
    if (!g_hiddenApplied || now - g_lastHideMs >= kHideReassertMs) {
        uint32_t hidden = 0;
        if (il2cpp::RunGuarded([&]() { hidden = ApplyRendererFlag(customization, true); }) && hidden > 0) {
            g_hiddenApplied = true;
            g_hiddenCustomization = customization;
            g_lastHideMs = now;
            g_renderersHidden.store(hidden, std::memory_order_relaxed);
        }
    }

    uint32_t shown = 0;
    il2cpp::RunGuarded([&]() { SetPartsShown(selection, shown); });
    g_partsShown.store(shown, std::memory_order_relaxed);
    if (shown > 0) {
        if (g_cfg.characterModelSpin) {
            const ULONGLONG spinNow = GetTickCount64();
            if (!g_spinWasActive) {
                g_spinWasActive = true;
                g_lastSpinMs = spinNow;
            }
            const float dt = (std::min)(static_cast<float>(spinNow - g_lastSpinMs) * 0.001f, 0.1f);
            g_lastSpinMs = spinNow;
            const float spinRps = std::isfinite(g_cfg.characterModelSpinSpeed)
                ? std::clamp(g_cfg.characterModelSpinSpeed, 0.1f, 5.0f) : 1.0f;
            g_spinAngle = std::fmod(g_spinAngle + dt * (kPi * 2.0f * spinRps), kPi * 2.0f);
            const Quaternionf spin{0.0f, std::sin(g_spinAngle * 0.5f), 0.0f, std::cos(g_spinAngle * 0.5f)};
            rotation = MultiplyQuats(spin, rotation);
        } else {
            g_spinWasActive = false;
            g_spinAngle = 0.0f;
        }
        PlaceParts(selection, position, rotation);
        SetState(State::Active, g_cfg.characterModelSpin
            ? "Local character replaced. 360 spin active." : "Local character replaced. Model is client-side only.");
    } else {
        g_spinWasActive = false;
        SetState(State::Failed, "Model renderer was not created.");
    }
    if (frame.viewCount) pose::EndFrame(frame);
}

State CurrentState() {
    return static_cast<State>(g_state.load(std::memory_order_relaxed));
}

} // namespace

void OnMainThreadTick() {
    if (g_unloadRequested.load(std::memory_order_acquire)) {
        ShutdownOnMainThread();
        return;
    }
    if (g_shutdownDone && g_ownerThread != 0) return;   // shut down for this session
    g_selection.store(ClampSelection(g_cfg.characterModel), std::memory_order_relaxed);
    if (!il2cpp::g_api.initialized || !il2cpp::g_api.base) {
        SetState(State::Unavailable, "Waiting for the Unity runtime.");
        return;
    }
    if (g_ownerThread == 0) {
        g_ownerThread = GetCurrentThreadId();
        g_shutdownDone = false;
    } else if (g_ownerThread != GetCurrentThreadId()) {
        return;   // never touch Unity objects from another thread
    }
    if (g_rt.base != il2cpp::g_api.base) {
        // A new GameAssembly image means the old managed objects and handles are gone.
        g_rt = {};
        g_models[0] = {};
        g_models[1] = {};
        g_rendererMethodCount = 0;
        g_hiddenApplied = false;
        g_hiddenCustomization = nullptr;
        SetState(State::Unavailable, "Unity runtime reloaded; re-resolving bindings.");
    }
    if (!g_rt.resolved) {
        const ULONGLONG now = GetTickCount64();
        if (now < g_rt.nextResolveMs) {
            SetState(State::Unavailable, g_resolveDetail);
            return;
        }
        const ULONGLONG retryAt = now + kResolveRetryMs;
        bool resolved = false;
        const bool ok = il2cpp::RunGuarded([&]() { resolved = ResolveRuntime(); });
        if (!ok) g_rt = {};   // ResolveRuntime clears g_rt first, so a fault leaves no partial bindings
        g_rt.resolved = ok && resolved;
        g_rt.nextResolveMs = retryAt;
        if (!g_rt.resolved) {
            SetState(State::Unavailable, g_resolveDetail);
            diagnostics::Log("Models: %s", g_resolveDetail);
            return;
        }
        diagnostics::Log("Models: Unity API bindings resolved");
    }

    const ULONGLONG now = GetTickCount64();
    if (now < g_nextTickMs) return;
    if (!il2cpp::RunGuarded([&]() { TickBody(); })) {
        g_nextTickMs = now + kFaultBackoffMs;
        SetState(State::Failed, "Model swap faulted; retrying.");
        diagnostics::Log("Models: guarded tick faulted; backing off");
    }
    const int selected = ClampSelection(g_cfg.characterModel);
    g_assetsReady.store(selected > 0 && g_models[selected - 1].built, std::memory_order_relaxed);
}

void ShutdownOnMainThread() {
    if (g_shutdownDone) return;
    if (g_ownerThread && g_ownerThread != GetCurrentThreadId()) return;   // Unity calls must stay on the main thread
    if (il2cpp::g_api.initialized && g_rt.resolved) {
        // Best effort: unhide the character renderers if the character view is still reachable.
        if (g_hiddenApplied) {
            il2cpp::RunGuarded([&]() {
                pose::Frame frame;
                if (!pose::BeginFrame(frame)) return;
                void* view = nullptr;
                for (size_t i = 0; i < frame.viewCount; ++i) {
                    if (frame.views[i].entityId == g_status.playerEntityId) { view = frame.views[i].view; break; }
                }
                void* customization = nullptr;
                if (view) il2cpp::ReadInstancePointer(view, RR_S("<CustomizationView>k__BackingField"), &customization);
                if (customization) ApplyRendererFlag(customization, false);
                pose::EndFrame(frame);
            });
            g_hiddenApplied = false;
            g_hiddenCustomization = nullptr;
        }
        for (int slot = 0; slot < 2; ++slot) ReleaseModelAsset(slot, true);
        g_rt = {};
    } else {
        g_rt = {};
        g_models[0] = {};
        g_models[1] = {};
    }
    g_rendererMethodCount = 0;
    g_spinWasActive = false;
    g_spinAngle = 0.0f;
    g_partsShown.store(0, std::memory_order_relaxed);
    g_renderersHidden.store(0, std::memory_order_relaxed);
    g_assetsReady.store(false, std::memory_order_relaxed);
    g_selection.store(0, std::memory_order_relaxed);
    SetState(State::Disabled, "Own character model.");
    g_shutdownDone = true;
    diagnostics::Log("Models: shutdown complete");
}

Diagnostics GetDiagnostics() {
    Diagnostics result;
    result.state = CurrentState();
    result.selection = g_selection.load(std::memory_order_relaxed);
    result.partsShown = g_partsShown.load(std::memory_order_relaxed);
    result.renderersHidden = g_renderersHidden.load(std::memory_order_relaxed);
    result.assetsReady = g_assetsReady.load(std::memory_order_relaxed);
    result.detail = g_detail.load(std::memory_order_relaxed);
    return result;
}

const char* StateName(State state) {
    switch (state) {
        case State::Disabled: return "Own character";
        case State::WaitingForCharacter: return "Waiting for character";
        case State::Active: return "Model active";
        case State::Unavailable: return "Runtime unavailable";
        case State::Failed: return "Model swap failed";
    }
    return "Unknown";
}

const char* SelectionName(int selection) {
    switch (ClampSelection(selection)) {
        case 0: return "Own character";
        case 1: return "Garamaraman";
        case 2: return "Tung Tung Tung Sahur";
        default: return "Own character";
    }
}

const char* SelectionSummary(int selection) {
    switch (ClampSelection(selection)) {
        case 1: return "garamararam-3d-model-free.zip  /  Garamraman.fbx  /  Garam figure, 1.90 m tall, 11,242 triangles, 1 texture";
        case 2: return "tung-tung-tung-sahur.zip  /  tung tung tung sahur.fbx  /  1.85 m tall, 35,818 triangles, 1 texture";
        default: return "Your normal game character. Original renderers are restored when this tab is selected.";
    }
}

} // namespace rr::models
