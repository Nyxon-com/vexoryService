#include "weapon_esp.h"
#include "il2cpp.h"
#include "renderer.h"
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>

namespace {
int checks = 0, methodLookups = 0, drawCalls = 0;
const uint32_t* drawnPixels = nullptr;
uint32_t drawnWidth = 0, drawnHeight = 0;
float drawWidth = 0.0f, drawHeight = 0.0f;
void Check(bool condition, const char* label) {
    ++checks;
    if (!condition) { std::fprintf(stderr, "FAIL: %s\n", label); std::exit(1); }
}
template<size_t Size> struct Object {
    alignas(16) std::array<unsigned char, Size> bytes{};
    void* ptr() { return bytes.data(); }
    template<class Value> void Set(size_t offset, Value value) {
        if (offset + sizeof(value) > Size) std::abort();
        std::memcpy(bytes.data() + offset, &value, sizeof(value));
    }
};
template<class Value> Value Load(void* object, size_t offset) {
    Value value{};
    std::memcpy(&value, static_cast<const unsigned char*>(object) + offset, sizeof(value));
    return value;
}
struct Class {
    const char* name;
    rr::il2cpp::Il2CppClass* ptr() { return reinterpret_cast<rr::il2cpp::Il2CppClass*>(this); }
};
Class characterClass{"BattleCharacterModel"}, weaponClass{"WeaponModel"},
    descriptionClass{"WeaponDescription"}, unknownClass{"UnknownWeapon"};
struct Method {
    void* call;
    const rr::il2cpp::MethodInfo* ptr() const { return reinterpret_cast<const rr::il2cpp::MethodInfo*>(this); }
};
bool Has(void* object, const void*) { return Load<bool>(object, 0x18); }
void* Value(void* object, const void*) { return Load<void*>(object, 0x10); }
void* Id(void* object, const void*) { return Load<void*>(object, 0x10); }
Method hasMethod{reinterpret_cast<void*>(&Has)}, valueMethod{reinterpret_cast<void*>(&Value)},
    idMethod{reinterpret_cast<void*>(&Id)};
const char* ClassName(rr::il2cpp::Il2CppClass* klass) { return reinterpret_cast<Class*>(klass)->name; }
const rr::il2cpp::MethodInfo* Lookup(rr::il2cpp::Il2CppClass* klass, const char* name, int arguments) {
    ++methodLookups;
    if (arguments != 0) return nullptr;
    if (klass == weaponClass.ptr() && std::strcmp(name, "get_HasValue") == 0) return hasMethod.ptr();
    if (klass == weaponClass.ptr() && std::strcmp(name, "get_Value") == 0) return valueMethod.ptr();
    if (klass == descriptionClass.ptr() && std::strcmp(name, "get_Id") == 0) return idMethod.ptr();
    return nullptr;
}
void SetString(Object<0xC0>& string, const char* text) {
    const size_t length = std::strlen(text);
    string.bytes = {};
    string.Set(0x10, static_cast<int32_t>(length));
    for (size_t i = 0; i < length; ++i) string.Set(0x14 + i * 2, static_cast<uint16_t>(text[i]));
}
}

namespace rr::il2cpp {
const MethodInfo* FindMethod(Il2CppClass* klass, const char* name, int arguments) {
    return g_api.class_get_method_from_name ? g_api.class_get_method_from_name(klass, name, arguments) : nullptr;
}
void* GetMethodPointer(const MethodInfo* method) { return method ? *reinterpret_cast<void* const*>(method) : nullptr; }
}
namespace rr::renderer {
bool DrawImageRgba(const uint32_t* pixels, uint32_t textureWidth, uint32_t textureHeight,
                   float, float, float width, float height, float u0, float v0, float u1, float v1, uint32_t) {
    ++drawCalls;
    drawnPixels = pixels; drawnWidth = textureWidth; drawnHeight = textureHeight;
    drawWidth = width; drawHeight = height;
    return pixels && u0 >= 0.0f && v0 >= 0.0f && u1 <= 1.0f && v1 <= 1.0f && u1 > u0 && v1 > v0;
}
}

int main() {
    using namespace rr;
    using namespace rr::weapon_esp;
    struct Family { const char* id; uint8_t tierMask; };
    constexpr std::array<Family, 17> provenFamilies{{
        {"apscalar", 14}, {"cb45", 14}, {"dp9", 6}, {"drm14", 14}, {"harris500", 14},
        {"jp7", 14}, {"kl545", 14}, {"lbr44", 6}, {"lmg", 4}, {"mc10", 14},
        {"ordr12", 14}, {"pdw90", 14}, {"rc556", 14}, {"srreaper", 14},
        {"starh", 14}, {"tag12k", 14}, {"vulture50", 6}
    }};
    size_t verifiedTiers = 0;
    for (const auto& family : provenFamilies) {
        const auto base = DescribeId(family.id);
        Check(base.valid && !base.tierKnown && base.tier == 0 && base.iconIndex >= 0 &&
            std::strcmp(base.family.data(), family.id) == 0 && base.baseName[0],
            "pure preview lookup resolves installed base family without fabricating a Mk tier");
        for (uint8_t tier = 1; tier <= 3; ++tier) {
            char variantId[80]{};
            std::snprintf(variantId, sizeof(variantId), "%s_m%u", family.id, static_cast<unsigned>(tier));
            const auto variant = DescribeId(variantId);
            if (family.tierMask & (1u << tier)) {
                ++verifiedTiers;
                char tierText[8]{};
                std::snprintf(tierText, sizeof(tierText), "Mk%u", static_cast<unsigned>(tier));
                Check(variant.valid && variant.tierKnown && variant.tier == tier &&
                    variant.iconIndex == base.iconIndex &&
                    std::strcmp(variant.family.data(), family.id) == 0 &&
                    std::strcmp(variant.baseName.data(), base.baseName.data()) == 0 &&
                    std::strstr(variant.name.data(), tierText),
                    "each exact installed Mk-prefab variant keeps its own tier and friendly name with real shared family art");
            } else {
                Check(!variant.valid && !variant.tierKnown && variant.tier == 0 && variant.iconIndex == -1,
                    "a missing Mk-prefab variant is not inferred from other tiers in its family");
            }
        }
    }
    Check(verifiedTiers == 46, "cover all 46 exact installed Mk-prefab variants");
    Check(!DescribeId(nullptr).valid && !DescribeId("").valid, "reject null and empty preview IDs");
    std::array<char, 80> unterminated{};
    unterminated.fill('a');
    Check(!DescribeId(unterminated.data()).valid, "bound preview lookup before reading beyond an unterminated maximum-length ID");
    constexpr std::array<const char*, 8> unknownIds{
        "kl545_m0", "kl545_m4", "kl545_m30", "kl545_m1skin", "kl545_s_1",
        "kl545/m1", "tag12prototype_m1", "future_weapon_m1"
    };
    for (const char* value : unknownIds)
        Check(!DescribeId(value).valid, "reject unsupported suffixes and unsafe punctuation without guessing weapon metadata");
    const auto exactPreview = DescribeId("KL_545_M_3");
    Check(exactPreview.valid && std::strcmp(exactPreview.name.data(), "KL-545 Mk3") == 0 &&
        std::strcmp(exactPreview.baseName.data(), "KL-545") == 0 && exactPreview.tier == 3,
        "normalize known ID separators while keeping full and compact display names separate");
    il2cpp::g_api.initialized = true;
    il2cpp::g_api.base = 1;
    il2cpp::g_api.class_get_name = &ClassName;
    il2cpp::g_api.class_get_method_from_name = &Lookup;
    Object<0x158> character;
    Object<0x20> weapon, description;
    Object<0x40> entity;
    Object<0xC0> id;
    character.Set(0, characterClass.ptr()); character.Set(0x150, weapon.ptr());
    weapon.Set(0, weaponClass.ptr()); weapon.Set(0x10, description.ptr()); weapon.Set(0x18, true);
    description.Set(0, descriptionClass.ptr()); description.Set(0x10, id.ptr());
    SetString(id, "kl545_m1");
    auto snapshot = Read(entity.ptr(), false, character.ptr());
    Check(snapshot.valid && std::strcmp(snapshot.id.data(), "kl545_m1") == 0 &&
        std::strcmp(snapshot.name.data(), "KL-545 Mk1") == 0 && snapshot.iconIndex >= 0,
        "read active weapon description and match actual English weapon name and sprite");
    const auto saved = snapshot;
    const int initialLookups = methodLookups;
    snapshot = Read(entity.ptr(), false, character.ptr());
    Check(methodLookups == initialLookups && snapshot.valid, "cache weapon getter resolution across snapshots");
    SetString(id, "kl_545_m_3");
    snapshot = Read(entity.ptr(), false, character.ptr());
    Check(snapshot.valid && std::strcmp(snapshot.name.data(), "KL-545 Mk3") == 0 && snapshot.iconIndex == saved.iconIndex,
        "normalize actual weapon tier ID separators while sharing its correct weapon-family sprite");
    Check(std::strcmp(saved.name.data(), "KL-545 Mk1") == 0, "snapshot names contain copied bytes rather than managed references");

    constexpr std::array<const char*, 3> tagIds{"tag12_m1", "tag12_m2", "tag12_m3"};
    constexpr std::array<const char*, 3> tagNames{"TAG-12K Mk1", "TAG-12K Mk2", "TAG-12K Mk3"};
    for (size_t tier = 0; tier < tagIds.size(); ++tier) {
        SetString(id, tagIds[tier]);
        snapshot = Read(entity.ptr(), false, character.ptr());
        Check(snapshot.valid && std::strcmp(snapshot.name.data(), tagNames[tier]) == 0 && snapshot.iconIndex >= 0,
            "resolve installed TAG-12 localization aliases before friendly-name lookup");
    }
    SetString(id, "vulture50_m1");
    snapshot = Read(entity.ptr(), false, character.ptr());
    Check(snapshot.valid && std::strcmp(snapshot.name.data(), "Vulture 50 Mk1") == 0 && snapshot.iconIndex >= 0 &&
        snapshot.tierKnown && snapshot.tier == 1 && std::strcmp(snapshot.baseName.data(), "Vulture 50") == 0,
        "retain verified prefab Mk metadata when only the family has a localized name");
    SetString(id, "tag12prototype_m1");
    snapshot = Read(entity.ptr(), false, character.ptr());
    Check(snapshot.valid && std::strcmp(snapshot.name.data(), "tag12prototype_m1") == 0 && snapshot.iconIndex == -1,
        "do not apply TAG-12 aliases to unrelated identifiers with the same prefix");

    constexpr std::array<const char*, 17> ids{
        "apscalar_m1", "cb45_m1", "dp9_m1", "drm14_m1", "harris500_m1", "jp7_m1", "kl545_m1",
        "lbr44_m1", "lmg_m2", "mc10_m1", "ordr12_m1", "pdw90_m1", "rc556_m1", "srreaper_m1",
        "starh_m1", "tag12k_m1", "vulture50_m1"
    };
    std::array<bool, 17> seen{};
    for (const char* value : ids) {
        SetString(id, value);
        snapshot = Read(entity.ptr(), false, character.ptr());
        Check(snapshot.valid && snapshot.iconIndex >= 0 && snapshot.iconIndex < 17,
            "match every installed base weapon family to an extracted actual sprite");
        seen[static_cast<size_t>(snapshot.iconIndex)] = true;
        float width = 0.0f, height = 0.0f;
        Check(IconSize(snapshot, 72.0f, 24.0f, width, height) && width <= 72.001f && height <= 24.001f && width > 0.0f && height > 0.0f,
            "fit each real weapon icon without exceeding the ESP label slot");
        Check(DrawIcon(snapshot, 20.0f, 30.0f, 72.0f, 24.0f) &&
            std::fabs(drawWidth - width) < 0.001f && std::fabs(drawHeight - height) < 0.001f,
            "draw the actual cropped atlas region with preserved aspect ratio");
    }
    for (bool value : seen) Check(value, "each weapon family resolves to a distinct actual icon");
    size_t colored = 0, transparent = 0;
    for (size_t i = 0; i < static_cast<size_t>(drawnWidth) * drawnHeight; ++i) {
        if ((drawnPixels[i] >> 24) == 0) ++transparent;
        else if ((drawnPixels[i] & 0xFFFFFFu) != 0xFFFFFFu) ++colored;
    }
    Check(drawnWidth == 512 && drawnHeight == 320 && colored > 10000 && transparent > 50000,
        "decode embedded actual textured weapon sprites and their transparent backgrounds");

    SetString(id, "future_weapon_m1");
    snapshot = Read(entity.ptr(), false, character.ptr());
    Check(snapshot.valid && snapshot.iconIndex == -1 && std::strcmp(snapshot.name.data(), "future_weapon_m1") == 0,
        "preserve an unknown weapon ID without substituting an unrelated weapon icon");
    const int callsBefore = drawCalls;
    Check(!DrawIcon(snapshot, 0.0f, 0.0f, 72.0f, 24.0f) && drawCalls == callsBefore,
        "emit no invented icon when no real asset matches");
    snapshot = saved;
    float width = 1.0f, height = 1.0f;
    Check(!IconSize(snapshot, std::numeric_limits<float>::quiet_NaN(), 24.0f, width, height) && width == 0.0f && height == 0.0f,
        "reject nonfinite icon layout bounds and clear output dimensions");
    snapshot.iconIndex = 30000;
    Check(!IconSize(snapshot, 72.0f, 24.0f, width, height), "bound malformed icon indices");
    weapon.Set(0x18, false);
    Check(!Read(entity.ptr(), false, character.ptr()).valid, "hide empty hands and nonweapon held items");
    weapon.Set(0x18, true);
    weapon.Set(0, unknownClass.ptr());
    Check(!Read(entity.ptr(), false, character.ptr()).valid, "fail closed when active-weapon getters are unavailable");
    weapon.Set(0, weaponClass.ptr());
    SetString(id, "rc556_m2");
    entity.Set(offsets::field::BattleCharEntity_ServerModel, character.ptr());
    Check(std::strcmp(Read(entity.ptr(), false, nullptr).name.data(), "RC 5.56 Mk2") == 0,
        "resolve a remote character server model from the real entity wrapper");
    id.Set(0x10, int32_t{1000});
    Check(!Read(entity.ptr(), false, character.ptr()).valid, "reject corrupt managed weapon-ID lengths");
    Shutdown();
    std::printf("PASS: %d weapon ESP checks\n", checks);
}
