#include "entity_pose.h"
#include "il2cpp.h"
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>

namespace {
using rr::Vec3;
using rr::pose::Joint;
using rr::il2cpp::Il2CppClass;
using rr::il2cpp::MethodInfo;
int checks = 0, boneCalls = 0, nameCalls = 0, methodLookups = 0, boneArrayCalls = 0;
bool human = true;
void Check(bool passed, const char* label) {
    ++checks;
    if (!passed) { std::fprintf(stderr, "FAIL: %s\n", label); std::exit(1); }
}
template<size_t Size> struct Object {
    alignas(16) std::array<unsigned char, Size> data{};
    void* ptr() { return data.data(); }
    template<typename T> void Set(size_t offset, T value) {
        if (offset + sizeof(T) > Size) std::abort();
        std::memcpy(data.data() + offset, &value, sizeof(value));
    }
};
template<typename T> T Load(void* object, size_t offset) {
    T result{};
    std::memcpy(&result, static_cast<unsigned char*>(object) + offset, sizeof(result));
    return result;
}
struct Class { const char* name; Il2CppClass* ptr() { return reinterpret_cast<Il2CppClass*>(this); } };
Class gameClass{"Game"}, listClass{"List`1"}, updaterClass{"BattleEntitiesUpdater"},
    dictionaryClass{"Dictionary`2"}, viewClass{"BattleCharacterEntityView"},
    movementClass{"CharacterMovementView"}, animationClass{"CharacterAnimationView"},
    animatorClass{"Animator"}, transformClass{"Transform"}, customizationClass{"CharacterCustomizationView"},
    lodClass{"LodCharacterView"}, rendererClass{"SkinnedMeshRenderer"}, meshClass{"Mesh"},
    battleScreenClass{"BattleScreenUpdater"}, battleUpdaterClass{"BattleUpdater"},
    screenManagerClass{"ScreenManager"}, startScreenClass{"StartGameScreenUpdater"};
struct Method { void* pointer; const MethodInfo* ptr() const { return reinterpret_cast<const MethodInfo*>(this); } };
std::array<void*, 20> humanoidBones{};
Vec3 GetPosition(void* object, const void*) { return Load<Vec3>(object, 0x10); }
bool IsHuman(void*, const void*) { return human; }
void* GetBone(void*, int index, const void*) {
    ++boneCalls;
    return index >= 0 && index < static_cast<int>(humanoidBones.size()) ? humanoidBones[static_cast<size_t>(index)] : nullptr;
}
void* GetBones(void* object, const void*) { ++boneArrayCalls; return Load<void*>(object, 0x10); }
void* GetMesh(void* object, const void*) { return Load<void*>(object, 0x18); }
int32_t GetRendererId(void* object, const void*) { return Load<int32_t>(object, 0x20); }
int32_t GetMeshId(void* object, const void*) { return Load<int32_t>(object, 0x10); }
void* GetName(void* object, const void*) { ++nameCalls; return Load<void*>(object, 0x20); }
Method positionMethod{reinterpret_cast<void*>(&GetPosition)}, humanMethod{reinterpret_cast<void*>(&IsHuman)},
    boneMethod{reinterpret_cast<void*>(&GetBone)}, bonesMethod{reinterpret_cast<void*>(&GetBones)},
    meshMethod{reinterpret_cast<void*>(&GetMesh)}, rendererIdMethod{reinterpret_cast<void*>(&GetRendererId)},
    meshIdMethod{reinterpret_cast<void*>(&GetMeshId)}, nameMethod{reinterpret_cast<void*>(&GetName)};
const char* ClassName(Il2CppClass* klass) { return reinterpret_cast<Class*>(klass)->name; }
const MethodInfo* Lookup(Il2CppClass* klass, const char* name, int args) {
    ++methodLookups;
    if (klass == transformClass.ptr() && args == 0 && std::strcmp(name, "get_position") == 0) return positionMethod.ptr();
    if (klass == transformClass.ptr() && args == 0 && std::strcmp(name, "get_name") == 0) return nameMethod.ptr();
    if (klass == animatorClass.ptr() && args == 0 && std::strcmp(name, "get_isHuman") == 0) return humanMethod.ptr();
    if (klass == animatorClass.ptr() && args == 1 && std::strcmp(name, "GetBoneTransform") == 0) return boneMethod.ptr();
    if (klass == rendererClass.ptr() && args == 0 && std::strcmp(name, "get_bones") == 0) return bonesMethod.ptr();
    if (klass == rendererClass.ptr() && args == 0 && std::strcmp(name, "get_sharedMesh") == 0) return meshMethod.ptr();
    if (klass == rendererClass.ptr() && args == 0 && std::strcmp(name, "GetInstanceID") == 0) return rendererIdMethod.ptr();
    if (klass == meshClass.ptr() && args == 0 && std::strcmp(name, "GetInstanceID") == 0) return meshIdMethod.ptr();
    return nullptr;
}
bool Same(Vec3 a, Vec3 b) { return a.x == b.x && a.y == b.y && a.z == b.z; }
}

// These stubs retain the public runtime boundary while the pose reader executes
// its real graph traversal, bone selection, cache, and world-coordinate copying.
namespace rr::il2cpp {
const MethodInfo* FindMethod(Il2CppClass* klass, const char* name, int args) {
    return klass && g_api.class_get_method_from_name ? g_api.class_get_method_from_name(klass, name, args) : nullptr;
}
void* GetMethodPointer(const MethodInfo* method) { return method ? *reinterpret_cast<void* const*>(method) : nullptr; }
bool ReadTransformPos(void* object, Vec3& out) {
    out = {};
    if (!object || !SafeRead<Vec3>(object, 0x10, &out)) return false;
    return std::isfinite(out.x) && std::isfinite(out.y) && std::isfinite(out.z);
}
}

int main() {
    using namespace rr::pose;
    rr::il2cpp::g_api.initialized = true;
    rr::il2cpp::g_api.base = reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
    rr::il2cpp::g_api.class_get_name = &ClassName;
    rr::il2cpp::g_api.class_get_method_from_name = &Lookup;
    Object<0x30> game, list;
    Object<0x28> items;
    Object<0x118> updater;
    Object<0x30> dictionary;
    Object<0x38> entries;
    Object<0xF0> view;
    Object<0x30> movementView, animationView, animator, renderedRoot;
    Object<0x30> entity;
    Object<0x38> client;
    Object<0x20> clientMovement, clientTransform;
    Object<0x60> server;
    Object<0x20> serverTransform;
    std::array<Object<0x30>, kJointCount> bones;
    game.Set(0, gameClass.ptr()); game.Set(0x20, list.ptr());
    list.Set(0, listClass.ptr()); list.Set(0x10, items.ptr()); list.Set(0x18, int32_t{1});
    items.Set(0x18, size_t{1}); items.Set(0x20, updater.ptr());
    updater.Set(0, updaterClass.ptr()); updater.Set(0x110, dictionary.ptr());
    dictionary.Set(0, dictionaryClass.ptr()); dictionary.Set(0x18, entries.ptr()); dictionary.Set(0x20, int32_t{1});
    entries.Set(0x18, size_t{1}); entries.Set(0x20, int32_t{42}); entries.Set(0x24, int32_t{-1});
    entries.Set(0x28, int32_t{42}); entries.Set(0x30, view.ptr());
    view.Set(0, viewClass.ptr()); view.Set(0x20, movementView.ptr()); view.Set(0x28, animationView.ptr());
    movementView.Set(0, movementClass.ptr()); movementView.Set(0x20, renderedRoot.ptr());
    renderedRoot.Set(0, transformClass.ptr()); renderedRoot.Set(0x10, Vec3{20.0f, 3.0f, 8.0f});
    animationView.Set(0, animationClass.ptr()); animationView.Set(0x20, animator.ptr()); animator.Set(0, animatorClass.ptr());
    entity.Set(0x10, int32_t{42}); entity.Set(0x18, client.ptr());
    client.Set(0x28, clientMovement.ptr()); clientMovement.Set(0x10, clientTransform.ptr());
    clientTransform.Set(0x10, Vec3{18.0f, 2.0f, 7.0f});
    server.Set(0x58, serverTransform.ptr()); serverTransform.Set(0x10, Vec3{-100.0f, -100.0f, -100.0f});
    constexpr std::array<int, kJointCount> ids{0,7,8,10,11,12,14,16,18,13,15,17,19,1,3,5,2,4,6};
    for (size_t i = 0; i < bones.size(); ++i) {
        bones[i].Set(0, transformClass.ptr());
        bones[i].Set(0x10, Vec3{20.0f + static_cast<float>(i), 5.0f + static_cast<float>(i) * 0.1f, 8.0f});
        humanoidBones[static_cast<size_t>(ids[i])] = bones[i].ptr();
    }
    view.Set(0xE8, bones[static_cast<size_t>(Joint::Head)].ptr());
    rr::g_status.game = game.ptr();

    Frame frame;
    Check(BeginFrame(frame) && frame.viewCount == 1, "discover rendered view through bounded updater graph");
    Object<0x20> battleScreen;
    Object<0x98> battleUpdater;
    battleScreen.Set(0, battleScreenClass.ptr());
    battleScreen.Set(0x18, battleUpdater.ptr());
    battleUpdater.Set(0, battleUpdaterClass.ptr());
    battleUpdater.Set(0x90, updater.ptr());
    items.Set(0x20, battleScreen.ptr());
    Check(BeginFrame(frame) && frame.viewCount == 1,
        "discover views through actual BattleScreenUpdater BattleUpdater battle-entities field chain");
    battleUpdater.Set(0x90, static_cast<void*>(nullptr));
    Check(!BeginFrame(frame) && frame.viewCount == 0,
        "clear prior bindings when actual BattleUpdater loses its entity updater");
    battleUpdater.Set(0x90, updater.ptr());
    Check(BeginFrame(frame) && frame.viewCount == 1,
        "recover actual battle-entities field chain without stale frame references");

    Object<0x58> screenManager;
    Object<0xC0> startScreen;
    screenManager.Set(0, screenManagerClass.ptr());
    screenManager.Set(0x50, startScreen.ptr());
    startScreen.Set(0, startScreenClass.ptr());
    startScreen.Set(0xB8, battleScreen.ptr());
    items.Set(0x20, screenManager.ptr());
    Check(BeginFrame(frame) && frame.viewCount == 1 && frame.diagnostics.graphNodes == 7 &&
        frame.diagnostics.screenManagers == 1 && frame.diagnostics.startGameUpdaters == 1 &&
        frame.diagnostics.battleScreenUpdaters == 1 && frame.diagnostics.battleUpdaters == 1 &&
        frame.diagnostics.battleEntityUpdaters == 1,
        "discover rendered views through full production Game ScreenManager start-screen battle route");
    screenManager.Set(0x50, static_cast<void*>(nullptr));
    Check(!BeginFrame(frame) && frame.viewCount == 0 && frame.diagnostics.screenManagers == 1 &&
        frame.diagnostics.startGameUpdaters == 0 && frame.diagnostics.battleUpdaters == 0,
        "clear views when the active screen updater disappears and diagnose the stopping stage");
    screenManager.Set(0x50, startScreen.ptr());
    Check(BeginFrame(frame) && frame.viewCount == 1,
        "recover full production route after active screen replacement");
    startScreen.Set(0xB8, static_cast<void*>(nullptr));
    Check(!BeginFrame(frame) && frame.viewCount == 0 && frame.diagnostics.startGameUpdaters == 1 &&
        frame.diagnostics.battleScreenUpdaters == 0,
        "clear views while the start screen has no loaded battle and diagnose the stopping stage");
    startScreen.Set(0xB8, battleScreen.ptr());
    Check(BeginFrame(frame) && frame.viewCount == 1,
        "recover production route when the start screen finishes loading the battle");
    screenManager.Set(0x50, battleScreen.ptr());
    Check(BeginFrame(frame) && frame.viewCount == 1 && frame.diagnostics.graphNodes == 6 &&
        frame.diagnostics.screenManagers == 1 && frame.diagnostics.startGameUpdaters == 0 &&
        frame.diagnostics.battleScreenUpdaters == 1 && frame.diagnostics.battleEntityUpdaters == 1,
        "discover direct active battle-screen branch without a start-screen wrapper");
    screenManager.Set(0x50, startScreen.ptr());
    Check(BeginFrame(frame) && frame.viewCount == 1,
        "retain only the current active screen branch after branch switching");

    list.Set(0x18, int32_t{2});
    Check(!BeginFrame(frame) && frame.diagnostics.collectionFailures == 1 &&
        std::strcmp(frame.diagnostics.lastCollectionFailure, "list-count-capacity") == 0 &&
        frame.diagnostics.lastCollectionCount == 2 && frame.diagnostics.lastCollectionCapacity == 1,
        "reject oversized list counts with exact failure and capacity diagnostics");
    list.Set(0x18, int32_t{1});
    dictionary.Set(0x18, static_cast<void*>(nullptr));
    Check(!BeginFrame(frame) && frame.diagnostics.collectionFailures == 1 &&
        std::strcmp(frame.diagnostics.lastCollectionFailure, "dictionary-entries-missing") == 0 &&
        frame.diagnostics.lastCollectionCount == 1,
        "diagnose missing canonical view dictionary entries before reflection");
    dictionary.Set(0x18, entries.ptr());
    entries.Set(0x18, size_t{0});
    Check(!BeginFrame(frame) && frame.diagnostics.collectionFailures == 1 &&
        std::strcmp(frame.diagnostics.lastCollectionFailure, "dictionary-capacity-range") == 0 &&
        frame.diagnostics.lastCollectionCount == 1 && frame.diagnostics.lastCollectionCapacity == 0,
        "diagnose empty canonical entry capacity independently of reflection failures");
    entries.Set(0x18, size_t{1});
    dictionary.Set(0x20, int32_t{2});
    Check(!BeginFrame(frame) && frame.diagnostics.collectionFailures == 1 &&
        std::strcmp(frame.diagnostics.lastCollectionFailure, "dictionary-count-capacity") == 0 &&
        frame.diagnostics.lastCollectionCount == 2 && frame.diagnostics.lastCollectionCapacity == 1,
        "reject canonical dictionary counts exceeding the entry array capacity");
    dictionary.Set(0x20, int32_t{1});
    Check(BeginFrame(frame) && frame.viewCount == 1 && frame.diagnostics.collectionFailures == 0,
        "recover full route with fresh diagnostics when canonical collection becomes valid");
    Pose pose;
    Check(Read(frame, entity.ptr(), true, server.ptr(), pose, false) && pose.rendered,
        "read actual rendered root without skeleton work");
    Check(Same(pose.root, {20.0f,3.0f,8.0f}) && pose.validMask == 0 && boneCalls == 0,
        "prefer rendered transform over stale server and client coordinates");
    Check(Read(frame, entity.ptr(), true, server.ptr(), pose), "read humanoid pose");
    Check(pose.validMask == (uint32_t{1} << kJointCount) - 1 && boneCalls == static_cast<int>(kJointCount),
        "read every actual humanoid joint");
    for (size_t i = 0; i < bones.size(); ++i)
        Check(Same(pose.joints[i], Load<Vec3>(bones[i].ptr(), 0x10)), "preserve bone world coordinates exactly");
    renderedRoot.Set(0x10, Vec3{200.0f,7.0f,9.0f});
    bones[static_cast<size_t>(Joint::Head)].Set(0x10, Vec3{200.4f,8.2f,9.3f});
    Check(Read(frame, entity.ptr(), true, server.ptr(), pose) && Same(pose.root, {200.0f,7.0f,9.0f}) &&
        Same(pose.joints[static_cast<size_t>(Joint::Head)], {200.4f,8.2f,9.3f}),
        "copy current vehicle-parented world transforms without model-position lag");
    int lookupsBefore = methodLookups;
    Read(frame, entity.ptr(), true, server.ptr(), pose);
    Check(methodLookups == lookupsBefore, "cache resolved and missing methods per metadata type");
    humanoidBones[16] = nullptr;
    Check(Read(frame, entity.ptr(), true, server.ptr(), pose) && !(pose.validMask & Bit(Joint::LeftForearm)),
        "leave missing joint invalid without fabricating a position");
    humanoidBones[16] = bones[static_cast<size_t>(Joint::LeftForearm)].ptr();
    bones[static_cast<size_t>(Joint::LeftHand)].Set(0x10,
        Vec3{std::numeric_limits<float>::quiet_NaN(), 0.0f, 0.0f});
    Check(Read(frame, entity.ptr(), true, server.ptr(), pose) && !(pose.validMask & Bit(Joint::LeftHand)),
        "reject nonfinite bone data");
    bones[static_cast<size_t>(Joint::LeftHand)].Set(0x10, Vec3{21.0f,5.0f,8.0f});

    Object<0x28> customization;
    Object<0x30> lods;
    Object<0x40> lod;
    Object<0x30> renderer;
    Object<0x20> mesh;
    Object<0x20 + kJointCount * sizeof(void*)> rigBones;
    std::array<Object<0xD4>, kJointCount> names;
    constexpr std::array<const char*, kJointCount> labels{"Hips","Spine","Chest","Neck","Head",
        "LeftShoulder","LeftArm","LeftForeArm","LeftHand","RightShoulder","RightArm","RightForeArm","RightHand",
        "LeftUpLeg","LeftLeg","LeftFoot","RightUpLeg","RightLeg","RightFoot"};
    customization.Set(0, customizationClass.ptr()); customization.Set(0x20, lods.ptr());
    lods.Set(0x18, size_t{1}); lods.Set(0x20, lod.ptr());
    lod.Set(0, lodClass.ptr()); lod.Set(0x38, renderer.ptr());
    renderer.Set(0, rendererClass.ptr()); renderer.Set(0x10, rigBones.ptr());
    renderer.Set(0x18, mesh.ptr()); renderer.Set(0x20, int32_t{700});
    mesh.Set(0, meshClass.ptr()); mesh.Set(0x10, int32_t{800});
    rigBones.Set(0x18, kJointCount);
    for (size_t i = 0; i < bones.size(); ++i) {
        size_t length = std::strlen(labels[i]);
        names[i].Set(0x10, static_cast<int32_t>(length));
        for (size_t j = 0; j < length; ++j) names[i].Set(0x14 + j * 2, static_cast<uint16_t>(labels[i][j]));
        bones[i].Set(0x20, names[i].ptr());
        rigBones.Set(0x20 + i * sizeof(void*), bones[i].ptr());
    }
    view.Set(0xB8, customization.ptr());
    humanoidBones[10] = humanoidBones[12] = humanoidBones[13] = nullptr;
    const uint32_t optionalMask = Bit(Joint::Neck) | Bit(Joint::LeftShoulder) | Bit(Joint::RightShoulder);
    Check(Read(frame, entity.ptr(), true, server.ptr(), pose) && (pose.validMask & optionalMask) == 0 &&
        (pose.validMask | optionalMask) == (uint32_t{1} << kJointCount) - 1,
        "keep absent optional humanoid joints invalid");
    Check(boneArrayCalls == 0 && nameCalls == 0,
        "skip managed skin bone allocation when only optional humanoid joints are missing");
    humanoidBones[10] = bones[static_cast<size_t>(Joint::Neck)].ptr();
    humanoidBones[12] = bones[static_cast<size_t>(Joint::LeftShoulder)].ptr();
    humanoidBones[13] = bones[static_cast<size_t>(Joint::RightShoulder)].ptr();
    human = false; boneCalls = 0;
    Check(Read(frame, entity.ptr(), true, server.ptr(), pose) && pose.validMask == (uint32_t{1} << kJointCount) - 1,
        "read actual named skin bones when Animator is not humanoid");
    Check(boneCalls == 0 && nameCalls == static_cast<int>(kJointCount), "avoid humanoid calls for generic rigs");
    int namesBefore = nameCalls;
    bones[static_cast<size_t>(Joint::Head)].Set(0x10, Vec3{223.0f,9.0f,10.0f});
    Check(Read(frame, entity.ptr(), true, server.ptr(), pose) && nameCalls == namesBefore &&
        Same(pose.joints[static_cast<size_t>(Joint::Head)], {223.0f,9.0f,10.0f}),
        "cache bone indices while rereading current transforms");
    for (int32_t id = 701; id < 750; ++id) {
        renderer.Set(0x20, id);
        Check(Read(frame, entity.ptr(), true, server.ptr(), pose), "cache bounded crowd rig metadata");
    }
    renderer.Set(0x20, int32_t{700});
    namesBefore = nameCalls;
    Check(Read(frame, entity.ptr(), true, server.ptr(), pose) && nameCalls == namesBefore,
        "retain rig mappings beyond thirty-two visible characters");
    // Exact names verified in both installed Man/Woman character prefabs.
    constexpr std::array<const char*, kJointCount> installedLabels{
        "M_spine_1_jnt", "M_spine_2_jnt", "M_spine_3_jnt", "M_neck_jnt", "M_head_1_jnt",
        "L_arm_0_jnt", "L_arm_1_jnt", "L_arm_2_jnt", "L_arm_3_jnt",
        "R_arm_0_jnt", "R_arm_1_jnt", "R_arm_2_jnt", "R_arm_3_jnt",
        "L_leg_1_jnt", "L_leg_2_jnt", "L_leg_3_jnt", "R_leg_1_jnt", "R_leg_2_jnt", "R_leg_3_jnt"
    };
    for (size_t i = 0; i < names.size(); ++i) {
        const size_t length = std::strlen(installedLabels[i]);
        names[i].Set(0x10, static_cast<int32_t>(length));
        for (size_t j = 0; j < length; ++j)
            names[i].Set(0x14 + j * 2, static_cast<uint16_t>(installedLabels[i][j]));
    }
    mesh.Set(0x10, int32_t{801});
    Check(Read(frame, entity.ptr(), true, server.ptr(), pose) &&
        pose.validMask == (uint32_t{1} << kJointCount) - 1,
        "map every installed numbered character-rig joint");
    for (size_t i = 0; i < bones.size(); ++i)
        Check(Same(pose.joints[i], Load<Vec3>(bones[i].ptr(), 0x10)),
            "preserve actual installed-rig joint world positions");

    for (size_t i = 0; i < names.size(); ++i) {
        constexpr char prefix[] = "Armature:";
        const size_t labelLength = std::strlen(installedLabels[i]);
        names[i].Set(0x10, static_cast<int32_t>(sizeof(prefix) - 1 + labelLength));
        for (size_t j = 0; j < sizeof(prefix) - 1; ++j)
            names[i].Set(0x14 + j * 2, static_cast<uint16_t>(prefix[j]));
        for (size_t j = 0; j < labelLength; ++j)
            names[i].Set(0x14 + (sizeof(prefix) - 1 + j) * 2, static_cast<uint16_t>(installedLabels[i][j]));
    }
    mesh.Set(0x10, int32_t{802});
    Check(Read(frame, entity.ptr(), true, server.ptr(), pose) &&
        pose.validMask == (uint32_t{1} << kJointCount) - 1,
        "recognize namespace-prefixed installed-rig labels without inferred joints");

    Object<0x40> incompleteLod;
    Object<0x30> incompleteRenderer;
    Object<0x20> incompleteMesh;
    Object<0x30> unknownBone;
    Object<0x28> incompleteBones;
    Object<0x40> unknownName;
    incompleteLod.Set(0, lodClass.ptr()); incompleteLod.Set(0x38, incompleteRenderer.ptr());
    incompleteRenderer.Set(0, rendererClass.ptr()); incompleteRenderer.Set(0x10, incompleteBones.ptr());
    incompleteRenderer.Set(0x18, incompleteMesh.ptr()); incompleteRenderer.Set(0x20, int32_t{900});
    incompleteMesh.Set(0, meshClass.ptr()); incompleteMesh.Set(0x10, int32_t{901});
    incompleteBones.Set(0x18, size_t{1}); incompleteBones.Set(0x20, unknownBone.ptr());
    unknownBone.Set(0, transformClass.ptr()); unknownBone.Set(0x20, unknownName.ptr());
    unknownName.Set(0x10, int32_t{3});
    unknownName.Set(0x14, uint16_t{'F'}); unknownName.Set(0x16, uint16_t{'X'}); unknownName.Set(0x18, uint16_t{'0'});
    lods.Set(0x18, size_t{2}); lods.Set(0x20, incompleteLod.ptr()); lods.Set(0x28, lod.ptr());
    const int arraysBefore = boneArrayCalls;
    Check(Read(frame, entity.ptr(), true, server.ptr(), pose) &&
        pose.validMask == (uint32_t{1} << kJointCount) - 1 && boneArrayCalls == arraysBefore + 2,
        "continue to usable LOD when the first skin exposes no recognized joints");
    lods.Set(0x18, size_t{1}); lods.Set(0x20, lod.ptr());

    // A .NET dictionary keeps _count and the entries array when a removed slot is
    // recycled, so identity/count/capacity cannot prove cached bindings are live.
    Object<0xF0> recycledView;
    Object<0x30> recycledMovement, recycledRoot;
    recycledView.Set(0, viewClass.ptr()); recycledView.Set(0x20, recycledMovement.ptr());
    recycledMovement.Set(0, movementClass.ptr()); recycledMovement.Set(0x20, recycledRoot.ptr());
    recycledRoot.Set(0, transformClass.ptr()); recycledRoot.Set(0x10, Vec3{50.0f, 1.0f, 60.0f});
    Check(BeginFrame(frame) && frame.viewCount == 1, "prime the view cache before slot recycling");
    entries.Set(0x30, recycledView.ptr());
    Check(BeginFrame(frame) && Read(frame, entity.ptr(), true, server.ptr(), pose, false) &&
        pose.rendered && Same(pose.root, {50.0f, 1.0f, 60.0f}),
        "view replaced in a recycled slot is not served from the 150 ms cache");
    entries.Set(0x30, view.ptr());
    Check(BeginFrame(frame) && frame.viewCount == 1, "prime the view cache again");
    entries.Set(0x20, int32_t{43}); entries.Set(0x28, int32_t{43});
    Check(BeginFrame(frame) && frame.viewCount == 1 &&
        Read(frame, entity.ptr(), true, server.ptr(), pose, false) && !pose.rendered &&
        Same(pose.root, {18.0f, 2.0f, 7.0f}),
        "entity id re-keyed in a recycled slot loses its cached view binding");
    entries.Set(0x20, int32_t{42}); entries.Set(0x28, int32_t{42});
    Check(BeginFrame(frame) && frame.viewCount == 1, "prime the view cache for slot removal");
    entries.Set(0x24, int32_t{-3}); // freed entry: next < -1
    Check(!BeginFrame(frame) && frame.viewCount == 0,
        "freed dictionary slot drops its binding instead of replaying the cache");
    entries.Set(0x24, int32_t{-1});
    Check(BeginFrame(frame) && frame.viewCount == 1 &&
        Read(frame, entity.ptr(), true, server.ptr(), pose, false) && pose.rendered,
        "restored dictionary slot is rediscovered immediately");

    dictionary.Set(0x20, int32_t{5000});
    Check(!BeginFrame(frame) && frame.viewCount == 0, "bound corrupt view dictionary count");
    Check(Read(frame, entity.ptr(), true, server.ptr(), pose) && !pose.rendered && pose.validMask == 0 &&
        Same(pose.root, {18.0f,2.0f,7.0f}), "fall back to client interpolation model when view is absent");
    entity.Set(0x18, static_cast<void*>(nullptr));
    Check(Read(frame, entity.ptr(), true, server.ptr(), pose) && Same(pose.root, {-100.0f,-100.0f,-100.0f}),
        "use server transform only as final fallback");
    Check(!Read(frame, entity.ptr(), true, nullptr, pose) && Same(pose.root, {}) && pose.validMask == 0,
        "clear output when every position source fails");
    frame.ownerThread += 1;
    Check(!Read(frame, entity.ptr(), true, server.ptr(), pose), "reject pose reads from another thread");
    EndFrame(frame);
    Check(!frame.active && frame.viewCount == 0 && !Read(frame, entity.ptr(), true, server.ptr(), pose),
        "discard callback-owned view references on frame end");
    std::printf("PASS: %d rendered pose checks\n", checks);
}
