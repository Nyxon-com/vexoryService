#include <windows.h>
#include <cstddef>
#include <cstring>
#include <cstdint>
#include <initializer_list>
#include <array>
namespace {
bool ready = false;
bool metadataReady = false;
int attaches = 0, detaches = 0;
thread_local void* currentThread = nullptr;
int domain = 1, klass = 4;
struct Image { const char* name; };
Image images[] = {{"Test.dll"}, {"UnityEngine.CoreModule.dll"}, {"Models.dll"}, {"Game.dll"}};
void* assemblies[] = {&images[0], &images[1], &images[2], &images[3]};
struct Field { const char* name = nullptr; size_t offset = 0; bool available = true; };
struct Class { const char* name; Field* fields = nullptr; size_t fieldCount = 0; };
Class cameraClass{"Camera"}, componentClass{"Component"}, transformClass{"Transform"},
    cursorClass{"Cursor"}, charTransformClass{"CharacterTransformModel"},
    replicatedTransformClass{"TransformModel"}, objectClass{"Object"}, entryClass{"UnityEntry"};
Class safeDoorClass{"LocationSafeDoorModel"};
struct Door { Class* klass; void* monitor; bool unlocked; } door{&safeDoorClass, nullptr, true};
struct Vec3 { float x, y, z; };
struct Transform { Class* klass; void* monitor; std::array<unsigned char, 0x20> padding{}; Vec3 position; };
Transform cameraTransform{&transformClass, nullptr, {}, {1.0f, 2.0f, 3.0f}};
Transform characterTransform{&charTransformClass, nullptr, {}, {4.0f, 5.0f, 6.0f}};
Transform replicatedTransform{&replicatedTransformClass, nullptr, {}, {7.0f, 8.0f, 9.0f}};
struct Camera { Class* klass; void* monitor; float fov; } camera{&cameraClass, nullptr, 75.0f};
bool cursorVisible = false;
int cursorLock = 1;
void* lookupEntry = nullptr;
struct ObjectArray { void* klass; void* monitor; void* bounds; size_t count; void* object; } objects{};
void* CameraMain(const void*) { return &camera; }
void* CameraTransform(void*, const void*) { return &cameraTransform; }
Vec3* Forward(Vec3* result, void*, const void*) { *result = {0.0f, 0.0f, 1.0f}; return result; }
Vec3* Right(Vec3* result, void*, const void*) { *result = {1.0f, 0.0f, 0.0f}; return result; }
Vec3* Position(Vec3* result, void* obj, const void*) { *result = static_cast<Transform*>(obj)->position; return result; }
void SetVisible(bool value, const void*) { cursorVisible = value; }
void SetLock(int value, const void*) { cursorLock = value; }
void SetFov(void* obj, float value, const void*) { static_cast<Camera*>(obj)->fov = value; }
float GetFov(void* obj, const void*) { return static_cast<Camera*>(obj)->fov; }
bool GetDoorUnlocked(void* obj, const void*) { return static_cast<Door*>(obj)->unlocked; }
float GetX(void* obj, const void*) { return static_cast<Transform*>(obj)->position.x; }
float GetY(void* obj, const void*) { return static_cast<Transform*>(obj)->position.y; }
float GetZ(void* obj, const void*) { return static_cast<Transform*>(obj)->position.z; }
void SetPosition(void* obj, float x, float y, float z, const void*) {
    static_cast<Transform*>(obj)->position = {x, y, z};
}
struct Method { void* pointer; };
Method mainMethod{reinterpret_cast<void*>(&CameraMain)}, transformMethod{reinterpret_cast<void*>(&CameraTransform)},
    forwardMethod{reinterpret_cast<void*>(&Forward)}, rightMethod{reinterpret_cast<void*>(&Right)},
    positionMethod{reinterpret_cast<void*>(&Position)}, visibleMethod{reinterpret_cast<void*>(&SetVisible)},
    lockMethod{reinterpret_cast<void*>(&SetLock)}, setFovMethod{reinterpret_cast<void*>(&SetFov)},
    getFovMethod{reinterpret_cast<void*>(&GetFov)}, xMethod{reinterpret_cast<void*>(&GetX)},
    yMethod{reinterpret_cast<void*>(&GetY)}, zMethod{reinterpret_cast<void*>(&GetZ)},
    setPositionMethod{reinterpret_cast<void*>(&SetPosition)},
    doorUnlockedMethod{reinterpret_cast<void*>(&GetDoorUnlocked)}, findMethod{};

constexpr unsigned kModelVariants = 6;
constexpr unsigned kModelCount = 11;
constexpr size_t kMovedFieldOffset = 0x100;
enum ModelIndex : unsigned {
    Entry, Game, GameModel, Battle, Entities, Player, Character, Body,
    Client, Rotation, Physics
};
struct ModelObject { alignas(16) std::array<unsigned char, 0x400> data{}; };
struct ModelFixture {
    std::array<Class, kModelCount> classes{};
    std::array<std::array<Field, 4>, kModelCount> fields{};
    std::array<ModelObject, kModelCount> objects{};
    bool initialized = false;
};
std::array<ModelFixture, kModelVariants> models{};

Field* ModelField(unsigned variant, unsigned object, const char* name) {
    if (variant >= kModelVariants || object >= kModelCount || !name || !models[variant].initialized)
        return nullptr;
    auto& cls = models[variant].classes[object];
    for (size_t index = 0; index < cls.fieldCount; ++index)
        if (strcmp(cls.fields[index].name, name) == 0) return &cls.fields[index];
    return nullptr;
}
template<typename T>
bool StoreModel(unsigned variant, unsigned object, const char* name, const T& value) {
    Field* field = ModelField(variant, object, name);
    if (!field || field->offset > models[variant].objects[object].data.size() - sizeof(T)) return false;
    std::memcpy(models[variant].objects[object].data.data() + field->offset, &value, sizeof(value));
    return true;
}
void* CreateModels(unsigned variant) {
    if (variant >= kModelVariants) return nullptr;
    auto& fixture = models[variant];
    fixture = {};
    constexpr const char* names[kModelCount] = {
        "UnityEntry", "Game", "GameModel", "BattleModel", "BattleEntitiesModel",
        "PlayerEntityModel", "BattleCharacterModel", "BodyIdModel", "PlayerClientModel",
        "PlayerRotationInputModel", "PhysicsSceneModel"
    };
    for (unsigned index = 0; index < kModelCount; ++index) {
        fixture.classes[index] = {names[index], fixture.fields[index].data(), 0};
        Class* cls = &fixture.classes[index];
        std::memcpy(fixture.objects[index].data.data(), &cls, sizeof(cls));
    }
    fixture.initialized = true;
    auto add = [&](unsigned object, const char* name) {
        auto& cls = fixture.classes[object];
        const size_t index = cls.fieldCount++;
        cls.fields[index] = {name, kMovedFieldOffset + index * 8, true};
    };
    add(Entry, "_game");
    add(Game, "<GameModel>k__BackingField");
    add(GameModel, "_battleModel");
    add(Battle, "<BattleEntitiesModel>k__BackingField");
    add(Battle, "LocationSafeDoorModel");
    add(Battle, "<PlayerRotationInput>k__BackingField");
    add(Entities, "_physicsSceneModel");
    add(Entities, "<Player>k__BackingField");
    add(Player, "<ClientModel>k__BackingField");
    add(Player, "<ServerModel>k__BackingField");
    add(Character, "<Id>k__BackingField");
    add(Character, "<BodyIdModel>k__BackingField");
    add(Character, "<Transform>k__BackingField");
    add(Body, "<Value>k__BackingField");
    auto pointer = [&](unsigned index) -> void* { return fixture.objects[index].data.data(); };
    StoreModel(variant, Entry, "_game", pointer(Game));
    StoreModel(variant, Game, "<GameModel>k__BackingField", pointer(GameModel));
    StoreModel(variant, GameModel, "_battleModel", pointer(Battle));
    StoreModel(variant, Battle, "<BattleEntitiesModel>k__BackingField", pointer(Entities));
    StoreModel(variant, Battle, "LocationSafeDoorModel", static_cast<void*>(&door));
    StoreModel(variant, Battle, "<PlayerRotationInput>k__BackingField", pointer(Rotation));
    StoreModel(variant, Entities, "_physicsSceneModel", pointer(Physics));
    StoreModel(variant, Entities, "<Player>k__BackingField", pointer(Player));
    StoreModel(variant, Player, "<ClientModel>k__BackingField", pointer(Client));
    StoreModel(variant, Player, "<ServerModel>k__BackingField", pointer(Character));
    StoreModel(variant, Character, "<Id>k__BackingField", int32_t{77});
    StoreModel(variant, Character, "<BodyIdModel>k__BackingField", pointer(Body));
    StoreModel(variant, Character, "<Transform>k__BackingField", static_cast<void*>(&characterTransform));
    StoreModel(variant, Body, "<Value>k__BackingField", uint64_t{42} | (uint64_t{2} << 32));
    return pointer(Entry);
}
}
#define API extern "C" __declspec(dllexport)
API void RRTestSetReady(bool value) { ready = value; }
API int RRTestAttaches() { return attaches; }
API int RRTestDetaches() { return detaches; }
API void RRTestSetMetadataReady(bool value) { metadataReady = value; }
API void* RRTestCamera() { return &camera; }
API void* RRTestCharacterTransform() { return &characterTransform; }
API void* RRTestReplicatedTransform() { return &replicatedTransform; }
API void* RRTestSafeDoor() { return &door; }
API bool RRTestCursorReleased() { return cursorVisible && cursorLock == 0; }
API void RRTestSetLookupEntry(void* entry) { lookupEntry = entry; }
API void* RRTestCreateModels(unsigned variant) { return CreateModels(variant); }
API void* RRTestModelObject(unsigned variant, unsigned object) {
    if (variant >= kModelVariants || object >= kModelCount || !models[variant].initialized) return nullptr;
    return models[variant].objects[object].data.data();
}
API bool RRTestSetModelPointer(unsigned variant, unsigned object, const char* name, void* value) {
    return StoreModel(variant, object, name, value);
}
API bool RRTestSetModelInt(unsigned variant, unsigned object, const char* name, int32_t value) {
    return StoreModel(variant, object, name, value);
}
API bool RRTestSetModelFieldAvailable(unsigned variant, unsigned object, const char* name, bool available) {
    Field* field = ModelField(variant, object, name);
    if (!field) return false;
    field->available = available;
    return true;
}
API bool RRTestSetModelFieldOffset(unsigned variant, unsigned object, const char* name, size_t offset) {
    Field* field = ModelField(variant, object, name);
    if (!field) return false;
    field->offset = offset;
    return true;
}
API void* il2cpp_domain_get() { return ready ? &domain : nullptr; }
API void** il2cpp_domain_get_assemblies(void*, size_t* count) { *count = metadataReady ? 4 : 1; return assemblies; }
API void* il2cpp_assembly_get_image(void* image) { return image; }
API const char* il2cpp_image_get_name(void* image) { return static_cast<Image*>(image)->name; }
API void* il2cpp_class_from_name(void* image, const char* ns, const char* name) {
    if (image == &images[0] && strcmp(name, "TestClass") == 0) return &klass;
    if (!metadataReady) return nullptr;
    if (image == &images[1] && strcmp(ns, "UnityEngine") == 0) {
        for (Class* cls : {&cameraClass, &componentClass, &transformClass, &cursorClass, &objectClass})
            if (strcmp(cls->name, name) == 0) return cls;
    }
    if (image == &images[2] && strcmp(ns, "Models.Models.TransformModel") == 0) {
        if (strcmp(name, charTransformClass.name) == 0) return &charTransformClass;
        if (strcmp(name, replicatedTransformClass.name) == 0) return &replicatedTransformClass;
    }
    if (image == &images[3] && strcmp(ns, "Start") == 0 && strcmp(name, "UnityEntry") == 0) return &entryClass;
    return nullptr;
}
API void* il2cpp_class_get_method_from_name(void* cls, const char* name, int count) {
    if (cls == &safeDoorClass && count == 0 && strcmp(name, "get_IsUnlocked") == 0) return &doorUnlockedMethod;
    if (cls == &cameraClass) {
        if (count == 0 && strcmp(name, "get_main") == 0) return &mainMethod;
        if (count == 0 && strcmp(name, "get_fieldOfView") == 0) return &getFovMethod;
        if (count == 1 && strcmp(name, "set_fieldOfView") == 0) return &setFovMethod;
    }
    if (cls == &componentClass && count == 0 && strcmp(name, "get_transform") == 0) return &transformMethod;
    if (cls == &transformClass && count == 0) {
        if (strcmp(name, "get_forward") == 0) return &forwardMethod;
        if (strcmp(name, "get_right") == 0) return &rightMethod;
        if (strcmp(name, "get_position") == 0) return &positionMethod;
    }
    if (cls == &cursorClass && count == 1) {
        if (strcmp(name, "set_visible") == 0) return &visibleMethod;
        if (strcmp(name, "set_lockState") == 0) return &lockMethod;
    }
    if (cls == &charTransformClass || cls == &replicatedTransformClass) {
        if (count == 3 && strcmp(name, "SetPosition") == 0) return &setPositionMethod;
        if (count == 0 && strcmp(name, "get_X") == 0) return &xMethod;
        if (count == 0 && strcmp(name, "get_Y") == 0) return &yMethod;
        if (count == 0 && strcmp(name, "get_Z") == 0) return &zMethod;
    }
    if (cls == &objectClass && count == 2 && strcmp(name, "FindObjectsOfType") == 0) return &findMethod;
    return nullptr;
}
API void* il2cpp_object_get_class(void* object) {
    if (!object || reinterpret_cast<uintptr_t>(object) < 0x10000) return nullptr;
    __try { return *static_cast<Class**>(object); }
    __except (EXCEPTION_EXECUTE_HANDLER) { return nullptr; }
}
API void* il2cpp_class_get_field_from_name(void* klassPtr, const char* name) {
    if (!metadataReady || !klassPtr || !name) return nullptr;
    auto* cls = static_cast<Class*>(klassPtr);
    for (size_t index = 0; index < cls->fieldCount; ++index)
        if (cls->fields[index].available && strcmp(cls->fields[index].name, name) == 0)
            return &cls->fields[index];
    return nullptr;
}
API size_t il2cpp_field_get_offset(void* field) { return static_cast<Field*>(field)->offset; }
API const char* il2cpp_class_get_name(void* cls) { return cls ? static_cast<Class*>(cls)->name : nullptr; }
API const char* il2cpp_class_get_namespace(void*) { return "Fixture"; }
API void* il2cpp_class_get_type(void* cls) { return cls; }
API void* il2cpp_type_get_object(void* type) { return type; }
API void* il2cpp_runtime_invoke(void* method, void*, void** params, void** exception) {
    *exception = nullptr;
    if (method != &findMethod || params[0] != &entryClass || *static_cast<bool*>(params[1])) return nullptr;
    objects.count = lookupEntry ? 1 : 0;
    objects.object = lookupEntry;
    return &objects;
}
API void* il2cpp_thread_current() { return currentThread; }
API void* il2cpp_thread_attach(void*) { ++attaches; return currentThread = &domain; }
API void il2cpp_thread_detach(void*) { ++detaches; currentThread = nullptr; }
