#pragma once
#include <cstdint>
#include <string>

namespace rr::identity {

struct Identity {
    int64_t publicId = 0;
    std::u16string partyId;
    std::u16string clanId;
};

struct Context {
    Identity local;
    void* partyModel = nullptr;
    void* clanModel = nullptr;
};

// Build and consume the context on Unity's main thread.
Context BuildContext();
bool Read(const Context& context, void* entity, void* battleCharacter, Identity& result);
bool AreAllies(const Identity& first, const Identity& second);

// Semantic descriptions: settler, citizen, robber, cop, clan member, prisoner,
// hubber are 0..6 respectively; an unreadable or unknown role is -1.
int ReadRole(void* battleCharacter);

// Civilians are the non-combatant semantic roles (citizen, hubber). Settlers (0)
// hold plots and participate in combat, so exclude them from civilian filtering.
// Unknown roles remain false so callers fail open when metadata is unavailable.
constexpr bool IsCivilianRole(int role) noexcept {
    return role == 1 || role == 6;
}

} // namespace rr::identity
