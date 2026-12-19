#include "entity_identity.h"
#include "il2cpp.h"
#include "config.h"
#include "obf_str.h"
#include <array>
#include <cstdio>
#include <cstring>

namespace rr::identity {
namespace {

// Global.dll.cs: Game.Global.Party.PartyModel._regionUserPartyData.
constexpr uint32_t kPartyRegionUserData = 0x58;
// Il2CppString has its UTF-16 length and first code unit after the object header.
constexpr uint32_t kStringLength = 0x10;
constexpr uint32_t kStringChars = 0x14;
constexpr int32_t kMaxMembershipIdLength = 128;
constexpr size_t kMethodCacheCapacity = 64;

struct CachedMethod {
    il2cpp::Il2CppClass* klass = nullptr;
    char name[48]{};
    int args = 0;
    const il2cpp::MethodInfo* method = nullptr;
};
std::array<CachedMethod, kMethodCacheCapacity> methodCache{};
size_t methodCount = 0;
uintptr_t cachedRuntimeBase = 0;

const il2cpp::MethodInfo* SafeFindMethod(il2cpp::Il2CppClass* klass, const char* name, int args) {
    const il2cpp::MethodInfo* method = nullptr;
    if (!il2cpp::RunGuarded([&]() { method = il2cpp::FindMethod(klass, name, args); })) return nullptr;
    return method;
}

const il2cpp::MethodInfo* Method(void* object, const char* name, int args) {
    if (!il2cpp::g_api.initialized || !object) return nullptr;
    if (cachedRuntimeBase != il2cpp::g_api.base) {
        cachedRuntimeBase = il2cpp::g_api.base;
        methodCount = 0;
    }
    il2cpp::Il2CppClass* klass = nullptr;
    if (!il2cpp::SafeReadPtr(object, reinterpret_cast<void**>(&klass)) || !klass) return nullptr;
    for (size_t i = 0; i < methodCount; ++i) {
        const auto& cached = methodCache[i];
        if (cached.klass == klass && cached.args == args && std::strcmp(cached.name, name) == 0)
            return cached.method;
    }
    const auto* method = SafeFindMethod(klass, name, args);
    // Missing metadata is retried after assemblies finish loading.
    if (method && methodCount < methodCache.size()) {
        auto& entry = methodCache[methodCount++];
        entry.klass = klass;
        entry.args = args;
        entry.method = method;
        std::snprintf(entry.name, sizeof(entry.name), "%s", name ? name : "");
    }
    return method;
}

template <typename T>
bool Getter(void* object, const char* name, T& result) {
    result = T{};
    const auto* method = Method(object, name, 0);
    using Function = T (*)(void*, const void*);
    auto function = reinterpret_cast<Function>(il2cpp::GetMethodPointer(method));
    if (!function) return false;
    T value{};
    if (!il2cpp::RunGuarded([&]() { value = function(object, method); })) {
        result = T{};
        return false;
    }
    result = value;
    return true;
}

bool Member(void* model, const char* name, int64_t publicId) {
    const auto* method = Method(model, name, 1);
    using Function = bool (*)(void*, int64_t, const void*);
    auto function = reinterpret_cast<Function>(il2cpp::GetMethodPointer(method));
    if (!function || publicId <= 0) return false;
    bool result = false;
    return il2cpp::RunGuarded([&]() { result = function(model, publicId, method); }) && result;
}

bool String(void* managed, std::u16string& result) {
    result.clear();
    int32_t length = 0;
    if (!managed || !il2cpp::SafeRead<int32_t>(managed, kStringLength, &length) ||
        length <= 0 || length > kMaxMembershipIdLength) return false;
    std::u16string next;
    next.reserve(static_cast<size_t>(length));
    for (int32_t i = 0; i < length; ++i) {
        char16_t value = 0;
        const uint32_t offset = kStringChars + static_cast<uint32_t>(i) * static_cast<uint32_t>(sizeof(char16_t));
        if (!il2cpp::SafeRead<char16_t>(managed, offset, &value) || value == u'\0') return false;
        next.push_back(value);
    }
    result.swap(next);
    return true;
}

const char* ClassName(il2cpp::Il2CppClass* klass) {
    if (!klass || !il2cpp::g_api.class_get_name) return nullptr;
    const char* name = nullptr;
    if (!il2cpp::RunGuarded([&]() { name = il2cpp::g_api.class_get_name(klass); })) return nullptr;
    return name;
}

bool PublicId(void* entity, int64_t& result) {
    result = 0;
    if (!entity) return false;
    // The local entity is PlayerEntityModel: PublicId is a plain field, no call needed.
    if (entity == g_status.playerEntity) {
        if (il2cpp::SafeRead<int64_t>(entity, offsets::field::PlayerEntity_PublicId, &result) && result > 0)
            return true;
    }
    il2cpp::Il2CppClass* klass = nullptr;
    const char* name = il2cpp::SafeReadPtr(entity, reinterpret_cast<void**>(&klass))
        ? ClassName(klass) : nullptr;
    if (name && std::strcmp(name, RR_S("PlayerEntityModel")) == 0) {
        // PublicId is a field on PlayerEntityModel; avoid managed dispatch.
        if (il2cpp::SafeRead<int64_t>(entity, offsets::field::PlayerEntity_PublicId, &result) && result > 0)
            return true;
        result = 0;
        return false;
    }
    if (name && std::strcmp(name, RR_S("BattleCharacterEntityModel")) == 0) {
        // Never call BattleCharacterEntityModel.get_PublicId(): it indexes the
        // character-slot dictionary with the entity id and throws
        // KeyNotFoundException for actors without a slot. That managed exception
        // is reported by Unity/Sentry as E-0904 and can interrupt the game loop.
        // Resolve it through the slots model's non-throwing Try API instead.
        // Layout: EntityModel.Id at 0x10, BattleCharacterEntityModel._slots at 0x18.
        void* slots = nullptr;
        int32_t entityModelId = 0;
        if (!il2cpp::SafeReadPtr(static_cast<const uint8_t*>(entity) + 0x18, &slots) || !slots ||
            !il2cpp::SafeRead<int32_t>(entity, 0x10, &entityModelId) || entityModelId == 0) {
            result = 0;
            return false;
        }
        const auto* method = Method(slots, RR_S("TryGetPublicIdByEntityId"), 2);
        using TryFn = bool (*)(void*, int32_t, int64_t*, const void*);
        auto function = reinterpret_cast<TryFn>(il2cpp::GetMethodPointer(method));
        if (!function) { result = 0; return false; }
        int64_t value = 0;
        bool found = false;
        if (!il2cpp::RunGuarded([&]() { found = function(slots, entityModelId, &value, method); }) ||
            !found || value <= 0) {
            result = 0;
            return false;
        }
        result = value;
        return true;
    }
    if (Getter(entity, RR_S("get_PublicId"), result) && result > 0) return true;
    if (il2cpp::SafeRead<int64_t>(entity, offsets::field::PlayerEntity_PublicId, &result) && result > 0) return true;
    result = 0;
    return false;
}

} // namespace

Context BuildContext() {
    Context context;
    if (!il2cpp::g_api.initialized) return context;
    void* global = nullptr;
    if (!Getter(g_status.gameModel, RR_S("get_GlobalModel"), global) || !global) return context;
    if (!PublicId(g_status.playerEntity, context.local.publicId)) {
        void* publicIdModel = nullptr;
        if (!Getter(global, RR_S("get_PublicIdModel"), publicIdModel) ||
            !Getter(publicIdModel, RR_S("get_Value"), context.local.publicId) || context.local.publicId <= 0) {
            context.local.publicId = 0;
            return context;
        }
    }

    bool hasClan = false;
    if (Getter(global, RR_S("get_ClanModel"), context.clanModel) &&
        Getter(context.clanModel, RR_S("get_HasClan"), hasClan) && hasClan) {
        void* id = nullptr;
        if (Getter(context.clanModel, RR_S("get_ClanId"), id)) String(id, context.local.clanId);
    }
    if (context.local.clanId.empty()) context.clanModel = nullptr;

    bool hasParty = false;
    if (Getter(global, RR_S("get_PartyModel"), context.partyModel) &&
        Getter(context.partyModel, RR_S("get_HasParty"), hasParty) && hasParty) {
        void* regionData = nullptr;
        void* idData = nullptr;
        void* id = nullptr;
        if (il2cpp::SafeReadPtr(static_cast<const uint8_t*>(context.partyModel) + kPartyRegionUserData, &regionData) &&
            Getter(regionData, RR_S("get_PartyId"), idData) && Getter(idData, RR_S("get_Value"), id))
            String(id, context.local.partyId);
    }
    if (context.local.partyId.empty()) context.partyModel = nullptr;
    return context;
}

bool Read(const Context& context, void* entity, void* /*battleCharacter*/, Identity& result) {
    result = {};
    if (!PublicId(entity, result.publicId)) return false;
    if (result.publicId == context.local.publicId) {
        result = context.local;
        return true;
    }
    // These queries consult actual rosters. Roles, clan tags, outfits, and
    // matching names carry no membership evidence.
    if (!context.local.clanId.empty() && Member(context.clanModel, RR_S("HasMember"), result.publicId))
        result.clanId = context.local.clanId;
    if (!context.local.partyId.empty() && Member(context.partyModel, RR_S("IsPartyMember"), result.publicId))
        result.partyId = context.local.partyId;
    return true;
}

bool AreAllies(const Identity& first, const Identity& second) {
    if (first.publicId <= 0 || second.publicId <= 0) return false;
    return (!first.clanId.empty() && first.clanId == second.clanId) ||
           (!first.partyId.empty() && first.partyId == second.partyId);
}

int ReadRole(void* battleCharacter) {
    if (!battleCharacter) return -1;
    void* roleModel = nullptr;
    if (!Getter(battleCharacter, RR_S("get_Role"), roleModel) || !roleModel) {
        if (!il2cpp::ReadInstancePointer(battleCharacter, RR_S("<Role>k__BackingField"), &roleModel) || !roleModel)
            il2cpp::SafeReadPtr(static_cast<const uint8_t*>(battleCharacter) + offsets::field::BattleChar_Role, &roleModel);
    }
    if (!roleModel) return -1;
    void* description = nullptr;
    if (!Getter(roleModel, RR_S("get_Value"), description) || !description) {
        void* fn = nullptr;
        const il2cpp::MethodInfo* method = nullptr;
        if (il2cpp::GetInterfaceMethodSlot(roleModel, RR_S("IPrimitiveModel"), 0, &fn, &method) && fn) {
            using GetValueFn = void* (*)(void*, const void*);
            if (!il2cpp::RunGuarded([&]() {
                description = reinterpret_cast<GetValueFn>(fn)(roleModel, method);
            })) {
                description = nullptr;
            }
        }
    }
    if (!description) return -1;
    static constexpr std::array<obf::FixedBlob<char, 64>, 7> properties{
        RR_TBL("get_IsSettler"), RR_TBL("get_IsCitizen"), RR_TBL("get_IsRobber"), RR_TBL("get_IsCop"),
        RR_TBL("get_IsClanBattleMember"), RR_TBL("get_IsPrisoner"), RR_TBL("get_IsHubber")
    };
    for (size_t i = 0; i < std::size(properties); ++i) {
        bool enabled = false;
        const auto prop = properties[i].Dec();
        if (Getter(description, prop.c_str(), enabled) && enabled) return static_cast<int>(i);
    }
    return -1;
}

} // namespace rr::identity
