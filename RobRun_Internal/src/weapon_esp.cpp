#include "weapon_esp.h"
#include "config.h"
#include "il2cpp.h"
#include "renderer.h"
#include "obf_str.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <limits>

namespace rr::weapon_esp {
namespace {
using il2cpp::Il2CppClass;
using il2cpp::MethodInfo;
constexpr uint32_t kMissing = std::numeric_limits<uint32_t>::max();
constexpr uint32_t kCharacterWeaponOffset = 0x150;
constexpr uint32_t kStringLength = 0x10;
constexpr uint32_t kStringData = 0x14;

#include "weapon_icons.inl"

enum class Method : uint8_t { HasValue, Value, Id, Total };
constexpr std::array<obf::FixedBlob<char, 64>, static_cast<size_t>(Method::Total)> kMethods{
    RR_TBL("get_HasValue"), RR_TBL("get_Value"), RR_TBL("get_Id")
};
struct Access {
    Il2CppClass* klass = nullptr;
    std::array<const MethodInfo*, static_cast<size_t>(Method::Total)> methods{};
    uint32_t tried = 0;
    uint32_t weaponOffset = kMissing;
    bool fieldTried = false;
};
std::array<Access, 64> g_types{};
size_t g_nextType = 0;
uintptr_t g_metadataBase = 0;

struct DescCacheEntry {
    std::array<char, 80> rawId{};
    Snapshot snapshot{};
    bool valid = false;
};
std::array<DescCacheEntry, 128> g_descCache{};
size_t g_nextDesc = 0;

Il2CppClass* ClassOf(void* object) {
    Il2CppClass* klass = nullptr;
    il2cpp::SafeReadPtr(object, reinterpret_cast<void**>(&klass));
    return klass;
}

Access& Type(Il2CppClass* klass) {
    for (auto& value : g_types) if (value.klass == klass) return value;
    auto& value = g_types[g_nextType++ % g_types.size()];
    value = {};
    value.klass = klass;
    return value;
}

const MethodInfo* Resolve(Il2CppClass* klass, Method method) {
    if (!klass) return nullptr;
    auto& type = Type(klass);
    const size_t index = static_cast<size_t>(method);
    const uint32_t bit = uint32_t{1} << index;
    if (!(type.tried & bit)) {
        type.tried |= bit;
        const MethodInfo* resolved = nullptr;
        if (il2cpp::RunGuarded([&]() {
            const auto name = kMethods[index].Dec();
            resolved = il2cpp::FindMethod(klass, name.c_str(), 0);
        }))
            type.methods[index] = resolved;
        else
            type.methods[index] = nullptr;
    }
    return type.methods[index];
}

void* Pointer(void* object, Method getter) {
    const auto* method = Resolve(ClassOf(object), getter);
    auto call = reinterpret_cast<void* (*)(void*, const MethodInfo*)>(il2cpp::GetMethodPointer(method));
    if (!call) return nullptr;
    void* out = nullptr;
    if (!il2cpp::RunGuarded([&]() { out = call(object, method); })) return nullptr;
    return out;
}

bool HasWeapon(void* object) {
    const auto* method = Resolve(ClassOf(object), Method::HasValue);
    auto call = reinterpret_cast<bool (*)(void*, const MethodInfo*)>(il2cpp::GetMethodPointer(method));
    if (!call) return false;
    bool result = false;
    return il2cpp::RunGuarded([&]() { result = call(object, method); }) && result;
}

uint32_t WeaponOffset(Il2CppClass* klass) {
    if (!klass) return kMissing;
    auto& type = Type(klass);
    if (!type.fieldTried) {
        type.fieldTried = true;
        uint32_t resolved = kMissing;
        if (il2cpp::RunGuarded([&]() {
            if (il2cpp::g_api.class_get_field_from_name && il2cpp::g_api.field_get_offset) {
                auto* field = il2cpp::g_api.class_get_field_from_name(klass, RR_S("<Weapon>k__BackingField"));
                if (field) {
                    const size_t offset = il2cpp::g_api.field_get_offset(field);
                    if (offset >= 0x10 && offset <= 0x10000) resolved = static_cast<uint32_t>(offset);
                }
            }
            if (resolved == kMissing && il2cpp::g_api.class_get_name) {
                const char* name = il2cpp::g_api.class_get_name(klass);
                if (name && std::strcmp(name, RR_S("BattleCharacterModel")) == 0)
                    resolved = kCharacterWeaponOffset;
            }
        })) {
            type.weaponOffset = resolved;
        } else {
            type.weaponOffset = kMissing;
        }
    }
    return type.weaponOffset;
}

template<size_t Count>
bool CopyString(void* string, std::array<char, Count>& out) {
    out = {};
    int32_t length = 0;
    if (!string || !il2cpp::SafeRead<int32_t>(string, kStringLength, &length) ||
        length <= 0 || length >= static_cast<int32_t>(Count)) return false;
    std::array<uint16_t, Count> wide{};
    const auto* src = reinterpret_cast<const uint16_t*>(reinterpret_cast<const uint8_t*>(string) + kStringData);
    if (!il2cpp::RunGuarded([&]() {
        std::memcpy(wide.data(), src, static_cast<size_t>(length) * sizeof(uint16_t));
    })) return false;
    for (int32_t i = 0; i < length; ++i) {
        const uint16_t value = wide[static_cast<size_t>(i)];
        if (value < 32 || value > 126) { out = {}; return false; }
        out[static_cast<size_t>(i)] = static_cast<char>(value);
    }
    return true;
}

std::array<char, 80> Normalize(const char* source) {
    std::array<char, 80> result{};
    size_t written = 0;
    for (size_t i = 0; source[i] && written + 1 < result.size(); ++i) {
        char value = source[i];
        if (value >= 'A' && value <= 'Z') value = static_cast<char>(value + 'a' - 'A');
        if ((value >= 'a' && value <= 'z') || (value >= '0' && value <= '9')) result[written++] = value;
    }
    return result;
}

std::array<char, 80> Canonical(const char* id) {
    auto normalized = Normalize(id);
    if (std::strncmp(normalized.data(), "tag12", 5) == 0) {
        const char* suffix = normalized.data() + 5;
        if (*suffix == '\0' || (suffix[0] == 'm' && suffix[1] >= '1' && suffix[1] <= '3' && suffix[2] == '\0')) {
            std::array<char, 80> canonical{};
            std::snprintf(canonical.data(), canonical.size(), "tag12k%s", suffix);
            normalized = canonical;
        }
    }
    return normalized;
}

const std::array<uint32_t, kAtlasWidth * kAtlasHeight>& AtlasPixels() {
    static std::array<uint32_t, kAtlasWidth * kAtlasHeight> pixels{};
    static const bool initialized = [] {
        size_t offset = 0;
        for (const auto& run : kAtlasRuns) {
            if (run.count > pixels.size() - offset) { pixels.fill(0); return false; }
            std::fill_n(pixels.begin() + offset, run.count, run.color);
            offset += run.count;
        }
        return offset == pixels.size();
    }();
    (void)initialized;
    return pixels;
}

const AtlasEntry* IconEntry(const Snapshot& weapon) {
    return weapon.valid && weapon.iconIndex >= 0 && static_cast<size_t>(weapon.iconIndex) < std::size(kAtlasEntries)
        ? &kAtlasEntries[static_cast<size_t>(weapon.iconIndex)] : nullptr;
}
} // namespace

Snapshot DescribeId(const char* id) {
    Snapshot result;
    if (!id) return result;
    size_t length = 0;
    for (; length < result.id.size(); ++length) {
        const unsigned char value = static_cast<unsigned char>(id[length]);
        if (value == 0) break;
        if (length + 1 >= result.id.size() ||
            !((value >= 'a' && value <= 'z') || (value >= 'A' && value <= 'Z') ||
              (value >= '0' && value <= '9') || value == '_' || value == '-')) return {};
        result.id[length] = static_cast<char>(value);
    }
    if (!length || length >= result.id.size()) return {};
    const auto normalized = Canonical(result.id.data());
    for (const auto& entry : kWeaponVariants) {
        if (std::strcmp(normalized.data(), entry.id) != 0) continue;
        std::snprintf(result.name.data(), result.name.size(), "%s", entry.name);
        std::snprintf(result.baseName.data(), result.baseName.size(), "%s", entry.baseName);
        std::snprintf(result.family.data(), result.family.size(), "%s", entry.family);
        result.tier = entry.tier;
        result.tierKnown = entry.tier != 0;
        result.valid = true;
        for (size_t i = 0; i < std::size(kAtlasEntries); ++i) {
            if (std::strcmp(entry.family, kAtlasEntries[i].family) == 0) {
                result.iconIndex = static_cast<int16_t>(i);
                break;
            }
        }
        return result;
    }
    return {};
}

Snapshot Read(void* entity, bool isPlayer, void* characterModel) {
    Snapshot result;
    if (!il2cpp::g_api.initialized) return result;
    if (g_metadataBase != il2cpp::g_api.base) {
        Shutdown();
        g_metadataBase = il2cpp::g_api.base;
    }
    if (!characterModel && entity) {
        const auto field = isPlayer ? offsets::field::PlayerEntity_ServerModel : offsets::field::BattleCharEntity_ServerModel;
        il2cpp::SafeRead<void*>(entity, field, &characterModel);
    }
    const auto offset = WeaponOffset(ClassOf(characterModel));
    void* model = nullptr;
    if (offset == kMissing || !il2cpp::SafeRead<void*>(characterModel, offset, &model) || !model || !HasWeapon(model)) return result;
    void* description = Pointer(model, Method::Value);
    if (!description || !CopyString(Pointer(description, Method::Id), result.id)) return {};
    for (const auto& cached : g_descCache) {
        if (cached.valid && std::strcmp(cached.rawId.data(), result.id.data()) == 0)
            return cached.snapshot;
    }
    Snapshot resolved = DescribeId(result.id.data());
    if (!resolved.valid) {
        resolved = result;
        resolved.valid = true;
        std::snprintf(resolved.name.data(), resolved.name.size(), "%s", result.id.data());
        std::snprintf(resolved.baseName.data(), resolved.baseName.size(), "%s", result.id.data());
    }
    auto& dst = g_descCache[g_nextDesc++ % g_descCache.size()];
    dst = {result.id, resolved, true};
    return resolved;
}

bool IconSize(const Snapshot& weapon, float maxWidth, float maxHeight, float& width, float& height) {
    width = height = 0.0f;
    const auto* icon = IconEntry(weapon);
    if (!icon || !std::isfinite(maxWidth) || !std::isfinite(maxHeight) || maxWidth <= 0.0f || maxHeight <= 0.0f) return false;
    const float scale = (std::min)(maxWidth / static_cast<float>(icon->width), maxHeight / static_cast<float>(icon->height));
    width = static_cast<float>(icon->width) * scale;
    height = static_cast<float>(icon->height) * scale;
    return true;
}

bool DrawIcon(const Snapshot& weapon, float x, float y, float maxWidth, float maxHeight, uint32_t color) {
    float width = 0.0f, height = 0.0f;
    if (!IconSize(weapon, maxWidth, maxHeight, width, height)) return false;
    const auto& icon = *IconEntry(weapon);
    return renderer::DrawImageRgba(AtlasPixels().data(), static_cast<uint32_t>(kAtlasWidth), static_cast<uint32_t>(kAtlasHeight),
        x, y, width, height,
        static_cast<float>(icon.x) / kAtlasWidth, static_cast<float>(icon.y) / kAtlasHeight,
        static_cast<float>(icon.x + icon.width) / kAtlasWidth, static_cast<float>(icon.y + icon.height) / kAtlasHeight, color);
}

void Shutdown() {
    g_types = {};
    g_nextType = 0;
    g_descCache = {};
    g_nextDesc = 0;
    g_metadataBase = 0;
}

} // namespace rr::weapon_esp
