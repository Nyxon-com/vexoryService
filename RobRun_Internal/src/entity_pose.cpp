#include "entity_pose.h"
#include "il2cpp.h"
#include "diagnostics.h"
#include "obf_str.h"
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
constexpr std::array<obf::FixedBlob<char, 64>, static_cast<size_t>(Field::Total)> kFieldNames{
    RR_TBL("_updater"), RR_TBL("_currentUpdater"), RR_TBL("_battleUpdaters"), RR_TBL("_battleEntitiesUpdater"),
    RR_TBL("_updaters"), RR_TBL("_disposeModels"), RR_TBL("_characterEntityViews"), RR_TBL("_characterViews"),
    RR_TBL("_items"), RR_TBL("_size"), RR_TBL("_entries"), RR_TBL("_count"), RR_TBL("hashCode"), RR_TBL("next"),
    RR_TBL("key"), RR_TBL("value"), RR_TBL("Item1"), RR_TBL("Item2"),
    RR_TBL("<MovementView>k__BackingField"), RR_TBL("<AnimationView>k__BackingField"),
    RR_TBL("_transform"), RR_TBL("_animator"),
    RR_TBL("<HeadPosition>k__BackingField"), RR_TBL("_value"), RR_TBL("_content"), RR_TBL("<Content>k__BackingField"),
    RR_TBL("<Value>k__BackingField"), RR_TBL("<CharacterView>k__BackingField"),
    RR_TBL("<CustomizationView>k__BackingField"), RR_TBL("_lods"), RR_TBL("<Body>k__BackingField")
};
static_assert(static_cast<size_t>(Field::Total) <= std::numeric_limits<uint32_t>::digits,
    "Field lookup flags must hold every cached field");
enum class Method : uint8_t {
    Position, Transform, Bone, IsHuman, ContentValue, Content, CharacterView,
    Bones, Name, SharedMesh, InstanceId, Total
};
constexpr std::array<obf::FixedBlob<char, 64>, static_cast<size_t>(Method::Total)> kMethodNames{
    RR_TBL("get_position"), RR_TBL("get_transform"), RR_TBL("GetBoneTransform"), RR_TBL("get_isHuman"),
    RR_TBL("get_Value"), RR_TBL("get_Content"), RR_TBL("get_CharacterView"), RR_TBL(""), RR_TBL("get_name"),
    RR_TBL("get_sharedMesh"), RR_TBL("GetInstanceID")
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

struct CachedEntryLayout {
    Il2CppClass* arrayClass = nullptr;
    uint32_t stride = 0;
    uint32_t key = kMissing;
    uint32_t value = kMissing;
    uint32_t hash = kMissing;
    uint32_t next = kMissing;
    Il2CppClass* valueClass = nullptr;
    bool valueIsStruct = false;
    bool valid = false;
};
std::array<CachedEntryLayout, 32> g_entryLayouts{};
size_t g_nextEntryLayout = 0;

// View-binding cache: BeginFrame's BFS re-discovery costs hundreds of
// guarded ops per pass and up to ~17k on the failure path (lobby/scene
// transitions). Cache the sorted bindings for 150 ms, validated on every
// hit by reachability chain + dictionary identity/count/capacity + a re-walk
// of every live entry (key and view pointer must match). Failures
// are not cached: the next BeginFrame retries immediately so a scene
// transition is picked up without waiting out a backoff window.
struct ViewCache {
    std::array<ViewBinding, kMaxViews> views{};
    size_t viewCount = 0;
    void* dictionary = nullptr;
    void* entries = nullptr;
    int32_t count = -1;
    uint32_t capacity = 0;
    void* owner = nullptr;       // node that held the views dictionary field
    uint32_t ownerField = kMissing;
    int32_t ownerNode = -1;
    // Reachability chain from g_status.game down to the owner node: every
    // hop revalidated on cache hit (field reads / collection entries), so a
    // mid-chain change (updater lost, scene swapped) invalidates the cache
    // even when the dictionary object itself is unchanged.
    struct Hop {
        void* parentObj = nullptr;
        void* expectedChild = nullptr;
        uint32_t viaField = kMissing;
        void* viaCollection = nullptr;
        size_t viaIndex = 0;
        uint32_t viaStride = sizeof(void*);
        uint32_t viaValueOff = 0;
        void* countObj = nullptr; // collection object whose count is rechecked
        uint32_t countOff = kMissing;
        int32_t expectedCount = -1;
    };
    std::array<Hop, 24> chain{};
    size_t chainCount = 0;
    // Live dictionary entries as discovered (index, key, raw value). A removed
    // slot is recycled without touching _count or the entries array, so the
    // identity/count/capacity check cannot see a replaced view; the hit path
    // re-walks these entries instead.
    struct Slot {
        size_t index = 0;
        int32_t key = 0;
        void* value = nullptr;
    };
    std::array<Slot, kMaxViews> slots{};
    size_t slotCount = 0;
    bool slotOverflow = false;
    uint32_t stride = 0;
    uint32_t keyOffset = kMissing;
    uint32_t valueOffset = kMissing;
    uint32_t hashOffset = kMissing;
    uint32_t nextOffset = kMissing;
    ULONGLONG refreshedMs = 0;
    ULONGLONG nextRetryMs = 0;
    uint32_t backoffMs = 100;
    bool valid = false;
};
ViewCache g_viewCache;

void ResetMetadataIfNeeded() {
    if (g_metadataBase == il2cpp::g_api.base) return;
    g_metadataBase = il2cpp::g_api.base;
    g_types = {};
    g_nextType = 0;
    g_reflection = {};
    g_viewCache = {};
    g_rigs = {};
    g_nextRig = 0;
    g_entryLayouts = {};
    g_nextEntryLayout = 0;
    HMODULE runtime = il2cpp::g_api.base
        ? reinterpret_cast<HMODULE>(il2cpp::g_api.base)
        : GetModuleHandleW(RR_WS(L"GameAssembly.dll"));
    if (!runtime) return;
    g_reflection.element = reinterpret_cast<Reflection::Element>(GetProcAddress(runtime, RR_S("il2cpp_class_get_element_class")));
    g_reflection.valueSize = reinterpret_cast<Reflection::ValueSize>(GetProcAddress(runtime, RR_S("il2cpp_class_value_size")));
    g_reflection.fieldType = reinterpret_cast<Reflection::FieldType>(GetProcAddress(runtime, RR_S("il2cpp_field_get_type")));
    g_reflection.fromType = reinterpret_cast<Reflection::FromType>(GetProcAddress(runtime, RR_S("il2cpp_class_from_type")));
    g_reflection.isValue = reinterpret_cast<Reflection::IsValue>(GetProcAddress(runtime, RR_S("il2cpp_class_is_valuetype")));
}

Il2CppClass* ClassOf(void* object) {
    Il2CppClass* result = nullptr;
    il2cpp::SafeReadPtr(object, reinterpret_cast<void**>(&result));
    return result;
}
const char* TypeName(Il2CppClass* klass) {
    if (!klass || !il2cpp::g_api.class_get_name) return nullptr;
    const char* name = nullptr;
    if (!il2cpp::RunGuarded([&]() { name = il2cpp::g_api.class_get_name(klass); })) return nullptr;
    return name;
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
        if (std::strcmp(name, RR_S("Game")) == 0) return 0x20;
        if (std::strcmp(name, RR_S("CompositeUpdater")) == 0) return 0x10;
        if (std::strcmp(name, RR_S("BattleScreensUpdater")) == 0) return 0x28;
    }
    if (field == Field::Updater && std::strcmp(name, RR_S("BattleScreenUpdater")) == 0) return 0x18;
    if (field == Field::CurrentUpdater && std::strcmp(name, RR_S("ScreenManager")) == 0) return 0x50;
    if (field == Field::BattleUpdaters && std::strcmp(name, RR_S("StartGameScreenUpdater")) == 0) return 0xB8;
    if (field == Field::BattleEntitiesUpdater && std::strcmp(name, RR_S("BattleUpdater")) == 0) return 0x90;
    if (field == Field::DisposeModels && std::strcmp(name, RR_S("ScreensUpdater")) == 0) return 0x20;
    if (field == Field::CharacterViews) {
        if (std::strcmp(name, RR_S("BattleEntitiesUpdater")) == 0) return 0x110;
        if (std::strcmp(name, RR_S("PlayerSexEntityViewUpdater")) == 0) return 0xB0;
    }
    if (field == Field::CharacterViewsShort && std::strcmp(name, RR_S("BattleCharacterSexEntityViewUpdater")) == 0) return 0x60;
    if (std::strcmp(name, RR_S("BattleCharacterEntityView")) == 0) {
        if (field == Field::MovementView) return 0x20;
        if (field == Field::AnimationView) return 0x28;
        if (field == Field::HeadPosition) return 0xE8;
        if (field == Field::Customization) return 0xB8;
    }
    if (field == Field::MovementTransform && std::strcmp(name, RR_S("CharacterMovementView")) == 0) return 0x20;
    if (field == Field::Animator && std::strcmp(name, RR_S("CharacterAnimationView")) == 0) return 0x20;
    if (field == Field::CharacterView && std::strcmp(name, RR_S("BattleCharacterViewsBlock")) == 0) return 0x10;
    if (field == Field::Lods && std::strcmp(name, RR_S("CharacterCustomizationView")) == 0) return 0x20;
    if (field == Field::Body && std::strcmp(name, RR_S("LodCharacterView")) == 0) return 0x38;
    return kMissing;
}

FieldInfo* FindField(Il2CppClass* klass, const char* name) {
    if (!klass || !il2cpp::g_api.class_get_field_from_name) return nullptr;
    FieldInfo* info = nullptr;
    if (!il2cpp::RunGuarded([&]() { info = il2cpp::g_api.class_get_field_from_name(klass, name); })) return nullptr;
    return info;
}
uint32_t OffsetOf(FieldInfo* field) {
    if (!field || !il2cpp::g_api.field_get_offset) return kMissing;
    uint32_t out = kMissing;
    if (!il2cpp::RunGuarded([&]() {
        const size_t offset = il2cpp::g_api.field_get_offset(field);
        out = offset <= 0x10000 ? static_cast<uint32_t>(offset) : kMissing;
    })) return kMissing;
    return out;
}
uint32_t FieldOffset(Il2CppClass* klass, Field field) {
    if (!klass) return kMissing;
    TypeAccess& type = Access(klass);
    const size_t index = static_cast<size_t>(field);
    const uint32_t mask = uint32_t{1} << index;
    if (!(type.triedFields & mask)) {
        type.triedFields |= mask;
        const auto fname = kFieldNames[index].Dec();
        type.fieldInfos[index] = FindField(klass, fname.c_str());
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
        const auto decName = kMethodNames[index].Dec();
        const char* methodName = decName.c_str();
        char decodedName[12]{};
        if (method == Method::Bones) {
            // Keep this reflection name off the mapped .rdata string table.
            constexpr unsigned char encoded[] = {
                'g' ^ 0x5A, 'e' ^ 0x5A, 't' ^ 0x5A, '_' ^ 0x5A,
                'b' ^ 0x5A, 'o' ^ 0x5A, 'n' ^ 0x5A, 'e' ^ 0x5A, 's' ^ 0x5A
            };
            for (size_t i = 0; i < sizeof(encoded); ++i)
                decodedName[i] = static_cast<char>(encoded[i] ^ 0x5A);
            methodName = decodedName;
        }
        type.methods[index] = il2cpp::FindMethod(klass, methodName, method == Method::Bone ? 1 : 0);
    }
    return type.methods[index];
}
void* CallPointer(void* object, Method getter) {
    const MethodInfo* method = FindMethod(ClassOf(object), getter);
    auto function = reinterpret_cast<void* (*)(void*, const void*)>(il2cpp::GetMethodPointer(method));
    if (!function) return nullptr;
    void* out = nullptr;
    if (!il2cpp::RunGuarded([&]() { out = function(object, method); })) return nullptr;
    return out;
}
bool Position(void* transform, Vec3& out) {
    const MethodInfo* method = FindMethod(ClassOf(transform), Method::Position);
    auto function = reinterpret_cast<Vec3 (*)(void*, const void*)>(il2cpp::GetMethodPointer(method));
    if (!function) return false;
    Vec3 value{};
    if (!il2cpp::RunGuarded([&]() { value = function(transform, method); })) return false;
    if (!std::isfinite(value.x) || !std::isfinite(value.y) || !std::isfinite(value.z)) return false;
    out = value;
    return true;
}
bool IsHuman(void* animator) {
    const MethodInfo* method = FindMethod(ClassOf(animator), Method::IsHuman);
    auto function = reinterpret_cast<bool (*)(void*, const void*)>(il2cpp::GetMethodPointer(method));
    if (!function) return true;
    bool result = false;
    if (!il2cpp::RunGuarded([&]() { result = function(animator, method); })) return false;
    return result;
}
void* BoneTransform(void* animator, int bone) {
    const MethodInfo* method = FindMethod(ClassOf(animator), Method::Bone);
    auto function = reinterpret_cast<void* (*)(void*, int, const void*)>(il2cpp::GetMethodPointer(method));
    if (!function) return nullptr;
    void* out = nullptr;
    if (!il2cpp::RunGuarded([&]() { out = function(animator, bone, method); })) return nullptr;
    return out;
}

int32_t InstanceId(void* object) {
    const MethodInfo* method = FindMethod(ClassOf(object), Method::InstanceId);
    auto function = reinterpret_cast<int32_t (*)(void*, const void*)>(il2cpp::GetMethodPointer(method));
    if (!function) return 0;
    int32_t out = 0;
    if (!il2cpp::RunGuarded([&]() { out = function(object, method); })) return 0;
    return out;
}

bool BoneName(void* transform, std::array<char, 96>& out) {
    out = {};
    void* text = CallPointer(transform, Method::Name);
    int32_t length = 0;
    if (!text || !il2cpp::SafeRead<int32_t>(text, 0x10, &length) || length <= 0 || length > 192) return false;
    std::array<uint16_t, 192> wide{};
    const auto* src = reinterpret_cast<const uint16_t*>(reinterpret_cast<const uint8_t*>(text) + 0x14);
    if (!il2cpp::RunGuarded([&]() {
        std::memcpy(wide.data(), src, static_cast<size_t>(length) * sizeof(uint16_t));
    })) return false;
    size_t written = 0;
    for (int32_t i = 0; i < length && written + 1 < out.size(); ++i) {
        uint16_t character = wide[static_cast<size_t>(i)];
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
        {{"hips", "pelvis", nullptr, "rootpelvis"}},
        {{"spine", "spine1", "spine01", "lowerchest"}},
        {{"chest", "spine2", "spine3", "upperchest"}},
        {{"neck", "neck1", "neck01", nullptr}},
        {{"head", "head1", "head01", nullptr}},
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
            char generated[32]{};
            if (!alias) {
                const char* stem = joint == 0 ? "pelvis" : joint == 3 ? "neck" : joint == 4 ? "head" : nullptr;
                if (!stem) continue;
                const size_t stemLength = std::strlen(stem);
                std::memcpy(generated, stem, stemLength);
                constexpr uint32_t kMask = 0x5A5A5A5Au;
                constexpr uint32_t kEncoded = (static_cast<uint32_t>('b') |
                    (static_cast<uint32_t>('o') << 8) |
                    (static_cast<uint32_t>('n') << 16) |
                    (static_cast<uint32_t>('e') << 24)) ^ kMask;
                volatile uint32_t mask = kMask;
                const uint32_t suffix = kEncoded ^ mask;
                std::memcpy(generated + stemLength, &suffix, 4);
                generated[stemLength + 4] = '\0';
                alias = generated;
            }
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
    for (size_t lod = 0; lod < (std::min)(lodCount, size_t{8}); ++lod) {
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
        if (Named(ClassOf(value), RR_S("BattleCharacterEntityView"))) return value;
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

struct Node {
    void* object = nullptr;
    uint8_t depth = 0;
    int32_t parent = -1;          // index into nodes, -1 for the root
    uint32_t viaField = kMissing; // field offset on parent (field hops)
    void* viaCollection = nullptr; // entries/items array (collection hops)
    size_t viaIndex = 0;
    uint32_t viaStride = sizeof(void*);
    uint32_t viaValueOff = 0;
    void* countObj = nullptr;
    uint32_t countOff = kMissing;
    int32_t expectedCount = -1;
};
struct Graph {
    static constexpr size_t kHashMask = 2047;
    std::array<Node, kGraphLimit> nodes{};
    std::array<void*, kHashMask + 1> seen{};
    size_t count = 0;
    void Add(void* object, uint8_t depth, int32_t parent = -1, uint32_t viaField = kMissing,
             void* viaCollection = nullptr, size_t viaIndex = 0,
             uint32_t viaStride = sizeof(void*), uint32_t viaValueOff = 0,
             void* countObj = nullptr, uint32_t countOff = kMissing, int32_t expectedCount = -1) {
        if (!object || depth > kGraphDepth || count == nodes.size()) return;
        size_t slot = (reinterpret_cast<uintptr_t>(object) >> 4) & kHashMask;
        for (size_t probe = 0; probe <= kHashMask; ++probe) {
            void* existing = seen[slot];
            if (!existing) {
                seen[slot] = object;
                nodes[count++] = {object, depth, parent, viaField, viaCollection, viaIndex, viaStride, viaValueOff,
                                  countObj, countOff, expectedCount};
                return;
            }
            if (existing == object) return;
            slot = (slot + 1) & kHashMask;
        }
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
    Il2CppClass* arrayClass = ClassOf(entries);
    if (!arrayClass) return false;
    for (const auto& cached : g_entryLayouts) {
        if (cached.arrayClass == arrayClass) {
            if (!cached.valid) return false;
            layout = {cached.stride, cached.key, cached.value, cached.hash, cached.next,
                      cached.valueClass, cached.valueIsStruct};
            return true;
        }
    }
    bool ok = false;
    il2cpp::RunGuarded([&]() {
        Il2CppClass* entryClass = g_reflection.element(arrayClass);
        if (!entryClass) return;
        uint32_t alignment = 0;
        const int32_t size = g_reflection.valueSize(entryClass, &alignment);
        if (size < 16 || size > 256) return;
        layout.stride = static_cast<uint32_t>(size);
        auto offset = [&](Field field) {
            const uint32_t boxed = FieldOffset(entryClass, field);
            return boxed != kMissing && boxed >= kObjectHeader ? boxed - kObjectHeader : kMissing;
        };
        layout.key = offset(Field::Key);
        layout.value = offset(Field::Value);
        layout.hash = offset(Field::Hash);
        layout.next = offset(Field::Next);
        if (layout.value == kMissing || layout.value >= layout.stride) return;
        if (g_reflection.fieldType && g_reflection.fromType && g_reflection.isValue) {
            FieldInfo* field = Access(entryClass).fieldInfos[static_cast<size_t>(Field::Value)];
            if (field) {
                layout.valueClass = g_reflection.fromType(g_reflection.fieldType(field));
                layout.valueIsStruct = layout.valueClass && g_reflection.isValue(layout.valueClass);
            }
        }
        ok = true;
    });
    auto& slot = g_entryLayouts[g_nextEntryLayout++ % g_entryLayouts.size()];
    slot = {arrayClass, layout.stride, layout.key, layout.value, layout.hash, layout.next,
            layout.valueClass, layout.valueIsStruct, ok};
    return ok;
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

void Dictionary(void* object, bool viewDictionary, Frame& frame, Graph& graph, uint8_t depth, int32_t parentIdx = -1) {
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
    if (viewDictionary && count > 0) {
        g_viewCache.dictionary = object;
        g_viewCache.entries = entries;
        g_viewCache.count = count;
        g_viewCache.capacity = static_cast<uint32_t>(length);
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
    if (viewDictionary) {
        auto& cache = g_viewCache;
        cache.slotCount = 0;
        cache.slotOverflow = false;
        cache.stride = layout.stride;
        cache.keyOffset = layout.key;
        cache.valueOffset = layout.value;
        cache.hashOffset = layout.hash;
        cache.nextOffset = layout.next;
    }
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
                    graph.Add(child, depth, parentIdx, kMissing, entries, i, layout.stride,
                              layout.value + offset - kObjectHeader, object, countOffset, count);
            }
            continue;
        }
        void* value = nullptr;
        if (!il2cpp::SafeRead<void*>(entry, layout.value, &value) || !value) continue;
        if (viewDictionary) {
            int32_t id = 0;
            if (layout.key != kMissing && il2cpp::SafeRead<int32_t>(entry, layout.key, &id)) {
                auto& cache = g_viewCache;
                if (cache.slotCount < cache.slots.size()) cache.slots[cache.slotCount++] = {i, id, value};
                else cache.slotOverflow = true;
                AddBinding(frame, id, value);
            }
        } else graph.Add(value, depth, parentIdx, kMissing, entries, i, layout.stride, layout.value,
                         object, countOffset, count);
    }
}

void List(void* object, Graph& graph, uint8_t depth, FrameDiagnostics& stats, int32_t parentIdx = -1) {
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
            graph.Add(value, depth, parentIdx, kMissing, items, i, sizeof(void*), 0,
                      object, sizeOffset, count);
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
// Full enum: Hips0 LeftUpperLeg1 RightUpperLeg2 LeftLowerLeg3 RightLowerLeg4
// LeftFoot5 RightFoot6 Spine7 Chest8 UpperChest9 Neck10 Head11 LeftShoulder12
// RightShoulder13 LeftUpperArm14 RightUpperArm15 LeftLowerArm16 RightLowerArm17
// LeftHand18 RightHand19. The previous table omitted UpperChest, so Head read
// the Neck bone and every arm joint from LeftShoulder up was shifted.
constexpr std::array<int, kJointCount> kHumanoidBones{
    0, 7, 8, 10, 11, 12, 14, 16, 18, 13, 15, 17, 19, 1, 3, 5, 2, 4, 6
};
constexpr uint32_t kRequiredHumanoidMask = ((uint32_t{1} << kJointCount) - 1) &
    ~(Bit(Joint::Neck) | Bit(Joint::LeftShoulder) | Bit(Joint::RightShoulder));

// Replays the discovery filter over the live entries array and requires the
// same (index, key, view) sequence the cache was built from. Any recycled,
// re-keyed, added or freed slot fails the walk and forces rediscovery.
bool CachedSlotsLive(const ViewCache& cache, void* entries, int32_t count, size_t length) {
    if (cache.slotOverflow || cache.slotCount == 0 || cache.stride < 16 || cache.stride > 256 ||
        cache.keyOffset == kMissing || cache.valueOffset == kMissing || count <= 0 ||
        length == 0 || length > kCollectionLimit || !entries) return false;
    // Reject any cached layout that would read outside an entry or an entry
    // array that is not self-consistent with the count.
    if (cache.keyOffset + sizeof(int32_t) > cache.stride ||
        cache.valueOffset + sizeof(void*) > cache.stride) return false;
    if (cache.hashOffset != kMissing && cache.hashOffset + sizeof(int32_t) > cache.stride) return false;
    if (cache.nextOffset != kMissing && cache.nextOffset + sizeof(int32_t) > cache.stride) return false;
    if (static_cast<size_t>(count) > length) return false;
    const size_t limit = (std::min)(static_cast<size_t>(count), length);
    if (limit > kCollectionLimit) return false;
    const auto* data = static_cast<const uint8_t*>(entries) + kArrayData;
    size_t live = 0;
    for (size_t i = 0; i < limit; ++i) {
        const uint8_t* entry = data + i * cache.stride;
        int32_t hash = 0, next = 0;
        if (cache.hashOffset != kMissing &&
            (!il2cpp::SafeRead<int32_t>(entry, cache.hashOffset, &hash) || hash == -1)) continue;
        if (cache.nextOffset != kMissing &&
            (!il2cpp::SafeRead<int32_t>(entry, cache.nextOffset, &next) || next < -1)) continue;
        void* value = nullptr;
        int32_t id = 0;
        if (!il2cpp::SafeRead<void*>(entry, cache.valueOffset, &value) || !value ||
            !il2cpp::SafeRead<int32_t>(entry, cache.keyOffset, &id)) continue;
        if (live == cache.slotCount) return false;
        const auto& slot = cache.slots[live++];
        if (slot.index != i || slot.key != id || slot.value != value) return false;
    }
    return live == cache.slotCount;
}

} // namespace

bool BeginFrame(Frame& frame) {
    EndFrame(frame);
    frame.ownerThread = GetCurrentThreadId();
    frame.active = true;
    frame.diagnostics = {};
    if (!il2cpp::g_api.initialized) return false;
    ResetMetadataIfNeeded();

    // Cache fast path: validated bindings reused for 150 ms; a miss or a
    // failed validation falls through to a full BFS this frame.
    {
        auto& cache = g_viewCache;
        const ULONGLONG nowMs = GetTickCount64();
        if (cache.valid && cache.viewCount > 0 && nowMs - cache.refreshedMs < 150) {
            void* entriesNow = nullptr;
            int32_t countNow = 0;
            size_t lengthNow = 0;
            Il2CppClass* dictKlass = ClassOf(cache.dictionary);
            const uint32_t entriesOff = FieldOffset(dictKlass, Field::Entries) != kMissing
                ? FieldOffset(dictKlass, Field::Entries) : kDictionaryEntries;
            const uint32_t countOff = FieldOffset(dictKlass, Field::Count) != kMissing
                ? FieldOffset(dictKlass, Field::Count) : kDictionaryCount;
            void* ownerDictNow = nullptr;
            bool ownerOk = cache.owner && cache.ownerField != kMissing &&
                il2cpp::SafeRead<void*>(cache.owner, cache.ownerField, &ownerDictNow) &&
                ownerDictNow == cache.dictionary;
            if (ownerOk) {
                // Rewalk the discovery chain from the live game root.
                if (cache.chainCount == 0 || cache.chain[0].parentObj != g_status.game) {
                    ownerOk = false;
                } else {
                    for (size_t h = 0; h < cache.chainCount && ownerOk; ++h) {
                        const auto& hop = cache.chain[h];
                        void* childNow = nullptr;
                        if (hop.viaCollection) {
                            const auto* base = static_cast<const uint8_t*>(hop.viaCollection) + kArrayData +
                                hop.viaIndex * hop.viaStride + hop.viaValueOff;
                            ownerOk = il2cpp::SafeReadPtr(base, &childNow) && childNow == hop.expectedChild;
                        } else if (hop.viaField != kMissing) {
                            ownerOk = il2cpp::SafeRead<void*>(hop.parentObj, hop.viaField, &childNow) &&
                                childNow == hop.expectedChild;
                        } else {
                            ownerOk = false;
                        }
                        if (ownerOk && hop.countObj && hop.countOff != kMissing && hop.expectedCount >= 0) {
                            int32_t countNow2 = -1;
                            ownerOk = il2cpp::SafeRead<int32_t>(hop.countObj, hop.countOff, &countNow2) &&
                                countNow2 == hop.expectedCount;
                        }
                    }
                }
            }
            if (ownerOk &&
                il2cpp::SafeRead<void*>(cache.dictionary, entriesOff, &entriesNow) &&
                il2cpp::SafeRead<int32_t>(cache.dictionary, countOff, &countNow) &&
                il2cpp::SafeRead<size_t>(entriesNow, kArrayLength, &lengthNow) &&
                entriesNow == cache.entries && countNow == cache.count &&
                static_cast<uint32_t>(lengthNow) == cache.capacity && countNow > 0 &&
                lengthNow <= kCollectionLimit && cache.viewCount <= cache.views.size() &&
                CachedSlotsLive(cache, entriesNow, countNow, lengthNow)) {
                std::copy_n(cache.views.begin(), cache.viewCount, frame.views.begin());
                frame.viewCount = cache.viewCount;
                return true;
            }
            cache.valid = false; // stale: fall through to rediscovery
        }
        // No negative cache: a failed walk may recover on the very next
        // frame (scene transitions), and upstream gates already keep
        // BeginFrame out of the lobby/menu states where it found nothing.
    }

    Graph graph;
    graph.Add(g_status.game, 0);
    for (size_t index = 0; index < graph.count; ++index) {
        Node node = graph.nodes[index];
        Il2CppClass* klass = ClassOf(node.object);
        if (!klass) continue;
        const char* name = TypeName(klass);
        if (!name) continue;
        if (std::strcmp(name, RR_S("ScreenManager")) == 0) ++frame.diagnostics.screenManagers;
        else if (std::strcmp(name, RR_S("StartGameScreenUpdater")) == 0) ++frame.diagnostics.startGameUpdaters;
        else if (std::strcmp(name, RR_S("BattleScreenUpdater")) == 0) ++frame.diagnostics.battleScreenUpdaters;
        else if (std::strcmp(name, RR_S("BattleUpdater")) == 0) ++frame.diagnostics.battleUpdaters;
        else if (std::strcmp(name, RR_S("BattleEntitiesUpdater")) == 0) ++frame.diagnostics.battleEntityUpdaters;
        for (Field field : {Field::CharacterViews, Field::CharacterViewsShort}) {
            if (void* dictionary = PointerField(node.object, field)) {
                Dictionary(dictionary, true, frame, graph, static_cast<uint8_t>(node.depth + 1),
                           static_cast<int32_t>(index));
                if (frame.viewCount) {
                    g_viewCache.owner = node.object;
                    g_viewCache.ownerField = FieldOffset(klass, field);
                    g_viewCache.ownerNode = static_cast<int32_t>(index);
                    break;
                }
            }
        }
        if (frame.viewCount) break;
        if (std::strncmp(name, "List`1", 6) == 0) {
            List(node.object, graph, static_cast<uint8_t>(node.depth + 1), frame.diagnostics,
                 static_cast<int32_t>(index));
        } else if (std::strncmp(name, "Dictionary`2", 12) == 0) {
            Dictionary(node.object, false, frame, graph, static_cast<uint8_t>(node.depth + 1),
                       static_cast<int32_t>(index));
        } else {
            for (Field field : {Field::Updater, Field::CurrentUpdater, Field::BattleUpdaters,
                               Field::BattleEntitiesUpdater, Field::Updaters,
                               Field::DisposeModels, Field::Item1, Field::Item2}) {
                void* child = PointerField(node.object, field);
                graph.Add(child, static_cast<uint8_t>(node.depth + 1), static_cast<int32_t>(index),
                          FieldOffset(klass, field));
            }
        }
    }
    std::sort(frame.views.begin(), frame.views.begin() + frame.viewCount,
        [](const ViewBinding& a, const ViewBinding& b) { return a.entityId < b.entityId; });
    frame.diagnostics.graphNodes = static_cast<uint32_t>(graph.count);
    {
        auto& cache = g_viewCache;
        const ULONGLONG nowMs = GetTickCount64();
        if (frame.viewCount > 0) {
            std::copy_n(frame.views.begin(), frame.viewCount, cache.views.begin());
            cache.viewCount = frame.viewCount;
            cache.refreshedMs = nowMs;
            cache.backoffMs = 100;
            cache.nextRetryMs = 0;
            cache.valid = true;
            // Capture the reachability chain owner -> ... -> game root.
            cache.chainCount = 0;
            if (cache.ownerNode >= 0 && static_cast<size_t>(cache.ownerNode) < graph.count) {
                ViewCache::Hop reversed[24];
                size_t revCount = 0;
                int32_t cursor = cache.ownerNode;
                while (cursor > 0 && revCount < 24) {
                    const Node& child = graph.nodes[static_cast<size_t>(cursor)];
                    const int32_t parent = child.parent;
                    if (parent < 0) break;
                    const Node& parentNode = graph.nodes[static_cast<size_t>(parent)];
                    reversed[revCount++] = {parentNode.object, child.object, child.viaField,
                                            child.viaCollection, child.viaIndex, child.viaStride,
                                            child.viaValueOff, child.countObj, child.countOff,
                                            child.expectedCount};
                    cursor = parent;
                }
                for (size_t h = 0; h < revCount; ++h)
                    cache.chain[h] = reversed[revCount - 1 - h];
                cache.chainCount = revCount;
            }
        } else {
            cache.valid = false;
            cache.viewCount = 0;
        }
    }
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
                "roots=%u rendered=%u fallback=%u joint-reads=%u animators=%u humanoid=%u skin-arrays=%u named=%u head-only=%u",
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
                const MethodInfo* boneMethod = FindMethod(ClassOf(animator), Method::Bone);
                auto boneFn = reinterpret_cast<void* (*)(void*, int, const void*)>(
                    il2cpp::GetMethodPointer(boneMethod));
                bool batchOk = false;
                if (boneFn) {
                    uint32_t batchMask = 0;
                    std::array<Vec3, kJointCount> batchPos{};
                    const MethodInfo* cachedPosMethod = nullptr;
                    Il2CppClass* cachedTrClass = nullptr;
                    Vec3 (*posFn)(void*, const void*) = nullptr;
                    if (il2cpp::RunGuarded([&]() {
                        for (size_t i = 0; i < kJointCount; ++i) {
                            void* tr = boneFn(animator, kHumanoidBones[i], boneMethod);
                            if (!tr) continue;
                            Il2CppClass* trCls = ClassOf(tr);
                            if (trCls && trCls != cachedTrClass) {
                                cachedTrClass = trCls;
                                cachedPosMethod = FindMethod(trCls, Method::Position);
                                posFn = reinterpret_cast<Vec3 (*)(void*, const void*)>(
                                    il2cpp::GetMethodPointer(cachedPosMethod));
                            }
                            if (!posFn || trCls != cachedTrClass) continue;
                            const Vec3 val = posFn(tr, cachedPosMethod);
                            if (std::isfinite(val.x) && std::isfinite(val.y) && std::isfinite(val.z)) {
                                batchPos[i] = val;
                                batchMask |= uint32_t{1} << i;
                            }
                        }
                    })) {
                        batchOk = true;
                        for (size_t i = 0; i < kJointCount; ++i) {
                            if (batchMask & (uint32_t{1} << i)) {
                                out.joints[i] = batchPos[i];
                                out.validMask |= uint32_t{1} << i;
                                ++frame.diagnostics.humanoidJoints;
                            }
                        }
                    }
                }
                if (!batchOk) {
                    for (size_t i = 0; i < kJointCount; ++i) {
                        if (Position(BoneTransform(animator, kHumanoidBones[i]), out.joints[i])) {
                            out.validMask |= uint32_t{1} << i;
                            ++frame.diagnostics.humanoidJoints;
                        }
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
