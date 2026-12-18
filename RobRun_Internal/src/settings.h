#pragma once
#include <string>

namespace rr::settings {

inline constexpr int kSlotCount = 4;

struct Status {
    bool success = true;
    std::string message;
};

// Initialize loads Default once when present. Other slots load only on request.
bool Initialize();
bool Save(int slot);
bool Load(int slot);
void ResetToDefaults();
Status GetStatus();
const char* GetSlotName(int slot);
std::wstring GetProfilePath(int slot);

#ifdef RR_SETTINGS_TESTING
namespace testing {
// Replaces only the profile directory and initialization state, not Config.
void SetProfileDirectory(const std::wstring& directory);
}
#endif

} // namespace rr::settings
