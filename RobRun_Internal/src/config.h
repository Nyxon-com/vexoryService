#pragma once
#include "obf_str.h"
#include <windows.h>
#include <atomic>
#include <cstdint>
#include <cstdio>

namespace rr {

inline constexpr char kRuntimeVersion[] = "3.5.0";
inline constexpr char kRuntimeRevision[] = "revamp-stable";
inline constexpr float kEspDistanceLimitM = 3000.0f;

struct Vec3 {
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
};

struct Quat {
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
    float w = 1.0f;
};

struct Config {
    // Menu & Hotkeys
    bool menuOpen = true;
    int toggleMenuKey = VK_INSERT;
    int toggleNoclipKey = 'V';
    int saveAnchorKey = VK_F6;
    int returnAnchorKey = VK_F7;
    int unloadKey = VK_END;

    // Character model swap (Models page): 0 = own character, 1 = Garamaraman,
    // 2 = Tung Tung Tung Sahur. Client-side visual only. Spin rotates the
    // replacement model one full turn per second while enabled.
    int characterModel = 0;
    bool characterModelSpin = false;
    float characterModelSpinSpeed = 1.0f;   // revolutions per second, 0.1..5.0

    // Client-side Skinchanger (Skins page; zero server messages).
    bool skinChangerEnabled = false;
    int skinMaskIndex = -1;                 // -1 = game default, 0..N-1 = catalog index
    int skinBodyIndex = -1;                 // -1 = game default (male costume)
    int skinFBodyIndex = -1;                // -1 = game default (female costume)
    int skinBagIndex = -1;                  // -1 = game default
    bool skinForceShowMask = true;
    bool skinForceShowBag = true;
    bool skinPairCostumes = true;

    // Noclip & Locked Area Access
    bool noclipEnabled = false;
    bool noclipThroughWalls = true;
    bool noclipThroughDoors = true;
    bool disableTriggerContacts = false;
    bool noclipFlyMode = true;
    bool suppressReconciliation = true;
    bool suppressPositionOffsetLerp = true;
    bool zeroGravityInNoclip = true;
    bool noclipServerSync = true;
    bool noclipSyncOnDisable = true;
    bool localSafeDoorPreview = false;
    float flySpeed = 14.0f;
    float fastMultiplier = 2.6f;

    // Protection & Hook Strategy
    bool protectedLaunch = false;          // Loader went through start_protected_game.exe; EAC session is genuine
    bool preferDataHooksOnly = true;       // Uses Il2Cpp vtable / MethodInfo / SwapChain VMT where possible
    bool allowInlineFallbacks = true;      // Uses instruction-boundary x64 detours for non-virtual calls
    bool lazyNoclipHooks = false;          // Optional: defer broadphase/prediction/ECS vtable hooks until noclip is enabled
    bool presentOnly = false;              // Protected session: render-thread-only runtime, zero IL2CPP vtable/interface hooks
    bool silentDiagnostics = false;        // Suppress disk log writes and OutputDebugString in protected sessions
    bool guardEosAntiCheatStartup = true;  // Clears HasAntiCheat before EOS initialization on direct launch
    bool guardIntegrityCallbacks = true;   // Guards integrity violation callbacks
    bool guardSecurityViolation = false;   // Leaves SecurityViolationCheckUpdater::Update unpatched so SecurityViolationError surfaces instead of silently reloading
    bool sanitizePlayerReport = true;      // Skips PlayerInfoReporter::Report telemetry appendage
    bool showHudWatermark = true;

    // Aimbot, Recoil & Weapon
    bool aimbotEnabled = false;
    bool aimRequireKey = true;
    int aimKey = VK_RBUTTON;
    bool aimShowFov = true;
    bool aimTeamCheck = true;
    bool aimIgnoreCivilians = true;
    bool aimIgnoreDead = true;
    bool aimIgnoreBehindWalls = true;
    int aimBone = 0; // 0 = Head, 1 = Chest, 2 = Pelvis
    float aimFovPx = 160.0f;
    float aimSmooth = 4.0f;
    float aimMaxDistance = 100.0f;
    float aimPredictionStrength = 1.0f;    // Scales the velocity/acceleration lead horizon; 0 disables lead
    bool aimPredictAcceleration = true;    // Adds the 0.5*a*t^2 term on top of linear velocity lead
    bool noRecoil = false;
    bool noSpread = false;
    bool rapidFire = false;
    bool customFovEnabled = false;
    float customFov = 90.0f;

    // Independent shot-direction targeting. Does not rotate the view model.
    bool silentAimEnabled = false;
    bool silentAimTeamCheck = true;
    bool silentAimIgnoreCivilians = true;
    bool silentAimIgnoreDead = true;
    bool silentAimIgnoreBehindWalls = true;
    bool silentAimShowFov = true;
    bool silentAimUseFov = false;
    int silentAimBone = 0;
    float silentAimFovPx = 450.0f;
    float silentAimMaxDistance = 250.0f;
    float silentAimPredictionStrength = 1.0f; // Shares aimPredictAcceleration's on/off for the quadratic term

    // Container presentation; persisted independently from aim and ESP.
    bool instantLootReveal = false;
    bool revealShowItemValue = true;      // Draws exact item $sellPrice in top-left of every inventory item

    // Visuals / ESP
    bool espEnabled = false;
    bool espSkeleton = true;
    bool espSmooth = true;
    bool espBoxes = true;
    bool espCornerBox = true;
    bool espHealthBar = true;
    bool espArmorBar = true;
    bool espInventoryValue = true;        // Other players' inventory/equip $value (strictly non-local)
    bool espHeadDot = true;
    bool espSnaplines = false;
    bool espDistance = true;
    bool espRoleTag = true;
    bool espHideTeammates = false;
    bool espHideDead = true;
    bool drawCrosshair = false;
    bool espWeaponName = true;
    bool espWeaponIcon = true;
    bool espWeaponTier = true;
    bool espOutline = true;
    bool espDeclutter = true;
    bool espHealthNumbers = false;
    float espMaxDistance = kEspDistanceLimitM;
    float espLineThickness = 1.35f;
    float espTextScale = 0.78f;
    float espBoxThickness = 1.0f;
    float espWeaponScale = 0.85f;
    float espSkeletonOpacity = 0.75f;
    float espLabelOpacity = 0.65f;
    bool espCustomColors = false;
    float espNeutralHue = 210.0f;
    float espAllyHue = 147.0f;
    float espPoliceHue = 213.0f;
    float espCriminalHue = 0.0f;

    // World Item, Cargo & Base Value ESP
    bool espItems = false;
    bool espItemIcons = true;
    float espItemMinValue = 0.0f;
    bool espCargo = false;
    bool espCargoIcons = true;
    bool espCargoShowEventSpawns = true;
    int espCargoFilterMask0 = 0x3FFFFFFF; // Per-cargo visibility bits 0..29
    int espCargoFilterMask1 = 0x3FFFFFFF; // Per-cargo visibility bits 30..59
    int espCargoFilterMask2 = 0x3FFFFFFF; // Per-cargo visibility bits 60..89
    bool espBases = false;
    bool espBasesHideEmpty = true;
    float espWorldMaxDistance = 350.0f;
    float espBaseMaxDistance = 1200.0f;

    // Bullet trace preferences. tracerEnabled draws live shot->impact trails
    // and also animates the style preview.
    bool tracerEnabled = false;
    bool tracerRepeat = false;
    int tracerColorMode = 0;
    int tracerOrigin = 0;
    float tracerHue = 315.0f;
    float tracerColorSpeed = 0.55f;
    float tracerWidth = 3.0f;
    float tracerLifetimeMs = 650.0f;
    float tracerGlow = 65.0f;
    float tracerIntervalMs = 150.0f;

    // Appearance values are saved in user-selected profiles.
    int uiTheme = 0;
    int uiAccentPreset = 2;
    float uiAccentHue = 174.0f;
    float uiAccentSaturation = 0.74f;
    float uiAccentValue = 0.90f;
    float uiOpacity = 0.97f;
    float uiScale = 1.0f;
    float uiCornerRadius = 10.0f;
};

struct RuntimeStatus {
    uintptr_t gameAssemblyBase = 0;
    uintptr_t unityPlayerBase = 0;
    uintptr_t dxgiBase = 0;
    uintptr_t eosSdkBase = 0;

    void* unityEntry = nullptr;
    void* game = nullptr;
    void* gameModel = nullptr;
    void* battleModel = nullptr;
    void* battleEntities = nullptr;
    void* playerEntity = nullptr;
    void* playerRotationInput = nullptr;
    void* clientCharacter = nullptr;
    void* battleCharacter = nullptr;
    void* physicsSceneModel = nullptr;
    void* locationSafeDoorModel = nullptr;
    void* mainCamera = nullptr;

    int32_t playerEntityId = 0;
    int32_t playerBodyValue = -1;
    uint8_t playerBodyType = 0;
    bool hasLocalPlayer = false;
    std::atomic<const char*> playerBindingStatus{"Waiting for runtime model metadata."};
    bool hasSavedAnchor = false;
    Vec3 playerPos{};
    Vec3 serverPos{};
    bool hasServerPos = false;
    float serverDesyncDist = 0.0f;
    bool serverBlocked = false;
    bool interactionActive = false;
    int32_t interactionEntityId = 0;
    Vec3 anchorPos{};

    bool safeDoorUnlockedState = false;
    uint32_t broadPhaseFilteredCount = 0;
    uint32_t integrityBlockedCount = 0;
    std::atomic<uint64_t> mainTickCount{0};
    std::atomic<uint64_t> presentCount{0};
    std::atomic<DWORD> mainThreadId{0};
    std::atomic<ULONGLONG> lastMainThreadTickMs{0};

    bool dxgiHookActive = false;
    bool unityUpdateHookActive = false;
    bool unityUpdateInlineFallback = false;
    bool broadPhaseHooksActive = false;
    bool reconcilHooksActive = false;
    bool eacGuardHooksActive = false;
    bool eosIatGuardActive = false;
    bool eosStartupPatched = false;
    uint32_t eosStartupInitCount = 0;
    bool aimHooksActive = false;
    bool aimLocked = false;
    int espEntityCount = 0;
    std::atomic<uint32_t> espRenderedCount{0};
    std::atomic<uint32_t> espSkeletonCount{0};
    std::atomic<uint32_t> espWorldItemCount{0};
    std::atomic<uint32_t> espWorldCargoCount{0};
    std::atomic<uint32_t> espBaseCount{0};
    std::atomic<bool> espCameraSynchronized{false};
    std::atomic<float> lastLocalSpread{0.0f};
    bool running = true;
};

inline Config g_cfg;
inline RuntimeStatus g_status;
inline HMODULE g_selfModule = nullptr;
inline std::atomic<bool> g_unloadRequested{ false };
inline std::atomic<bool> g_mainThreadCleanupDone{ false };

// The loader sets this before CreateProcess on start_protected_game.exe. The variable
// survives into the game child, so the payload can tell a genuine EAC session from a
// direct launch where HasAntiCheat must be cleared to reach the menu at all.
inline bool DetectProtectedLaunchEnvironment() {
    // AppInit loads the DLL at process creation, before the loader can place a
    // per-PID marker and before start_protected_game.exe rebuilds the child's
    // environment. The loader publishes this registry flag first instead.
    // It is one-shot and game-only: only ROB RUN.exe may read/consume it, so
    // unrelated hosts (tools, test fixtures) never inherit protected mode
    // from a stale value, and the value is deleted on consumption.
    wchar_t hostPath[MAX_PATH]{};
    bool isGameHost = false;
    if (GetModuleFileNameW(nullptr, hostPath, MAX_PATH)) {
        const wchar_t* hostName = wcsrchr(hostPath, L'\\');
        isGameHost = hostName && _wcsicmp(hostName + 1, RR_WS(L"ROB RUN.exe")) == 0;
    }
    if (isGameHost) {
        HKEY key = nullptr;
        if (RegOpenKeyExW(HKEY_CURRENT_USER, RR_WS(L"Software\\SysCache"), 0,
                          KEY_READ | KEY_SET_VALUE, &key) == ERROR_SUCCESS && key) {
            DWORD mode = 0;
            DWORD size = sizeof(mode);
            DWORD type = 0;
            const LONG result = RegQueryValueExW(key, RR_WS(L"Mode"), nullptr, &type,
                                                 reinterpret_cast<LPBYTE>(&mode), &size);
            const bool matched = result == ERROR_SUCCESS && type == REG_DWORD && mode != 0;
            // Consume the one-shot flag: leaving it set would make every later
            // launch believe it is protected (and leaves a registry trace).
            if (matched) RegDeleteValueW(key, RR_WS(L"Mode"));
            RegCloseKey(key);
            if (matched) {
                // The loader creates this key only to hand off the mode; drop
                // the whole key so nothing under HKCU remains after a launch.
                RegDeleteKeyW(HKEY_CURRENT_USER, RR_WS(L"Software\\SysCache"));
                return true;
            }
        }
    }

    wchar_t value[8]{};
    const DWORD length = GetEnvironmentVariableW(RR_WS(L"SC_LAUNCH"), value, 8);
    if (length > 0 && length < 8 && (value[0] == L'1' || value[0] == L'2'))
        return true;

    // start_protected_game.exe does not reliably forward custom variables into
    // the game child. The loader also drops a per-PID marker immediately before
    // injection; the PID in the name keeps a stale marker from another session
    // from turning a direct launch into protected mode. Check beside the DLL as
    // well as in TEMP, since EAC can change the child's environment block.
    wchar_t name[64]{};
    if (swprintf_s(name, RR_WS(L"cache_%lu.tmp"),
                   static_cast<unsigned long>(GetCurrentProcessId())) < 0)
        return false;

    if (g_selfModule) {
        wchar_t modulePath[MAX_PATH]{};
        const DWORD moduleLength = GetModuleFileNameW(g_selfModule, modulePath, MAX_PATH);
        if (moduleLength > 0 && moduleLength < MAX_PATH) {
            wchar_t* slash = wcsrchr(modulePath, L'\\');
            if (slash) {
                *(slash + 1) = L'\0';
                if (wcscat_s(modulePath, name) == 0 &&
                    GetFileAttributesW(modulePath) != INVALID_FILE_ATTRIBUTES) {
                    DeleteFileW(modulePath);
                    return true;
                }
            }
        }
    }

    wchar_t temp[MAX_PATH]{};
    if (!GetTempPathW(MAX_PATH, temp)) return false;
    wchar_t marker[MAX_PATH + 64]{};
    if (swprintf_s(marker, L"%s%s", temp, name) < 0) return false;
    if (GetFileAttributesW(marker) == INVALID_FILE_ATTRIBUTES) return false;
    DeleteFileW(marker);
    return true;
}

} // namespace rr

