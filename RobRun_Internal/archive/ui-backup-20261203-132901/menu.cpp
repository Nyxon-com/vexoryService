#include "menu.h"
#include "appearance.h"
#include "aimbot.h"
#include "aim_control.h"
#include "config.h"
#include "noclip.h"
#include "renderer.h"
#include "settings.h"
#include "silent_aim.h"
#include "esp_visuals.h"
#include "il2cpp.h"
#include "tools.h"
#include "target_visibility.h"
#include <windowsx.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <string>

namespace rr::menu {
namespace {
constexpr float kWidth = 940, kHeight = 650, kSidebar = 166;
constexpr float kLeft = 192, kRight = 566, kCardWidth = 348;
std::recursive_mutex g_mutex;
float g_x = 0, g_y = 0, g_scale = 1, g_hoverX = -1, g_hoverY = -1;
bool g_positioned = false, g_dragWindow = false;
float g_dragOffsetX = 0, g_dragOffsetY = 0;
int g_page = 0, g_subpage = 0, g_profile = 0, g_focus = -1;
std::array<int, 7> g_pageSubpages{};
int* g_keyCapture = nullptr;
bool g_keyCaptureMouseRejected = false;
float* g_slider = nullptr;
float g_sliderX = 0, g_sliderWidth = 1, g_sliderMin = 0, g_sliderMax = 1;
enum class Kind { Navigation, Subpage, Toggle, Slider, Choice, Bind, Profile, Save, Load, Reset,
    SaveAnchor, ReturnAnchor, SafeDoor, Unload, EspStyle };
struct Bounds { float x, y, w, h; };
struct Zone { Bounds bounds{}; Kind kind{}; void* value = nullptr; int argument = 0; float low = 0, high = 1; };
std::array<Zone, 96> g_zones{};
size_t g_zoneCount = 0;

bool In(float x, float y, Bounds r) { return x >= r.x && y >= r.y && x <= r.x + r.w && y <= r.y + r.h; }
int Opacity(int alpha = 255) { return static_cast<int>(std::lround(alpha * std::clamp(g_cfg.uiOpacity, 0.4f, 1.0f))); }
uint32_t Color(int r, int g, int b, int a = 255) { return appearance::Rgb(r, g, b, a); }
uint32_t Surface() { return g_cfg.uiTheme == 2 ? Color(244, 245, 247, Opacity()) : g_cfg.uiTheme == 1 ? Color(27, 28, 31, Opacity()) : Color(19, 22, 27, Opacity()); }
uint32_t Side() { return g_cfg.uiTheme == 2 ? Color(232, 234, 238, Opacity()) : g_cfg.uiTheme == 1 ? Color(20, 21, 23, Opacity()) : Color(14, 17, 21, Opacity()); }
uint32_t CardColor() { return g_cfg.uiTheme == 2 ? Color(251, 252, 253, Opacity()) : g_cfg.uiTheme == 1 ? Color(34, 35, 38, Opacity()) : Color(26, 30, 36, Opacity()); }
uint32_t Border() { return g_cfg.uiTheme == 2 ? Color(191, 197, 207, 170) : Color(80, 88, 101, 85); }
uint32_t TextColor() { return g_cfg.uiTheme == 2 ? Color(35, 42, 54) : Color(224, 228, 235); }
uint32_t Muted() { return g_cfg.uiTheme == 2 ? Color(101, 112, 128) : Color(134, 144, 160); }
uint32_t Accent(int a = 255) { return appearance::InterfaceAccent(g_cfg.uiTheme == 2 ? Side() : CardColor(), a); }
uint32_t OnAccent(uint32_t fill, uint32_t background) { return appearance::InterfaceOnAccent(appearance::BlendOver(fill, background)); }
float Radius(float requested = 10) { return (std::min)(requested, g_cfg.uiCornerRadius); }
void Rect(float x, float y, float w, float h, uint32_t color, float radius = 0) {
    renderer::DrawRoundedRectFilled(g_x + x * g_scale, g_y + y * g_scale, w * g_scale, h * g_scale, Radius(radius) * g_scale, color);
}
void Outline(float x, float y, float w, float h, uint32_t color, float radius = 8) {
    renderer::DrawRoundedRectOutline(g_x + x * g_scale, g_y + y * g_scale, w * g_scale, h * g_scale, Radius(radius) * g_scale, g_scale, color);
}
void Text(float x, float y, const char* text, uint32_t color, float size = 0.90f) {
    renderer::DrawTextRegular(g_x + x * g_scale, g_y + y * g_scale, color, text, size * g_scale);
}
void StrongText(float x, float y, const char* text, uint32_t color, float size = 0.90f) {
    renderer::DrawText(g_x + x * g_scale, g_y + y * g_scale, color, text, size * g_scale);
}
void Line(float x1, float y1, float x2, float y2, uint32_t color, float thickness = 1) {
    renderer::DrawLine(g_x + x1 * g_scale, g_y + y1 * g_scale, g_x + x2 * g_scale, g_y + y2 * g_scale, thickness * g_scale, color);
}
void Dot(float x, float y, float r, uint32_t color) { renderer::DrawCircleFilled(g_x + x * g_scale, g_y + y * g_scale, r * g_scale, color, 16); }
void RightText(float right, float y, const char* text, uint32_t color, float size = 0.82f) {
    Text(right - renderer::MeasureTextWidthRegular(text, size), y, text, color, size);
}
void RightStrong(float right, float y, const char* text, uint32_t color, float size = 0.82f) {
    StrongText(right - renderer::MeasureTextWidth(text, size), y, text, color, size);
}
void Wrapped(float x, float y, float width, const char* text, uint32_t color, float size = 0.85f) {
    char line[128]{};
    size_t used = 0;
    for (const char* cursor = text; *cursor;) {
        const char* end = cursor;
        while (*end && *end != ' ' && *end != '\n') ++end;
        const size_t word = (std::min)(static_cast<size_t>(end - cursor), sizeof(line) - 2);
        char candidate[128]{};
        std::snprintf(candidate, sizeof(candidate), "%s%s%.*s", line, used ? " " : "", static_cast<int>(word), cursor);
        if (used && renderer::MeasureTextWidthRegular(candidate, size) > width) { Text(x, y, line, color, size); y += 22; used = 0; line[0] = 0; }
        if (used && sizeof(line) - used > 2) line[used++] = ' ';
        const size_t take = (std::min)(word, sizeof(line) - used - 1);
        std::memcpy(line + used, cursor, take); used += take; line[used] = 0;
        cursor = end;
        if (*cursor == '\n') { Text(x, y, line, color, size); y += 22; used = 0; line[0] = 0; ++cursor; }
        else if (*cursor == ' ') ++cursor;
    }
    if (used) Text(x, y, line, color, size);
}
void Add(Bounds bounds, Kind kind, void* value = nullptr, int argument = 0, float low = 0, float high = 1) {
    if (g_zoneCount < g_zones.size()) g_zones[g_zoneCount++] = {bounds, kind, value, argument, low, high};
}
bool Hover(Bounds r) { return In(g_hoverX, g_hoverY, r); }
void Card(float x, float y, float w, float h, const char* title, const char* detail = nullptr) {
    Rect(x, y, w, h, CardColor(), 6);
    Outline(x, y, w, h, Border(), 6);
    StrongText(x + 16, y + 12, title, TextColor(), 0.87f);
    if (detail) RightText(x + w - 16, y + 14, detail, Muted(), 0.68f);
    Line(x + 16, y + 37, x + w - 16, y + 37, Border());
}
void Toggle(float x, float y, float w, const char* label, bool& value) {
    const Bounds area{x, y, w, 34};
    if (Hover(area)) Rect(x + 3, y + 1, w - 6, 32, Accent(13), 3);
    Text(x + 8, y + 10, label, TextColor(), 0.81f);
    const uint32_t fill = value ? Accent(220) : Side();
    Rect(x + w - 38, y + 10, 28, 16, fill, 8);
    if (!value) Outline(x + w - 38, y + 10, 28, 16, Border(), 8);
    Dot(x + w - (value ? 18 : 30), y + 18, 4.5f, value ? OnAccent(fill, CardColor()) : Muted());
    Line(x + 8, y + 33, x + w - 8, y + 33, Border(), 0.5f);
    Add(area, Kind::Toggle, &value);
}
void Slider(float x, float y, float w, const char* label, float& value, float low, float high, const char* suffix, int precision = 1) {
    Text(x + 8, y + 2, label, Muted(), 0.79f);
    char number[48]{}; std::snprintf(number, sizeof(number), "%.*f%s", precision, value, suffix);
    const float numberWidth = (std::max)(44.0f, renderer::MeasureTextWidth(number, 0.74f) + 16);
    Rect(x + w - 8 - numberWidth, y - 4, numberWidth, 23, Side(), 4);
    RightStrong(x + w - 16, y + 2, number, TextColor(), 0.74f);
    const float bx = x + 8, bw = w - 16, by = y + 29;
    const float fraction = std::clamp((value - low) / (high - low), 0.0f, 1.0f);
    Rect(bx, by, bw, 3, Side(), 1); Rect(bx, by, bw * fraction, 3, Accent(210), 1);
    const bool active = g_slider == &value || Hover({bx, by - 10, bw, 24});
    Dot(bx + bw * fraction, by + 1.5f, active ? 4.8f : 4.0f, Accent());
    Add({bx, by - 10, bw, 24}, Kind::Slider, &value, 0, low, high);
}
Bounds ChoiceField(Bounds row) {
    const float width = (std::min)(176.0f, row.w * 0.56f);
    return {row.x + row.w - width - 8, row.y + 5, width, 30};
}
Bounds ChoiceArrow(Bounds row, int direction) {
    const auto field = ChoiceField(row);
    return {direction < 0 ? field.x : field.x + field.w - 26, field.y, 26, field.h};
}
void Choice(float x, float y, float w, const char* label, int& value, const char* const* options, int count) {
    const Bounds area{x, y, w, 40};
    const Bounds field = ChoiceField(area), previous = ChoiceArrow(area, -1), next = ChoiceArrow(area, 1);
    Text(x + 8, y + 13, label, Muted(), 0.78f);
    Rect(field.x, field.y, field.w, field.h, Side(), 4);
    Outline(field.x, field.y, field.w, field.h, Hover(field) ? Accent(120) : Border(), 4);
    if (Hover(previous)) Rect(previous.x + 2, previous.y + 2, previous.w - 4, previous.h - 4, Accent(24), 3);
    if (Hover(next)) Rect(next.x + 2, next.y + 2, next.w - 4, next.h - 4, Accent(24), 3);
    Text(previous.x + 9, previous.y + 8, "<", Hover(previous) ? Accent() : Muted(), 0.80f);
    Text(next.x + 9, next.y + 8, ">", Hover(next) ? Accent() : Muted(), 0.80f);
    const int selected = std::clamp(value, 0, count - 1);
    char ordinal[16]{}; std::snprintf(ordinal, sizeof(ordinal), "%d/%d", selected + 1, count);
    const float naturalWidth = renderer::MeasureTextWidth(options[selected], 0.75f) +
        renderer::MeasureTextWidthRegular(ordinal, 0.56f) + 7;
    const float fit = (std::min)(1.0f, (field.w - 64) / (std::max)(1.0f, naturalWidth));
    const float nameScale = 0.75f * fit, ordinalScale = 0.56f * fit;
    const float nameWidth = renderer::MeasureTextWidth(options[selected], nameScale);
    const float ordinalWidth = renderer::MeasureTextWidthRegular(ordinal, ordinalScale);
    const float valueX = field.x + (field.w - nameWidth - ordinalWidth - 7 * fit) * 0.5f;
    StrongText(valueX, field.y + (field.h - renderer::GetTextHeight(nameScale)) * 0.5f, options[selected], TextColor(), nameScale);
    Text(valueX + nameWidth + 7 * fit, field.y + (field.h - renderer::GetTextHeight(ordinalScale)) * 0.5f, ordinal, Muted(), ordinalScale);
    Line(x + 8, y + 39, x + w - 8, y + 39, Border(), 0.5f);
    Add(area, Kind::Choice, &value, count);
}
std::string KeyName(int key) {
    switch (key) {
        case VK_LBUTTON: return "MOUSE 1"; case VK_RBUTTON: return "MOUSE 2"; case VK_MBUTTON: return "MOUSE 3";
        case VK_XBUTTON1: return "MOUSE 4"; case VK_XBUTTON2: return "MOUSE 5";
        case VK_LMENU: case VK_MENU: return "ALT"; case VK_SHIFT: return "SHIFT"; case VK_CONTROL: return "CTRL";
        case VK_INSERT: return "INSERT"; case VK_END: return "END"; default: break;
    }
    char label[64]{};
    const UINT scan = MapVirtualKeyW(static_cast<UINT>(key), MAPVK_VK_TO_VSC);
    if (!GetKeyNameTextA(static_cast<LONG>(scan << 16), label, static_cast<int>(sizeof(label))))
        std::snprintf(label, sizeof(label), "KEY %d", key);
    return label;
}
bool KeyboardOnlyBinding(const int* value) {
    return value == &g_cfg.toggleMenuKey || value == &g_cfg.unloadKey;
}
void Bind(float x, float y, float w, const char* label, int& value) {
    const Bounds area{x, y, w, 42};
    const auto name = g_keyCapture == &value ? std::string(KeyboardOnlyBinding(&value)
        ? (g_keyCaptureMouseRejected ? "Keyboard only - press a key..." : "Press a keyboard key...")
        : "Press a key or mouse button...") : KeyName(value);
    if (g_keyCapture == &value) {
        Rect(x + 8, y + 5, w - 16, 30, Accent(25), 3);
        Outline(x + 8, y + 5, w - 16, 30, Accent(140), 3);
        Text(x + 18, y + 14, name.c_str(), Accent(), 0.74f);
    } else {
        Text(x + 8, y + 14, label, Muted(), 0.78f);
        const float keyWidth = (std::max)(76.0f, renderer::MeasureTextWidth(name.c_str(), 0.73f) + 20.0f);
        Rect(x + w - 8 - keyWidth, y + 7, keyWidth, 28, Side(), 3);
        Outline(x + w - 8 - keyWidth, y + 7, keyWidth, 28, Hover(area) ? Accent(150) : Border(), 3);
        RightStrong(x + w - 18, y + 15, name.c_str(), TextColor(), 0.73f);
    }
    Line(x + 8, y + 41, x + w - 8, y + 41, Border(), 0.5f);
    Add(area, Kind::Bind, &value);
}
void Button(float x, float y, float w, const char* label, Kind kind, bool primary = false, int argument = 0) {
    const Bounds area{x, y, w, 36};
    const uint32_t fill = primary ? Accent(Hover(area) ? 245 : 210) : Hover(area) ? Accent(24) : Side();
    Rect(x, y, w, 36, fill, 4);
    Outline(x, y, w, 36, primary ? Accent(170) : Hover(area) ? Accent(110) : Border(), 4);
    StrongText(x + (w - renderer::MeasureTextWidth(label, 0.80f)) / 2, y + 11, label, primary ? OnAccent(fill, CardColor()) : TextColor(), 0.80f);
    Add(area, kind, nullptr, argument);
}
void Row(float x, float y, float w, const char* label, const char* value, uint32_t color = 0) {
    Text(x + 8, y, label, Muted(), 0.79f); RightStrong(x + w - 8, y, value, color ? color : TextColor(), 0.78f);
}
void Tabs(const char* const* labels, int count) {
    const float width = (kWidth - kLeft - 26) / static_cast<float>(count);
    Rect(kLeft, 122, kWidth - kLeft - 26, 34, Side(), 5);
    for (int i = 0; i < count; ++i) {
        const float x = kLeft + width * static_cast<float>(i);
        const bool active = g_subpage == i;
        if (active || Hover({x, 124, width, 30})) Rect(x + 3, 125, width - 6, 28, active ? CardColor() : Accent(10), 4);
        if (active) Outline(x + 3, 125, width - 6, 28, Border(), 4);
        const float labelWidth = active ? renderer::MeasureTextWidth(labels[i], 0.78f) : renderer::MeasureTextWidthRegular(labels[i], 0.78f);
        if (active) StrongText(x + (width - labelWidth) * 0.5f, 133, labels[i], TextColor(), 0.78f);
        else Text(x + (width - labelWidth) * 0.5f, 133, labels[i], Muted(), 0.78f);
        Add({x, 124, width - 8, 32}, Kind::Subpage, nullptr, i);
    }
}
void Banner(const char* title, const char* description, uint32_t color = 0) {
    Rect(kLeft, 566, kWidth - kLeft - 26, 43, Side(), 4);
    Dot(kLeft + 14, 580, 2.5f, color ? color : Accent());
    StrongText(kLeft + 26, 573, title, color ? color : TextColor(), 0.74f);
    Text(kLeft + 14, 593, description, Muted(), 0.68f);
}
aim_control::State AimState() {
    using S = aim_control::State;
    if (!g_cfg.aimbotEnabled) return S::Disabled;
    if (!g_status.hasLocalPlayer) return S::WaitingPlayer;
    if (!g_status.battleEntities) return S::EntitiesUnavailable;
    if (!g_status.mainCamera) return S::WaitingCamera;
    if (g_cfg.menuOpen) return S::MenuOpen;
    if (g_cfg.aimRequireKey && !(GetAsyncKeyState(g_cfg.aimKey) & 0x8000)) return S::KeyUp;
    return aim_control::GetDiagnostics().state;
}
void AimPage() {
    const char* tabs[] = {"Camera tracking", "Silent aim", "Weapon controls"}; Tabs(tabs, 3);
    const char* bones[] = {"Head", "Chest", "Pelvis"};
    if (g_subpage == 0) {
        Card(kLeft, 164, kCardWidth, 354, "Tracking", "Camera"); Card(kRight, 164, kCardWidth, 384, "Acquisition and response");
        Toggle(kLeft + 12, 211, 328, "Enable camera tracking", g_cfg.aimbotEnabled);
        Toggle(kLeft + 12, 250, 328, "Require activation key", g_cfg.aimRequireKey);
        Toggle(kLeft + 12, 289, 328, "Skip party and clan allies", g_cfg.aimTeamCheck);
        Toggle(kLeft + 12, 328, 328, "Ignore knocked / dead", g_cfg.aimIgnoreDead);
        Choice(kLeft + 12, 379, 328, "Target bone", g_cfg.aimBone, bones, 3);
        Bind(kLeft + 12, 462, 328, "Activation key", g_cfg.aimKey);
        Slider(kRight + 12, 216, 328, "Acquisition radius", g_cfg.aimFovPx, 30, 450, " px", 0);
        Slider(kRight + 12, 282, 328, "Smoothing  /  1 = instant", g_cfg.aimSmooth, 1, 20, "", 1);
        Slider(kRight + 12, 348, 328, "Maximum target distance", g_cfg.aimMaxDistance, 10, 500, " m", 0);
        Toggle(kRight + 12, 408, 328, "Ignore targets behind walls", g_cfg.aimIgnoreBehindWalls);
        Toggle(kRight + 12, 447, 328, "Show acquisition circle", g_cfg.aimShowFov);
        Wrapped(kRight + 20, 493, 306, "With a supported shot query: walls / intact glass block; broken glass / bushes pass.", Muted(), 0.70f);
        Wrapped(kLeft + 20, 532, 306, "Close this menu to use the activation key.", Muted(), 0.72f);
        const auto scan = aimbot::GetAcquisitionDiagnostics();
        char detail[160]{};
        std::snprintf(detail, sizeof(detail), "Scan %u  |  too far %u  |  allies %u  |  dead %u  |  outside circle %u  |  no point %u",
            scan.candidates, scan.outsideRange, scan.teammate, scan.dead, scan.outsideFov, scan.noAimPoint);
        Banner(aim_control::StateName(AimState()), !g_status.hasLocalPlayer ?
            g_status.playerBindingStatus.load(std::memory_order_acquire) : detail);
    } else if (g_subpage == 1) {
        Card(kLeft, 164, kCardWidth, 354, "Shot targeting"); Card(kRight, 164, kCardWidth, 318, "Acquisition");
        Toggle(kLeft + 12, 211, 328, "Enable silent aim", g_cfg.silentAimEnabled);
        Toggle(kLeft + 12, 250, 328, "Skip party and clan allies", g_cfg.silentAimTeamCheck);
        Toggle(kLeft + 12, 289, 328, "Ignore knocked / dead", g_cfg.silentAimIgnoreDead);
        Toggle(kLeft + 12, 328, 328, "Ignore targets behind walls", g_cfg.silentAimIgnoreBehindWalls);
        Choice(kLeft + 12, 390, 328, "Shot target bone", g_cfg.silentAimBone, bones, 3);
        Wrapped(kLeft + 20, 455, 305, "With a supported shot query: walls / intact glass block; broken glass / bushes pass.", Muted(), 0.70f);
        Toggle(kRight + 12, 211, 328, "Restrict to screen radius", g_cfg.silentAimUseFov);
        Slider(kRight + 12, 270, 328, "Screen radius", g_cfg.silentAimFovPx, 30, 800, " px", 0);
        Slider(kRight + 12, 348, 328, "Maximum target distance", g_cfg.silentAimMaxDistance, 30, 500, " m", 0);
        Toggle(kRight + 12, 430, 328, "Show selection circle", g_cfg.silentAimShowFov);
        const auto diagnostic = silent_aim::GetDiagnostics();
        Banner(silent_aim::StateName(diagnostic.state), g_cfg.silentAimIgnoreBehindWalls ?
            target_visibility::StateName(target_visibility::GetDiagnostics().result) : "Obstacle filter disabled; server shot validation still applies.", diagnostic.hooked ? Accent() : Color(246, 181, 90));
    } else {
        Card(kLeft, 164, kCardWidth, 142, "Weapon"); Card(kRight, 164, kCardWidth, 186, "Camera");
        Toggle(kLeft + 12, 211, 328, "Suppress recoil", g_cfg.noRecoil);
        Toggle(kLeft + 12, 254, 328, "Suppress weapon spread", g_cfg.noSpread);
        Wrapped(kLeft + 20, 326, 306, "Recoil and spread settings apply independently of the selected targeting mode.", Muted(), 0.78f);
        Toggle(kRight + 12, 211, 328, "Override field of view", g_cfg.customFovEnabled);
        Slider(kRight + 12, 285, 328, "Camera field of view", g_cfg.customFov, 60, 120, " deg", 0);
        Wrapped(kRight + 20, 388, 305, "Disable the override to restore the active camera's original field of view.", Muted(), 0.78f);
        Banner("Weapon controls", "These settings are saved with your selected profile.");
    }
}
void EspPage() {
    Card(kLeft, 122, kCardWidth, 394, "Character", "Geometry"); Card(kRight, 122, kCardWidth, 430, "Information");
    const float lx = kLeft + 12, rx = kRight + 12;
    Toggle(lx, 170, 328, "Enable ESP", g_cfg.espEnabled);
    Toggle(lx, 207, 328, "Skeleton", g_cfg.espSkeleton);
    Toggle(lx, 244, 328, "Bounding boxes", g_cfg.espBoxes);
    Toggle(lx, 281, 328, "Corner box style", g_cfg.espCornerBox);
    Toggle(lx, 318, 328, "Health bar", g_cfg.espHealthBar);
    Toggle(lx, 355, 328, "Head position dot", g_cfg.espHeadDot);
    Toggle(lx, 392, 328, "Role badge", g_cfg.espRoleTag);
    Toggle(lx, 429, 328, "Distance label", g_cfg.espDistance);
    Toggle(lx, 466, 328, "Motion prediction", g_cfg.espSmooth);
    Toggle(rx, 170, 328, "Equipped weapon icon", g_cfg.espWeaponIcon);
    Toggle(rx, 207, 328, "Equipped weapon name", g_cfg.espWeaponName);
    Toggle(rx, 244, 328, "Bottom snaplines", g_cfg.espSnaplines);
    Toggle(rx, 281, 328, "Hide party and clan allies", g_cfg.espHideTeammates);
    Toggle(rx, 318, 328, "Center crosshair", g_cfg.drawCrosshair);
    Slider(rx, 389, 328, "Maximum ESP distance", g_cfg.espMaxDistance, 30, kEspDistanceLimitM, " m", 0);
    Button(rx + 8, 466, 312, "Customize overlay", Kind::EspStyle);
    Text(rx + 8, 518, "Live preview, colors, and rendering controls", Muted(), 0.71f);
    char title[96]{}; std::snprintf(title, sizeof(title), "%d tracked  /  %u rendered  /  %u skeletons", g_status.espEntityCount,
        g_status.espRenderedCount.load(), g_status.espSkeletonCount.load());
    Banner(title, !g_status.hasLocalPlayer ? g_status.playerBindingStatus.load(std::memory_order_acquire) :
        g_status.espCameraSynchronized.load() ? "Pose and projection captured together at the active camera render." :
        "Player resolved; waiting for an active camera capture.");
}
void MovementPage() {
    Card(kLeft, 122, kCardWidth, 354, "Movement"); Card(kRight, 122, kCardWidth, 430, "Speed and anchors");
    Toggle(kLeft + 12, 170, 328, "Enable noclip", g_cfg.noclipEnabled);
    Toggle(kLeft + 12, 207, 328, "Fly mode", g_cfg.noclipFlyMode);
    Toggle(kLeft + 12, 244, 328, "Pass through walls", g_cfg.noclipThroughWalls);
    Toggle(kLeft + 12, 281, 328, "Pass through doors", g_cfg.noclipThroughDoors);
    Toggle(kLeft + 12, 318, 328, "Disable trigger contacts", g_cfg.disableTriggerContacts);
    Toggle(kLeft + 12, 355, 328, "Zero gravity in noclip", g_cfg.zeroGravityInNoclip);
    Toggle(kLeft + 12, 392, 328, "Suppress reconciliation", g_cfg.suppressReconciliation);
    Toggle(kLeft + 12, 429, 328, "Suppress position interpolation", g_cfg.suppressPositionOffsetLerp);
    Slider(kRight + 12, 176, 328, "Travel speed", g_cfg.flySpeed, 2, 60, " m/s", 1);
    Slider(kRight + 12, 252, 328, "Sprint multiplier", g_cfg.fastMultiplier, 1, 5, "x", 1);
    Button(kRight + 20, 337, 312, "Save current anchor", Kind::SaveAnchor, true);
    Button(kRight + 20, 386, 312, "Return to saved anchor", Kind::ReturnAnchor);
    Button(kRight + 20, 435, 312, "Toggle local safe-door preview", Kind::SafeDoor);
    Row(kRight + 12, 508, 328, "Anchor", g_status.hasSavedAnchor ? "SAVED" : "NOT SET", g_status.hasSavedAnchor ? Accent() : Muted());
    Banner("Movement", "Shortcut bindings are available in System / Keybinds.");
}
void Preview() {
    const float x = kRight + 20, y = 368, w = 308, h = 174;
    Text(x, y - 24, "ESP render preview", Muted(), 0.72f);
    Rect(x, y, w, h, g_cfg.uiTheme == 2 ? Color(25, 30, 38) : Side(), 4);
    esp_visuals::DrawPreview(g_x + x * g_scale, g_y + y * g_scale, w * g_scale, h * g_scale, g_cfg);
}
void AppearancePage() {
    const char* tabs[] = {"Interface", "ESP styling", "Rendering"}; Tabs(tabs, 3);
    Card(kLeft, 164, kCardWidth, 390, g_subpage == 0 ? "Color" : g_subpage == 1 ? "Role palette" : "Geometry");
    Card(kRight, 164, kCardWidth, 390, g_subpage == 0 ? "Layout" : g_subpage == 1 ? "Lines and labels" : "Equipment and labels");
    if (!g_subpage) {
        const char* themes[] = {"Midnight", "Graphite", "Light"};
        const char* accents[] = {"Teal", "Cyan", "Violet", "Amber", "Rose", "Custom HSV"};
        Choice(kLeft + 12, 213, 328, "Surface theme", g_cfg.uiTheme, themes, 3);
        Choice(kLeft + 12, 287, 328, "Accent color", g_cfg.uiAccentPreset, accents, 6);
        Slider(kLeft + 12, 365, 328, "Custom hue", g_cfg.uiAccentHue, 0, 360, " deg", 0);
        Slider(kLeft + 12, 426, 328, "Custom saturation", g_cfg.uiAccentSaturation, 0, 1, "", 2);
        Slider(kLeft + 12, 487, 328, "Custom brightness", g_cfg.uiAccentValue, 0, 1, "", 2);
        Slider(kRight + 12, 217, 328, "Panel opacity", g_cfg.uiOpacity, 0.4f, 1, "", 2);
        Slider(kRight + 12, 294, 328, "Interface scale", g_cfg.uiScale, 0.7f, 1.6f, "x", 2);
        Slider(kRight + 12, 371, 328, "Corner radius", g_cfg.uiCornerRadius, 0, 20, " px", 0);
        Toggle(kRight + 12, 448, 328, "Show compact status HUD", g_cfg.showHudWatermark);
        Text(kRight + 20, 509, "The panel fits within the current viewport.", Muted(), 0.78f);
    } else if (g_subpage == 1) {
        Toggle(kLeft + 12, 210, 328, "Use custom role colors", g_cfg.espCustomColors);
        Slider(kLeft + 12, 267, 328, "Neutral character hue", g_cfg.espNeutralHue, 0, 360, " deg", 0);
        Slider(kLeft + 12, 334, 328, "Party and clan hue", g_cfg.espAllyHue, 0, 360, " deg", 0);
        Slider(kLeft + 12, 401, 328, "Police hue", g_cfg.espPoliceHue, 0, 360, " deg", 0);
        Slider(kLeft + 12, 468, 328, "Criminal hue", g_cfg.espCriminalHue, 0, 360, " deg", 0);
        Slider(kRight + 12, 217, 328, "Skeleton line weight", g_cfg.espLineThickness, 0.5f, 5, " px", 2);
        Slider(kRight + 12, 283, 328, "ESP label scale", g_cfg.espTextScale, 0.5f, 1.5f, "x", 2);
        Preview();
    } else {
        Toggle(kLeft + 12, 211, 324, "Outline geometry", g_cfg.espOutline);
        Toggle(kLeft + 12, 250, 324, "Avoid overlapping labels", g_cfg.espDeclutter);
        Toggle(kLeft + 12, 289, 324, "Hide dead characters", g_cfg.espHideDead);
        Toggle(kLeft + 12, 328, 324, "Show health numbers", g_cfg.espHealthNumbers);
        Slider(kLeft + 12, 389, 324, "Box line weight", g_cfg.espBoxThickness, 0.5f, 3, " px", 2);
        Slider(kLeft + 12, 467, 324, "Skeleton opacity", g_cfg.espSkeletonOpacity, 0.1f, 1, "", 2);
        Toggle(kRight + 12, 211, 324, "Show weapon variant", g_cfg.espWeaponTier);
        Slider(kRight + 12, 278, 324, "Weapon icon scale", g_cfg.espWeaponScale, 0.5f, 1.5f, "x", 2);
        Slider(kRight + 12, 357, 324, "Label background opacity", g_cfg.espLabelOpacity, 0, 1, "", 2);
        Wrapped(kRight + 20, 448, 303, "The preview uses the same rendering code as the in-game overlay. Weapon variants use the game's exact tier metadata.", Muted(), 0.78f);
    }
    Banner("Appearance", "All changes apply immediately. Save a profile to keep them.");
}
void ProfilesPage() {
    Card(kLeft, 122, 250, 382, "Configurations", "4 slots");
    for (int i = 0; i < settings::kSlotCount; ++i) {
        const Bounds r{kLeft + 12, 176.0f + static_cast<float>(i) * 80.0f, 226, 66};
        const bool active = g_profile == i;
        Rect(r.x, r.y, r.w, r.h, active ? Accent(14) : Side(), 4);
        if (active) Rect(r.x, r.y + 14, 2, r.h - 28, Accent(), 0);
        StrongText(r.x + 14, r.y + 13, settings::GetSlotName(i), active ? Accent() : TextColor(), 0.88f);
        Text(r.x + 14, r.y + 39, i == 0 ? "Loaded automatically at startup" : "Manual save and load", Muted(), 0.71f);
        Add(r, Kind::Profile, nullptr, i);
    }
    Card(470, 122, 444, 430, "Manage profile");
    StrongText(486, 181, settings::GetSlotName(g_profile), TextColor(), 1.22f);
    Wrapped(486, 223, 412, "Save targeting, overlay, hotkeys, movement, and appearance together. Loading applies the complete saved profile.", Muted());
    Button(486, 318, 412, "Save current settings", Kind::Save, true);
    Button(486, 369, 412, "Load selected profile", Kind::Load);
    Button(486, 420, 412, "Reset configurable settings", Kind::Reset);
    Text(486, 494, "Profiles are stored locally as editable INI files.", Muted(), 0.78f);
    const auto status = settings::GetStatus();
    Banner(status.success ? "Profile storage" : "Profile action failed", status.message.empty() ? "Use Default for automatic startup settings." : status.message.c_str(), status.success ? Accent() : Color(246, 181, 90));
}
void ToolsPage() {
    const auto diagnostic = tools::GetDiagnostics();
    Card(kLeft, 122, kCardWidth, 292, "Container contents");
    Card(kRight, 122, kCardWidth, 292, "Runtime", "THIS SESSION");
    Toggle(kLeft + 12, 174, 328, "Instant container reveal", g_cfg.instantLootReveal);
    Wrapped(kLeft + 20, 234, 304, "Reveal available item details as soon as a container opens.", Muted());
    Wrapped(kLeft + 20, 318, 304, "Changes apply on the next opening. Save your profile to keep this setting.", Muted(), 0.78f);
    Row(kRight + 12, 184, 328, "Reveal hook", diagnostic.hooked ? "CONNECTED" : "WAITING",
        diagnostic.hooked ? Accent() : Muted());
    char count[48]{};
    std::snprintf(count, sizeof(count), "%llu", static_cast<unsigned long long>(diagnostic.callbacks));
    Row(kRight + 12, 225, 328, "Callbacks", count);
    std::snprintf(count, sizeof(count), "%llu", static_cast<unsigned long long>(diagnostic.revealed));
    Row(kRight + 12, 266, 328, "Instant reveal uses", count);
    std::snprintf(count, sizeof(count), "%llu", static_cast<unsigned long long>(diagnostic.failures));
    Row(kRight + 12, 307, 328, "Unavailable / invalid", count);
    Row(kRight + 12, 366, 328, "Setting", g_cfg.instantLootReveal ? "ENABLED" : "DISABLED",
        g_cfg.instantLootReveal ? Accent() : Muted());
    Banner(tools::StateName(diagnostic.state),
        "Item data must arrive from the server before it can be displayed.",
        diagnostic.hooked ? Accent() : Muted());
}
void SystemPage() {
    const char* tabs[] = {"Keybinds", "Runtime", "Advanced"}; Tabs(tabs, 3);
    Card(kLeft, 164, kCardWidth, g_subpage == 0 ? 318.0f : g_subpage == 1 ? 354.0f : 144.0f,
        g_subpage == 0 ? "Keybinds" : g_subpage == 1 ? "Runtime" : "Hook strategy");
    Card(kRight, 164, kCardWidth, g_subpage == 0 ? 352.0f : g_subpage == 1 ? 354.0f : 230.0f,
        g_subpage == 0 ? "Shortcuts" : g_subpage == 1 ? "Render pipeline" : "Startup status");
    if (g_subpage == 0) {
        Bind(kLeft + 12, 214, 328, "Open / close menu", g_cfg.toggleMenuKey);
        Bind(kLeft + 12, 284, 328, "Toggle noclip", g_cfg.toggleNoclipKey);
        Bind(kLeft + 12, 354, 328, "Save anchor", g_cfg.saveAnchorKey);
        Bind(kLeft + 12, 424, 328, "Return to anchor", g_cfg.returnAnchorKey);
        Bind(kRight + 12, 214, 328, "Unload features", g_cfg.unloadKey);
        Wrapped(kRight + 20, 300, 305, "Menu and unload shortcuts require keyboard keys. Other bindings also accept mouse buttons. Escape cancels. F4 reopens the menu.", Muted());
        Button(kRight + 20, 463, 312, "Unload features", Kind::Unload);
    } else if (g_subpage == 1) {
        char count[48]{};
        Row(kLeft + 12, 220, 328, "Game state", g_status.hasLocalPlayer ? "IN MATCH" : "WAITING", Accent());
        Row(kLeft + 12, 261, 328, "Main-thread updates", g_status.unityUpdateHookActive ? "CONNECTED" : "WAITING");
        Row(kLeft + 12, 302, 328, "Camera capture", g_status.espCameraSynchronized.load() ? "SYNCHRONIZED" : "UPDATE FALLBACK");
        std::snprintf(count, sizeof(count), "%d", g_status.espEntityCount); Row(kLeft + 12, 343, 328, "Tracked characters", count);
        std::snprintf(count, sizeof(count), "%u", g_status.espSkeletonCount.load()); Row(kLeft + 12, 384, 328, "Skeletons available", count);
        const auto aim = aim_control::GetDiagnostics(); const auto silent = silent_aim::GetDiagnostics();
        Row(kRight + 12, 220, 328, "Renderer", g_status.dxgiHookActive ? "CONNECTED" : "WAITING");
        Row(kRight + 12, 261, 328, "Aim consumer", aim.hooked ? "CONNECTED" : "WAITING");
        Row(kRight + 12, 302, 328, "Shot consumer", silent.hooked ? "CONNECTED" : "WAITING");
        std::snprintf(count, sizeof(count), "%llu", static_cast<unsigned long long>(g_status.presentCount.load())); Row(kRight + 12, 343, 328, "Presented frames", count);
        std::snprintf(count, sizeof(count), "%llu", static_cast<unsigned long long>(silent.redirected)); Row(kRight + 12, 384, 328, "Redirected shot inputs", count);
        const auto visibility = target_visibility::GetDiagnostics();
        Row(kLeft + 12, 425, 328, "Shot obstacle test", visibility.ready ? "READY" : "WAITING");
        std::snprintf(count, sizeof(count), "%llu", static_cast<unsigned long long>(visibility.queries)); Row(kRight + 12, 425, 328, "Shot obstacle queries", count);
        char visibilityDetail[240]{};
        std::snprintf(visibilityDetail, sizeof(visibilityDetail), "%s: %s",
            target_visibility::StageName(visibility.stage), visibility.detail);
        Wrapped(kLeft + 20, 467, 305, visibilityDetail, Muted(), 0.72f);
    } else {
        Toggle(kLeft + 12, 216, 328, "Prefer data hooks", g_cfg.preferDataHooksOnly);
        Toggle(kLeft + 12, 257, 328, "Allow inline fallbacks", g_cfg.allowInlineFallbacks);
        Wrapped(kLeft + 20, 337, 304, "These runtime switches retain their existing behavior. They are excluded from saved appearance and feature profiles.", Muted());
        Row(kRight + 12, 216, 328, "EOS startup guard",
            g_status.eosStartupPatched ? "APPLIED" : (g_cfg.guardEosAntiCheatStartup && g_status.eacGuardHooksActive ? "ARMED" : "INACTIVE"));
        Row(kRight + 12, 257, 328, "Integrity callbacks", g_cfg.guardIntegrityCallbacks ? "GUARDED" : "UNCHANGED");
        Row(kRight + 12, 298, 328, "Security callbacks", g_cfg.guardSecurityViolation ? "GUARDED" : "UNCHANGED");
        Row(kRight + 12, 339, 328, "Player reports", g_cfg.sanitizePlayerReport ? "FILTERED" : "UNCHANGED");
    }
    Banner("Keyboard navigation", "Tab moves focus. Enter activates. Arrow keys adjust focused sliders and choices.");
}
void Layout() {
    const float width = static_cast<float>((std::max)(1, renderer::GetScreenWidth()));
    const float height = static_cast<float>((std::max)(1, renderer::GetScreenHeight()));
    const float fit = (std::min)((width - 24) / kWidth, (height - 24) / kHeight);
    g_scale = (std::max)(0.15f, (std::min)(std::clamp(g_cfg.uiScale, 0.7f, 1.6f), fit));
    if (!g_positioned) { g_x = (width - kWidth * g_scale) * 0.5f; g_y = (height - kHeight * g_scale) * 0.5f; g_positioned = true; }
    g_x = std::clamp(g_x, 0.0f, (std::max)(0.0f, width - kWidth * g_scale));
    g_y = std::clamp(g_y, 0.0f, (std::max)(0.0f, height - kHeight * g_scale));
}
void SetSliderValue(float* target, float value, float low, float high) {
    *target = std::clamp(value, low, high);
    if (target == &g_cfg.uiAccentHue || target == &g_cfg.uiAccentSaturation || target == &g_cfg.uiAccentValue) g_cfg.uiAccentPreset = 5;
}
void ApplySlider(float x) {
    if (!g_slider) return;
    const float fraction = std::clamp((x - g_sliderX) / g_sliderWidth, 0.0f, 1.0f);
    SetSliderValue(g_slider, g_sliderMin + fraction * (g_sliderMax - g_sliderMin), g_sliderMin, g_sliderMax);
}
void CancelCapture(HWND window) {
    g_dragWindow = false; g_slider = nullptr; g_keyCapture = nullptr;
    g_keyCaptureMouseRejected = false;
    if (GetCapture() == window) ReleaseCapture();
}
void Activate(const Zone& zone, HWND window, float pixelX, int direction = 1) {
    switch (zone.kind) {
        case Kind::Navigation:
            g_pageSubpages[static_cast<size_t>(g_page)] = g_subpage;
            g_page = zone.argument;
            g_subpage = g_pageSubpages[static_cast<size_t>(g_page)];
            g_focus = -1;
            break;
        case Kind::EspStyle:
            g_pageSubpages[static_cast<size_t>(g_page)] = g_subpage;
            g_page = 3; g_subpage = 1; g_pageSubpages[3] = 1; g_focus = -1;
            break;
        case Kind::Subpage:
            g_subpage = zone.argument; g_pageSubpages[static_cast<size_t>(g_page)] = g_subpage; g_focus = -1;
            break;
        case Kind::Toggle: *static_cast<bool*>(zone.value) = !*static_cast<bool*>(zone.value); break;
        case Kind::Choice: { auto& value = *static_cast<int*>(zone.value); value = (value + direction + zone.argument) % zone.argument; break; }
        case Kind::Bind: g_keyCapture = static_cast<int*>(zone.value); g_keyCaptureMouseRejected = false; break;
        case Kind::Slider:
            g_slider = static_cast<float*>(zone.value); g_sliderMin = zone.low; g_sliderMax = zone.high;
            g_sliderX = g_x + zone.bounds.x * g_scale; g_sliderWidth = zone.bounds.w * g_scale;
            SetCapture(window); ApplySlider(pixelX); break;
        case Kind::Profile: g_profile = zone.argument; break;
        case Kind::Save: settings::Save(g_profile); break;
        case Kind::Load: settings::Load(g_profile); break;
        case Kind::Reset: settings::ResetToDefaults(); break;
        case Kind::SaveAnchor: noclip::SaveAnchor(); break;
        case Kind::ReturnAnchor: if (g_status.hasSavedAnchor) noclip::RequestTeleport(g_status.anchorPos); break;
        case Kind::SafeDoor: noclip::RequestSafeDoorState(!g_status.safeDoorUnlockedState); break;
        case Kind::Unload: g_unloadRequested.store(true); break;
    }
}
void Hud() {
    if (!g_cfg.showHudWatermark) return;
    char label[192]{};
    std::snprintf(label, sizeof(label), "RR / %s    AIM %s    ESP %d    RIGS %u",
        kRuntimeVersion, aim_control::StateName(AimState()),
        g_cfg.espEnabled ? g_status.espEntityCount : 0, g_status.espSkeletonCount.load());
    const float size = (std::min)(0.75f * g_cfg.uiScale,
        (std::max)(100.0f, static_cast<float>(renderer::GetScreenWidth()) - 60) / (std::max)(1.0f, renderer::MeasureTextWidth(label, 1)));
    const float width = renderer::MeasureTextWidth(label, size) + 28;
    const float height = renderer::GetTextHeight(size) + 16;
    renderer::DrawRoundedRectFilled(15, 14, width, height, 3, Side());
    renderer::DrawRoundedRectOutline(15, 14, width, height, 3, 1, Border());
    renderer::DrawRectFilled(15, 22, 3, height - 16, Accent());
    renderer::DrawText(29, 22, TextColor(), label, size);
}
void NavigationIcon(int page, float x, float y, uint32_t color) {
    const auto ring = [&](float radius) {
        renderer::DrawCircleOutline(g_x + x * g_scale, g_y + y * g_scale,
            radius * g_scale, g_scale, color, 20);
    };
    switch (page) {
        case 0:
            ring(5); Line(x - 9, y, x - 3, y, color); Line(x + 3, y, x + 9, y, color);
            Line(x, y - 9, x, y - 3, color); Line(x, y + 3, x, y + 9, color); break;
        case 1:
            Outline(x - 7, y - 8, 14, 16, color, 0);
            Line(x - 3, y - 3, x + 3, y + 3, color); Line(x + 3, y - 3, x - 3, y + 3, color); break;
        case 2:
            Line(x, y - 8, x, y + 8, color); Line(x - 8, y, x + 8, y, color);
            Line(x - 3, y - 5, x, y - 8, color); Line(x, y - 8, x + 3, y - 5, color);
            Line(x + 5, y - 3, x + 8, y, color); Line(x + 8, y, x + 5, y + 3, color); break;
        case 3:
            Outline(x - 7, y - 7, 14, 14, color, 2); Rect(x - 4, y - 4, 8, 8, color, 1); break;
        case 4:
            Outline(x - 7, y - 8, 11, 13, color, 0); Line(x - 3, y + 8, x + 7, y + 8, color);
            Line(x + 7, y - 4, x + 7, y + 8, color); break;
        case 5:
            for (int i = 0; i < 3; ++i) {
                const float row = y - 6 + static_cast<float>(i) * 6;
                Line(x - 8, row, x + 8, row, color);
                Rect(x + (i == 1 ? 2 : -4), row - 2, 3, 4, color, 0);
            }
            break;
        case 6:
            Outline(x - 8, y - 4, 16, 12, color, 1);
            Outline(x - 3, y - 8, 6, 4, color, 1);
            Line(x - 8, y + 1, x + 8, y + 1, color);
            Rect(x - 1, y - 1, 2, 4, color, 0); break;
        default: break;
    }
}
} // namespace

bool IsCapturingInput() { std::lock_guard<std::recursive_mutex> lock(g_mutex); return g_keyCapture != nullptr; }

// The game reads look input through raw input, so WM_MOUSEMOVE stops arriving
// as soon as it takes the device. The overlay therefore polls the real pointer
// and synthesises the messages the widget code already understands.
void PollCursor(HWND window) {
    if (!window) return;
    std::lock_guard<std::recursive_mutex> lock(g_mutex);
    if (!g_cfg.menuOpen) return;

    POINT point{};
    if (!GetCursorPos(&point)) return;
    if (!ScreenToClient(window, &point)) return;
    RECT client{};
    if (!GetClientRect(window, &client)) return;
    const long clientW = (std::max)(1L, client.right - client.left);
    const long clientH = (std::max)(1L, client.bottom - client.top);
    const float px = static_cast<float>(point.x) * static_cast<float>(renderer::GetScreenWidth()) / static_cast<float>(clientW);
    const float py = static_cast<float>(point.y) * static_cast<float>(renderer::GetScreenHeight()) / static_cast<float>(clientH);

    const LPARAM packed = MAKELPARAM(point.x, point.y);
    const bool inside = px >= 0.0f && py >= 0.0f &&
                        px <= static_cast<float>(renderer::GetScreenWidth()) &&
                        py <= static_cast<float>(renderer::GetScreenHeight());
    if (inside) HandleWindowMessage(window, WM_MOUSEMOVE, 0, packed);

    static bool wasDown = false;
    const bool down = (GetAsyncKeyState(VK_LBUTTON) & 0x8000) != 0;
    if (down != wasDown) {
        wasDown = down;
        if (inside) HandleWindowMessage(window, down ? WM_LBUTTONDOWN : WM_LBUTTONUP, down ? MK_LBUTTON : 0, packed);
    }
}

// The toggle cannot rely on the game's window procedure: Unity keeps focus on
// its own hidden window and raw input swallows the rest. Poll the key state on
// the render thread instead. No focus gate: the console that launched the game
// keeps foreground on this desktop, so requiring focus would make the menu
// unreachable.
void PollHotkeys(HWND window) {
    if (!window) return;
    static bool wasToggle = false, wasInsert = false;
    const bool toggle = (GetAsyncKeyState(VK_F4) & 0x8000) != 0;
    const bool insert = (GetAsyncKeyState(VK_INSERT) & 0x8000) != 0;

    if ((toggle && !wasToggle) || (insert && !wasInsert)) {
        g_cfg.menuOpen = !g_cfg.menuOpen;
        if (!g_cfg.menuOpen) HandleWindowMessage(window, WM_CANCELMODE, 0, 0);
    }
    wasToggle = toggle;
    wasInsert = insert;
}

bool HandleWindowMessage(HWND window, UINT message, WPARAM wParam, LPARAM lParam) {
    std::lock_guard<std::recursive_mutex> lock(g_mutex);
    if (message == WM_CANCELMODE || message == WM_KILLFOCUS || message == WM_CAPTURECHANGED) { CancelCapture(window); return false; }
    if (!g_cfg.menuOpen) return false;
    if (g_keyCapture) {
        int key = 0;
        if (message == WM_KEYDOWN || message == WM_SYSKEYDOWN) key = static_cast<int>(wParam);
        if (message == WM_LBUTTONDOWN) key = VK_LBUTTON;
        if (message == WM_RBUTTONDOWN) key = VK_RBUTTON;
        if (message == WM_MBUTTONDOWN) key = VK_MBUTTON;
        if (message == WM_XBUTTONDOWN) key = GET_XBUTTON_WPARAM(wParam) == XBUTTON1 ? VK_XBUTTON1 : VK_XBUTTON2;
        if (key) {
            const bool mouseButton = key == VK_LBUTTON || key == VK_RBUTTON || key == VK_MBUTTON ||
                key == VK_XBUTTON1 || key == VK_XBUTTON2;
            if (mouseButton && KeyboardOnlyBinding(g_keyCapture)) { g_keyCaptureMouseRejected = true; return true; }
            if (key != VK_ESCAPE && key < 255) *g_keyCapture = key;
            g_keyCapture = nullptr; g_keyCaptureMouseRejected = false; return true;
        }
    }
    Layout();
    if ((message == WM_KEYDOWN || message == WM_SYSKEYDOWN) && g_zoneCount) {
        if (wParam == VK_TAB) {
            const int count = static_cast<int>(g_zoneCount);
            const bool backwards = (GetKeyState(VK_SHIFT) & 0x8000) != 0;
            g_focus = g_focus < 0 ? (backwards ? count - 1 : 0) : (g_focus + (backwards ? -1 : 1) + count) % count;
            return true;
        }
        if (g_focus >= 0 && static_cast<size_t>(g_focus) < g_zoneCount) {
            const auto zone = g_zones[static_cast<size_t>(g_focus)];
            if (wParam == VK_LEFT || wParam == VK_RIGHT) {
                const int direction = wParam == VK_LEFT ? -1 : 1;
                if (zone.kind == Kind::Slider) {
                    auto* value = static_cast<float*>(zone.value);
                    SetSliderValue(value, *value + static_cast<float>(direction) * (zone.high - zone.low) * 0.01f, zone.low, zone.high);
                } else if (zone.kind == Kind::Choice) Activate(zone, window, 0, direction);
                return true;
            }
            if (wParam == VK_RETURN || wParam == VK_SPACE) {
                if (zone.kind != Kind::Slider) Activate(zone, window, 0);
                return true;
            }
        }
    }
    switch (message) {
        case WM_MOUSEMOVE: case WM_LBUTTONDOWN: case WM_LBUTTONUP: case WM_RBUTTONDOWN:
        case WM_RBUTTONUP: case WM_MBUTTONDOWN: case WM_MBUTTONUP: case WM_XBUTTONDOWN:
        case WM_XBUTTONUP: case WM_MOUSEWHEEL: case WM_MOUSEHWHEEL: break;
        default: return false;
    }
    POINT point{GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)};
    if (message == WM_MOUSEWHEEL || message == WM_MOUSEHWHEEL) ScreenToClient(window, &point);
    RECT client{}; if (!GetClientRect(window, &client)) return false;
    const float px = static_cast<float>(point.x) * static_cast<float>(renderer::GetScreenWidth()) / static_cast<float>((std::max)(1L, client.right - client.left));
    const float py = static_cast<float>(point.y) * static_cast<float>(renderer::GetScreenHeight()) / static_cast<float>((std::max)(1L, client.bottom - client.top));
    g_hoverX = (px - g_x) / g_scale; g_hoverY = (py - g_y) / g_scale;
    if (message == WM_MOUSEMOVE) {
        if (g_dragWindow) { g_x = px - g_dragOffsetX; g_y = py - g_dragOffsetY; Layout(); return true; }
        if (g_slider) { ApplySlider(px); return true; }
    }
    if (message == WM_LBUTTONUP) {
        const bool captured = g_dragWindow || g_slider;
        g_dragWindow = false; g_slider = nullptr;
        if (GetCapture() == window) ReleaseCapture();
        return captured || In(g_hoverX, g_hoverY, {0, 0, kWidth, kHeight});
    }
    if (message == WM_LBUTTONDOWN) {
        for (size_t i = g_zoneCount; i > 0; --i) {
            const auto& zone = g_zones[i - 1];
            if (!In(g_hoverX, g_hoverY, zone.bounds)) continue;
            g_focus = static_cast<int>(i - 1);
            if (zone.kind == Kind::Choice) {
                if (In(g_hoverX, g_hoverY, ChoiceArrow(zone.bounds, -1))) Activate(zone, window, px, -1);
                else if (In(g_hoverX, g_hoverY, ChoiceArrow(zone.bounds, 1))) Activate(zone, window, px, 1);
            } else Activate(zone, window, px);
            return true;
        }
        if (In(g_hoverX, g_hoverY, {0, 0, kWidth, 94})) {
            g_dragWindow = true; g_dragOffsetX = px - g_x; g_dragOffsetY = py - g_y; SetCapture(window); return true;
        }
    }
    return In(g_hoverX, g_hoverY, {0, 0, kWidth, kHeight});
}

void RenderFrame() {
    // The overlay reads cached targets but also re-resolves the camera basis
    // through il2cpp, so it runs under the same fault guard as the collectors.
    if (::rr::il2cpp::GuardEnter()) { aimbot::RenderOverlay(); ::rr::il2cpp::GuardLeave(); }
    std::lock_guard<std::recursive_mutex> lock(g_mutex);
    if (!g_cfg.menuOpen) { Hud(); return; }
    Layout(); g_zoneCount = 0;
    Rect(-3, -2, kWidth + 6, kHeight + 6, Color(0, 0, 0, 100), 9);
    Rect(0, 0, kWidth, kHeight, Surface(), 7);
    Rect(0, 0, kSidebar, kHeight, Side(), 7);
    Rect(kSidebar - 7, 0, 7, kHeight, Side());
    Rect(0, 0, kWidth, 48, Side(), 7);
    Rect(0, 7, kWidth, 41, Side(), 0);
    Outline(0, 0, kWidth, kHeight, Border(), 7);
    Line(kSidebar, 48, kSidebar, kHeight, Border());
    Line(0, 48, kWidth, 48, Border());
    Rect(16, 12, 27, 27, CardColor(), 5);
    StrongText(20, 19, "RR", Accent(), 0.76f);
    StrongText(52, 15, "ROB RUN", TextColor(), 0.84f);
    Text(52, 32, "INTERNAL", Muted(), 0.53f);
    Text(kLeft + 8, 18, "Configuration", Muted(), 0.74f);
    char version[32]{}; std::snprintf(version, sizeof(version), "v%s", kRuntimeVersion);
    RightText(kWidth - 25, 18, version, Muted(), 0.73f);
    Dot(kWidth - 177, 25, 2.5f, g_status.hasLocalPlayer ? Accent() : Color(222, 172, 92));
    Text(kWidth - 165, 18, g_status.hasLocalPlayer ? "Session active" : "Awaiting session", Muted(), 0.70f);
    Text(22, 83, "FEATURES", Muted(), 0.62f);
    Text(22, 306, "PREFERENCES", Muted(), 0.62f);
    const char* navigation[] = {"Aim", "ESP", "Movement", "Appearance", "Profiles", "System", "Tools"};
    constexpr float positions[] = {112, 154, 196, 332, 374, 416, 238};
    constexpr int navigationOrder[] = {0, 1, 2, 6, 3, 4, 5};
    for (const int i : navigationOrder) {
        const Bounds area{10, positions[i], kSidebar - 20, 36};
        const bool active = g_page == i;
        if (active || Hover(area)) Rect(area.x, area.y, area.w, area.h, active ? CardColor() : Accent(9), 4);
        if (active) {
            Outline(area.x, area.y, area.w, area.h, Border(), 4);
            Rect(area.x, area.y + 10, 2, 16, Accent(), 0);
        }
        NavigationIcon(i, 28, area.y + 18, active ? Accent() : Muted());
        if (active) StrongText(49, area.y + 11, navigation[i], TextColor(), 0.83f);
        else Text(49, area.y + 11, navigation[i], Muted(), 0.83f);
        Add(area, Kind::Navigation, nullptr, i);
    }
    Rect(14, 556, kSidebar - 28, 51, CardColor(), 5);
    Text(24, 566, "LOCAL PROFILE", Muted(), 0.58f);
    StrongText(24, 586, settings::GetSlotName(g_profile), TextColor(), 0.80f);
    Rect(22, 619, 27, 18, CardColor(), 3); StrongText(27, 623, "F4", Muted(), 0.60f);
    Text(56, 623, "Toggle menu", Muted(), 0.65f);
    const char* descriptions[] = {"Camera tracking and weapon input", "Character overlay and equipment", "Travel settings and saved anchors", "Interface, colors, and rendering", "Saved local configurations", "Bindings and runtime status", "Container visibility and utilities"};
    StrongText(kLeft + 8, 72, navigation[g_page], TextColor(), 1.30f);
    Text(kLeft + 8, 105, descriptions[g_page], Muted(), 0.77f);
    switch (g_page) { case 0: AimPage(); break; case 1: EspPage(); break; case 2: MovementPage(); break;
        case 3: AppearancePage(); break; case 4: ProfilesPage(); break; case 5: SystemPage(); break;
        case 6: ToolsPage(); break; default: break; }
    Line(kLeft + 8, 618, kWidth - 34, 618, Border());
    Text(kLeft + 8, 627, g_keyCapture ? "Listening for input. Escape cancels." :
        g_page == 6 ? "Reveal changes apply on the next opening" : "Changes apply immediately", g_keyCapture ? Accent() : Muted(), 0.65f);
    RightText(kWidth - 34, 627, "TAB / SHIFT+TAB  Navigate    ENTER  Select", Muted(), 0.60f);
    if (g_focus >= 0 && static_cast<size_t>(g_focus) < g_zoneCount) {
        const auto& zone = g_zones[static_cast<size_t>(g_focus)];
        const auto r = zone.kind == Kind::Choice ? ChoiceField(zone.bounds) : zone.bounds;
        Outline(r.x - 2, r.y - 2, r.w + 4, r.h + 4, Accent(130), 6);
    }
    // Unity hides the hardware cursor every frame while the game has focus, so
    // the overlay draws its own pointer at the polled position.
    if (g_hoverX >= -8.0f && g_hoverY >= -8.0f) {
        Rect(g_hoverX, g_hoverY, 2, 14, Color(0, 0, 0, 200));
        Rect(g_hoverX + 2, g_hoverY, 2, 14, Color(0, 0, 0, 200));
        Rect(g_hoverX, g_hoverY, 14, 2, Color(0, 0, 0, 200));
        Rect(g_hoverX, g_hoverY + 12, 2, 2, Accent());
        Rect(g_hoverX, g_hoverY, 2, 2, Accent());
        Rect(g_hoverX + 12, g_hoverY, 2, 2, Accent());
        Rect(g_hoverX, g_hoverY + 12, 2, 2, Accent());
    }
}
#ifdef RR_RENDERER_TESTING
namespace testing {
bool CopyBounds(Bounds bounds, float* rectangle) {
    if (!rectangle) return false;
    rectangle[0] = g_x + bounds.x * g_scale; rectangle[1] = g_y + bounds.y * g_scale;
    rectangle[2] = bounds.w * g_scale; rectangle[3] = bounds.h * g_scale;
    return true;
}
bool ControlBounds(const void* target, float* rectangle) {
    std::lock_guard<std::recursive_mutex> lock(g_mutex);
    for (size_t i = 0; i < g_zoneCount; ++i) if (g_zones[i].value == target && target) return CopyBounds(g_zones[i].bounds, rectangle);
    return false;
}
bool ChoiceBounds(const void* target, int direction, float* rectangle) {
    std::lock_guard<std::recursive_mutex> lock(g_mutex);
    if (!target || direction == 0) return false;
    for (size_t i = 0; i < g_zoneCount; ++i)
        if (g_zones[i].kind == Kind::Choice && g_zones[i].value == target)
            return CopyBounds(ChoiceArrow(g_zones[i].bounds, direction), rectangle);
    return false;
}
bool NavigationBounds(int page, float* rectangle) {
    std::lock_guard<std::recursive_mutex> lock(g_mutex);
    for (size_t i = 0; i < g_zoneCount; ++i) if (g_zones[i].kind == Kind::Navigation && g_zones[i].argument == page) return CopyBounds(g_zones[i].bounds, rectangle);
    return false;
}
bool SubpageBounds(int page, float* rectangle) {
    std::lock_guard<std::recursive_mutex> lock(g_mutex);
    for (size_t i = 0; i < g_zoneCount; ++i) if (g_zones[i].kind == Kind::Subpage && g_zones[i].argument == page) return CopyBounds(g_zones[i].bounds, rectangle);
    return false;
}
void PanelBounds(float* rectangle) {
    std::lock_guard<std::recursive_mutex> lock(g_mutex);
    Layout(); CopyBounds({0, 0, kWidth, kHeight}, rectangle);
}
}
#endif
} // namespace rr::menu
