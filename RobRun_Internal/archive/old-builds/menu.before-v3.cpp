#include "menu.h"
#include "config.h"
#include "renderer.h"
#include "noclip.h"
#include "aimbot.h"
#include "aim_control.h"
#include <windowsx.h>
#include <cstdio>
#include <algorithm>
#include <cmath>
#include <mutex>

namespace rr::menu {

namespace {

std::recursive_mutex g_menuMutex;

float g_winX = 48.0f;
float g_winY = 58.0f;
float g_winTotalH = 528.0f;
constexpr float kWinW = 464.0f;
constexpr float kHeaderH = 42.0f;
constexpr float kTabBarH = 32.0f;
constexpr float kFooterH = 28.0f;
constexpr float kPad = 14.0f;
constexpr float kRowH = 26.0f;

int g_activeTab = 0; // 0 = Combat, 1 = Visuals, 2 = Movement, 3 = Guard, 4 = Telemetry
bool g_draggingWin = false;
float g_dragOffX = 0.0f;
float g_dragOffY = 0.0f;

float g_hoverX = -1000.0f;
float g_hoverY = -1000.0f;

int g_draggingSlider = 0; // 1..6
struct SliderBounds {
    float x = 0.0f;
    float w = 1.0f;
};
SliderBounds g_sliders[7]{};

struct ClickZone {
    float x, y, w, h;
    int id;
};

constexpr int kMaxZones = 48;
ClickZone g_zones[kMaxZones]{};
int g_zoneCount = 0;

void ResetZones() { g_zoneCount = 0; }

void AddZone(float x, float y, float w, float h, int id) {
    if (g_zoneCount < kMaxZones) {
        g_zones[g_zoneCount++] = ClickZone{ x, y, w, h, id };
    }
}

bool PointIn(float px, float py, float x, float y, float w, float h) {
    return px >= x && px <= (x + w) && py >= y && py <= (y + h);
}

enum ZoneId : int {
    Z_TAB_COMBAT = 1,
    Z_TAB_VISUALS,
    Z_TAB_MOVEMENT,
    Z_TAB_GUARD,
    Z_TAB_INFO,

    // Movement
    Z_TOGGLE_NOCLIP = 10,
    Z_TOGGLE_WALLS,
    Z_TOGGLE_DOORS,
    Z_TOGGLE_TRIGGERS,
    Z_TOGGLE_FLY,
    Z_TOGGLE_RECON,
    Z_TOGGLE_POSLERP,
    Z_TOGGLE_ZEROGRAV,
    Z_SLIDER_SPEED,
    Z_SLIDER_BOOST,
    Z_BTN_SAVE_ANCHOR,
    Z_BTN_TP_ANCHOR,
    Z_BTN_UNLOCK_SAFE,

    // Guard
    Z_TOGGLE_DATA_ONLY = 30,
    Z_TOGGLE_INLINE_FALLBACK,
    Z_TOGGLE_GUARD_EOS_STARTUP,
    Z_TOGGLE_GUARD_INTEGRITY,
    Z_TOGGLE_GUARD_SECVIOL,
    Z_TOGGLE_SANITIZE_REPORT,
    Z_TOGGLE_WATERMARK,

    // Combat
    Z_TOGGLE_AIMBOT = 60,
    Z_TOGGLE_AIM_KEY_REQ,
    Z_TOGGLE_AIM_TEAM,
    Z_TOGGLE_AIM_DEAD,
    Z_TOGGLE_AIM_FOV_CIRCLE,
    Z_TOGGLE_NO_RECOIL,
    Z_TOGGLE_NO_SPREAD,
    Z_TOGGLE_CUSTOM_FOV,
    Z_BTN_CYCLE_AIM_KEY,
    Z_BTN_CYCLE_AIM_BONE,
    Z_SLIDER_AIM_FOV,
    Z_SLIDER_AIM_SMOOTH,
    Z_SLIDER_CAM_FOV,

    // Visuals
    Z_TOGGLE_ESP = 80,
    Z_TOGGLE_ESP_BOX,
    Z_TOGGLE_ESP_CORNER,
    Z_TOGGLE_ESP_HEALTH,
    Z_TOGGLE_ESP_ROLE,
    Z_TOGGLE_ESP_DIST,
    Z_TOGGLE_ESP_HEAD,
    Z_TOGGLE_ESP_SNAP,
    Z_TOGGLE_ESP_HIDE_ALLY,
    Z_TOGGLE_CROSSHAIR,
    Z_SLIDER_ESP_DIST,
    Z_TOGGLE_ESP_SKELETON,
    Z_TOGGLE_ESP_SMOOTH,

    Z_BTN_UNLOAD = 100
};

namespace theme {
inline uint32_t WinBg()       { return renderer::PackColor(14, 17, 25, 240); }
inline uint32_t CardBg()      { return renderer::PackColor(20, 25, 36, 225); }
inline uint32_t CardBorder()  { return renderer::PackColor(44, 56, 78, 185); }
inline uint32_t RowHover()    { return renderer::PackColor(32, 41, 58, 220); }
inline uint32_t AccentCyan()  { return renderer::PackColor(56, 189, 248, 255); }
inline uint32_t AccentTeal()  { return renderer::PackColor(45, 212, 191, 255); }
inline uint32_t AccentGreen() { return renderer::PackColor(52, 211, 153, 255); }
inline uint32_t AccentAmber() { return renderer::PackColor(251, 191, 36, 255); }
inline uint32_t AccentRed()   { return renderer::PackColor(244, 63, 94, 255); }
inline uint32_t TextHi()      { return renderer::PackColor(241, 245, 249, 255); }
inline uint32_t TextMid()     { return renderer::PackColor(186, 198, 216, 255); }
inline uint32_t TextMuted()   { return renderer::PackColor(126, 142, 166, 255); }
} // namespace theme

void ApplySliderAt(int sliderId, float mx) {
    if (sliderId < 1 || sliderId > 6 || g_sliders[sliderId].w <= 1.0f) return;
    float t = std::clamp((mx - g_sliders[sliderId].x) / g_sliders[sliderId].w, 0.0f, 1.0f);
    struct SliderSpec { float* target; float minV; float maxV; } specs[6] = {
        { &g_cfg.flySpeed,       2.0f,  60.0f }, // 1
        { &g_cfg.fastMultiplier, 1.0f,   5.0f }, // 2
        { &g_cfg.aimFovPx,      30.0f, 450.0f }, // 3
        { &g_cfg.aimSmooth,      1.0f,  20.0f }, // 4
        { &g_cfg.customFov,     60.0f, 120.0f }, // 5
        { &g_cfg.espMaxDistance, 30.0f, 400.0f }, // 6
    };
    const auto& s = specs[sliderId - 1];
    *s.target = s.minV + t * (s.maxV - s.minV);
}

void BeginSliderDrag(HWND window, int sliderId, float mx) {
    g_draggingSlider = sliderId;
    SetCapture(window);
    ApplySliderAt(sliderId, mx);
}

bool CancelDrag(HWND window, bool releaseCapture) {
    const bool wasDragging = g_draggingWin || g_draggingSlider != 0;
    g_draggingWin = false;
    g_draggingSlider = 0;
    if (wasDragging && releaseCapture && GetCapture() == window) ReleaseCapture();
    return wasDragging;
}

const char* GetAimKeyName(int vk) {
    switch (vk) {
        case VK_RBUTTON:  return "RMB";
        case VK_XBUTTON1: return "MOUSE4";
        case VK_XBUTTON2: return "MOUSE5";
        case VK_LMENU:    return "LALT";
        case 'F':         return "F KEY";
        default:          return "RMB";
    }
}

aim_control::State CurrentAimState(const aim_control::Diagnostics& diagnostics) {
    using State = aim_control::State;
    if (!g_cfg.aimbotEnabled) return State::Disabled;
    if (g_cfg.menuOpen) return State::MenuOpen;
    if (!g_status.hasLocalPlayer) return State::NoTarget;
    DWORD foregroundPid = 0;
    if (HWND window = GetForegroundWindow()) GetWindowThreadProcessId(window, &foregroundPid);
    if (foregroundPid != GetCurrentProcessId()) return State::Unfocused;
    if (g_cfg.aimRequireKey && (GetAsyncKeyState(g_cfg.aimKey) & 0x8000) == 0) return State::KeyUp;
    // A recovered live gate is waiting for a fresh consumer result; do not
    // continue displaying the blocker from its previous input callback.
    if (diagnostics.state == State::Disabled || diagnostics.state == State::MenuOpen ||
        diagnostics.state == State::Unfocused || diagnostics.state == State::KeyUp)
        return State::WaitingInput;
    return diagnostics.state;
}

const char* CompactAimState(aim_control::State state) {
    using State = aim_control::State;
    switch (state) {
        case State::Disabled: return "OFF";
        case State::NoTarget: return "NO TARGET";
        case State::WaitingInput: return "INPUT WAIT";
        case State::MenuOpen: return "MENU OPEN";
        case State::Unfocused: return "UNFOCUSED";
        case State::KeyUp: return "HOLD KEY";
        case State::Stale: return "EXPIRED";
        case State::InvalidModel: return "MODEL WAIT";
        case State::Applied: return "APPLIED";
        case State::InputRejected: return "UNAVAILABLE";
    }
    return "WAIT";
}

void CycleAimKey() {
    static constexpr int kKeys[] = { VK_RBUTTON, VK_XBUTTON1, VK_XBUTTON2, VK_LMENU, 'F' };
    constexpr int n = static_cast<int>(sizeof(kKeys) / sizeof(kKeys[0]));
    for (int i = 0; i < n; ++i) {
        if (kKeys[i] == g_cfg.aimKey) {
            g_cfg.aimKey = kKeys[(i + 1) % n];
            return;
        }
    }
    g_cfg.aimKey = VK_RBUTTON;
}

const char* GetAimBoneName(int bone) {
    switch (bone) {
        case 0: return "HEAD";
        case 1: return "CHEST";
        default: return "PELVIS";
    }
}

void DrawSectionTitle(float x, float y, const char* title) {
    renderer::DrawTextShadowed(x + 2.0f, y, theme::AccentCyan(), title, 0.80f);
}

void DrawToggleRow(float x, float y, float w, const char* label, bool checked, int zoneId) {
    const bool hovered = PointIn(g_hoverX, g_hoverY, x, y, w, kRowH);
    if (hovered) {
        renderer::DrawRoundedRectFilled(x, y, w, kRowH, 5.0f, theme::RowHover());
    }

    const float textH = renderer::GetTextHeight(0.92f);
    const float textY = y + (kRowH - textH) * 0.5f;
    renderer::DrawText(x + 8.0f, textY, checked ? theme::TextHi() : theme::TextMid(), label, 0.92f);

    const float pillW = 34.0f;
    const float pillH = 16.0f;
    const float pillX = x + w - pillW - 8.0f;
    const float pillY = y + (kRowH - pillH) * 0.5f;

    const uint32_t pillBg = checked
        ? renderer::PackColor(20, 168, 128, 245)
        : (hovered ? renderer::PackColor(52, 62, 80, 235) : renderer::PackColor(38, 45, 60, 235));
    const uint32_t pillBorder = checked
        ? renderer::PackColor(74, 240, 185, 220)
        : renderer::PackColor(68, 82, 108, 190);

    renderer::DrawRoundedRectFilled(pillX, pillY, pillW, pillH, pillH * 0.5f, pillBg);
    renderer::DrawRoundedRectOutline(pillX, pillY, pillW, pillH, pillH * 0.5f, 1.0f, pillBorder);

    const float knobX = checked ? (pillX + pillW - 8.5f) : (pillX + 8.5f);
    const float knobY = pillY + pillH * 0.5f;
    renderer::DrawCircleFilled(knobX, knobY, 5.5f, renderer::PackColor(246, 250, 255, 255), 14);

    AddZone(x, y, w, kRowH, zoneId);
}

void DrawSliderRow(float x, float y, float w, const char* label, float val, float minV, float maxV, const char* unit, int sliderId, int zoneId) {
    renderer::DrawText(x + 8.0f, y + 2.0f, theme::TextMid(), label, 0.88f);

    char badge[32]{};
    std::snprintf(badge, sizeof(badge), "%.1f%s", val, unit);
    float bw = (std::max)(56.0f, renderer::MeasureTextWidth(badge, 0.82f) + 14.0f);
    float bx = x + w - bw - 8.0f;
    renderer::DrawRoundedRectFilled(bx, y + 1.0f, bw, 17.0f, 4.0f, renderer::PackColor(28, 36, 52, 245));
    renderer::DrawRoundedRectOutline(bx, y + 1.0f, bw, 17.0f, 4.0f, 1.0f, renderer::PackColor(56, 189, 248, 120));
    float btw = renderer::MeasureTextWidth(badge, 0.82f);
    renderer::DrawText(bx + (bw - btw) * 0.5f, y + 1.0f + (17.0f - renderer::GetTextHeight(0.82f)) * 0.5f,
                       theme::AccentCyan(), badge, 0.82f);

    float tx = x + 8.0f;
    float ty = y + 23.0f;
    float tw = w - 16.0f;
    float th = 6.0f;
    if (sliderId >= 1 && sliderId <= 6) {
        g_sliders[sliderId] = SliderBounds{ tx, tw };
    }

    bool hovered = PointIn(g_hoverX, g_hoverY, tx - 4.0f, ty - 7.0f, tw + 8.0f, th + 14.0f) ||
                   (g_draggingSlider == sliderId);

    float norm = std::clamp((val - minV) / (maxV - minV), 0.0f, 1.0f);
    renderer::DrawRoundedRectFilled(tx, ty, tw, th, 3.0f, renderer::PackColor(34, 41, 56, 245));
    if (tw * norm > 2.0f) {
        renderer::DrawRectGradientH(tx, ty + 1.0f, tw * norm, th - 2.0f, theme::AccentTeal(), theme::AccentCyan());
    }
    renderer::DrawRoundedRectOutline(tx, ty, tw, th, 3.0f, 1.0f, renderer::PackColor(58, 72, 98, 190));

    float kx = tx + tw * norm;
    float ky = ty + th * 0.5f;
    float kr = hovered ? 7.0f : 5.8f;
    renderer::DrawCircleFilled(kx, ky, kr + 1.5f, renderer::PackColor(56, 189, 248, hovered ? 120 : 60), 16);
    renderer::DrawCircleFilled(kx, ky, kr, renderer::PackColor(244, 249, 255, 255), 16);

    AddZone(tx - 4.0f, ty - 7.0f, tw + 8.0f, th + 14.0f, zoneId);
}

void DrawModernButton(float x, float y, float w, float h, const char* label,
                      uint32_t topCol, uint32_t botCol, uint32_t borderCol, int zoneId) {
    bool hovered = PointIn(g_hoverX, g_hoverY, x, y, w, h);
    if (hovered) {
        renderer::DrawRoundedRectFilled(x - 1.0f, y - 1.0f, w + 2.0f, h + 2.0f, 7.0f, renderer::PackColor(56, 189, 248, 36));
    }
    renderer::DrawRoundedRectFilled(x, y, w, h, 6.0f, hovered ? botCol : topCol);
    renderer::DrawRectGradientV(x + 2.0f, y + 2.0f, w - 4.0f, h - 4.0f, topCol, botCol);
    renderer::DrawRoundedRectOutline(x, y, w, h, 6.0f, 1.0f, hovered ? theme::AccentCyan() : borderCol);

    float tw = renderer::MeasureTextWidth(label, 0.88f);
    float th = renderer::GetTextHeight(0.88f);
    renderer::DrawTextShadowed(x + (w - tw) * 0.5f, y + (h - th) * 0.5f, theme::TextHi(), label, 0.88f);
    AddZone(x, y, w, h, zoneId);
}

void DrawKeyValueLine(float x, float y, float w, const char* key, const char* val, uint32_t valCol) {
    float th = renderer::GetTextHeight(0.86f);
    renderer::DrawText(x + 8.0f, y + (21.0f - th) * 0.5f, theme::TextMuted(), key, 0.86f);
    float vw = renderer::MeasureTextWidth(val, 0.86f);
    renderer::DrawText(x + w - vw - 8.0f, y + (21.0f - th) * 0.5f, valCol, val, 0.86f);
}

} // namespace

bool HandleWindowMessage(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    std::lock_guard<std::recursive_mutex> lock(g_menuMutex);
    float mx = static_cast<float>(GET_X_LPARAM(lParam));
    float my = static_cast<float>(GET_Y_LPARAM(lParam));

    if (msg == WM_MOUSEWHEEL || msg == WM_MOUSEHWHEEL) {
        POINT point{ GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
        if (hWnd && ScreenToClient(hWnd, &point)) {
            mx = static_cast<float>(point.x);
            my = static_cast<float>(point.y);
        }
    }

    RECT rc{};
    if (hWnd && GetClientRect(hWnd, &rc)) {
        int cw = rc.right - rc.left;
        int ch = rc.bottom - rc.top;
        int sw = renderer::GetScreenWidth();
        int sh = renderer::GetScreenHeight();
        if (cw > 0 && ch > 0 && sw > 0 && sh > 0 && (cw != sw || ch != sh)) {
            mx *= static_cast<float>(sw) / static_cast<float>(cw);
            my *= static_cast<float>(sh) / static_cast<float>(ch);
        }
    }

    switch (msg) {
        case WM_LBUTTONDOWN: {
            if (PointIn(mx, my, g_winX, g_winY, kWinW, kHeaderH)) {
                g_draggingWin = true;
                g_dragOffX = mx - g_winX;
                g_dragOffY = my - g_winY;
                SetCapture(hWnd);
                return true;
            }
            for (int i = g_zoneCount - 1; i >= 0; --i) {
                const auto& z = g_zones[i];
                if (!PointIn(mx, my, z.x, z.y, z.w, z.h)) continue;
                switch (z.id) {
                    case Z_TAB_COMBAT:   g_activeTab = 0; return true;
                    case Z_TAB_VISUALS:  g_activeTab = 1; return true;
                    case Z_TAB_MOVEMENT: g_activeTab = 2; return true;
                    case Z_TAB_GUARD:    g_activeTab = 3; return true;
                    case Z_TAB_INFO:     g_activeTab = 4; return true;

                    // Combat
                    case Z_TOGGLE_AIMBOT:        g_cfg.aimbotEnabled = !g_cfg.aimbotEnabled; return true;
                    case Z_TOGGLE_AIM_KEY_REQ:   g_cfg.aimRequireKey = !g_cfg.aimRequireKey; return true;
                    case Z_TOGGLE_AIM_TEAM:      g_cfg.aimTeamCheck = !g_cfg.aimTeamCheck; return true;
                    case Z_TOGGLE_AIM_DEAD:      g_cfg.aimIgnoreDead = !g_cfg.aimIgnoreDead; return true;
                    case Z_TOGGLE_AIM_FOV_CIRCLE:g_cfg.aimShowFov = !g_cfg.aimShowFov; return true;
                    case Z_TOGGLE_NO_RECOIL:     g_cfg.noRecoil = !g_cfg.noRecoil; return true;
                    case Z_TOGGLE_NO_SPREAD:     g_cfg.noSpread = !g_cfg.noSpread; return true;
                    case Z_TOGGLE_CUSTOM_FOV:    g_cfg.customFovEnabled = !g_cfg.customFovEnabled; return true;
                    case Z_BTN_CYCLE_AIM_KEY:    CycleAimKey(); return true;
                    case Z_BTN_CYCLE_AIM_BONE:   g_cfg.aimBone = (g_cfg.aimBone + 1) % 3; return true;
                    case Z_SLIDER_AIM_FOV:       BeginSliderDrag(hWnd, 3, mx); return true;
                    case Z_SLIDER_AIM_SMOOTH:    BeginSliderDrag(hWnd, 4, mx); return true;
                    case Z_SLIDER_CAM_FOV:       BeginSliderDrag(hWnd, 5, mx); return true;

                    // Visuals
                    case Z_TOGGLE_ESP:           g_cfg.espEnabled = !g_cfg.espEnabled; return true;
                    case Z_TOGGLE_ESP_SKELETON:  g_cfg.espSkeleton = !g_cfg.espSkeleton; return true;
                    case Z_TOGGLE_ESP_SMOOTH:    g_cfg.espSmooth = !g_cfg.espSmooth; return true;
                    case Z_TOGGLE_ESP_BOX:       g_cfg.espBoxes = !g_cfg.espBoxes; return true;
                    case Z_TOGGLE_ESP_CORNER:    g_cfg.espCornerBox = !g_cfg.espCornerBox; return true;
                    case Z_TOGGLE_ESP_HEALTH:    g_cfg.espHealthBar = !g_cfg.espHealthBar; return true;
                    case Z_TOGGLE_ESP_ROLE:      g_cfg.espRoleTag = !g_cfg.espRoleTag; return true;
                    case Z_TOGGLE_ESP_DIST:      g_cfg.espDistance = !g_cfg.espDistance; return true;
                    case Z_TOGGLE_ESP_HEAD:      g_cfg.espHeadDot = !g_cfg.espHeadDot; return true;
                    case Z_TOGGLE_ESP_SNAP:      g_cfg.espSnaplines = !g_cfg.espSnaplines; return true;
                    case Z_TOGGLE_ESP_HIDE_ALLY: g_cfg.espHideTeammates = !g_cfg.espHideTeammates; return true;
                    case Z_TOGGLE_CROSSHAIR:     g_cfg.drawCrosshair = !g_cfg.drawCrosshair; return true;
                    case Z_SLIDER_ESP_DIST:      BeginSliderDrag(hWnd, 6, mx); return true;

                    // Movement
                    case Z_TOGGLE_NOCLIP:
                        g_cfg.noclipEnabled = !g_cfg.noclipEnabled;
                        if (g_cfg.noclipEnabled && g_status.hasLocalPlayer && !g_status.hasSavedAnchor) {
                            noclip::SaveAnchor();
                        }
                        return true;
                    case Z_TOGGLE_WALLS:     g_cfg.noclipThroughWalls = !g_cfg.noclipThroughWalls; return true;
                    case Z_TOGGLE_DOORS:     g_cfg.noclipThroughDoors = !g_cfg.noclipThroughDoors; return true;
                    case Z_TOGGLE_TRIGGERS:  g_cfg.disableTriggerContacts = !g_cfg.disableTriggerContacts; return true;
                    case Z_TOGGLE_FLY:       g_cfg.noclipFlyMode = !g_cfg.noclipFlyMode; return true;
                    case Z_TOGGLE_RECON:     g_cfg.suppressReconciliation = !g_cfg.suppressReconciliation; return true;
                    case Z_TOGGLE_POSLERP:   g_cfg.suppressPositionOffsetLerp = !g_cfg.suppressPositionOffsetLerp; return true;
                    case Z_TOGGLE_ZEROGRAV:  g_cfg.zeroGravityInNoclip = !g_cfg.zeroGravityInNoclip; return true;
                    case Z_SLIDER_SPEED:     BeginSliderDrag(hWnd, 1, mx); return true;
                    case Z_SLIDER_BOOST:     BeginSliderDrag(hWnd, 2, mx); return true;
                    case Z_BTN_SAVE_ANCHOR:  noclip::SaveAnchor(); return true;
                    case Z_BTN_TP_ANCHOR:    if (g_status.hasSavedAnchor) noclip::RequestTeleport(g_status.anchorPos); return true;
                    case Z_BTN_UNLOCK_SAFE:  noclip::RequestSafeDoorState(!g_status.safeDoorUnlockedState); return true;

                    // Guard
                    case Z_TOGGLE_DATA_ONLY:         g_cfg.preferDataHooksOnly = !g_cfg.preferDataHooksOnly; return true;
                    case Z_TOGGLE_INLINE_FALLBACK:   g_cfg.allowInlineFallbacks = !g_cfg.allowInlineFallbacks; return true;
                    case Z_TOGGLE_GUARD_EOS_STARTUP: g_cfg.guardEosAntiCheatStartup = !g_cfg.guardEosAntiCheatStartup; return true;
                    case Z_TOGGLE_GUARD_INTEGRITY:   g_cfg.guardIntegrityCallbacks = !g_cfg.guardIntegrityCallbacks; return true;
                    case Z_TOGGLE_GUARD_SECVIOL:   g_cfg.guardSecurityViolation = !g_cfg.guardSecurityViolation; return true;
                    case Z_TOGGLE_SANITIZE_REPORT: g_cfg.sanitizePlayerReport = !g_cfg.sanitizePlayerReport; return true;
                    case Z_TOGGLE_WATERMARK:       g_cfg.showHudWatermark = !g_cfg.showHudWatermark; return true;

                    case Z_BTN_UNLOAD:
                        g_unloadRequested.store(true);
                        return true;
                }
            }
            if (PointIn(mx, my, g_winX, g_winY, kWinW, g_winTotalH)) return true;
            break;
        }
        case WM_MOUSEMOVE: {
            g_hoverX = mx;
            g_hoverY = my;
            if (g_draggingWin) {
                g_winX = std::clamp(mx - g_dragOffX, 0.0f,
                    (std::max)(0.0f, static_cast<float>(renderer::GetScreenWidth()) - kWinW));
                g_winY = std::clamp(my - g_dragOffY, 0.0f,
                    (std::max)(0.0f, static_cast<float>(renderer::GetScreenHeight()) - 80.0f));
                return true;
            }
            if (g_draggingSlider != 0 && (wParam & MK_LBUTTON)) {
                ApplySliderAt(g_draggingSlider, mx);
                return true;
            }
            break;
        }
        case WM_LBUTTONUP: {
            if (CancelDrag(hWnd, true)) return true;
            break;
        }
        case WM_CANCELMODE:
        case WM_KILLFOCUS:
            CancelDrag(hWnd, true);
            g_hoverX = g_hoverY = -1000.0f;
            break;
        case WM_CAPTURECHANGED:
            CancelDrag(hWnd, false);
            break;
        case WM_MOUSEWHEEL:
        case WM_MOUSEHWHEEL:
        case WM_RBUTTONDOWN:
        case WM_RBUTTONUP: {
            if (PointIn(mx, my, g_winX, g_winY, kWinW, g_winTotalH)) return true;
            break;
        }
    }
    return false;
}

void RenderFrame() {
    // Draw in-game ESP / FOV circle / Crosshair beneath menu panel
    aimbot::RenderOverlay();

    std::lock_guard<std::recursive_mutex> lock(g_menuMutex);

    const auto aimDiagnostics = aim_control::GetDiagnostics();
    const auto aimState = CurrentAimState(aimDiagnostics);
    const bool aimApplied = aimState == aim_control::State::Applied;
    char aimStateText[64]{};
    if (g_cfg.aimbotEnabled && !g_status.hasLocalPlayer)
        std::snprintf(aimStateText, sizeof(aimStateText), "no local player");
    else if (aimState == aim_control::State::KeyUp)
        std::snprintf(aimStateText, sizeof(aimStateText), "hold %s", GetAimKeyName(g_cfg.aimKey));
    else
        std::snprintf(aimStateText, sizeof(aimStateText), "%s", aim_control::StateName(aimState));

    // Sleek Top-Left HUD Pill
    if (g_cfg.showHudWatermark) {
        char hud[220]{};
        char espText[48]{};
        if (g_cfg.espEnabled) std::snprintf(espText, sizeof(espText), "%d / BONES %u",
            g_status.espEntityCount, g_status.espSkeletonCount.load());
        else std::snprintf(espText, sizeof(espText), "OFF");
        std::snprintf(hud, sizeof(hud), "ROB RUN %s | AIM %s | ESP %s | NC %s | [INS] MENU",
                      kRuntimeVersion, aimStateText, espText, g_cfg.noclipEnabled ? "ON" : "OFF");

        const float pillH = 28.0f;
        const float nativeTextW = renderer::MeasureTextWidth(hud, 1.0f);
        const float hudScale = (std::min)(0.86f,
            (std::max)(1.0f, static_cast<float>(renderer::GetScreenWidth()) - 68.0f) /
            (std::max)(1.0f, nativeTextW));
        const float textW = renderer::MeasureTextWidth(hud, hudScale);
        const float pillW = textW + 40.0f;
        const uint32_t stateCol = aimApplied ? theme::AccentGreen()
                                : (g_cfg.aimbotEnabled ? theme::AccentAmber()
                                : (g_cfg.noclipEnabled ? theme::AccentGreen() : theme::AccentCyan()));

        renderer::DrawRoundedRectFilled(15.0f, 15.0f, pillW + 2.0f, pillH + 2.0f, 8.0f, renderer::PackColor(0, 0, 0, 95));
        renderer::DrawRoundedRectFilled(14.0f, 14.0f, pillW, pillH, 8.0f, renderer::PackColor(14, 18, 27, 224));
        renderer::DrawRoundedRectOutline(14.0f, 14.0f, pillW, pillH, 8.0f, 1.0f,
                                         g_cfg.aimbotEnabled ? stateCol
                                         : (g_cfg.noclipEnabled ? renderer::PackColor(52, 211, 153, 210) : renderer::PackColor(56, 189, 248, 175)));

        renderer::DrawCircleFilled(28.0f, 14.0f + pillH * 0.5f, 4.5f, stateCol, 14);
        renderer::DrawTextShadowed(40.0f, 14.0f + (pillH - renderer::GetTextHeight(hudScale)) * 0.5f,
                                   theme::TextHi(), hud, hudScale);
    }

    if (!g_cfg.menuOpen) return;

    ResetZones();

    static constexpr float kTabHeights[5] = { 434.0f, 440.0f, 430.0f, 380.0f, 318.0f };
    const float contentH = kTabHeights[(g_activeTab >= 0 && g_activeTab < 5) ? g_activeTab : 0];
    const float totalH = kHeaderH + 8.0f + kTabBarH + 10.0f + contentH + kFooterH;
    g_winTotalH = totalH;
    g_winX = std::clamp(g_winX, 0.0f,
        (std::max)(0.0f, static_cast<float>(renderer::GetScreenWidth()) - kWinW));
    g_winY = std::clamp(g_winY, 0.0f,
        (std::max)(0.0f, static_cast<float>(renderer::GetScreenHeight()) - totalH));

    // Drop shadow & Main dark-glass panel
    renderer::DrawRoundedRectFilled(g_winX - 4.0f, g_winY - 2.0f, kWinW + 10.0f, totalH + 10.0f, 13.0f, renderer::PackColor(0, 0, 0, 55));
    renderer::DrawRoundedRectFilled(g_winX - 1.0f, g_winY + 1.0f, kWinW + 4.0f, totalH + 4.0f, 11.0f, renderer::PackColor(0, 0, 0, 90));
    renderer::DrawRoundedRectFilled(g_winX, g_winY, kWinW, totalH, 10.0f, theme::WinBg());
    renderer::DrawRoundedRectOutline(g_winX, g_winY, kWinW, totalH, 10.0f, 1.25f, renderer::PackColor(64, 84, 118, 195));

    // Title Header
    renderer::DrawRoundedRectFilled(g_winX + 1.0f, g_winY + 1.0f, kWinW - 2.0f, kHeaderH, 9.0f, renderer::PackColor(20, 26, 38, 248));
    renderer::DrawRectGradientH(g_winX + 2.0f, g_winY + kHeaderH - 2.0f, kWinW - 4.0f, 2.0f, theme::AccentTeal(), theme::AccentCyan());

    renderer::DrawCircleFilled(g_winX + kPad + 5.0f, g_winY + kHeaderH * 0.5f, 4.5f, theme::AccentTeal(), 14);
    renderer::DrawTextShadowed(g_winX + kPad + 16.0f, g_winY + (kHeaderH - renderer::GetTextHeight(1.04f)) * 0.5f - 1.0f,
                               theme::TextHi(), "ROB RUN", 1.04f);
    float brandW = renderer::MeasureTextWidth("ROB RUN", 1.04f);
    char version[32]{};
    std::snprintf(version, sizeof(version), "INTERNAL  v%s", kRuntimeVersion);
    renderer::DrawText(g_winX + kPad + 24.0f + brandW, g_winY + (kHeaderH - renderer::GetTextHeight(0.84f)) * 0.5f,
                               theme::TextMuted(), version, 0.84f);

    char aimHeader[40]{};
    std::snprintf(aimHeader, sizeof(aimHeader), "AIM %s", CompactAimState(aimState));
    const char* hdrPill = g_cfg.aimbotEnabled ? aimHeader : (g_cfg.noclipEnabled ? "NOCLIP ON" : "READY");
    bool pillActive = g_cfg.aimbotEnabled || g_cfg.noclipEnabled;
    float hpW = renderer::MeasureTextWidth(hdrPill, 0.78f) + 18.0f;
    float hpX = g_winX + kWinW - hpW - kPad;
    float hpY = g_winY + (kHeaderH - 22.0f) * 0.5f - 1.0f;
    renderer::DrawRoundedRectFilled(hpX, hpY, hpW, 22.0f, 11.0f,
                                    pillActive ? renderer::PackColor(18, 92, 72, 235) : renderer::PackColor(30, 38, 54, 235));
    renderer::DrawRoundedRectOutline(hpX, hpY, hpW, 22.0f, 11.0f, 1.0f,
                                     g_cfg.aimbotEnabled && !aimApplied ? theme::AccentAmber() : (pillActive ? theme::AccentGreen() : theme::CardBorder()));
    renderer::DrawText(hpX + (hpW - renderer::MeasureTextWidth(hdrPill, 0.78f)) * 0.5f,
                       hpY + (22.0f - renderer::GetTextHeight(0.78f)) * 0.5f,
                       g_cfg.aimbotEnabled && !aimApplied ? theme::AccentAmber() : (pillActive ? theme::AccentGreen() : theme::TextMid()), hdrPill, 0.78f);

    // 5-Tab Segmented Bar
    const float ty = g_winY + kHeaderH + 8.0f;
    const float innerW = kWinW - kPad * 2.0f;
    const float cx = g_winX + kPad;
    renderer::DrawRoundedRectFilled(cx, ty, innerW, kTabBarH, 7.0f, renderer::PackColor(20, 25, 36, 235));
    renderer::DrawRoundedRectOutline(cx, ty, innerW, kTabBarH, 7.0f, 1.0f, theme::CardBorder());

    const char* tabLabels[5] = { "Combat", "Visuals", "Movement", "Guard", "Telemetry" };
    const int tabIds[5] = { Z_TAB_COMBAT, Z_TAB_VISUALS, Z_TAB_MOVEMENT, Z_TAB_GUARD, Z_TAB_INFO };
    float tabW = (innerW - 8.0f) / 5.0f;
    for (int t = 0; t < 5; ++t) {
        float bx = cx + 4.0f + tabW * static_cast<float>(t);
        float by = ty + 3.0f;
        float bh = kTabBarH - 6.0f;
        bool active = (g_activeTab == t);
        bool hovered = PointIn(g_hoverX, g_hoverY, bx, by, tabW, bh);

        if (active) {
            renderer::DrawRoundedRectFilled(bx, by, tabW, bh, 5.0f, renderer::PackColor(28, 72, 112, 250));
            renderer::DrawRectGradientH(bx + 4.0f, by + bh - 2.0f, tabW - 8.0f, 2.0f, theme::AccentTeal(), theme::AccentCyan());
        } else if (hovered) {
            renderer::DrawRoundedRectFilled(bx, by, tabW, bh, 5.0f, renderer::PackColor(30, 38, 54, 220));
        }
        float ltw = renderer::MeasureTextWidth(tabLabels[t], 0.84f);
        renderer::DrawTextShadowed(bx + (tabW - ltw) * 0.5f,
                                   by + (bh - renderer::GetTextHeight(0.84f)) * 0.5f,
                                   active ? theme::TextHi() : (hovered ? theme::TextMid() : theme::TextMuted()),
                                   tabLabels[t], 0.84f);
        AddZone(bx, by, tabW, bh, tabIds[t]);
    }

    float cy = ty + kTabBarH + 10.0f;

    if (g_activeTab == 0) {
        DrawSectionTitle(cx, cy, "AIMBOT & WEAPON ASSISTANCE");
        cy += 17.0f;
        const float card1H = kRowH * 8.0f + 8.0f;
        renderer::DrawRoundedRectFilled(cx, cy, innerW, card1H, 8.0f, theme::CardBg());
        renderer::DrawRoundedRectOutline(cx, cy, innerW, card1H, 8.0f, 1.0f, theme::CardBorder());
        float ry = cy + 4.0f;
        DrawToggleRow(cx + 4.0f, ry, innerW - 8.0f, "Enable Camera Aimbot", g_cfg.aimbotEnabled, Z_TOGGLE_AIMBOT); ry += kRowH;
        DrawToggleRow(cx + 4.0f, ry, innerW - 8.0f, "Require Held Aim Key", g_cfg.aimRequireKey, Z_TOGGLE_AIM_KEY_REQ); ry += kRowH;
        DrawToggleRow(cx + 4.0f, ry, innerW - 8.0f, "Skip Party / Clan Allies", g_cfg.aimTeamCheck, Z_TOGGLE_AIM_TEAM); ry += kRowH;
        DrawToggleRow(cx + 4.0f, ry, innerW - 8.0f, "Ignore Knocked / Dead Targets", g_cfg.aimIgnoreDead, Z_TOGGLE_AIM_DEAD); ry += kRowH;
        DrawToggleRow(cx + 4.0f, ry, innerW - 8.0f, "Draw Aimbot FOV Circle", g_cfg.aimShowFov, Z_TOGGLE_AIM_FOV_CIRCLE); ry += kRowH;
        DrawToggleRow(cx + 4.0f, ry, innerW - 8.0f, "No Recoil (Sprite & Camera)", g_cfg.noRecoil, Z_TOGGLE_NO_RECOIL); ry += kRowH;
        DrawToggleRow(cx + 4.0f, ry, innerW - 8.0f, "No Spread (Zero Weapon Bloom)", g_cfg.noSpread, Z_TOGGLE_NO_SPREAD); ry += kRowH;
        DrawToggleRow(cx + 4.0f, ry, innerW - 8.0f, "Override Camera FOV", g_cfg.customFovEnabled, Z_TOGGLE_CUSTOM_FOV);
        cy += card1H + 10.0f;

        float bw = (innerW - 10.0f) * 0.5f;
        char keyLbl[48]{}, boneLbl[48]{};
        std::snprintf(keyLbl, sizeof(keyLbl), "Aim Key: %s", GetAimKeyName(g_cfg.aimKey));
        std::snprintf(boneLbl, sizeof(boneLbl), "Target Bone: %s", GetAimBoneName(g_cfg.aimBone));
        DrawModernButton(cx, cy, bw, 28.0f, keyLbl,
                         renderer::PackColor(34, 72, 118, 250), renderer::PackColor(24, 52, 88, 250),
                         renderer::PackColor(66, 128, 198, 210), Z_BTN_CYCLE_AIM_KEY);
        DrawModernButton(cx + bw + 10.0f, cy, bw, 28.0f, boneLbl,
                         renderer::PackColor(34, 72, 118, 250), renderer::PackColor(24, 52, 88, 250),
                         renderer::PackColor(66, 128, 198, 210), Z_BTN_CYCLE_AIM_BONE);
        cy += 38.0f;

        DrawSectionTitle(cx, cy, "AIMBOT & CAMERA TUNING");
        cy += 17.0f;
        const float card2H = 122.0f;
        renderer::DrawRoundedRectFilled(cx, cy, innerW, card2H, 8.0f, theme::CardBg());
        renderer::DrawRoundedRectOutline(cx, cy, innerW, card2H, 8.0f, 1.0f, theme::CardBorder());
        float sy = cy + 6.0f;
        DrawSliderRow(cx + 4.0f, sy, innerW - 8.0f, "FOV Radius", g_cfg.aimFovPx, 30.0f, 450.0f, " px", 3, Z_SLIDER_AIM_FOV); sy += 38.0f;
        DrawSliderRow(cx + 4.0f, sy, innerW - 8.0f, "Smoothing (1 = Instant)", g_cfg.aimSmooth, 1.0f, 20.0f, "x", 4, Z_SLIDER_AIM_SMOOTH); sy += 38.0f;
        DrawSliderRow(cx + 4.0f, sy, innerW - 8.0f, "Camera FOV", g_cfg.customFov, 60.0f, 120.0f, " deg", 5, Z_SLIDER_CAM_FOV);
    } else if (g_activeTab == 1) {
        DrawSectionTitle(cx, cy, "PLAYER & NPC ESP");
        const char* legendLabels[] = { "Party / Clan", "Police", "Criminals" };
        const uint32_t legendColors[] = { theme::AccentGreen(), renderer::PackColor(70, 140, 255), theme::AccentRed() };
        float legendWidth = 20.0f;
        for (const char* label : legendLabels) legendWidth += renderer::MeasureTextWidth(label, 0.76f);
        float legendX = cx + innerW - legendWidth;
        for (int i = 0; i < 3; ++i) {
            renderer::DrawTextShadowed(legendX, cy, legendColors[i], legendLabels[i], 0.76f);
            legendX += renderer::MeasureTextWidth(legendLabels[i], 0.76f) + 10.0f;
        }
        cy += 17.0f;
        const float card1H = kRowH * 10.0f + 8.0f;
        renderer::DrawRoundedRectFilled(cx, cy, innerW, card1H, 8.0f, theme::CardBg());
        renderer::DrawRoundedRectOutline(cx, cy, innerW, card1H, 8.0f, 1.0f, theme::CardBorder());
        float ry = cy + 4.0f;
        DrawToggleRow(cx + 4.0f, ry, innerW - 8.0f, "Enable 2D Overlay ESP", g_cfg.espEnabled, Z_TOGGLE_ESP); ry += kRowH;
        DrawToggleRow(cx + 4.0f, ry, innerW - 8.0f, "Skeleton", g_cfg.espSkeleton, Z_TOGGLE_ESP_SKELETON); ry += kRowH;
        DrawToggleRow(cx + 4.0f, ry, innerW - 8.0f, "Bounding Boxes", g_cfg.espBoxes, Z_TOGGLE_ESP_BOX); ry += kRowH;
        DrawToggleRow(cx + 4.0f, ry, innerW - 8.0f, "Corner Style Boxes", g_cfg.espCornerBox, Z_TOGGLE_ESP_CORNER); ry += kRowH;
        DrawToggleRow(cx + 4.0f, ry, innerW - 8.0f, "Vertical Health Bar", g_cfg.espHealthBar, Z_TOGGLE_ESP_HEALTH); ry += kRowH;
        DrawToggleRow(cx + 4.0f, ry, innerW - 8.0f, "Role Badges (Ally / Police / Criminal)", g_cfg.espRoleTag, Z_TOGGLE_ESP_ROLE); ry += kRowH;
        DrawToggleRow(cx + 4.0f, ry, innerW - 8.0f, "Distance Meters", g_cfg.espDistance, Z_TOGGLE_ESP_DIST); ry += kRowH;
        DrawToggleRow(cx + 4.0f, ry, innerW - 8.0f, "Head Position Dot", g_cfg.espHeadDot, Z_TOGGLE_ESP_HEAD); ry += kRowH;
        DrawToggleRow(cx + 4.0f, ry, innerW - 8.0f, "Bottom Snaplines", g_cfg.espSnaplines, Z_TOGGLE_ESP_SNAP); ry += kRowH;
        DrawToggleRow(cx + 4.0f, ry, innerW - 8.0f, "Smooth ESP Motion", g_cfg.espSmooth, Z_TOGGLE_ESP_SMOOTH);
        cy += card1H + 10.0f;

        DrawSectionTitle(cx, cy, "FILTER & RETICLE");
        cy += 17.0f;
        const float card2H = kRowH * 2.0f + 8.0f;
        renderer::DrawRoundedRectFilled(cx, cy, innerW, card2H, 8.0f, theme::CardBg());
        renderer::DrawRoundedRectOutline(cx, cy, innerW, card2H, 8.0f, 1.0f, theme::CardBorder());
        float ry2 = cy + 4.0f;
        DrawToggleRow(cx + 4.0f, ry2, innerW - 8.0f, "Hide Party / Clan Allies", g_cfg.espHideTeammates, Z_TOGGLE_ESP_HIDE_ALLY); ry2 += kRowH;
        DrawToggleRow(cx + 4.0f, ry2, innerW - 8.0f, "Tactical Center Crosshair", g_cfg.drawCrosshair, Z_TOGGLE_CROSSHAIR);
        cy += card2H + 10.0f;

        const float card3H = 48.0f;
        renderer::DrawRoundedRectFilled(cx, cy, innerW, card3H, 8.0f, theme::CardBg());
        renderer::DrawRoundedRectOutline(cx, cy, innerW, card3H, 8.0f, 1.0f, theme::CardBorder());
        DrawSliderRow(cx + 4.0f, cy + 5.0f, innerW - 8.0f, "ESP Max Distance", g_cfg.espMaxDistance, 30.0f, 400.0f, " m", 6, Z_SLIDER_ESP_DIST);
    } else if (g_activeTab == 2) {
        DrawSectionTitle(cx, cy, "COLLISION & FLIGHT");
        cy += 17.0f;
        const float card1H = kRowH * 8.0f + 8.0f;
        renderer::DrawRoundedRectFilled(cx, cy, innerW, card1H, 8.0f, theme::CardBg());
        renderer::DrawRoundedRectOutline(cx, cy, innerW, card1H, 8.0f, 1.0f, theme::CardBorder());
        float ry = cy + 4.0f;
        DrawToggleRow(cx + 4.0f, ry, innerW - 8.0f, "Enable Noclip [V]", g_cfg.noclipEnabled, Z_TOGGLE_NOCLIP); ry += kRowH;
        DrawToggleRow(cx + 4.0f, ry, innerW - 8.0f, "Pass Through Walls (BroadPhase)", g_cfg.noclipThroughWalls, Z_TOGGLE_WALLS); ry += kRowH;
        DrawToggleRow(cx + 4.0f, ry, innerW - 8.0f, "Pass Through Locked Doors", g_cfg.noclipThroughDoors, Z_TOGGLE_DOORS); ry += kRowH;
        DrawToggleRow(cx + 4.0f, ry, innerW - 8.0f, "Disable Trigger Contacts", g_cfg.disableTriggerContacts, Z_TOGGLE_TRIGGERS); ry += kRowH;
        DrawToggleRow(cx + 4.0f, ry, innerW - 8.0f, "Free-Fly Movement (WASD / Space / Ctrl)", g_cfg.noclipFlyMode, Z_TOGGLE_FLY); ry += kRowH;
        DrawToggleRow(cx + 4.0f, ry, innerW - 8.0f, "Suppress Server Position Rollback", g_cfg.suppressReconciliation, Z_TOGGLE_RECON); ry += kRowH;
        DrawToggleRow(cx + 4.0f, ry, innerW - 8.0f, "Suppress Prediction Offset Lerp", g_cfg.suppressPositionOffsetLerp, Z_TOGGLE_POSLERP); ry += kRowH;
        DrawToggleRow(cx + 4.0f, ry, innerW - 8.0f, "Zero Gravity While Noclip Active", g_cfg.zeroGravityInNoclip, Z_TOGGLE_ZEROGRAV);
        cy += card1H + 10.0f;

        DrawSectionTitle(cx, cy, "FLIGHT TUNING");
        cy += 17.0f;
        const float card2H = 84.0f;
        renderer::DrawRoundedRectFilled(cx, cy, innerW, card2H, 8.0f, theme::CardBg());
        renderer::DrawRoundedRectOutline(cx, cy, innerW, card2H, 8.0f, 1.0f, theme::CardBorder());
        float sy = cy + 6.0f;
        DrawSliderRow(cx + 4.0f, sy, innerW - 8.0f, "Fly Speed", g_cfg.flySpeed, 2.0f, 60.0f, " m/s", 1, Z_SLIDER_SPEED); sy += 38.0f;
        DrawSliderRow(cx + 4.0f, sy, innerW - 8.0f, "Shift Boost Multiplier", g_cfg.fastMultiplier, 1.0f, 5.0f, "x", 2, Z_SLIDER_BOOST);
        cy += card2H + 10.0f;

        float bw = (innerW - 10.0f) * 0.5f;
        DrawModernButton(cx, cy, bw, 28.0f, "Save Anchor [F6]",
                         renderer::PackColor(34, 72, 118, 250), renderer::PackColor(24, 52, 88, 250),
                         renderer::PackColor(66, 128, 198, 210), Z_BTN_SAVE_ANCHOR);
        DrawModernButton(cx + bw + 10.0f, cy, bw, 28.0f, "Return Anchor [F7]",
                         renderer::PackColor(34, 72, 118, 250), renderer::PackColor(24, 52, 88, 250),
                         renderer::PackColor(66, 128, 198, 210), Z_BTN_TP_ANCHOR);
        cy += 34.0f;

        char doorLabel[64]{};
        std::snprintf(doorLabel, sizeof(doorLabel), "Local Safe Door Preview: %s", g_status.safeDoorUnlockedState ? "OPEN" : "LOCKED");
        DrawModernButton(cx, cy, innerW, 28.0f, doorLabel,
                         renderer::PackColor(102, 74, 34, 245), renderer::PackColor(78, 54, 24, 245),
                         renderer::PackColor(186, 134, 58, 210), Z_BTN_UNLOCK_SAFE);
    } else if (g_activeTab == 3) {
        DrawSectionTitle(cx, cy, "HOOKS & RUNTIME GUARD");
        cy += 17.0f;
        const float card1H = kRowH * 7.0f + 8.0f;
        renderer::DrawRoundedRectFilled(cx, cy, innerW, card1H, 8.0f, theme::CardBg());
        renderer::DrawRoundedRectOutline(cx, cy, innerW, card1H, 8.0f, 1.0f, theme::CardBorder());
        float ry = cy + 4.0f;
        DrawToggleRow(cx + 4.0f, ry, innerW - 8.0f, "Prefer VTable / Pointer Hooks", g_cfg.preferDataHooksOnly, Z_TOGGLE_DATA_ONLY); ry += kRowH;
        DrawToggleRow(cx + 4.0f, ry, innerW - 8.0f, "Allow Non-Virtual Fallbacks", g_cfg.allowInlineFallbacks, Z_TOGGLE_INLINE_FALLBACK); ry += kRowH;
        DrawToggleRow(cx + 4.0f, ry, innerW - 8.0f, "Guard EOS AntiCheat Init (E-0501)", g_cfg.guardEosAntiCheatStartup, Z_TOGGLE_GUARD_EOS_STARTUP); ry += kRowH;
        DrawToggleRow(cx + 4.0f, ry, innerW - 8.0f, "Guard EOS Integrity Callback", g_cfg.guardIntegrityCallbacks, Z_TOGGLE_GUARD_INTEGRITY); ry += kRowH;
        DrawToggleRow(cx + 4.0f, ry, innerW - 8.0f, "Guard SecurityViolation Handler", g_cfg.guardSecurityViolation, Z_TOGGLE_GUARD_SECVIOL); ry += kRowH;
        DrawToggleRow(cx + 4.0f, ry, innerW - 8.0f, "Sanitize PlayerInfoReporter", g_cfg.sanitizePlayerReport, Z_TOGGLE_SANITIZE_REPORT); ry += kRowH;
        DrawToggleRow(cx + 4.0f, ry, innerW - 8.0f, "Show Top-Left HUD Pill", g_cfg.showHudWatermark, Z_TOGGLE_WATERMARK);
        cy += card1H + 10.0f;

        DrawSectionTitle(cx, cy, "HOOK PIPELINE STATUS");
        cy += 17.0f;
        const float card2H = 92.0f;
        renderer::DrawRoundedRectFilled(cx, cy, innerW, card2H, 8.0f, theme::CardBg());
        renderer::DrawRoundedRectOutline(cx, cy, innerW, card2H, 8.0f, 1.0f, theme::CardBorder());
        float sy = cy + 4.0f;

        char st1[96]{}, st2[96]{}, st3[96]{}, st4[32]{};
        std::snprintf(st1, sizeof(st1), "DXGI: %s   Unity: %s   BroadPhase: %s",
                      g_status.dxgiHookActive ? "OK" : "NO",
                      g_status.unityUpdateHookActive ? "OK" : "NO",
                      g_status.broadPhaseHooksActive ? "OK" : "NO");
        std::snprintf(st2, sizeof(st2), "Recoil/Spread: %s   ESP Tracked: %d",
                      g_status.aimHooksActive ? "ACTIVE" : "IDLE",
                      g_status.espEntityCount);
        std::snprintf(st3, sizeof(st3), "Guard: %s   EOS Init: %s   Slot: %s",
                      g_status.eacGuardHooksActive ? "ACTIVE" : "IDLE",
                      g_status.eosStartupPatched ? "PATCHED" : "WAIT",
                      g_status.eosIatGuardActive ? "ARMED" : "WAIT");
        std::snprintf(st4, sizeof(st4), "%u events", g_status.integrityBlockedCount);

        DrawKeyValueLine(cx + 4.0f, sy, innerW - 8.0f, "Core Hooks", st1, theme::AccentCyan()); sy += 21.0f;
        DrawKeyValueLine(cx + 4.0f, sy, innerW - 8.0f, "Combat Layer", st2, theme::AccentGreen()); sy += 21.0f;
        DrawKeyValueLine(cx + 4.0f, sy, innerW - 8.0f, "Integrity Layer", st3, theme::AccentTeal()); sy += 21.0f;
        DrawKeyValueLine(cx + 4.0f, sy, innerW - 8.0f, "Shielded Callbacks", st4, theme::AccentGreen());
        cy += card2H + 12.0f;

        DrawModernButton(cx, cy, innerW, 30.0f, "Disable Internal Features [END]",
                         renderer::PackColor(142, 42, 54, 245), renderer::PackColor(106, 28, 38, 245),
                         renderer::PackColor(224, 78, 96, 210), Z_BTN_UNLOAD);
    } else {
        DrawSectionTitle(cx, cy, "PROCESS & IL2CPP TELEMETRY");
        cy += 17.0f;
        const float cardH = 240.0f;
        renderer::DrawRoundedRectFilled(cx, cy, innerW, cardH, 8.0f, theme::CardBg());
        renderer::DrawRoundedRectOutline(cx, cy, innerW, cardH, 8.0f, 1.0f, theme::CardBorder());
        float sy = cy + 4.0f;

        char vGa[48]{}, vUp[48]{}, vEos[48]{}, vEnt[48]{}, vBm[48]{}, vRot[48]{};
        char vLp[64]{}, vPb[48]{}, vPos[64]{}, vAnc[64]{}, vTicks[64]{};
        std::snprintf(vGa, sizeof(vGa), "0x%llX", static_cast<unsigned long long>(g_status.gameAssemblyBase));
        std::snprintf(vUp, sizeof(vUp), "0x%llX", static_cast<unsigned long long>(g_status.unityPlayerBase));
        std::snprintf(vEos, sizeof(vEos), "0x%llX", static_cast<unsigned long long>(g_status.eosSdkBase));
        std::snprintf(vEnt, sizeof(vEnt), "0x%p", g_status.unityEntry);
        std::snprintf(vBm, sizeof(vBm), "0x%p", g_status.battleModel);
        std::snprintf(vRot, sizeof(vRot), "0x%p", g_status.playerRotationInput);
        std::snprintf(vLp, sizeof(vLp), "%s (Id=%d)", g_status.hasLocalPlayer ? "FOUND" : "SEARCHING", g_status.playerEntityId);
        std::snprintf(vPb, sizeof(vPb), "Val=%d  Type=%u", g_status.playerBodyValue, g_status.playerBodyType);
        std::snprintf(vPos, sizeof(vPos), "%.2f, %.2f, %.2f", g_status.playerPos.x, g_status.playerPos.y, g_status.playerPos.z);
        std::snprintf(vAnc, sizeof(vAnc), "%s (%.1f, %.1f, %.1f)", g_status.hasSavedAnchor ? "SAVED" : "NONE",
                      g_status.anchorPos.x, g_status.anchorPos.y, g_status.anchorPos.z);
        std::snprintf(vTicks, sizeof(vTicks), "U%llu P%llu | E%u S%u %s",
                      static_cast<unsigned long long>(g_status.mainTickCount),
                      static_cast<unsigned long long>(g_status.presentCount),
                      g_status.espRenderedCount.load(), g_status.espSkeletonCount.load(),
                      g_status.espCameraSynchronized.load() ? "SYNC" : "UPDATE");

        DrawKeyValueLine(cx + 4.0f, sy, innerW - 8.0f, "GameAssembly.dll", vGa, theme::TextHi()); sy += 21.0f;
        DrawKeyValueLine(cx + 4.0f, sy, innerW - 8.0f, "UnityPlayer.dll", vUp, theme::TextHi()); sy += 21.0f;
        DrawKeyValueLine(cx + 4.0f, sy, innerW - 8.0f, "EOSSDK-Win64", vEos, theme::TextMid()); sy += 21.0f;
        DrawKeyValueLine(cx + 4.0f, sy, innerW - 8.0f, "UnityEntry", vEnt, theme::TextMid()); sy += 21.0f;
        DrawKeyValueLine(cx + 4.0f, sy, innerW - 8.0f, "BattleModel", vBm, theme::TextMid()); sy += 21.0f;
        DrawKeyValueLine(cx + 4.0f, sy, innerW - 8.0f, "RotInputModel", vRot, theme::TextMid()); sy += 21.0f;
        DrawKeyValueLine(cx + 4.0f, sy, innerW - 8.0f, "LocalPlayer", vLp,
                         g_status.hasLocalPlayer ? theme::AccentGreen() : theme::AccentAmber()); sy += 21.0f;
        DrawKeyValueLine(cx + 4.0f, sy, innerW - 8.0f, "PhysicsBody", vPb, theme::TextMid()); sy += 21.0f;
        DrawKeyValueLine(cx + 4.0f, sy, innerW - 8.0f, "Position XYZ", vPos, theme::AccentCyan()); sy += 21.0f;
        DrawKeyValueLine(cx + 4.0f, sy, innerW - 8.0f, "Saved Anchor", vAnc, theme::TextMid()); sy += 21.0f;
        DrawKeyValueLine(cx + 4.0f, sy, innerW - 8.0f, "Frames", vTicks, theme::TextMuted());
        cy += cardH + 14.0f;

        DrawModernButton(cx, cy, innerW, 30.0f, "Disable Internal Features [END]",
                         renderer::PackColor(142, 42, 54, 245), renderer::PackColor(106, 28, 38, 245),
                         renderer::PackColor(224, 78, 96, 210), Z_BTN_UNLOAD);
    }

    // Bottom status bar
    const float fy = g_winY + totalH - kFooterH;
    renderer::DrawRectFilled(g_winX + 1.0f, fy, kWinW - 2.0f, 1.0f, theme::CardBorder());
    const uint32_t dotCol = g_status.hasLocalPlayer ? theme::AccentGreen() : theme::AccentAmber();
    renderer::DrawCircleFilled(g_winX + kPad + 4.0f, fy + kFooterH * 0.5f, 3.5f, dotCol, 12);

    char footL[96]{};
    if (g_status.hasLocalPlayer) {
        std::snprintf(footL, sizeof(footL), "In-Match (Id %d)  |  ESP %d  |  XYZ %.1f, %.1f, %.1f",
                      g_status.playerEntityId, g_status.espEntityCount,
                      g_status.playerPos.x, g_status.playerPos.y, g_status.playerPos.z);
    } else {
        std::snprintf(footL, sizeof(footL), "Waiting for Battle / Local Player...");
    }
    const float footTh = renderer::GetTextHeight(0.80f);
    renderer::DrawText(g_winX + kPad + 14.0f, fy + (kFooterH - footTh) * 0.5f, theme::TextMuted(), footL, 0.80f);

    const char* footR = "[INS / F4] Hide";
    renderer::DrawText(g_winX + kWinW - kPad - renderer::MeasureTextWidth(footR, 0.80f),
                       fy + (kFooterH - footTh) * 0.5f, theme::TextMuted(), footR, 0.80f);
}

} // namespace rr::menu
