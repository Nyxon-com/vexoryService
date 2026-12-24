#include "settings.h"
#include "config.h"
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <limits>
#include <string>

namespace {
int checks = 0;
void Check(bool value, const char* label) {
    ++checks;
    if (!value) { std::fprintf(stderr, "FAIL: %s\n", label); std::exit(1); }
}
bool Near(float first, float second) { return std::fabs(first - second) < 0.00001f; }

struct TestDirectory {
    std::filesystem::path path;
    TestDirectory() {
        std::array<wchar_t, MAX_PATH> temporary{};
        const DWORD length = GetTempPathW(static_cast<DWORD>(temporary.size()), temporary.data());
        Check(length != 0 && length < temporary.size(), "locate isolated test temporary directory");
        path = std::filesystem::path(temporary.data()) /
            (L"rr-settings-" + std::to_wstring(GetCurrentProcessId()) + L"-" +
             std::to_wstring(GetTickCount64()) + L"-\u00e8 space");
        Check(std::filesystem::create_directory(path), "create a unique test-owned profile directory");
        rr::settings::testing::SetProfileDirectory(path.wstring());
    }
    ~TestDirectory() {
        std::error_code error;
        std::filesystem::remove_all(path, error);
    }
};

void Write(int slot, const std::string& text) {
    const auto path = rr::settings::GetProfilePath(slot);
    HANDLE file = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    Check(file != INVALID_HANDLE_VALUE, "create an isolated test profile");
    DWORD written = 0;
    const bool result = WriteFile(file, text.data(), static_cast<DWORD>(text.size()), &written, nullptr) != FALSE;
    CloseHandle(file);
    Check(result && written == text.size(), "write complete isolated test profile contents");
}

std::string Read(int slot) {
    const auto path = rr::settings::GetProfilePath(slot);
    HANDLE file = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_DELETE,
        nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    Check(file != INVALID_HANDLE_VALUE, "open saved test profile for readback");
    LARGE_INTEGER size{};
    Check(GetFileSizeEx(file, &size) != FALSE && size.QuadPart >= 0 && size.QuadPart < 1024 * 1024,
        "bound readback to test fixture size");
    std::string text(static_cast<size_t>(size.QuadPart), '\0');
    DWORD received = 0;
    const bool result = ReadFile(file, text.data(), static_cast<DWORD>(text.size()), &received, nullptr) != FALSE;
    CloseHandle(file);
    Check(result && received == text.size(), "read complete saved test profile");
    return text;
}

bool NoTemporaryFiles(const std::filesystem::path& directory) {
    for (const auto& entry : std::filesystem::directory_iterator(directory))
        if (entry.path().filename().wstring().find(L".tmp-") != std::wstring::npos) return false;
    return true;
}

void Rejected(const std::string& text, const char* label) {
    using namespace rr;
    g_cfg.aimbotEnabled = false;
    g_cfg.aimSmooth = 3.75f;
    g_cfg.aimMaxDistance = 87.0f;
    g_cfg.aimIgnoreBehindWalls = false;
    g_cfg.silentAimIgnoreBehindWalls = false;
    g_cfg.uiTheme = 1;
    g_cfg.menuOpen = false;
    g_cfg.guardIntegrityCallbacks = false;
    g_cfg.espOutline = false;
    g_cfg.espWeaponTier = false;
    g_cfg.espBoxThickness = 1.25f;
    g_cfg.espSkeletonOpacity = 0.6f;
    g_cfg.instantLootReveal = false;
    Write(3, text);
    Check(!settings::Load(3) && !settings::GetStatus().success, label);
    Check(!g_cfg.aimbotEnabled && Near(g_cfg.aimSmooth, 3.75f) && g_cfg.uiTheme == 1 &&
        !g_cfg.menuOpen && !g_cfg.guardIntegrityCallbacks && !g_cfg.espOutline &&
        !g_cfg.espWeaponTier && Near(g_cfg.espBoxThickness, 1.25f) && Near(g_cfg.espSkeletonOpacity, 0.6f) &&
        !g_cfg.instantLootReveal && Near(g_cfg.aimMaxDistance, 87.0f) &&
        !g_cfg.aimIgnoreBehindWalls && !g_cfg.silentAimIgnoreBehindWalls,
        "rejected profile cannot partially alter targeting, ESP, tools, menu visibility or protection");
}
}

int main() {
    using namespace rr;
    using namespace rr::settings;
    TestDirectory directory;
    Check(std::string(GetSlotName(0)) == "Default" && std::string(GetSlotName(3)) == "Profile3" &&
        std::string(GetSlotName(-1)) == "Invalid", "four fixed named slots reject arbitrary names");
    Check(std::filesystem::path(GetProfilePath(0)) == directory.path / L"settings.ini" &&
        GetProfilePath(4).empty(), "fixed slot paths remain under the selected directory");
    Check(!Save(-1) && !Load(4), "invalid slot indexes cannot read or write profiles");
    g_cfg.menuOpen = false;
    g_cfg.aimSmooth = 3.0f;
    Check(Initialize() && GetStatus().success && !g_cfg.menuOpen && Near(g_cfg.aimSmooth, 3.0f),
        "initialization without Default preserves live settings and menu state");
    Check(std::filesystem::is_empty(directory.path), "missing Default creates no profile files");
    Check(!Config{}.instantLootReveal, "instant container reveal starts disabled");
    Check(Near(Config{}.aimMaxDistance, 100.0f) && Config{}.aimIgnoreBehindWalls &&
        Config{}.silentAimIgnoreBehindWalls && Config{}.aimIgnoreCivilians &&
        Config{}.silentAimIgnoreCivilians, "camera acquisition starts with independent obstruction and civilian filters enabled");

    g_cfg = Config{};
    g_cfg.aimbotEnabled = true;
    g_cfg.aimKey = VK_XBUTTON1;
    g_cfg.aimSmooth = 2.75f;
    g_cfg.aimMaxDistance = 72.5f;
    g_cfg.aimIgnoreBehindWalls = false;
    g_cfg.aimIgnoreCivilians = false;
    g_cfg.silentAimIgnoreBehindWalls = false;
    g_cfg.silentAimIgnoreCivilians = false;
    g_cfg.silentAimEnabled = true;
    g_cfg.silentAimUseFov = true;
    g_cfg.silentAimFovPx = 610.0f;
    g_cfg.rapidFire = true;
    g_cfg.instantLootReveal = true;
    g_cfg.characterModelSpin = true;
    g_cfg.characterModelSpinSpeed = 2.5f;
    g_cfg.characterModel = 2;
    g_cfg.espWeaponName = false;
    g_cfg.espWeaponIcon = true;
    g_cfg.espWeaponTier = false;
    g_cfg.espOutline = false;
    g_cfg.espDeclutter = false;
    g_cfg.espHideDead = false;
    g_cfg.espHealthNumbers = true;
    g_cfg.tracerEnabled = true;
    g_cfg.tracerRepeat = true;
    g_cfg.tracerColorMode = 2;
    g_cfg.tracerOrigin = 1;
    g_cfg.tracerHue = 103;
    g_cfg.tracerColorSpeed = 1.75f;
    g_cfg.tracerWidth = 4;
    g_cfg.tracerLifetimeMs = 520;
    g_cfg.tracerGlow = 40;
    g_cfg.tracerIntervalMs = 230;
    g_cfg.espArmorBar = false;
    g_cfg.espBoxThickness = 1.75f;
    g_cfg.espWeaponScale = 1.2f;
    g_cfg.espSkeletonOpacity = 0.4f;
    g_cfg.espLabelOpacity = 0.25f;
    g_cfg.espLineThickness = 2.25f;
    g_cfg.espTextScale = 1.1f;
    g_cfg.espCustomColors = true;
    g_cfg.espNeutralHue = 274.5f;
    g_cfg.noclipEnabled = true;
    g_cfg.flySpeed = 34.5f;
    g_cfg.uiTheme = 2;
    g_cfg.uiAccentPreset = 5;
    g_cfg.uiAccentHue = 312.25f;
    g_cfg.uiScale = 1.3f;
    g_cfg.uiOpacity = 0.82f;
    g_cfg.menuOpen = true;
    g_cfg.guardIntegrityCallbacks = false;
    g_cfg.allowInlineFallbacks = false;
    Check(Save(0) && GetStatus().success, "save complete customized Default profile");
    const auto saved = Read(0);
    Check(saved.find("version=1") != std::string::npos && saved.find("silentAimUseFov=1") != std::string::npos &&
        saved.find("uiAccentHue=312.25") != std::string::npos, "profile stores version and new customization fields");
    Check(saved.find("[weapon]") != std::string::npos && saved.find("rapidFire=1") != std::string::npos,
        "profile stores the rapid fire toggle in its own weapon section");
    Check(saved.find("[tools]") != std::string::npos && saved.find("instantLootReveal=1") != std::string::npos,
        "profile stores the instant reveal switch in its own tools section");
    Check(saved.find("characterModel=2") != std::string::npos,
        "profile stores the selected character model tab");
    Check(saved.find("characterModelSpin=1") != std::string::npos,
        "profile stores the 360 model spin switch");
    Check(saved.find("characterModelSpinSpeed=2.5") != std::string::npos,
        "profile stores the 360 model spin speed");
    Check(saved.find("aimMaxDistance=72.5") != std::string::npos &&
        saved.find("aimIgnoreBehindWalls=0") != std::string::npos &&
        saved.find("aimIgnoreCivilians=0") != std::string::npos &&
        saved.find("silentAimIgnoreBehindWalls=0") != std::string::npos &&
        saved.find("silentAimIgnoreCivilians=0") != std::string::npos,
        "profile stores the camera range and each targeting mode's obstruction and civilian preferences");
    Check(saved.find("menuOpen") == std::string::npos && saved.find("guardIntegrityCallbacks") == std::string::npos &&
        saved.find("allowInlineFallbacks") == std::string::npos && saved.find("sanitizePlayerReport") == std::string::npos &&
        saved.find("preferDataHooksOnly") == std::string::npos && saved.find("guardEosAntiCheatStartup") == std::string::npos &&
        saved.find("guardSecurityViolation") == std::string::npos,
        "saved whitelist excludes session visibility and all protection or hook flags");
    Check(NoTemporaryFiles(directory.path), "successful atomic save leaves no temporary files");

    g_cfg = Config{};
    g_cfg.menuOpen = false;
    g_cfg.guardIntegrityCallbacks = true;
    g_cfg.allowInlineFallbacks = true;
    Check(Load(0) && g_cfg.aimbotEnabled && g_cfg.aimKey == VK_XBUTTON1 && Near(g_cfg.aimSmooth, 2.75f) &&
        g_cfg.silentAimEnabled && g_cfg.silentAimUseFov && Near(g_cfg.silentAimFovPx, 610.0f) && g_cfg.rapidFire,
        "load restores aim booleans, enums, keys and finite numeric values");
    Check(g_cfg.instantLootReveal, "load restores an enabled instant container reveal preference");
    Check(g_cfg.characterModel == 2, "load restores the selected character model tab");
    Check(g_cfg.characterModelSpin, "load restores the 360 model spin switch");
    Check(Near(g_cfg.characterModelSpinSpeed, 2.5f), "load restores the 360 model spin speed");
    Check(Near(g_cfg.aimMaxDistance, 72.5f) && !g_cfg.aimIgnoreBehindWalls && !g_cfg.aimIgnoreCivilians &&
        !g_cfg.silentAimIgnoreBehindWalls && !g_cfg.silentAimIgnoreCivilians,
        "load round-trips camera range and both disabled obstruction and civilian preferences");
    Check(!g_cfg.espArmorBar && !g_cfg.espWeaponName && g_cfg.espWeaponIcon && g_cfg.espCustomColors &&
        Near(g_cfg.espNeutralHue, 274.5f) && Near(g_cfg.espLineThickness, 2.25f) &&
        Near(g_cfg.espTextScale, 1.1f) && g_cfg.noclipEnabled && Near(g_cfg.flySpeed, 34.5f),
        "load restores ESP styling, weapon display and movement preferences");
    Check(g_cfg.tracerEnabled && g_cfg.tracerRepeat && g_cfg.tracerColorMode == 2 && g_cfg.tracerOrigin == 1 &&
        Near(g_cfg.tracerHue, 103) && Near(g_cfg.tracerColorSpeed, 1.75f) && Near(g_cfg.tracerWidth, 4) &&
        Near(g_cfg.tracerLifetimeMs, 520) && Near(g_cfg.tracerGlow, 40) && Near(g_cfg.tracerIntervalMs, 230),
        "all trail controls round-trip together");
    Check(!g_cfg.espWeaponTier && !g_cfg.espOutline && !g_cfg.espDeclutter && !g_cfg.espHideDead &&
        g_cfg.espHealthNumbers && Near(g_cfg.espBoxThickness, 1.75f) && Near(g_cfg.espWeaponScale, 1.2f) &&
        Near(g_cfg.espSkeletonOpacity, 0.4f) && Near(g_cfg.espLabelOpacity, 0.25f),
        "load restores refined ESP rendering, independent death filter and equipment settings");
    Check(g_cfg.uiTheme == 2 && g_cfg.uiAccentPreset == 5 && Near(g_cfg.uiAccentHue, 312.25f) &&
        Near(g_cfg.uiScale, 1.3f) && Near(g_cfg.uiOpacity, 0.82f) && !g_cfg.menuOpen &&
        g_cfg.guardIntegrityCallbacks && g_cfg.allowInlineFallbacks,
        "load restores UI while preserving current menu visibility and protection flags");
    for (int slot = 1; slot < kSlotCount; ++slot) {
        g_cfg.aimSmooth = static_cast<float>(slot + 1);
        Check(Save(slot), "save each independent named profile slot");
    }
    Check(Load(1) && Near(g_cfg.aimSmooth, 2.0f) && Load(2) && Near(g_cfg.aimSmooth, 3.0f) &&
        Load(3) && Near(g_cfg.aimSmooth, 4.0f), "named slots retain separate saved preferences");

    testing::SetProfileDirectory(directory.path.wstring());
    g_cfg.aimbotEnabled = false;
    g_cfg.menuOpen = false;
    Check(Initialize() && g_cfg.aimbotEnabled && Near(g_cfg.aimSmooth, 2.75f) && !g_cfg.menuOpen,
        "initialization autoloads Default once without opening the menu");
    g_cfg.aimSmooth = 9.0f;
    Check(Initialize() && Near(g_cfg.aimSmooth, 9.0f), "repeated initialization never reapplies Default over live changes");
    g_cfg.preferDataHooksOnly = false;
    g_cfg.guardSecurityViolation = true;
    g_cfg.menuOpen = true;
    g_cfg.instantLootReveal = true;
    g_cfg.characterModelSpinSpeed = 2.5f;
    ResetToDefaults();
    const Config defaults{};
    Check(!g_cfg.tracerEnabled && !g_cfg.tracerRepeat && g_cfg.tracerColorMode == 0,
        "reset uses rainbow with playback and repeat off");
    Check(!defaults.guardSecurityViolation,
        "security disconnect updater defaults to unguarded so SecurityViolationError surfaces instead of looping");
    Check(!g_cfg.rapidFire && !defaults.rapidFire,
        "reset returns rapid fire toggle to its disabled default");
    Check(!g_cfg.instantLootReveal && !defaults.instantLootReveal,
        "reset returns instant container reveal to its disabled default");
    Check(g_cfg.characterModel == 0 && defaults.characterModel == 0,
        "reset returns the character model selection to own character");
    Check(!g_cfg.characterModelSpin && !defaults.characterModelSpin,
        "reset returns the 360 model spin switch to disabled");
    Check(Near(g_cfg.characterModelSpinSpeed, 1.0f) && Near(defaults.characterModelSpinSpeed, 1.0f),
        "reset returns the 360 model spin speed to one revolution per second");
    Check(Near(g_cfg.aimMaxDistance, 100.0f) && g_cfg.aimIgnoreBehindWalls && g_cfg.silentAimIgnoreBehindWalls,
        "reset restores the bounded camera range and both obstruction defaults");
    Check(defaults.espOutline && defaults.espDeclutter && defaults.espWeaponTier && defaults.espHideDead &&
        !defaults.espHealthNumbers && Near(defaults.espBoxThickness, 1.0f) && Near(defaults.espWeaponScale, 0.85f) &&
        Near(defaults.espSkeletonOpacity, 0.75f) && Near(defaults.espLabelOpacity, 0.65f),
        "refined ESP starts with outlined geometry, decluttering and readable restrained defaults");
    Check(g_cfg.menuOpen && !g_cfg.preferDataHooksOnly && g_cfg.guardSecurityViolation &&
        g_cfg.aimbotEnabled == defaults.aimbotEnabled && Near(g_cfg.uiScale, defaults.uiScale) &&
        g_cfg.espWeaponName == defaults.espWeaponName && g_cfg.silentAimUseFov == defaults.silentAimUseFov &&
        Near(g_cfg.espNeutralHue, defaults.espNeutralHue),
        "reset restores whitelist defaults while preserving menu and protection flags");
    Check(g_cfg.espArmorBar && g_cfg.espOutline && g_cfg.espDeclutter && g_cfg.espWeaponTier && g_cfg.espHideDead &&
        !g_cfg.espHealthNumbers && Near(g_cfg.espBoxThickness, defaults.espBoxThickness) &&
        Near(g_cfg.espWeaponScale, defaults.espWeaponScale) && Near(g_cfg.espSkeletonOpacity, defaults.espSkeletonOpacity) &&
        Near(g_cfg.espLabelOpacity, defaults.espLabelOpacity),
        "reset restores all independently customized ESP rendering and equipment controls");
    Check(GetStatus().success && GetStatus().message.find("not saved") != std::string::npos,
        "reset status distinguishes live defaults from a saved profile");

    constexpr const char* prefix = "[profile]\nversion=1\n[aim]\naimbotEnabled=1\n";
    for (const char* invalid : {"enabled=2", "repeat=2", "hue=361", "width=0", "origin=3", "colorMode=-1",
                                "colorSpeed=nan", "lifetimeMs=0", "intervalMs=0", "glow=101"})
        Rejected(std::string(prefix) + "[tracers]\n" + invalid + "\n", "reject invalid trail setting");
    for (const char* value : {"nan", "inf", "1e999", "0", "21", "2.5junk"})
        Rejected(std::string(prefix) + "aimSmooth=" + value + "\n", "invalid finite/range numeric value is rejected");
    Rejected(std::string(prefix) + "aimTeamCheck=yes\n", "nonboolean known value is rejected");
    for (const char* value : {"nan", "inf", "9.99", "500.01", "100junk"})
        Rejected(std::string(prefix) + "aimMaxDistance=" + value + "\n", "camera range rejects malformed or out-of-range profile values atomically");
    Rejected(std::string(prefix) + "aimIgnoreBehindWalls=yes\n", "camera obstruction switch rejects malformed booleans atomically");
    Rejected(std::string(prefix) + "[silent_aim]\nsilentAimIgnoreBehindWalls=2\n",
        "silent obstruction switch rejects malformed booleans atomically");
    Rejected(std::string(prefix) + "aimBone=3\n", "out-of-range enum is rejected");
    Rejected(std::string(prefix) + "[ui]\nuiTheme=-1\n", "negative theme is rejected");
    Rejected(std::string(prefix) + "[ui]\nuiOpacity=0.1\n", "out-of-range UI opacity is rejected");
    for (const char* assignment : {"espBoxThickness=0.499", "espBoxThickness=3.001", "espBoxThickness=inf",
                                  "espWeaponScale=0.499", "espWeaponScale=1.501", "espWeaponScale=nan",
                                  "espSkeletonOpacity=0.099", "espSkeletonOpacity=1.001", "espSkeletonOpacity=nan",
                                  "espLabelOpacity=-0.001", "espLabelOpacity=1.001", "espLabelOpacity=inf"})
        Rejected(std::string(prefix) + "[esp]\nespOutline=1\n" + assignment + "\n",
            "invalid ESP rendering number rejects the entire profile before applying a valid preceding edit");
    for (const char* key : {"espOutline", "espDeclutter", "espArmorBar", "espHealthNumbers", "espWeaponTier", "espHideDead"})
        Rejected(std::string(prefix) + "[esp]\n" + key + "=2\n", "ESP switch rejects nonboolean profile value");
    for (const char* value : {"2", "-1", "yes", "1junk"})
        Rejected(std::string(prefix) + "[tools]\ninstantLootReveal=" + value + "\n",
            "instant reveal rejects malformed booleans before applying any profile field");
    Rejected(std::string(prefix) + "[tools]\ninstantLootReveal=1\n[aim]\naimBone=3\n",
        "a later invalid field cannot partially enable instant container reveal");
    Rejected(std::string(prefix) + "[tools]\ninstantLootReveal=1\ninstantLootReveal=0\n",
        "duplicate instant reveal settings reject the complete profile");
    for (const char* value : {"0.05", "5.01", "nan", "inf", "junk"})
        Rejected(std::string(prefix) + "[tools]\ncharacterModelSpinSpeed=" + value + "\n",
            "360 spin speed rejects out-of-range or non-finite values");
    Rejected(std::string(prefix) + "[hotkeys]\naimKey=0\n", "zero hotkey is rejected");
    Rejected(std::string(prefix) + "[hotkeys]\naimKey=7\n", "reserved virtual key is rejected");
    Rejected(std::string(prefix) + "[hotkeys]\nunloadKey=255\n", "out-of-range hotkey is rejected");
    Rejected(std::string(prefix) + "[hotkeys]\ntoggleMenuKey=2\n", "menu shortcut rejects unsupported mouse binding from edited profile");
    Rejected(std::string(prefix) + "[hotkeys]\nunloadKey=5\n", "unload shortcut rejects unsupported side-mouse binding from edited profile");
    Rejected(std::string(prefix) + "aimbotEnabled=0\n", "duplicate known setting is rejected");
    Rejected("[profile]\nversion=2\n", "unsupported profile version is rejected");
    Rejected("[profile]\nversion=1\nversion=1\n", "duplicate version is rejected");
    Rejected("[aim]\naimbotEnabled=1\n", "missing profile version is rejected");
    Rejected(std::string(prefix) + "[ui\nuiTheme=2\n", "malformed section is rejected");
    Rejected(std::string(prefix) + "aimSmooth\n", "malformed assignment is rejected");
    Rejected(std::string(prefix) + std::string(1025, 'x') + "=1\n", "oversized line is rejected");
    Rejected(std::string(prefix) + std::string(513, '\n'), "excessive line count is rejected");
    Rejected(std::string(prefix) + std::string("uiTheme=2\0", 10), "embedded NUL is rejected");
    Rejected("", "empty profile is rejected");
    Rejected(std::string(65537, 'x'), "oversized file is rejected before parsing");

    g_cfg.menuOpen = false;
    g_cfg.guardIntegrityCallbacks = false;
    g_cfg.allowInlineFallbacks = false;
    g_cfg.instantLootReveal = true;
    g_cfg.tracerEnabled = true;
    Write(3, "\xEF\xBB\xBF[PROFILE]\nVERSION=1\n[AIM]\nAIMSMOOTH=2.5\n"
        "[guard]\nguardIntegrityCallbacks=1\nallowInlineFallbacks=1\n[future]\nfutureKey=abc\n");
    Check(Load(3) && Near(g_cfg.aimSmooth, 2.5f) && !g_cfg.guardIntegrityCallbacks &&
        !g_cfg.allowInlineFallbacks && !g_cfg.menuOpen && g_cfg.uiTheme == defaults.uiTheme,
        "BOM and case-insensitive known fields load; unknown fields cannot alter protection; missing fields default");
    Check(!g_cfg.tracerEnabled, "older profiles default trails to off");
    Check(!g_cfg.instantLootReveal,
        "older version-one profiles without a tools section acquire the disabled reveal default");
    Check(Near(g_cfg.aimMaxDistance, 100.0f) && g_cfg.aimIgnoreBehindWalls && g_cfg.silentAimIgnoreBehindWalls,
        "legacy profiles acquire range and obstruction defaults without a schema migration");
    Write(3, "[profile]\nversion=1\n[aim]\naimMaxDistance=10\naimIgnoreBehindWalls=0\n[silent_aim]\nsilentAimIgnoreBehindWalls=1\n");
    Check(Load(3) && Near(g_cfg.aimMaxDistance, 10.0f) && !g_cfg.aimIgnoreBehindWalls && g_cfg.silentAimIgnoreBehindWalls,
        "minimum camera range and independently enabled silent obstruction filter load correctly");
    Write(3, "[profile]\nversion=1\n[aim]\naimMaxDistance=500\naimIgnoreBehindWalls=1\n[silent_aim]\nsilentAimIgnoreBehindWalls=0\n");
    Check(Load(3) && Near(g_cfg.aimMaxDistance, 500.0f) && g_cfg.aimIgnoreBehindWalls && !g_cfg.silentAimIgnoreBehindWalls && Save(3),
        "maximum camera range and independently enabled camera obstruction filter load and save correctly");
    Write(3, "[profile]\nversion=1\n[tools]\ninstantLootReveal=0\n");
    g_cfg.instantLootReveal = true;
    Check(Load(3) && !g_cfg.instantLootReveal && Save(3) &&
        Read(3).find("instantLootReveal=0") != std::string::npos,
        "an explicitly disabled reveal preference loads and saves independently");
    Write(3, "[profile]\nversion=1\n[tools]\ninstantLootReveal=TrUe\n");
    Check(Load(3) && g_cfg.instantLootReveal,
        "instant reveal accepts the existing case-insensitive textual boolean profile format");
    Write(3, "[profile]\nversion=1\n[tools]\ninstantLootReveal=false\n");
    Check(Load(3) && !g_cfg.instantLootReveal,
        "textual false disables instant reveal using the existing profile format");
    Check(g_cfg.espArmorBar && g_cfg.espOutline && g_cfg.espDeclutter && g_cfg.espWeaponTier && g_cfg.espHideDead && !g_cfg.espHealthNumbers &&
        Near(g_cfg.espBoxThickness, defaults.espBoxThickness) && Near(g_cfg.espWeaponScale, defaults.espWeaponScale) &&
        Near(g_cfg.espSkeletonOpacity, defaults.espSkeletonOpacity) && Near(g_cfg.espLabelOpacity, defaults.espLabelOpacity),
        "older version-one profiles acquire every new ESP default without schema migration");
    Write(3, "[profile]\nversion=1\n[ui]\nuiScale=0.7\nuiOpacity=0.4\n[esp]\nespTextScale=0.5\n");
    Check(Load(3) && Near(g_cfg.uiScale, 0.7f) && Near(g_cfg.uiOpacity, 0.4f) && Near(g_cfg.espTextScale, 0.5f),
        "inclusive floating-point lower boundaries round to their stored float type");
    Write(3, "[profile]\nversion=1\n[esp]\nespBoxThickness=0.5\nespWeaponScale=0.5\n"
        "espSkeletonOpacity=0.1\nespLabelOpacity=0\n");
    Check(Load(3) && Near(g_cfg.espBoxThickness, 0.5f) && Near(g_cfg.espWeaponScale, 0.5f) &&
        Near(g_cfg.espSkeletonOpacity, 0.1f) && Near(g_cfg.espLabelOpacity, 0.0f) && Save(3),
        "minimum geometry and icon scale, faint skeletons and transparent labels load and save inclusively");
    Write(3, "[profile]\nversion=1\n[esp]\nespBoxThickness=3\nespWeaponScale=1.5\n"
        "espSkeletonOpacity=1\nespLabelOpacity=1\n");
    Check(Load(3) && Near(g_cfg.espBoxThickness, 3.0f) && Near(g_cfg.espWeaponScale, 1.5f) &&
        Near(g_cfg.espSkeletonOpacity, 1.0f) && Near(g_cfg.espLabelOpacity, 1.0f) && Save(3),
        "maximum box and icon scale and fully opaque rendering controls load and save inclusively");

    g_cfg = Config{};
    Check(Save(2), "create baseline for atomic replacement failure test");
    const auto baseline = Read(2);
    const auto protectedPath = GetProfilePath(2);
    HANDLE reader = CreateFileW(protectedPath.c_str(), GENERIC_READ, FILE_SHARE_READ,
        nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    Check(reader != INVALID_HANDLE_VALUE, "hold target without delete sharing to force atomic replacement failure");
    g_cfg.uiTheme = 2;
    Check(!Save(2) && !GetStatus().success, "failed atomic replace reports failure");
    CloseHandle(reader);
    Check(Read(2) == baseline && NoTemporaryFiles(directory.path),
        "failed replacement preserves previous profile and removes only its temporary file");
    g_cfg.uiOpacity = std::numeric_limits<float>::quiet_NaN();
    Check(!Save(2) && Read(2) == baseline && NoTemporaryFiles(directory.path),
        "invalid live setting never overwrites an existing profile");
    g_cfg = Config{};
    g_cfg.espWeaponScale = std::numeric_limits<float>::infinity();
    Check(!Save(2) && Read(2) == baseline && NoTemporaryFiles(directory.path),
        "nonfinite live equipment scale cannot replace a known-good profile or leave temporary files");
    const Status copiedStatus = GetStatus();
    Write(3, "[profile]\nversion=1\n[tools]\ninstantLootReveal=1\nrevealShowItemValue=0\n"
        "[esp]\ninventoryValue=0\n"
        "[world]\nespItems=1\nespItemIcons=0\nespItemMinValue=2500\nespCargo=1\nespCargoIcons=0\n"
        "espCargoShowEventSpawns=0\nespCargoFilterMask0=12345\nespCargoFilterMask1=67890\nespCargoFilterMask2=54321\n"
        "espBases=1\nespBasesHideEmpty=0\nespWorldMaxDistance=600\nespBaseMaxDistance=1800\n");
    Check(Load(3) && g_cfg.instantLootReveal && !g_cfg.revealShowItemValue && !g_cfg.espInventoryValue &&
        g_cfg.espItems && !g_cfg.espItemIcons && Near(g_cfg.espItemMinValue, 2500.0f) &&
        g_cfg.espCargo && !g_cfg.espCargoIcons && !g_cfg.espCargoShowEventSpawns &&
        g_cfg.espCargoFilterMask0 == 12345 && g_cfg.espCargoFilterMask1 == 67890 &&
        g_cfg.espCargoFilterMask2 == 54321 &&
        g_cfg.espBases && !g_cfg.espBasesHideEmpty &&
        Near(g_cfg.espWorldMaxDistance, 600.0f) && Near(g_cfg.espBaseMaxDistance, 1800.0f) && Save(3),
        "world ESP, cargo filters, base ESP, player inventory value and top-left item value settings persist cleanly");
    const auto savedWorld = Read(3);
    Check(savedWorld.find("espBases=1") != std::string::npos &&
          savedWorld.find("espCargoFilterMask0=12345") != std::string::npos &&
          savedWorld.find("espCargoShowEventSpawns=0") != std::string::npos &&
          savedWorld.find("revealShowItemValue=0") != std::string::npos,
        "serialized profile records world, cargo filter, and reveal overlay keys");

    g_cfg = Config{};
    Check(Save(2) && Read(2) == baseline, "valid atomic replacement succeeds after blocked operation");
    Check(!copiedStatus.success && GetStatus().success, "status snapshots remain owned copies after subsequent operations");
    std::printf("PASS: %d isolated profile checks\n", checks);
}
