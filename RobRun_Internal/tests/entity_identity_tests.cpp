#include "entity_identity.h"
#include "il2cpp.h"
#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>

namespace {
int checks = 0;
void Check(bool value, const char* label) {
    ++checks;
    if (!value) { std::fprintf(stderr, "FAIL: %s\n", label); std::exit(1); }
}
struct Class { int id; } gameClass{1}, globalClass{2}, clanClass{3}, partyClass{4},
    regionClass{5}, stringDataClass{6}, localEntityClass{7}, remoteEntityClass{8},
    characterClass{9}, roleModelClass{10}, roleDescriptionClass{11};

template <size_t Size = 0x80>
struct Object {
    alignas(16) std::array<unsigned char, Size> bytes{};
    void* ptr() { return bytes.data(); }
    template <typename T> void Set(size_t offset, const T& value) {
        if (offset + sizeof(T) > Size) std::abort();
        std::memcpy(bytes.data() + offset, &value, sizeof(value));
    }
    explicit Object(Class* klass) { Set(0, klass); }
};
Object game{&gameClass}, global{&globalClass}, clan{&clanClass}, party{&partyClass},
    region{&regionClass}, partyData{&stringDataClass}, local{&localEntityClass},
    clanMember{&remoteEntityClass}, partyMember{&remoteEntityClass}, unrelated{&remoteEntityClass},
    character{&characterClass}, roleModel{&roleModelClass}, roleDescription{&roleDescriptionClass};
Object<0x140> clanString{nullptr}, partyString{nullptr};
bool hasClan = true, hasParty = true;
int role = 3;
bool methodsReady = true;

template <size_t Size>
void String(Object<Size>& object, const char16_t* value) {
    const int32_t length = static_cast<int32_t>(std::char_traits<char16_t>::length(value));
    object.Set(0x10, length);
    std::memcpy(object.bytes.data() + 0x14, value, static_cast<size_t>(length) * sizeof(char16_t));
}
void* Global(void*, const void*) { return global.ptr(); }
void* Clan(void*, const void*) { return clan.ptr(); }
void* Party(void*, const void*) { return party.ptr(); }
bool HasClan(void*, const void*) { return hasClan; }
bool HasParty(void*, const void*) { return hasParty; }
void* ClanId(void*, const void*) { return clanString.ptr(); }
void* PartyIdData(void*, const void*) { return partyData.ptr(); }
void* PartyId(void*, const void*) { return partyString.ptr(); }
void* RoleModel(void*, const void*) { return roleModel.ptr(); }
void* RoleDescription(void*, const void*) { return roleDescription.ptr(); }
bool ClanMember(void*, int64_t publicId, const void*) { return publicId == 2; }
bool PartyMember(void*, int64_t publicId, const void*) { return publicId == 3; }
int64_t PublicId(void* object, const void*) {
    int64_t value = 0;
    std::memcpy(&value, static_cast<unsigned char*>(object) + 0x10, sizeof(value));
    return value;
}
template <int Role> bool IsRole(void*, const void*) { return role == Role; }
struct Method {
    void* pointer;
    Class* klass;
    const char* name;
    int count;
};
Method methods[] = {
    {reinterpret_cast<void*>(&Global), &gameClass, "get_GlobalModel", 0},
    {reinterpret_cast<void*>(&Clan), &globalClass, "get_ClanModel", 0},
    {reinterpret_cast<void*>(&Party), &globalClass, "get_PartyModel", 0},
    {reinterpret_cast<void*>(&HasClan), &clanClass, "get_HasClan", 0},
    {reinterpret_cast<void*>(&ClanId), &clanClass, "get_ClanId", 0},
    {reinterpret_cast<void*>(&HasParty), &partyClass, "get_HasParty", 0},
    {reinterpret_cast<void*>(&PartyIdData), &regionClass, "get_PartyId", 0},
    {reinterpret_cast<void*>(&PartyId), &stringDataClass, "get_Value", 0},
    {reinterpret_cast<void*>(&ClanMember), &clanClass, "HasMember", 1},
    {reinterpret_cast<void*>(&PartyMember), &partyClass, "IsPartyMember", 1},
    {reinterpret_cast<void*>(&PublicId), &remoteEntityClass, "get_PublicId", 0},
    {reinterpret_cast<void*>(&RoleModel), &characterClass, "get_Role", 0},
    {reinterpret_cast<void*>(&RoleDescription), &roleModelClass, "get_Value", 0},
    {reinterpret_cast<void*>(&IsRole<0>), &roleDescriptionClass, "get_IsSettler", 0},
    {reinterpret_cast<void*>(&IsRole<1>), &roleDescriptionClass, "get_IsCitizen", 0},
    {reinterpret_cast<void*>(&IsRole<2>), &roleDescriptionClass, "get_IsRobber", 0},
    {reinterpret_cast<void*>(&IsRole<3>), &roleDescriptionClass, "get_IsCop", 0},
    {reinterpret_cast<void*>(&IsRole<4>), &roleDescriptionClass, "get_IsClanBattleMember", 0},
    {reinterpret_cast<void*>(&IsRole<5>), &roleDescriptionClass, "get_IsPrisoner", 0},
    {reinterpret_cast<void*>(&IsRole<6>), &roleDescriptionClass, "get_IsHubber", 0}
};
const rr::il2cpp::MethodInfo* FindMethod(rr::il2cpp::Il2CppClass* klass, const char* name, int count) {
    if (!methodsReady) return nullptr;
    for (const auto& item : methods) {
        if (reinterpret_cast<void*>(klass) == item.klass && item.count == count && std::strcmp(name, item.name) == 0)
            return reinterpret_cast<const rr::il2cpp::MethodInfo*>(&item);
    }
    return nullptr;
}
}

int main() {
    using namespace rr;
    auto& api = il2cpp::g_api;
    api.initialized = true;
    api.base = reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
    api.class_get_method_from_name = &FindMethod;
    g_status.gameModel = game.ptr();
    g_status.playerEntity = local.ptr();
    local.Set(offsets::field::PlayerEntity_PublicId, int64_t{1});
    clanMember.Set(0x10, int64_t{2});
    partyMember.Set(0x10, int64_t{3});
    unrelated.Set(0x10, int64_t{4});
    party.Set(0x58, region.ptr());
    String(clanString, u"clan-\u03b1");
    String(partyString, u"party-1");

    methodsReady = false;
    Check(identity::BuildContext().local.publicId == 0, "wait for identity metadata");
    methodsReady = true;
    auto context = identity::BuildContext();
    Check(context.local.publicId == 1 && context.local.clanId == u"clan-\u03b1" &&
        context.local.partyId == u"party-1", "resolve exact local clan and party identities after delayed metadata");
    identity::Identity target;
    Check(identity::Read(context, clanMember.ptr(), nullptr, target) &&
        identity::AreAllies(context.local, target) && !target.clanId.empty() && target.partyId.empty(),
        "same-clan roster membership classifies ally");
    Check(identity::Read(context, partyMember.ptr(), nullptr, target) &&
        identity::AreAllies(context.local, target) && target.clanId.empty() && !target.partyId.empty(),
        "same-party roster membership classifies ally");
    Check(identity::Read(context, unrelated.ptr(), nullptr, target) &&
        !identity::AreAllies(context.local, target), "unrelated player is not an ally");
    Check(!identity::AreAllies({1, {}, {}}, {2, {}, {}}), "empty memberships never match");
    Check(!identity::AreAllies({1, u"party", u"clan"}, {2, u"PARTY", u"CLAN"}),
        "membership identifiers compare exact UTF-16 content");
    Check(!identity::AreAllies({0, u"party", {}}, {2, u"party", {}}), "unknown identity never classifies ally");
    Check(!identity::Read(context, nullptr, nullptr, target) && target.publicId == 0 && target.clanId.empty(),
        "failed identity read clears previous result");
    hasClan = hasParty = false;
    auto empty = identity::BuildContext();
    Check(empty.local.clanId.empty() && empty.local.partyId.empty() && !empty.clanModel && !empty.partyModel,
        "leaving clan and party clears membership context");
    hasClan = hasParty = true;
    clanString.Set(0x10, int32_t{129});
    Check(identity::BuildContext().local.clanId.empty(), "oversized ID fails without truncating to an apparent match");
    String(clanString, u"clan-\u03b1");
    String(partyString, u"");
    Check(identity::BuildContext().local.partyId.empty(), "empty party ID disables membership classification");
    for (role = 0; role < 7; ++role)
        Check(identity::ReadRole(character.ptr()) == role, "semantic role properties override ordinal assumptions");
    role = -1;
    Check(identity::ReadRole(character.ptr()) == -1 && identity::ReadRole(nullptr) == -1,
        "unknown and missing roles stay unknown");
    Check(!identity::IsCivilianRole(0) && identity::IsCivilianRole(1) && identity::IsCivilianRole(6) &&
        !identity::IsCivilianRole(2) && !identity::IsCivilianRole(3) && !identity::IsCivilianRole(4) &&
        !identity::IsCivilianRole(5) && !identity::IsCivilianRole(-1),
        "civilian filter excludes settlers (0) and covers citizen (1) and hubber (6)");
    std::printf("PASS: %d entity identity checks\n", checks);
}
