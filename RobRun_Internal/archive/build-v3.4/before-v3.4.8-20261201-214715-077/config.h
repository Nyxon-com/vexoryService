#pragma once
#include <windows.h>
#include <atomic>
#include <cstdint>

namespace rr {

inline constexpr char kRuntimeVersion[] = "3.4.7";
inline constexpr char kRuntimeRevision[] = "visibility-binding-diagnostics";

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

    // Noclip & Locked Area Access
    bool noclipEnabled = false;
    bool noclipThroughWalls = true;
    bool noclipThroughDoors = true;
    bool disableTriggerContacts = true;
    bool noclipFlyMode = true;
    bool suppressReconciliation = true;
    bool suppressPositionOffsetLerp = true;
    bool zeroGravityInNoclip = true;
    bool localSafeDoorPreview = false;
    float flySpeed = 14.0f;
    float fastMultiplier = 2.6f;

    // Protection & Hook Strategy
    bool preferDataHooksOnly = true;       // Uses Il2Cpp vtable / MethodInfo / SwapChain VMT where possible
    bool allowInlineFallbacks = true;      // Uses instruction-boundary x64 detours for non-virtual calls
    bool guardEosAntiCheatStartup = true;  // Clears HasAntiCheat before EOS initialization on direct launch
    bool guardIntegrityCallbacks = true;   // Guards integrity violation callbacks
    bool guardSecurityViolation = true;    // Guards SecurityViolationCheckUpdater::Update
    bool sanitizePlayerReport = true;      // Skips PlayerInfoReporter::Report telemetry appendage
    bool showHudWatermark = true;

    // Aimbot, Recoil & Weapon
    bool aimbotEnabled = false;
    bool aimRequireKey = true;
    int aimKey = VK_RBUTTON;
    bool aimShowFov = true;
    bool aimTeamCheck = true;
    bool aimIgnoreDead = true;
    bool aimIgnoreBehindWalls = true;
    int aimBone = 0; // 0 = Head, 1 = Chest, 2 = Pelvis
    float aimFovPx = 160.0f;
    float aimSmooth = 4.0f;
    float aimMaxDistance = 100.0f;
    bool noRecoil = false;
    bool noSpread = false;
    bool customFovEnabled = false;
    float customFov = 90.0f;

    // Independent shot-direction targeting. Does not rotate the view model.
    bool silentAimEnabled = false;
    bool silentAimTeamCheck = true;
    bool silentAimIgnoreDead = true;
    bool silentAimIgnoreBehindWalls = true;
    bool silentAimShowFov = true;
    bool silentAimUseFov = false;
    int silentAimBone = 0;
    float silentAimFovPx = 450.0f;
    float silentAimMaxDistance = 250.0f;

    // Container presentation; persisted independently from aim and ESP.
    bool instantLootReveal = false;

    // Visuals / ESP
    bool espEnabled = false;
    bool espSkeleton = true;
    bool espSmooth = true;
    bool espBoxes = true;
    bool espCornerBox = true;
    bool espHealthBar = true;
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
    float espMaxDistance = 250.0f;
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

    // Appearance values are saved in user-selected profiles.
    int uiTheme = 0;
    int uiAccentPreset = 0;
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
    Vec3 anchorPos{};

    bool safeDoorUnlockedState = false;
    uint32_t broadPhaseFilteredCount = 0;
    uint32_t integrityBlockedCount = 0;
    std::atomic<uint64_t> mainTickCount{0};
    std::atomic<uint64_t> presentCount{0};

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
    std::atomic<bool> espCameraSynchronized{false};
    bool running = true;
};

inline Config g_cfg;
inline RuntimeStatus g_status;
inline HMODULE g_selfModule = nullptr;
inline std::atomic<bool> g_unloadRequested{ false };
inline std::atomic<bool> g_mainThreadCleanupDone{ false };

} // namespace rr

