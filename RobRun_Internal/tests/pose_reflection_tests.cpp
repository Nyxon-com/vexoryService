#include "entity_pose.h"
#include "il2cpp.h"
#include "pose_reflection_runtime.h"
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace {
using rr::pose_test::Class;
using rr::pose_test::Field;
using rr::il2cpp::Il2CppClass;
using rr::il2cpp::MethodInfo;
int checks = 0;
void Check(bool value, const char* label) {
    ++checks;
    if (!value) { std::fprintf(stderr, "FAIL: %s\n", label); std::exit(1); }
}
template<size_t Size> struct Object {
    alignas(16) std::array<unsigned char, Size> bytes{};
    void* ptr() { return bytes.data(); }
    template<typename T> void Set(size_t offset, T value) {
        if (offset > Size || sizeof(T) > Size - offset) std::abort();
        std::memcpy(bytes.data() + offset, &value, sizeof(value));
    }
};
template<typename T> T Load(void* object, size_t offset) {
    T result{};
    std::memcpy(&result, static_cast<unsigned char*>(object) + offset, sizeof(result));
    return result;
}
rr::Vec3 Position(void* transform, const void*) { return Load<rr::Vec3>(transform, 0x10); }
struct Method { void* function; } positionMethod{reinterpret_cast<void*>(&Position)};
bool Same(rr::Vec3 first, rr::Vec3 second) {
    return first.x == second.x && first.y == second.y && first.z == second.z;
}
template<typename Function> Function Export(HMODULE module, const char* name) {
    const auto function = reinterpret_cast<Function>(GetProcAddress(module, name));
    Check(function != nullptr, name);
    return function;
}
} // namespace

namespace rr::il2cpp {
const MethodInfo* FindMethod(Il2CppClass* klass, const char* name, int args) {
    if (klass && args == 0 && std::strcmp(reinterpret_cast<Class*>(klass)->name, "Transform") == 0 &&
        std::strcmp(name, "get_position") == 0)
        return reinterpret_cast<const MethodInfo*>(&positionMethod);
    return nullptr;
}
void* GetMethodPointer(const MethodInfo* method) {
    return method ? *reinterpret_cast<void* const*>(method) : nullptr;
}
bool ReadTransformPos(void* transform, Vec3& out) {
    out = {};
    return transform && SafeRead<Vec3>(transform, 0x10, &out) &&
        std::isfinite(out.x) && std::isfinite(out.y) && std::isfinite(out.z);
}
} // namespace rr::il2cpp

int wmain(int argc, wchar_t** argv) {
    Check(argc == 2, "supply absolute fake GameAssembly.dll path");
    HMODULE runtime = LoadLibraryW(argv[1]);
    Check(runtime != nullptr, "load isolated reflected runtime");
    Check(GetModuleHandleW(L"GameAssembly.dll") == runtime, "real pose reflection locates the fake runtime by its production module name");
    using namespace rr;
    il2cpp::g_api.class_get_name = Export<il2cpp::Api::fn_class_get_name>(runtime, "il2cpp_class_get_name");
    il2cpp::g_api.class_get_field_from_name = Export<il2cpp::Api::fn_class_get_field_from_name>(runtime, "il2cpp_class_get_field_from_name");
    il2cpp::g_api.field_get_offset = Export<il2cpp::Api::fn_field_get_offset>(runtime, "il2cpp_field_get_offset");
    for (const char* name : {"il2cpp_class_get_element_class", "il2cpp_class_value_size", "il2cpp_field_get_type",
                            "il2cpp_class_from_type", "il2cpp_class_is_valuetype"})
        Check(GetProcAddress(runtime, name) != nullptr, name);
    il2cpp::g_api.base = reinterpret_cast<uintptr_t>(runtime);
    il2cpp::g_api.initialized = true;

    Class referenceClass{"Object"};
    Class integerClass{"Int32", nullptr, 0, nullptr, 4, true};
    Field tupleFields[]{{"Item1", 0x10, {&referenceClass}}, {"Item2", 0x18, {&referenceClass}}};
    Class tupleClass{"ValueTuple`2", tupleFields, std::size(tupleFields), nullptr, 16, true};
    Field screenEntryFields[]{
        {"hashCode", 0x10, {&integerClass}}, {"next", 0x14, {&integerClass}},
        {"key", 0x18, {&referenceClass}}, {"value", 0x20, {&tupleClass}}
    };
    Class screenEntryClass{"Entry", screenEntryFields, std::size(screenEntryFields), nullptr, 32, true};
    Class screenArrayClass{"Entry[]", nullptr, 0, &screenEntryClass};
    Field viewEntryFields[]{
        {"hashCode", 0x10, {&integerClass}}, {"next", 0x14, {&integerClass}},
        {"key", 0x18, {&integerClass}}, {"value", 0x20, {&referenceClass}}
    };
    Class viewEntryClass{"Entry", viewEntryFields, std::size(viewEntryFields), nullptr, 24, true};
    Class viewArrayClass{"Entry[]", nullptr, 0, &viewEntryClass};
    Field dictionaryFields[]{{"_entries", 0x18, {&referenceClass}}, {"_count", 0x20, {&integerClass}}};
    Class dictionaryClass{"Dictionary`2", dictionaryFields, std::size(dictionaryFields)};
    Field movedDictionaryFields[]{{"_entries", 0x28, {&referenceClass}}, {"_count", 0x30, {&integerClass}}};
    Class movedDictionaryClass{"Dictionary`2", movedDictionaryFields, std::size(movedDictionaryFields)};
    Field gameFields[]{{"_updaters", 0x20, {&referenceClass}}};
    Class gameClass{"Game", gameFields, std::size(gameFields)};
    Field listFields[]{{"_items", 0x10, {&referenceClass}}, {"_size", 0x18, {&integerClass}}};
    Class listClass{"List`1", listFields, std::size(listFields)};
    Field screensFields[]{{"_disposeModels", 0x20, {&referenceClass}}};
    Class screensClass{"ScreensUpdater", screensFields, std::size(screensFields)};
    Field battleScreenFields[]{{"_updater", 0x18, {&referenceClass}}};
    Class battleScreenClass{"BattleScreenUpdater", battleScreenFields, std::size(battleScreenFields)};
    Field battleFields[]{{"_battleEntitiesUpdater", 0x90, {&referenceClass}}};
    Class battleClass{"BattleUpdater", battleFields, std::size(battleFields)};
    Field entitiesFields[]{{"_characterEntityViews", 0x110, {&referenceClass}}};
    Class entitiesClass{"BattleEntitiesUpdater", entitiesFields, std::size(entitiesFields)};
    Field contentFields[]{{"_value", 0x10, {&referenceClass}}};
    Class contentClass{"DisposableContent`1", contentFields, std::size(contentFields)};
    Field blockFields[]{{"<CharacterView>k__BackingField", 0x10, {&referenceClass}}};
    Class blockClass{"BattleCharacterViewsBlock", blockFields, std::size(blockFields)};
    Field viewFields[]{{"<MovementView>k__BackingField", 0x20, {&referenceClass}}};
    Class viewClass{"BattleCharacterEntityView", viewFields, std::size(viewFields)};
    Field movementFields[]{{"_transform", 0x20, {&referenceClass}}};
    Class movementClass{"CharacterMovementView", movementFields, std::size(movementFields)};
    Class transformClass{"Transform"};

    Object<0x30> game, list, listArray, screens, battleScreen, disposable;
    Object<0x98> battle;
    Object<0x118> entities;
    Object<0x50> screenDictionary, viewDictionary;
    Object<0x20 + 7 * 32> screenEntries;
    Object<0x20 + 3 * 24> viewEntries;
    Object<0x20> wrapper, block, entity, renderedRoot;
    Object<0xF0> view;
    Object<0x28> movement;
    game.Set(0, &gameClass); game.Set(0x20, list.ptr());
    list.Set(0, &listClass); list.Set(0x10, listArray.ptr()); list.Set(0x18, int32_t{1});
    listArray.Set(0x18, size_t{1}); listArray.Set(0x20, screens.ptr());
    screens.Set(0, &screensClass); screens.Set(0x20, screenDictionary.ptr());
    screenDictionary.Set(0, &dictionaryClass); screenDictionary.Set(0x18, screenEntries.ptr());
    screenDictionary.Set(0x20, int32_t{5});
    screenEntries.Set(0, &screenArrayClass); screenEntries.Set(0x18, size_t{7});
    disposable.Set(0, &referenceClass);
    battleScreen.Set(0, &battleScreenClass); battleScreen.Set(0x18, battle.ptr());
    battle.Set(0, &battleClass); battle.Set(0x90, entities.ptr());
    entities.Set(0, &entitiesClass); entities.Set(0x110, viewDictionary.ptr());
    viewDictionary.Set(0, &dictionaryClass); viewDictionary.Set(0x18, viewEntries.ptr());
    viewDictionary.Set(0x20, int32_t{3});
    viewEntries.Set(0, &viewArrayClass); viewEntries.Set(0x18, size_t{3});
    wrapper.Set(0, &contentClass); wrapper.Set(0x10, block.ptr());
    block.Set(0, &blockClass); block.Set(0x10, view.ptr());
    view.Set(0, &viewClass); view.Set(0x20, movement.ptr());
    movement.Set(0, &movementClass); movement.Set(0x20, renderedRoot.ptr());
    renderedRoot.Set(0, &transformClass); renderedRoot.Set(0x10, Vec3{10.0f, 2.0f, 4.0f});
    entity.Set(0x10, int32_t{42});

    // Dictionary._count is the used-entry high-water mark, including holes.
    // The only updater occupies Item2 of the last live 32-byte tuple entry.
    screenEntries.Set(0x20, int32_t{-1}); screenEntries.Set(0x24, int32_t{-1});
    screenEntries.Set(0x20 + 32, int32_t{17}); screenEntries.Set(0x24 + 32, int32_t{-3});
    for (size_t index : {size_t{2}, size_t{3}, size_t{4}}) {
        const size_t offset = 0x20 + index * 32;
        screenEntries.Set(offset, int32_t{23}); screenEntries.Set(offset + 4, int32_t{-1});
        screenEntries.Set(offset + 8, disposable.ptr());
        screenEntries.Set(offset + 16, disposable.ptr());
        screenEntries.Set(offset + 24, index == 4 ? battleScreen.ptr() : disposable.ptr());
    }
    viewEntries.Set(0x20, int32_t{-1}); viewEntries.Set(0x24, int32_t{-1});
    viewEntries.Set(0x20 + 24, int32_t{11}); viewEntries.Set(0x24 + 24, int32_t{-3});
    viewEntries.Set(0x20 + 48, int32_t{42}); viewEntries.Set(0x24 + 48, int32_t{-1});
    viewEntries.Set(0x28 + 48, int32_t{42}); viewEntries.Set(0x30 + 48, wrapper.ptr());
    g_status.game = game.ptr();

    pose::Frame frame;
    Check(pose::BeginFrame(frame) && frame.viewCount == 1,
        "reflect reference-key tuple-value dictionary and reach Item2 updater past removed slots");
    Check(frame.views[0].entityId == 42 && frame.views[0].view == view.ptr(),
        "reflect int-key reference-value entries and unwrap disposable content");
    Check(frame.diagnostics.dictionaries >= 2 && frame.diagnostics.reflectionFailures == 0,
        "exercise successful runtime Entry reflection rather than a fixed-layout fallback");
    pose::Pose value;
    Check(pose::Read(frame, entity.ptr(), true, nullptr, value, false) && value.rendered &&
        Same(value.root, {10.0f, 2.0f, 4.0f}), "read world root discovered exclusively through reflected collections");
    renderedRoot.Set(0x10, Vec3{300.0f, 7.0f, 80.0f});
    Check(pose::Read(frame, entity.ptr(), true, nullptr, value, false) &&
        Same(value.root, {300.0f, 7.0f, 80.0f}), "reread current world transform after vehicle-parent motion");

    screenEntries.Set(0x20 + 4 * 32 + 16, battleScreen.ptr());
    screenEntries.Set(0x20 + 4 * 32 + 24, disposable.ptr());
    Check(pose::BeginFrame(frame) && frame.viewCount == 1, "follow reflected tuple Item1 as well as Item2");
    screenDictionary.Set(0, &movedDictionaryClass);
    screenDictionary.Set(0x18, static_cast<void*>(nullptr)); screenDictionary.Set(0x20, int32_t{0});
    screenDictionary.Set(0x28, screenEntries.ptr()); screenDictionary.Set(0x30, int32_t{5});
    Check(pose::BeginFrame(frame) && frame.viewCount == 1,
        "honor metadata-resolved collection fields when their offsets differ from fallback layout");
    screenDictionary.Set(0x30, int32_t{4097});
    Check(!pose::BeginFrame(frame) && frame.viewCount == 0, "bound corrupt reflected collection count");
    screenDictionary.Set(0x30, int32_t{5});
    screenDictionary.Set(0x28, reinterpret_cast<void*>(uintptr_t{0x1000}));
    Check(!pose::BeginFrame(frame) && frame.viewCount == 0, "reject unreadable reflected collection storage");
    screenDictionary.Set(0x28, screenEntries.ptr());
    Check(pose::BeginFrame(frame) && frame.viewCount == 1, "recover after collection storage becomes valid again");
    pose::EndFrame(frame);
    il2cpp::g_api = {};
    g_status.game = nullptr;
    Check(FreeLibrary(runtime) != 0, "release isolated reflection runtime");
    std::printf("PASS: %d reflected pose-collection checks\n", checks);
}
