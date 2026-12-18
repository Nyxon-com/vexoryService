#include "settings.h"
#include "config.h"
#include <array>
#include <charconv>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <mutex>
#include <string_view>
#include <system_error>

namespace rr::settings {
namespace {

constexpr size_t kMaxProfileBytes = 64 * 1024;
constexpr size_t kMaxLineBytes = 1024;
constexpr size_t kMaxLines = 512;
constexpr const char* kSlotNames[kSlotCount] = {"Default", "Profile1", "Profile2", "Profile3"};
constexpr const wchar_t* kSlotFiles[kSlotCount] = {
    L"Default.ini", L"Profile1.ini", L"Profile2.ini", L"Profile3.ini"
};
std::mutex g_mutex;
std::wstring g_directory;
Status g_status{true, "Profiles not initialized."};
bool g_initialized = false;
unsigned int g_tempSequence = 0;

enum class Kind { Boolean, Integer, Number, Hotkey };
struct Field {
    const char* section;
    const char* key;
    Kind kind;
    bool Config::* boolean = nullptr;
    int Config::* integer = nullptr;
    float Config::* number = nullptr;
    double minimum = 0.0;
    double maximum = 1.0;
};

#define RR_BOOL(section, member) {section, #member, Kind::Boolean, &Config::member}
#define RR_INT(section, member, lo, hi) {section, #member, Kind::Integer, nullptr, &Config::member, nullptr, lo, hi}
#define RR_FLOAT(section, member, lo, hi) {section, #member, Kind::Number, nullptr, nullptr, &Config::member, lo, hi}
#define RR_KEY(member) {"hotkeys", #member, Kind::Hotkey, nullptr, &Config::member, nullptr, 1, 254}

// Only these user-facing fields can enter or leave a profile. Session state,
// menu visibility and protection/hook strategy are deliberately not members.
const Field kFields[] = {
    RR_KEY(toggleMenuKey), RR_KEY(toggleNoclipKey), RR_KEY(saveAnchorKey),
    RR_KEY(returnAnchorKey), RR_KEY(unloadKey), RR_KEY(aimKey),
    RR_BOOL("aim", aimbotEnabled), RR_BOOL("aim", aimRequireKey),
    RR_BOOL("aim", aimShowFov), RR_BOOL("aim", aimTeamCheck), RR_BOOL("aim", aimIgnoreDead),
    RR_BOOL("aim", aimIgnoreBehindWalls), RR_FLOAT("aim", aimMaxDistance, 10, 500),
    RR_INT("aim", aimBone, 0, 2), RR_FLOAT("aim", aimFovPx, 30, 450),
    RR_FLOAT("aim", aimSmooth, 1, 20), RR_BOOL("aim", noRecoil), RR_BOOL("aim", noSpread),
    RR_BOOL("aim", customFovEnabled), RR_FLOAT("aim", customFov, 60, 120),
    RR_BOOL("silent_aim", silentAimEnabled), RR_BOOL("silent_aim", silentAimUseFov),
    RR_BOOL("silent_aim", silentAimTeamCheck),
    RR_BOOL("silent_aim", silentAimIgnoreDead), RR_BOOL("silent_aim", silentAimShowFov),
    RR_BOOL("silent_aim", silentAimIgnoreBehindWalls),
    RR_INT("silent_aim", silentAimBone, 0, 2), RR_FLOAT("silent_aim", silentAimFovPx, 30, 800),
    RR_FLOAT("silent_aim", silentAimMaxDistance, 30, 500),
    RR_BOOL("tools", instantLootReveal),
    RR_BOOL("esp", espEnabled), RR_BOOL("esp", espSkeleton), RR_BOOL("esp", espSmooth),
    RR_BOOL("esp", espBoxes), RR_BOOL("esp", espCornerBox), RR_BOOL("esp", espHealthBar),
    RR_BOOL("esp", espHeadDot), RR_BOOL("esp", espSnaplines), RR_BOOL("esp", espDistance),
    RR_BOOL("esp", espRoleTag), RR_BOOL("esp", espHideTeammates), RR_BOOL("esp", drawCrosshair),
    RR_BOOL("esp", espWeaponName), RR_BOOL("esp", espWeaponIcon),
    RR_BOOL("esp", espWeaponTier), RR_BOOL("esp", espOutline), RR_BOOL("esp", espDeclutter),
    RR_BOOL("esp", espHealthNumbers), RR_BOOL("esp", espHideDead),
    RR_FLOAT("esp", espMaxDistance, 30, 400), RR_FLOAT("esp", espLineThickness, 0.5, 5),
    RR_FLOAT("esp", espTextScale, 0.5, 1.5), RR_BOOL("esp", espCustomColors),
    RR_FLOAT("esp", espBoxThickness, 0.5, 3), RR_FLOAT("esp", espWeaponScale, 0.5, 1.5),
    RR_FLOAT("esp", espSkeletonOpacity, 0.1, 1), RR_FLOAT("esp", espLabelOpacity, 0, 1),
    RR_FLOAT("esp", espNeutralHue, 0, 360), RR_FLOAT("esp", espAllyHue, 0, 360),
    RR_FLOAT("esp", espPoliceHue, 0, 360), RR_FLOAT("esp", espCriminalHue, 0, 360),
    RR_BOOL("movement", noclipEnabled), RR_BOOL("movement", noclipThroughWalls),
    RR_BOOL("movement", noclipThroughDoors), RR_BOOL("movement", disableTriggerContacts),
    RR_BOOL("movement", noclipFlyMode), RR_BOOL("movement", suppressReconciliation),
    RR_BOOL("movement", suppressPositionOffsetLerp), RR_BOOL("movement", zeroGravityInNoclip),
    RR_BOOL("movement", localSafeDoorPreview), RR_FLOAT("movement", flySpeed, 2, 60),
    RR_FLOAT("movement", fastMultiplier, 1, 5),
    RR_BOOL("ui", showHudWatermark), RR_INT("ui", uiTheme, 0, 2),
    RR_INT("ui", uiAccentPreset, 0, 5), RR_FLOAT("ui", uiAccentHue, 0, 360),
    RR_FLOAT("ui", uiAccentSaturation, 0, 1), RR_FLOAT("ui", uiAccentValue, 0, 1),
    RR_FLOAT("ui", uiOpacity, 0.4, 1), RR_FLOAT("ui", uiScale, 0.7, 1.6),
    RR_FLOAT("ui", uiCornerRadius, 0, 20)
};

#undef RR_BOOL
#undef RR_INT
#undef RR_FLOAT
#undef RR_KEY

bool Report(bool success, const std::string& message) {
    g_status = {success, message};
    return success;
}

bool Win32Error(const char* operation, int slot, DWORD error) {
    char message[192]{};
    std::snprintf(message, sizeof(message), "%s %s failed (Win32 %lu).", operation,
        slot >= 0 && slot < kSlotCount ? kSlotNames[slot] : "profile", static_cast<unsigned long>(error));
    return Report(false, message);
}

bool ValidSlot(int slot) {
    return slot >= 0 && slot < kSlotCount;
}

bool ResolveDirectory() {
    if (!g_directory.empty()) return true;
    std::array<wchar_t, 32768> local{};
    const DWORD length = GetEnvironmentVariableW(L"LOCALAPPDATA", local.data(), static_cast<DWORD>(local.size()));
    if (length == 0 || length >= local.size())
        return Report(false, "Profile directory unavailable: LOCALAPPDATA is missing or too long.");
    g_directory = (std::filesystem::path(local.data()) / L"RobRunInternal" / L"profiles").wstring();
    return true;
}

std::wstring ProfilePath(int slot) {
    return ValidSlot(slot) && ResolveDirectory()
        ? (std::filesystem::path(g_directory) / kSlotFiles[slot]).wstring() : std::wstring{};
}

std::string_view Trim(std::string_view value) {
    constexpr std::string_view space = " \t\r\n";
    const auto begin = value.find_first_not_of(space);
    if (begin == std::string_view::npos) return {};
    const auto end = value.find_last_not_of(space);
    return value.substr(begin, end - begin + 1);
}

bool Equal(std::string_view first, std::string_view second) {
    if (first.size() != second.size()) return false;
    for (size_t i = 0; i < first.size(); ++i) {
        const auto lower = [](unsigned char ch) {
            return ch >= 'A' && ch <= 'Z' ? static_cast<unsigned char>(ch + ('a' - 'A')) : ch;
        };
        if (lower(static_cast<unsigned char>(first[i])) != lower(static_cast<unsigned char>(second[i]))) return false;
    }
    return true;
}

bool ValidHotkey(int key) {
    return key == VK_LBUTTON || key == VK_RBUTTON || key == VK_MBUTTON ||
        key == VK_XBUTTON1 || key == VK_XBUTTON2 || key == VK_BACK || key == VK_TAB ||
        key == VK_CLEAR || key == VK_RETURN || (key >= VK_SHIFT && key <= VK_CAPITAL) ||
        key == VK_ESCAPE || (key >= VK_SPACE && key <= VK_DOWN) ||
        (key >= VK_SNAPSHOT && key <= VK_DELETE) || (key >= '0' && key <= '9') ||
        (key >= 'A' && key <= 'Z') || (key >= VK_LWIN && key <= VK_APPS) ||
        (key >= VK_NUMPAD0 && key <= VK_DIVIDE) || (key >= VK_F1 && key <= VK_F24) ||
        key == VK_NUMLOCK || key == VK_SCROLL || (key >= VK_LSHIFT && key <= VK_LAUNCH_APP2) ||
        (key >= VK_OEM_1 && key <= VK_OEM_3) || (key >= VK_OEM_4 && key <= VK_OEM_8) ||
        key == VK_OEM_102;
}

bool ValidValue(const Field& field, const Config& config) {
    if (field.kind == Kind::Boolean) return true;
    if (field.number) {
        const float value = config.*field.number;
        return std::isfinite(value) && value >= static_cast<float>(field.minimum) &&
            value <= static_cast<float>(field.maximum);
    }
    const int integer = config.*field.integer;
    const bool keyboardOnly = field.integer == &Config::toggleMenuKey || field.integer == &Config::unloadKey;
    const double value = static_cast<double>(integer);
    return std::isfinite(value) && value >= field.minimum && value <= field.maximum &&
        (field.kind != Kind::Hotkey || (ValidHotkey(integer) && (!keyboardOnly || integer > VK_XBUTTON2)));
}

void CopyWhitelisted(Config& destination, const Config& source) {
    for (const auto& field : kFields) {
        if (field.boolean) destination.*field.boolean = source.*field.boolean;
        else if (field.integer) destination.*field.integer = source.*field.integer;
        else destination.*field.number = source.*field.number;
    }
}

bool ParseValue(const Field& field, std::string_view text, Config& config) {
    text = Trim(text);
    if (field.kind == Kind::Boolean) {
        if (Equal(text, "true") || text == "1") config.*field.boolean = true;
        else if (Equal(text, "false") || text == "0") config.*field.boolean = false;
        else return false;
    } else if (field.number) {
        float value = 0.0f;
        const auto result = std::from_chars(text.data(), text.data() + text.size(), value, std::chars_format::general);
        if (result.ec != std::errc{} || result.ptr != text.data() + text.size()) return false;
        config.*field.number = value;
    } else {
        int value = 0;
        const auto result = std::from_chars(text.data(), text.data() + text.size(), value, 10);
        if (result.ec != std::errc{} || result.ptr != text.data() + text.size()) return false;
        config.*field.integer = value;
    }
    return ValidValue(field, config);
}

bool Parse(std::string_view text, Config& config, std::string& error) {
    if (text.empty() || text.find('\0') != std::string_view::npos) {
        error = "empty profile or embedded NUL";
        return false;
    }
    if (text.size() >= 3 && text.substr(0, 3) == "\xEF\xBB\xBF") text.remove_prefix(3);
    std::array<bool, std::size(kFields)> seen{};
    bool versionSeen = false;
    std::string section;
    size_t lines = 0;
    while (!text.empty()) {
        if (++lines > kMaxLines) { error = "too many lines"; return false; }
        const auto end = text.find('\n');
        auto line = text.substr(0, end);
        if (line.size() > kMaxLineBytes) { error = "line exceeds size limit"; return false; }
        text = end == std::string_view::npos ? std::string_view{} : text.substr(end + 1);
        line = Trim(line);
        if (line.empty() || line.front() == ';' || line.front() == '#') continue;
        if (line.front() == '[') {
            if (line.back() != ']' || line.size() < 3 || line.find(']') != line.size() - 1) {
                error = "malformed section"; return false;
            }
            section.assign(Trim(line.substr(1, line.size() - 2)));
            continue;
        }
        const auto equals = line.find('=');
        if (equals == std::string_view::npos || Trim(line.substr(0, equals)).empty()) {
            error = "malformed assignment"; return false;
        }
        const auto key = Trim(line.substr(0, equals));
        const auto value = Trim(line.substr(equals + 1));
        if (Equal(section, "profile") && Equal(key, "version")) {
            if (versionSeen || value != "1") { error = "unsupported or duplicate profile version"; return false; }
            versionSeen = true;
            continue;
        }
        for (size_t i = 0; i < std::size(kFields); ++i) {
            const auto& field = kFields[i];
            if (!Equal(section, field.section) || !Equal(key, field.key)) continue;
            if (seen[i] || !ParseValue(field, value, config)) {
                error = std::string("invalid or duplicate ") + field.section + "." + field.key;
                return false;
            }
            seen[i] = true;
            break;
        }
    }
    if (!versionSeen) { error = "missing profile version"; return false; }
    return true;
}

bool Serialize(const Config& config, std::string& text) {
    text = "; RobRunInternal profile. Unknown fields are ignored.\r\n[profile]\r\nversion=1\r\n";
    const char* section = nullptr;
    for (const auto& field : kFields) {
        if (!ValidValue(field, config))
            return Report(false, std::string("Save rejected invalid ") + field.section + "." + field.key + ".");
        if (!section || std::strcmp(section, field.section) != 0) {
            text += std::string("\r\n[") + field.section + "]\r\n";
            section = field.section;
        }
        char value[64]{};
        if (field.boolean) std::snprintf(value, sizeof(value), "%d", config.*field.boolean ? 1 : 0);
        else if (field.integer) std::snprintf(value, sizeof(value), "%d", config.*field.integer);
        else {
            const auto result = std::to_chars(value, value + sizeof(value), config.*field.number,
                std::chars_format::general, 9);
            if (result.ec != std::errc{}) return Report(false, "Save failed to encode a numeric setting.");
            *result.ptr = '\0';
        }
        text += std::string(field.key) + "=" + value + "\r\n";
    }
    return text.size() <= kMaxProfileBytes;
}

bool ReadFileText(const std::wstring& path, int slot, std::string& text) {
    HANDLE file = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_DELETE,
        nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) return Win32Error("Load", slot, GetLastError());
    LARGE_INTEGER size{};
    if (!GetFileSizeEx(file, &size)) {
        const DWORD error = GetLastError(); CloseHandle(file);
        return Win32Error("Read", slot, error);
    }
    if (size.QuadPart <= 0 || size.QuadPart > static_cast<LONGLONG>(kMaxProfileBytes)) {
        CloseHandle(file);
        return Report(false, "Load rejected an empty or oversized profile.");
    }
    text.resize(static_cast<size_t>(size.QuadPart));
    DWORD received = 0;
    const bool read = ReadFile(file, text.data(), static_cast<DWORD>(text.size()), &received, nullptr) != FALSE;
    const DWORD error = read ? ERROR_HANDLE_EOF : GetLastError();
    CloseHandle(file);
    return read && received == text.size() ? true : Win32Error("Read", slot, error);
}

bool LoadLocked(int slot) {
    if (!ValidSlot(slot)) return Report(false, "Profile slot must be Default, Profile1, Profile2 or Profile3.");
    const auto path = ProfilePath(slot);
    if (path.empty()) return false;
    std::string text;
    if (!ReadFileText(path, slot, text)) return false;
    Config candidate = g_cfg;
    CopyWhitelisted(candidate, Config{});
    std::string error;
    if (!Parse(text, candidate, error))
        return Report(false, std::string("Load ") + kSlotNames[slot] + " rejected: " + error + ".");
    CopyWhitelisted(g_cfg, candidate);
    return Report(true, std::string("Loaded ") + kSlotNames[slot] + ".");
}

} // namespace

bool Initialize() {
    std::lock_guard<std::mutex> lock(g_mutex);
    if (g_initialized) return true;
    const auto path = ProfilePath(0);
    if (path.empty()) return false;
    const DWORD attributes = GetFileAttributesW(path.c_str());
    if (attributes == INVALID_FILE_ATTRIBUTES) {
        const DWORD error = GetLastError();
        if (error != ERROR_FILE_NOT_FOUND && error != ERROR_PATH_NOT_FOUND)
            return Win32Error("Initialize", 0, error);
        g_initialized = true;
        return Report(true, "No Default profile saved yet.");
    }
    if (attributes & FILE_ATTRIBUTE_DIRECTORY) return Report(false, "Default profile is a directory.");
    if (!LoadLocked(0)) return false;
    g_initialized = true;
    return true;
}

bool Save(int slot) {
    std::lock_guard<std::mutex> lock(g_mutex);
    if (!ValidSlot(slot)) return Report(false, "Profile slot must be Default, Profile1, Profile2 or Profile3.");
    const auto path = ProfilePath(slot);
    if (path.empty()) return false;
    std::string text;
    if (!Serialize(g_cfg, text)) return false;
    std::error_code directoryError;
    std::filesystem::create_directories(std::filesystem::path(g_directory), directoryError);
    if (directoryError) return Report(false, "Save failed to create the profile directory.");

    HANDLE file = INVALID_HANDLE_VALUE;
    std::wstring temporary;
    for (int attempt = 0; attempt < 8; ++attempt) {
        temporary = path + L".tmp-" + std::to_wstring(GetCurrentProcessId()) + L"-" + std::to_wstring(++g_tempSequence);
        file = CreateFileW(temporary.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW,
            FILE_ATTRIBUTE_TEMPORARY, nullptr);
        if (file != INVALID_HANDLE_VALUE) break;
        if (GetLastError() != ERROR_FILE_EXISTS) return Win32Error("Save", slot, GetLastError());
    }
    if (file == INVALID_HANDLE_VALUE) return Win32Error("Save", slot, ERROR_FILE_EXISTS);
    DWORD written = 0;
    bool complete = WriteFile(file, text.data(), static_cast<DWORD>(text.size()), &written, nullptr) != FALSE;
    DWORD error = complete ? ERROR_WRITE_FAULT : GetLastError();
    complete = complete && written == text.size();
    if (complete && !FlushFileBuffers(file)) { complete = false; error = GetLastError(); }
    if (!CloseHandle(file) && complete) { complete = false; error = GetLastError(); }
    if (!complete) {
        DeleteFileW(temporary.c_str());
        return Win32Error("Write", slot, error);
    }
    if (!MoveFileExW(temporary.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        error = GetLastError();
        DeleteFileW(temporary.c_str());
        return Win32Error("Replace", slot, error);
    }
    return Report(true, std::string("Saved ") + kSlotNames[slot] + ".");
}

bool Load(int slot) {
    std::lock_guard<std::mutex> lock(g_mutex);
    return LoadLocked(slot);
}

void ResetToDefaults() {
    std::lock_guard<std::mutex> lock(g_mutex);
    CopyWhitelisted(g_cfg, Config{});
    Report(true, "Defaults restored (not saved).");
}

Status GetStatus() {
    std::lock_guard<std::mutex> lock(g_mutex);
    return g_status;
}

const char* GetSlotName(int slot) {
    return ValidSlot(slot) ? kSlotNames[slot] : "Invalid";
}

std::wstring GetProfilePath(int slot) {
    std::lock_guard<std::mutex> lock(g_mutex);
    return ProfilePath(slot);
}

#ifdef RR_SETTINGS_TESTING
namespace testing {
void SetProfileDirectory(const std::wstring& directory) {
    std::lock_guard<std::mutex> lock(g_mutex);
    g_directory = directory;
    g_initialized = false;
    g_status = {true, "Test profile directory selected."};
}
}
#endif

} // namespace rr::settings
