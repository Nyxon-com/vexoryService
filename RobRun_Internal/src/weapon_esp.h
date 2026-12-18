#pragma once
#include <array>
#include <cstdint>

namespace rr::weapon_esp {

struct Snapshot {
    std::array<char, 80> id{};
    std::array<char, 96> name{};
    std::array<char, 32> family{};
    std::array<char, 96> baseName{};
    int16_t iconIndex = -1;
    uint8_t tier = 0;
    bool tierKnown = false;
    bool valid = false;
};

// Pure bounded lookup. Only installed base IDs and proven Mk-prefab IDs match.
Snapshot DescribeId(const char* id);
// Resolve on the main-thread snapshot callback. The result has no managed refs.
Snapshot Read(void* entity, bool isPlayer, void* characterModel);
bool IconSize(const Snapshot& weapon, float maxWidth, float maxHeight, float& width, float& height);
bool DrawIcon(const Snapshot& weapon, float x, float y, float maxWidth, float maxHeight,
              uint32_t color = 0xFFFFFFFFu);
void Shutdown();

} // namespace rr::weapon_esp
