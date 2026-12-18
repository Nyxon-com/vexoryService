#include "entity_pose.h"
#include "il2cpp.h"
#include "diagnostics.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <limits>

namespace rr::pose {
namespace {
using il2cpp::Il2CppClass;
using il2cpp::Il2CppType;
using il2cpp::FieldInfo;
using il2cpp::MethodInfo;

constexpr uint32_t kMissing = std::numeric_limits<uint32_t>::max();
constexpr uint32_t kObjectHeader = 0x10;
constexpr uint32_t kArrayLength = 0x18;
constexpr uint32_t kArrayData = 0x20;
constexpr uint32_t kListItems = 0x10;
constexpr uint32_t kListSize = 0x18;
constexpr uint32_t kDictionaryEntries = 0x18;
constexpr uint32_t kDictionaryCount = 0x20;
constexpr uint32_t kEntityId = 0x10;
constexpr size_t kGraphLimit = 768;
constexpr uint8_t kGraphDepth = 16;
constexpr uint32_t kCollectionLimit = 4096;

enum class Field : uint8_t {
    Updater, CurrentUpdater, BattleUpdaters, BattleEntitiesUpdater, Updaters, DisposeModels, CharacterViews, CharacterViewsShort,
    Items, Size, Entries, Count, Hash, Next, Key, Value, Item1, Item2,
    MovementView, AnimationView, MovementTransform, Animator, HeadPosition,
    ContentValue, Content, ContentBacking, ValueBacking, CharacterView,
    Customization, Lods, Body, Total
};
constexpr std::array<const char*, static_cast<size_t>(Field::Total)> kFieldNames{
    "_updater", "_currentUpdater", "_battleUpdaters", "_battleEntitiesUpdater", "_updaters", "_disposeModels", "_characterEntityViews", "_characterViews",
    "_items", "_size", "_entries", "_count", "hashCode", "next", "key", "value", "Item1", "Item2",
    "<MovementView>k__BackingField", "<AnimationView>k__BackingField", "_transform", "_animator",
    "<HeadPosition>k__BackingField", "_value", "_content", "<Content>k__BackingField",
    "<Value>k__BackingField", "<CharacterView>k__BackingField",
    "<CustomizationView>k__BackingField", "_lods", "<Body>k__BackingField"
};
static_assert(static_cast<size_t>(Field::Total) <= std::numeric_limits<uint32_t>::digits,
    "Field lookup flags must hold every cached field");
enum class Method : uint8_t {
    Position, Transform, Bone, IsHuman, ContentValue, Content, CharacterView,
    Bones, Name, SharedMesh, InstanceId, Total
};
constexpr std::array<const char*, static_cast<size_t>(Method::Total)> kMethodNames{
    "get_position", "get_transform", "GetBoneTransform", "get_isHuman",
    "get_Value", "get_Content", "get_CharacterView", "get_bones", "get_name",
    "get_sharedMesh", "GetInstanceID"
};

struct TypeAccess {
    Il2CppClass* klass = nullptr;
    std::array<uint32_t, static_cast<size_t>(Field::Total)> fields{};
    std::array<FieldInfo*, static_cast<size_t>(Field::Total)> fieldInfos{};
    std::array<const MethodInfo*, static_cast<size_t>(Method::Total)> methods{};
    uint32_t triedFields = 0;
    uint32_t triedMethods = 0;
};
std::array<TypeAccess, 128> g_types{};
size_t g_nextType = 0;
uintptr_t g_metadataBase = 0;

struct Reflection {
    using Element = Il2CppClass* (*)(Il2CppClass*);
    using ValueSize = int32_t (*)(Il2CppClass*, uint32_t*);
    using FieldType = const Il2CppType* (*)(FieldInfo*);
    using FromType = Il2CppClass* (*)(const Il2CppType*);
    using IsValue = bool (*)(const Il2CppClass*);
    Element element = nullptr;
    ValueSize valueSize = nullptr;
    FieldType fieldType = nullptr;
    FromType fromType = nullptr;
    IsValue isValue = nullptr;
};
Reflection g_reflection;
struct RigMap {
    int32_t rendererId = 0;
    int32_t meshId = 0;
    size_t boneCount = 0;
    std::array<int16_t, kJointCount> indices{};
};
std::array<RigMap, kMaxViews> g_rigs{};
size_t g_nextRig = 0;

void ResetMetadataIfNeeded() {
    if (g_metadataBase == il2cpp::g_api.base) return;
    g_metadataBase = il2cpp::g_api.base;
    g_types = {};
    g_nextType = 0;
    g_reflection = {};
    g_rigs = {};
    g_nextRig = 0;
    HMODULE runtime = GetModuleHandleW(L"GameAssembly.dll");
    if (!runtime) return;
    g_reflection.element = reinterpret_cast<Reflection::Element>(GetProcAddress(runtime, "il2cpp_class_get_element_class"));
    g_reflection.valueSize = reinterpret_cast<Reflection::ValueSize>(GetProcAddress(runtime, "il2cpp_class_value_size"));
    g_reflection.fieldType = reinterpret_cast<Reflection::FieldType>(GetProcAddress(runtime, "il2cpp_field_get_type"));
    g_reflection.fromType = reinterpret_cast<Reflection::FromType>(GetProcAddress(runtime, "il2cpp_class_from_type"));
    g_reflection.isValue = reinterpret_cast<Reflection::IsValue>(GetProcAddress(runtime, "il2cpp_class_is_valuetype"));
}

Il2CppClass* ClassOf(void* object) {
    Il2CppClass* result = nullptr;
    il2cpp::SafeReadPtr(object, reinterpret_cast<void**>(&result));
    return result;
}
const char* TypeName(Il2CppClass* klass) {
    if (!klass || !il2cpp::g_api.class_get_name) return nullptr;
    __try { return il2cpp::g_api.class_get_name(klass); }
    __except (EXCEPTION_EXECUTE_HANDLER) { return nullptr; }
}
bool Named(Il2CppClass* klass, const char* name) {
    const char* actual = TypeName(klass);
    return actual && std::strcmp(actual, name) == 0;
}
TypeAccess& Access(Il2CppClass* klass) {
    for (auto& type : g_types) if (type.klass == klass) return type;
    TypeAccess& type = g_types[g_nextType++ % g_types.size()];
    type = {};
    type.klass = klass;
    type.fields.fill(kMissing);
    return type;
}

uint32_t KnownField(Il2CppClass* klass, Field field) {
    const char* name = TypeName(klass);
    if (!name) return kMissing;
    if (field == Field::Updaters) {
        if (std::strcmp(name, "Game") == 0) return 0x20;
        if (std::strcmp(name, "CompositeUpdater") == 0) return 0x10;
        if (std::strcmp(name, "BattleScreensUpdater") == 0) return 0x28;
    }
    if (field == Field::Updater && std::strcmp(name, "BattleScreenUpdater") == 0) return 0x18;
    if (field == Field::CurrentUpdater && std::strcmp(name, "ScreenManager") == 0) return kMissing;
    if (field == Field::BattleUpdaters && std::strcmp(name, "StartGameScreenUpdater") == 0) return kMissing;
    if (field == Field::BattleEntitiesUpdater && std::strcmp(name, "BattleUpdater") == 0) return 0x90;
    if (field == Field::DisposeModels && std::strcmp(name, "ScreensUpdater") == 0) return 0x20;
    if (field == Field::CharacterViews) {
        if (std::strcmp(name, "BattleEntitiesUpdater") == 0) return 0x110;
        if (std::strcmp(name, "PlayerSexEntityViewUpdater") == 0) return 0xB0;
    }
    if (field == Field::CharacterViewsShort && std::strcmp(name, "BattleCharacterSexEntityViewUpdater") == 0) return 0x60;
    if (std::strcmp(name, "BattleCharacterEntityView") == 0) {
        if (field == Field::MovementView) return 0x20;
        if (field == Field::AnimationView) return 0x28;
        if (field == Field::HeadPosition) return 0xE8;
        if (field == Field::Customization) return 0xB8;
    }
    if (field == Field::MovementTransform && std::strcmp(name, "CharacterMovementView") == 0) return 0x20;
    if (field == Field::Animator && std::strcmp(name, "CharacterAnimationView") == 0) return 0x20;
    if (field == Field::CharacterView && std::strcmp(name, "BattleCharacterViewsBlock") == 0) return 0x10;
    if (field == Field::Lods && std::strcmp(name, "CharacterCustomizationView") == 0) return 0x20;
    if (field == Field::Body && std::strcmp(name, "LodCharacterView") == 0) return 0x38;
    return kMissing;
}

FieldInfo* FindField(Il2CppClass* klass, const char* name) {
    if (!klass || !il2cpp::g_api.class_get_field_from_name) return nullptr;
    __try { return il2cpp::g_api.class_get_field_from_name(klass, name); }
    __except (EXCEPTION_EXECUTE_HANDLER) { return nullptr; }
}
uint32_t OffsetOf(FieldInfo* field) {
    if (!field || !il2cpp::g_api.field_get_offset) return kMissing;
    __try {
        const size_t offset = il2cpp::g_api.field_get_offset(field);
        return offset <= 0x10000 ? static_cast<uint32_t>(offset) : kMissing;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return kMissing; }
}
uint32_t FieldOffset(Il2CppClass* klass, Field field) {
    if (!klass) return kMissing;
    TypeAccess& type = Access(klass);
    const size_t index = static_cast<size_t>(field);
    const uint32_t mask = uint32_t{1} << index;
    if (!(type.triedFields & mask)) {
        type.triedFields |= mask;
        type.fieldInfos[index] = FindField(klass, kFieldNames[index]);
        type.fields[index] = OffsetOf(type.fieldInfos[index]);
        if (type.fields[index] == kMissing) type.fields[index] = KnownField(klass, field);
    }
    return type.fields[index];
}
void* PointerField(void* object, Field field) {
    const uint32_t offset = FieldOffset(ClassOf(object), field);
    void* result = nullptr;
    if (offset != kMissing) il2cpp::SafeRead<void*>(object, offset, &result);
    return result;
}
const MethodInfo* FindMethod(Il2CppClass* klass, Method method) {
    if (!klass) return nullptr;
    TypeAccess& type = Access(klass);
    const size_t index = static_cast<size_t>(method);
    const uint32_t mask = uint32_t{1} << index;
    if (!(type.triedMethods & mask)) {
        type.triedMethods |= mask;
        type.methods[index] = il2cpp::FindMethod(klass, kMethodNames[index], method == Method::Bone ? 1 : 0);
    }
    return type.methods[index];
}
void* CallPointer(void* object, Method getter) {
    const MethodInfo* method = FindMethod(ClassOf(object), getter);
    auto function = reinterpret_cast<void* (*)(void*, const void*)>(il2cpp::GetMethodPointer(method));
    if (!function) return nullptr;
    __try { return function(object, method); }
    __except (EXCEPTION_EXECUTE_HANDLER) { return nullptr; }
}
bool Position(void* transform, Vec3& out) {
    const MethodInfo* method = FindMethod(ClassOf(transform), Method::Position);
    auto function = reinterpret_cast<Vec3 (*)(void*, const void*)>(il2cpp::GetMethodPointer(method));
    if (!function) return false;
    Vec3 value{};
    __try { value = function(transform, method); }
    __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
    if (!std::isfinite(value.x) || !std::isfinite(value.y) || !std::isfinite(value.z)) return false;
    out = value;
    return true;
}
bool IsHuman(void* animator) {
    const MethodInfo* method = FindMethod(ClassOf(animator), Method::IsHuman);
    auto function = reinterpret_cast<bool (*)(void*, const void*)>(il2cpp::GetMethodPointer(method));
    if (!function) return true;
    __try { return function(animator, method); }
    __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
void* BoneTransform(void* animator, int bone) {
    const MethodInfo* method = FindMethod(ClassOf(animator), Method::Bone);
    auto function = reinterpret_cast<void* (*)(void*, int, const void*)>(il2cpp::GetMethodPointer(method));
    if (!function) return nullptr;
    __try { return function(animator, bone, method); }
    __except (EXCEPTION_EXECUTE_HANDLER) { return nullptr; }
}

int32_t InstanceId(void* object) {
    const MethodInfo* method = FindMethod(ClassOf(object), Method::InstanceId);
    auto function = reinterpret_cast<int32_t (*)(void*, const void*)>(il2cpp::GetMethodPointer(method));
    if (!function) return 0;
    __try { return function(object, method); }
    __except (EXCEPTION_EXECUTE_HANDLER) { return 0; }
}

bool BoneName(void* transform, std::array<char, 96>& out) {
    out = {};
    void* text = CallPointer(transform, Method::Name);
    int32_t length = 0;
    if (!text || !il2cpp::SafeRead<int32_t>(text, 0x10, &length) || length <= 0 || length > 192) return false;
    size_t written = 0;
    for (int32_t i = 0; i < length && written + 1 < out.size(); ++i) {
        uint16_t character = 0;
        if (!il2cpp::SafeRead<uint16_t>(text, 0x14 + static_cast<uint32_t>(i) * 2, &character)) return false;
        if (character >= 'A' && character <= 'Z') character += 'a' - 'A';
        if ((character >= 'a' && character <= 'z') || (character >= '0' && character <= '9'))
            out[written++] = static_cast<char>(character);
    }
    return written != 0;
}

int JointForName(const char* name) {
    // Man and Woman prefabs in character_assets_.bundle use this explicit rig.
    // Numbered leg joints end at the ankle; foot_1/2 are toe-chain bones.
    constexpr std::array<const char*, kJointCount> installedRig{
        "mspine1jnt", "mspine2jnt", "mspine3jnt", "mneckjnt", "mhead1jnt",
        "larm0jnt", "larm1jnt", "larm2jnt", "larm3jnt",
        "rarm0jnt", "rarm1jnt", "rarm2jnt", "rarm3jnt",
        "lleg1jnt", "lleg2jnt", "lleg3jnt", "rleg1jnt", "rleg2jnt", "rleg3jnt"
    };
    const size_t length = std::strlen(name);
    for (size_t joint = 0; joint < installedRig.size(); ++joint) {
        const size_t labelLength = std::strlen(installedRig[joint]);
        if (length >= labelLength && std::strcmp(name + length - labelLength, installedRig[joint]) == 0)
            return static_cast<int>(joint);
    }
    // Match real rig labels after namespace/separator normalization. No position
    // or bone length is inferred when a rig omits a recognized joint.
    constexpr std::array<std::array<const char*, 4>, kJointCount> aliases{{
        {{"hips", "pelvis", "pelvisbone", "rootpelvis"}},
        {{"spine", "spine1", "spine01", "lowerchest"}},
        {{"chest", "spine2", "spine3", "upperchest"}},
        {{"neck", "neck1", "neck01", "neckbone"}},
        {{"head", "head1", "head01", "headbone"}},
        {{"leftshoulder", "lshoulder", "claviclel", "lclavicle"}},
        {{"leftupperarm", "leftarm", "upperarml", "lupperarm"}},
        {{"leftforearm", "leftlowerarm", "lowerarml", "lforearm"}},
        {{"lefthand", "lhand", "handl", "leftwrist"}},
        {{"rightshoulder", "rshoulder", "clavicler", "rclavicle"}},
        {{"rightupperarm", "rightarm", "upperarmr", "rupperarm"}},
        {{"rightforearm", "rightlowerarm", "lowerarmr", "rforearm"}},
        {{"righthand", "rhand", "handr", "rightwrist"}},
        {{"leftupleg", "leftthigh", "thighl", "lthigh"}},
        {{"leftleg", "leftcalf", "calfl", "lcalf"}},
        {{"leftfoot", "lfoot", "footl", "leftankle"}},
        {{"rightupleg", "rightthigh", "thighr", "rthigh"}},
        {{"rightleg", "rightcalf", "calfr", "rcalf"}},
        {{"rightfoot", "rfoot", "footr", "rightankle"}}
    }};
    for (size_t joint = 0; joint < aliases.size(); ++joint) {
        for (const char* alias : aliases[joint]) {
            const size_t aliasLength = std::strlen(alias);
            if (length >= aliasLength && std::strcmp(name + length - aliasLength, alias) == 0)
                return static_cast<int>(joint);
        }
    }
    return -1;
}

void GenericBones(void* view, Pose& out, FrameDiagnostics& stats) {
    void* lods = PointerField(PointerField(view, Field::Customization), Field::Lods);
    size_t lodCount = 0;
    if (!lods || !il2cpp::SafeRead<size_t>(lods, kArrayLength, &lodCount) || lodCount > 16) return;
    for (size_t lod = 0; lod < (std::min)(lodCount, size_t{4}); ++lod) {
        void* lodView = nullptr;
        if (!il2cpp::SafeRead<void*>(lods, kArrayData + static_cast<uint32_t>(lod * sizeof(void*)), &lodView)) continue;
        void* renderer = PointerField(lodView, Field::Body);
        void* bones = CallPointer(renderer, Method::Bones);
        size_t count = 0;
        if (!bones || !il2cpp::SafeRead<size_t>(bones, kArrayLength, &count) || count == 0 || count > 256) continue;
        ++stats.skinArrays;
        const int32_t rendererId = InstanceId(renderer);
        const int32_t meshId = InstanceId(CallPointer(renderer, Method::SharedMesh));
        RigMap* mapping = nullptr;
        if (rendererId && meshId) {
            for (auto& rig : g_rigs) {
                if (rig.rendererId == rendererId && rig.meshId == meshId && rig.boneCount == count) {
                    mapping = &rig;
                    break;
                }
            }
        }
        RigMap uncached;
        if (!mapping) {
            mapping = rendererId && meshId ? &g_rigs[g_nextRig++ % g_rigs.size()] : &uncached;
            *mapping = {};
            mapping->rendererId = rendererId;
            mapping->meshId = meshId;
            mapping->boneCount = count;
            mapping->indices.fill(-1);
            for (size_t index = 0; index < count; ++index) {
                void* transform = nullptr;
                std::array<char, 96> name{};
                if (!il2cpp::SafeRead<void*>(bones, kArrayData + static_cast<uint32_t>(index * sizeof(void*)), &transform) ||
                    !BoneName(transform, name)) continue;
                const int joint = JointForName(name.data());
                if (joint >= 0 && mapping->indices[static_cast<size_t>(joint)] < 0)
                    mapping->indices[static_cast<size_t>(joint)] = static_cast<int16_t>(index);
            }
        }
        for (size_t joint = 0; joint < kJointCount; ++joint) {
            const int16_t index = mapping->indices[joint];
            if (index < 0 || (out.validMask & (uint32_t{1} << joint))) continue;
            void* transform = nullptr;
            if (il2cpp::SafeRead<void*>(bones, kArrayData + static_cast<uint32_t>(static_cast<size_t>(index) * sizeof(void*)), &transform) &&
                Position(transform, out.joints[joint])) {
                out.validMask |= uint32_t{1} << joint;
                ++stats.namedJoints;
            }
        }
        if (out.validMask == (uint32_t{1} << kJointCount) - 1) return;
    }
}

void* UnwrapView(void* value) {
    for (unsigned depth = 0; value && depth < 4; ++depth) {
        if (Named(ClassOf(value), "BattleCharacterEntityView")) return value;
        void* next = PointerField(value, Field::CharacterView);
        if (!next) next = CallPointer(value, Method::CharacterView);
        if (!next) next = CallPointer(value, Method::ContentValue);
        if (!next) next = CallPointer(value, Method::Content);
        if (!next) next = PointerField(value, Field::ContentValue);
        if (!next) next = PointerField(value, Field::Content);
        if (!next) next = PointerField(value, Field::ContentBacking);
        if (!next) next = PointerField(value, Field::ValueBacking);
        if (!next || next == value) break;
        value = next;
    }
    return nullptr;
}

struct Node { void* object = nullptr; uint8_t depth = 0; };
struct Graph {
    std::array<Node, kGraphLimit> nodes{};
    size_t count = 0;
    void Add(void* object, uint8_t depth) {
        if (!object || depth > kGraphDepth || count == nodes.size()) return;
        for (size_t i = 0; i < count; ++i) if (nodes[i].object == object) return;
        nodes[count++] = {object, depth};
    }
};

struct EntryLayout {
    uint32_t stride = 0;
    uint32_t key = kMissing;
    uint32_t value = kMissing;
    uint32_t hash = kMissing;
    uint32_t next = kMissing;
    Il2CppClass* valueClass = nullptr;
    bool valueIsStruct = false;
};
bool ReflectEntry(void* entries, EntryLayout& layout) {
    if (!g_reflection.element || !g_reflection.valueSize) return false;
    __try {
        Il2CppClass* entryClass = g_reflection.element(ClassOf(entries));
        if (!entryClass) return false;
        uint32_t alignment = 0;
        const int32_t size = g_reflection.valueSize(entryClass, &alignment);
        if (size < 16 || size > 256) return false;
        layout.stride = static_cast<uint32_t>(size);
        auto offset = [&](Field field) {
            const uint32_t boxed = FieldOffset(entryClass, field);
            return boxed != kMissing && boxed >= kObjectHeader ? boxed - kObjectHeader : kMissing;
        };
        layout.key = offset(Field::Key);
        layout.value = offset(Field::Value);
        layout.hash = offset(Field::Hash);
        layout.next = offset(Field::Next);
        if (layout.value == kMissing || layout.value >= layout.stride) return false;
        if (g_reflection.fieldType && g_reflection.fromType && g_reflection.isValue) {
            FieldInfo* field = Access(entryClass).fieldInfos[static_cast<size_t>(Field::Value)];
            if (field) {
                layout.valueClass = g_reflection.fromType(g_reflection.fieldType(field));
                layout.valueIsStruct = layout.valueClass && g_reflection.isValue(layout.valueClass);
            }
        }
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}

void AddBinding(Frame& frame, int32_t id, void* value) {
    if (frame.viewCount == frame.views.size()) return;
    void* view = UnwrapView(value);
    if (!view) { ++frame.diagnostics.unresolvedViews; return; }
    for (size_t i = 0; i < frame.viewCount; ++i) {
        if (frame.views[i].entityId == id) { frame.views[i].view = view; return; }
    }
    frame.views[frame.viewCount++] = {id, view};
}

void CollectionFailure(FrameDiagnostics& stats, const char* reason, int32_t count, size_t capacity) {
    ++stats.collectionFailures;
    stats.lastCollectionFailure = reason;
    stats.lastCollectionCount = count;
    stats.lastCollectionCapacity = capacity;
}

void Dictionary(void* object, bool viewDictionary, Frame& frame, Graph& graph, uint8_t depth) {
    ++frame.diagnostics.dictionaries;
    Il2CppClass* klass = ClassOf(object);
    uint32_t entriesOffset = FieldOffset(klass, Field::Entries);
    uint32_t countOffset = FieldOffset(klass, Field::Count);
    if (entriesOffset == kMissing) entriesOffset = kDictionaryEntries;
    if (countOffset == kMissing) countOffset = kDictionaryCount;
    void* entries = nullptr;
    int32_t count = 0;
    size_t length = 0;
    if (!il2cpp::SafeRead<int32_t>(object, countOffset, &count)) {
        CollectionFailure(frame.diagnostics, "dictionary-count-read", count, length); return;
    }
    if (!il2cpp::SafeRead<void*>(object, entriesOffset, &entries) || !entries) {
        CollectionFailure(frame.diagnostics, "dictionary-entries-missing", count, length); return;
    }
    if (!il2cpp::SafeRead<size_t>(entries, kArrayLength, &length)) {
        CollectionFailure(frame.diagnostics, "dictionary-capacity-read", count, length); return;
    }
    if (count == 0) {
        CollectionFailure(frame.diagnostics, "dictionary-empty", count, length); return;
    }
    if (count < 0 || count > kCollectionLimit) {
        CollectionFailure(frame.diagnostics, "dictionary-count-range", count, length); return;
    }
    if (length == 0 || length > kCollectionLimit) {
        CollectionFailure(frame.diagnostics, "dictionary-capacity-range", count, length); return;
    }
    if (static_cast<size_t>(count) > length) {
        CollectionFailure(frame.diagnostics, "dictionary-count-capacity", count, length); return;
    }
    EntryLayout layout;
    if (!ReflectEntry(entries, layout)) {
        ++frame.diagnostics.reflectionFailures;
        if (!viewDictionary) {
            CollectionFailure(frame.diagnostics, "dictionary-entry-layout", count, length); return;
        }
        layout = {24, 8, 16, 0, 4, nullptr, false};
    }
    const size_t limit = (std::min)(static_cast<size_t>(count), length);
    auto data = static_cast<const uint8_t*>(entries) + kArrayData;
    for (size_t i = 0; i < limit; ++i) {
        const uint8_t* entry = data + i * layout.stride;
        int32_t hash = 0, next = 0;
        if (layout.hash != kMissing && (!il2cpp::SafeRead<int32_t>(entry, layout.hash, &hash) || hash == -1)) continue;
        if (layout.next != kMissing && (!il2cpp::SafeRead<int32_t>(entry, layout.next, &next) || next < -1)) continue;
        if (layout.valueIsStruct) {
            for (Field item : {Field::Item1, Field::Item2}) {
                const uint32_t offset = FieldOffset(layout.valueClass, item);
                void* child = nullptr;
                if (offset != kMissing && offset >= kObjectHeader &&
                    offset - kObjectHeader + sizeof(void*) <= layout.stride - layout.value &&
                    il2cpp::SafeRead<void*>(entry, layout.value + offset - kObjectHeader, &child))
                    graph.Add(child, depth);
            }
            continue;
        }
        void* value = nullptr;
        if (!il2cpp::SafeRead<void*>(entry, layout.value, &value) || !value) continue;
        if (viewDictionary) {
            int32_t id = 0;
            if (layout.key != kMissing && il2cpp::SafeRead<int32_t>(entry, layout.key, &id)) AddBinding(frame, id, value);
        } else graph.Add(value, depth);
    }
}

void List(void* object, Graph& graph, uint8_t depth, FrameDiagnostics& stats) {
    Il2CppClass* klass = ClassOf(object);
    uint32_t itemsOffset = FieldOffset(klass, Field::Items);
    uint32_t sizeOffset = FieldOffset(klass, Field::Size);
    if (itemsOffset == kMissing) itemsOffset = kListItems;
    if (sizeOffset == kMissing) sizeOffset = kListSize;
    void* items = nullptr;
    int32_t count = 0;
    size_t length = 0;
    if (!il2cpp::SafeRead<int32_t>(object, sizeOffset, &count)) {
        CollectionFailure(stats, "list-count-read", count, length); return;
    }
    if (!il2cpp::SafeRead<void*>(object, itemsOffset, &items) || !items) {
        CollectionFailure(stats, "list-items-missing", count, length); return;
    }
    if (!il2cpp::SafeRead<size_t>(items, kArrayLength, &length)) {
        CollectionFailure(stats, "list-capacity-read", count, length); return;
    }
    if (count < 0 || count > kCollectionLimit) {
        CollectionFailure(stats, "list-count-range", count, length); return;
    }
    if (length > kCollectionLimit) {
        CollectionFailure(stats, "list-capacity-range", count, length); return;
    }
    if (static_cast<size_t>(count) > length) {
        CollectionFailure(stats, "list-count-capacity", count, length); return;
    }
    const size_t limit = (std::min)(static_cast<size_t>(count), length);
    for (size_t i = 0; i < limit && graph.count < graph.nodes.size(); ++i) {
        void* value = nullptr;
        if (il2cpp::SafeRead<void*>(items, kArrayData + static_cast<uint32_t>(i * sizeof(void*)), &value))
            graph.Add(value, depth);
    }
}

bool FallbackRoot(void* entity, bool isPlayer, void* character, Vec3& out) {
    using namespace offsets::field;
    void* client = nullptr;
    void* movement = nullptr;
    void* transform = nullptr;
    const uint32_t clientOffset = isPlayer ? PlayerEntity_ClientModel : BattleCharEntity_ClientModel;
    if (il2cpp::SafeRead<void*>(entity, clientOffset, &client) && client &&
        il2cpp::SafeRead<void*>(client, ClientChar_Movement, &movement) && movement &&
        il2cpp::SafeRead<void*>(movement, MovementModel_Transform, &transform) && transform &&
        il2cpp::ReadTransformPos(transform, out)) return true;
    transform = nullptr;
    return character && il2cpp::SafeRead<void*>(character, BattleChar_Transform, &transform) &&
        transform && il2cpp::ReadTransformPos(transform, out);
}

// UnityEngine.HumanBodyBones values are stable API enum values, independent of
// skeleton array ordering. Missing optional bones leave their validity bit clear.
constexpr std::array<int, kJointCount> kHumanoidBones{
    0, 7, 8, 9, 10, 11, 13, 15, 17, 12, 14, 16, 18, 1, 3, 5, 2, 4, 6
};
constexpr uint32_t kRequiredHumanoidMask = ((uint32_t{1} << kJointCount) - 1) &
    ~(Bit(Joint::Neck) | Bit(Joint::LeftShoulder) | Bit(Joint::RightShoulder));
} // namespace

bool BeginFrame(Frame& frame) {
    EndFrame(frame);
    frame.ownerThread = GetCurrentThreadId();
    frame.active = true;
    frame.diagnostics = {};
    if (!il2cpp::g_api.initialized) return false;
    ResetMetadataIfNeeded();
    Graph graph;
    graph.Add(g_status.game, 0);
    for (size_t index = 0; index < graph.count; ++index) {
        Node node = graph.nodes[index];
        Il2CppClass* klass = ClassOf(node.object);
        if (!klass) continue;
        const char* name = TypeName(klass);
        if (!name) continue;
        if (std::strcmp(name, "ScreenManager") == 0) ++frame.diagnostics.screenManagers;
        else if (std::strcmp(name, "StartGameScreenUpdater") == 0) ++frame.diagnostics.startGameUpdaters;
        else if (std::strcmp(name, "BattleScreenUpdater") == 0) ++frame.diagnostics.battleScreenUpdaters;
        else if (std::strcmp(name, "BattleUpdater") == 0) ++frame.diagnostics.battleUpdaters;
        else if (std::strcmp(name, "BattleEntitiesUpdater") == 0) ++frame.diagnostics.battleEntityUpdaters;
        for (Field field : {Field::CharacterViews, Field::CharacterViewsShort}) {
            if (void* dictionary = PointerField(node.object, field))
                Dictionary(dictionary, true, frame, graph, static_cast<uint8_t>(node.depth + 1));
        }
        if (frame.viewCount) break;
        if (std::strncmp(name, "List`1", 6) == 0) {
            List(node.object, graph, static_cast<uint8_t>(node.depth + 1), frame.diagnostics);
        } else if (std::strncmp(name, "Dictionary`2", 12) == 0) {
            Dictionary(node.object, false, frame, graph, static_cast<uint8_t>(node.depth + 1));
        } else {
            for (Field field : {Field::Updater, Field::CurrentUpdater, Field::BattleUpdaters,
                               Field::BattleEntitiesUpdater, Field::Updaters,
                               Field::DisposeModels, Field::Item1, Field::Item2})
                graph.Add(PointerField(node.object, field), static_cast<uint8_t>(node.depth + 1));
        }
    }
    std::sort(frame.views.begin(), frame.views.begin() + frame.viewCount,
        [](const ViewBinding& a, const ViewBinding& b) { return a.entityId < b.entityId; });
    frame.diagnostics.graphNodes = static_cast<uint32_t>(graph.count);
    return frame.viewCount != 0;
}

void EndFrame(Frame& frame) {
    if (g_selfModule && frame.active) {
        static ULONGLONG lastReport = 0;
        const ULONGLONG now = GetTickCount64();
        if (now - lastReport >= 5000) {
            lastReport = now;
            const auto& d = frame.diagnostics;
            diagnostics::Log("Pose: views=%zu graph=%u dicts=%u reflection-fail=%u unwrap-fail=%u "
                "roots=%u rendered=%u fallback=%u bone-reads=%u animators=%u humanoid=%u skin-arrays=%u named=%u head-only=%u",
                frame.viewCount, d.graphNodes, d.dictionaries, d.reflectionFailures, d.unresolvedViews,
                d.rootReads, d.renderedRoots, d.fallbackRoots, d.boneReads, d.animators,
                d.humanoidJoints, d.skinArrays, d.namedJoints, d.headOnly);
            if (frame.viewCount == 0) {
                diagnostics::Log("Pose discovery: screen-manager=%u start=%u battle-screen=%u battle=%u entities=%u "
                    "collection-errors=%u last=%s count=%d capacity=%zu",
                    d.screenManagers, d.startGameUpdaters, d.battleScreenUpdaters,
                    d.battleUpdaters, d.battleEntityUpdaters, d.collectionFailures,
                    d.lastCollectionFailure ? d.lastCollectionFailure : "none",
                    d.lastCollectionCount, d.lastCollectionCapacity);
            }
        }
    }
    for (size_t i = 0; i < (std::min)(frame.viewCount, frame.views.size()); ++i) frame.views[i] = {};
    frame.viewCount = 0;
    frame.ownerThread = 0;
    frame.active = false;
}

bool Read(const Frame& frame, void* entity, bool isPlayer, void* characterModel,
          Pose& out, bool includeBones) {
    out = {};
    if (!frame.active || frame.ownerThread != GetCurrentThreadId() ||
        !il2cpp::g_api.initialized || !entity || frame.viewCount > frame.views.size()) return false;
    ++frame.diagnostics.rootReads;
    int32_t id = 0;
    if (!il2cpp::SafeRead<int32_t>(entity, kEntityId, &id)) return false;
    const auto end = frame.views.begin() + frame.viewCount;
    const auto binding = std::lower_bound(frame.views.begin(), end, id,
        [](const ViewBinding& value, int32_t key) { return value.entityId < key; });
    void* view = binding != end && binding->entityId == id ? binding->view : nullptr;
    bool haveRoot = false;
    if (view) {
        void* movement = PointerField(view, Field::MovementView);
        void* transform = PointerField(movement, Field::MovementTransform);
        if (!transform) transform = CallPointer(view, Method::Transform);
        haveRoot = Position(transform, out.root);
        out.rendered = haveRoot;
        if (haveRoot) ++frame.diagnostics.renderedRoots;
        if (includeBones) {
            ++frame.diagnostics.boneReads;
            void* animation = PointerField(view, Field::AnimationView);
            void* animator = PointerField(animation, Field::Animator);
            if (animator) ++frame.diagnostics.animators;
            if (animator && IsHuman(animator)) {
                for (size_t i = 0; i < kJointCount; ++i) {
                    if (Position(BoneTransform(animator, kHumanoidBones[i]), out.joints[i])) {
                        out.validMask |= uint32_t{1} << i;
                        ++frame.diagnostics.humanoidJoints;
                    }
                }
            }
            // Neck and shoulder bones are optional in Unity humanoid avatars.
            // Their absence does not justify allocating a skin bone array.
            if ((out.validMask & kRequiredHumanoidMask) != kRequiredHumanoidMask)
                GenericBones(view, out, frame.diagnostics);
            if (!(out.validMask & Bit(Joint::Head)) &&
                Position(PointerField(view, Field::HeadPosition), out.joints[static_cast<size_t>(Joint::Head)]))
                out.validMask |= Bit(Joint::Head);
            if (out.validMask == Bit(Joint::Head)) ++frame.diagnostics.headOnly;
            if (!haveRoot && (out.validMask & Bit(Joint::Pelvis))) {
                out.root = out.joints[static_cast<size_t>(Joint::Pelvis)];
                haveRoot = out.rendered = true;
            }
        }
    }
    if (!haveRoot) {
        haveRoot = FallbackRoot(entity, isPlayer, characterModel, out.root);
        if (haveRoot) ++frame.diagnostics.fallbackRoots;
    }
    if (!haveRoot) { out = {}; return false; }
    return true;
}

} // namespace rr::pose

