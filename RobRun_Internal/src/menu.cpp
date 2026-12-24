#include "menu.h"
#include "menu_landscape.h"
#include "menu_icons.h"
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
#include "world_esp.h"
#include "character_models.h"
#include "skin_changer.h"
#include "target_visibility.h"
#include "input.h"
#include "obf_str.h"
#include <windowsx.h>
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <string>

namespace rr::menu {
namespace {

// Panel coordinate system (logical px, scaled cleanly to fit any viewport).
constexpr float kSidebar = 192.0f, kWidth = 974.0f, kHeight = 622.0f;
constexpr float kLeft = kSidebar + 24.0f, kCardWidth = 358.0f, kRight = kLeft + kCardWidth + 18.0f;
constexpr float kContentRight = kWidth - 24.0f;
constexpr float kContentWidth = kContentRight - kLeft;
constexpr float kPanelRadius = 16.0f, kCardRadius = 12.0f, kFieldRadius = 6.0f;
constexpr float kBodyOffset = -34.0f, kHeaderHeight = 76.0f;

std::recursive_mutex g_mutex;
float g_x = 0.0f, g_y = 0.0f, g_scale = 1.0f, g_hoverX = -100.0f, g_hoverY = -100.0f;
float g_drawOffsetY = 0.0f, g_menuReveal = 0.0f;
std::chrono::steady_clock::time_point g_animationTime{};
float g_frameMs = 0.0f;
float g_pageProgress = 1.0f;
bool g_keyboardFocus = false;
#ifdef RR_RENDERER_TESTING
float g_testFrameMs = -1.0f;
#endif
constexpr float kWalkPeriodMs = 1600.0f;
float g_walkCycle = 0.125f;
bool g_walkPlaying = true;
float g_tracePreviewPhase = 0.18f;
bool g_positioned = false, g_dragWindow = false;
float g_dragOffsetX = 0.0f, g_dragOffsetY = 0.0f;
int g_page = 0, g_subpage = 0, g_profile = 0, g_focus = -1;
std::array<int, 9> g_pageSubpages{};
std::array<int, 4> g_skinPages{};
bool g_cargoFilterOpen = false;
int g_cargoFilterPage = 0;
int* g_keyCapture = nullptr;
bool g_keyCaptureMouseRejected = false;
float* g_slider = nullptr;
float g_sliderX = 0.0f, g_sliderWidth = 1.0f, g_sliderMin = 0.0f, g_sliderMax = 1.0f;
HWND g_polledWindow = nullptr;
std::array<bool, 256> g_previousKeys{};
std::array<ULONGLONG, 256> g_keyRepeatAt{};
bool g_pollFocused = false, g_dispatchingPoll = false, g_polledShift = false;
POINT g_lastPointer{};

enum class Kind {
    Navigation, Subpage, Close, Toggle, Slider, Choice, Bind, Profile,
    Save, Load, Reset, SaveAnchor, ReturnAnchor, SyncServer, SafeDoor, Unload, EspStyle,
    SkinSelect, SkinPage, SkinClearSlot, SkinResetAll,
    CargoFilterOpen, CargoFilterClose, CargoFilterToggleItem,
    CargoFilterAll, CargoFilterNone, CargoFilterRarity, CargoFilterPage
};
struct Bounds { float x, y, w, h; };
struct Zone { Bounds bounds{}; Kind kind{}; void* value = nullptr; int argument = 0; float low = 0.0f, high = 1.0f; };
std::array<Zone, 128> g_zones{};
size_t g_zoneCount = 0;

float SmoothStep(float value) {
    value = std::clamp(value, 0.0f, 1.0f);
    return value * value * (3.0f - 2.0f * value);
}

// Exponential easing uses elapsed time so travel is consistent at different frame rates.
float Approach(float from, float to, float durationMs) {
    if (from == to) return to;
    const float next = to + (from - to) * std::exp(-g_frameMs / durationMs);
    return std::abs(next - to) < 0.001f ? to : next;
}

struct WidgetMotion {
    const void* key = nullptr;
    float hover = 0;
    float selected = 0;
};
std::array<WidgetMotion, 128> g_motion{};

// Widget motion follows the order of the hit regions. Reset on page change.
WidgetMotion Animate(const void* key, bool hovered, bool selected = false) {
    if (g_zoneCount >= g_motion.size()) return {key, float(hovered), float(selected)};
    auto& motion = g_motion[g_zoneCount];
    if (motion.key != key) motion = {key, 0.0f, float(selected)};
    motion.hover = Approach(motion.hover, float(hovered), 48.0f);
    motion.selected = Approach(motion.selected, float(selected), 42.0f);
    return motion;
}

float DrawY(float y) { return y + g_drawOffsetY; }
bool IsLightTheme() { return g_cfg.uiTheme == 2; }
bool In(float x, float y, Bounds r) { return x >= r.x && y >= r.y && x <= r.x + r.w && y <= r.y + r.h; }
int Opacity(int alpha = 255) { return static_cast<int>(std::lround(alpha * std::clamp(g_cfg.uiOpacity, 0.4f, 1.0f))); }
uint32_t Color(int r, int g, int b, int a = 255) { return appearance::Rgb(r, g, b, a); }
const appearance::MenuPalette& Palette() { return appearance::MenuTheme(g_cfg.uiTheme); }
uint32_t Surface() { return appearance::WithAlpha(Palette().surface, Opacity()); }
uint32_t Side() { return appearance::WithAlpha(Palette().sidebar, Opacity()); }
uint32_t SideBottom() { return appearance::WithAlpha(appearance::ShiftTone(Palette().sidebar, IsLightTheme() ? -5 : -3), Opacity()); }
uint32_t CardColor() { return appearance::WithAlpha(Palette().card, Opacity()); }
uint32_t CardTop() { return appearance::WithAlpha(appearance::ShiftTone(Palette().card, IsLightTheme() ? 3 : 6), Opacity()); }
uint32_t Field() { return appearance::WithAlpha(Palette().field, Opacity()); }
uint32_t Border(int alpha = 195) { return appearance::WithAlpha(Palette().border, alpha); }
uint32_t TextColor() { return Palette().text; }
uint32_t Muted() { return Palette().muted; }
uint32_t Accent(int alpha = 255) { return appearance::InterfaceAccent(IsLightTheme() ? Side() : CardColor(), alpha); }
uint32_t OnAccent(uint32_t fill, uint32_t background) { return appearance::InterfaceOnAccent(appearance::BlendOver(fill, background)); }
float Radius(float requested = 10.0f) { return (std::min)(requested, g_cfg.uiCornerRadius); }

void Rect(float x, float y, float w, float h, uint32_t color, float radius = 0.0f) {
    renderer::DrawRoundedRectFilled(g_x + x * g_scale, g_y + DrawY(y) * g_scale,
        w * g_scale, h * g_scale, Radius(radius) * g_scale, color);
}
void RectGradV(float x, float y, float w, float h, uint32_t top, uint32_t bottom, float radius = 0.0f) {
    renderer::DrawRoundedRectGradientV(g_x + x * g_scale, g_y + DrawY(y) * g_scale,
        w * g_scale, h * g_scale, Radius(radius) * g_scale, top, bottom);
}
void Outline(float x, float y, float w, float h, uint32_t color, float radius = 8.0f, float thickness = 1.0f) {
    renderer::DrawRoundedRectOutline(g_x + x * g_scale, g_y + DrawY(y) * g_scale,
        w * g_scale, h * g_scale, Radius(radius) * g_scale, thickness * g_scale, color);
}
void Tri(float x1, float y1, float x2, float y2, float x3, float y3, uint32_t color) {
    renderer::DrawTriangleFilled(
        g_x + x1 * g_scale, g_y + DrawY(y1) * g_scale,
        g_x + x2 * g_scale, g_y + DrawY(y2) * g_scale,
        g_x + x3 * g_scale, g_y + DrawY(y3) * g_scale, color);
}
void Text(float x, float y, const char* text, uint32_t color, float size = 0.88f) {
    renderer::DrawTextRegular(g_x + x * g_scale, g_y + DrawY(y) * g_scale, color, text, size * g_scale);
}
void StrongText(float x, float y, const char* text, uint32_t color, float size = 0.88f) {
    renderer::DrawText(g_x + x * g_scale, g_y + DrawY(y) * g_scale, color, text, size * g_scale);
}
void Line(float x1, float y1, float x2, float y2, uint32_t color, float thickness = 1.0f) {
    renderer::DrawLine(g_x + x1 * g_scale, g_y + DrawY(y1) * g_scale,
        g_x + x2 * g_scale, g_y + DrawY(y2) * g_scale, thickness * g_scale, color);
}
void Dot(float x, float y, float r, uint32_t color, int segs = 16) {
    renderer::DrawCircleFilled(g_x + x * g_scale, g_y + DrawY(y) * g_scale, r * g_scale, color, segs);
}
void Icon(MenuIcons::Icon icon, float cx, float cy, float size, uint32_t color) {
    static const MenuIcons atlas;
    constexpr int cell = MenuIcons::cell;
    constexpr float step = 1.0f / static_cast<float>(MenuIcons::Count);
    const float top = static_cast<float>(icon) * step;
    renderer::DrawImageRgba(atlas.pixels.data(), cell, cell * MenuIcons::Count,
        g_x + (cx - size * 0.5f) * g_scale, g_y + (DrawY(cy) - size * 0.5f) * g_scale,
        size * g_scale, size * g_scale, 0, top, 1, top + step, color);
}
void RightText(float right, float y, const char* text, uint32_t color, float size = 0.82f) {
    Text(right - renderer::MeasureTextWidthRegular(text, size), y, text, color, size);
}
void RightStrong(float right, float y, const char* text, uint32_t color, float size = 0.82f) {
    StrongText(right - renderer::MeasureTextWidth(text, size), y, text, color, size);
}
void Wrapped(float x, float y, float width, const char* text, uint32_t color, float size = 0.78f) {
    char line[128]{};
    size_t used = 0;
    float lineWidth = 0.0f;
    const float step = (std::max)(17.0f, renderer::GetTextHeight(size) + 4.0f);
    const float spaceWidth = renderer::MeasureTextWidthRegular(" ", size);
    for (const char* cursor = text; *cursor;) {
        const char* end = cursor;
        while (*end && *end != ' ' && *end != '\n') ++end;
        const size_t word = (std::min)(static_cast<size_t>(end - cursor), sizeof(line) - 2);
        char wordBuf[128]{};
        std::memcpy(wordBuf, cursor, word);
        const float wordWidth = renderer::MeasureTextWidthRegular(wordBuf, size);
        if (used && lineWidth + spaceWidth + wordWidth > width) {
            Text(x, y, line, color, size); y += step; used = 0; line[0] = 0; lineWidth = 0.0f;
        }
        if (used && sizeof(line) - used > 2) { line[used++] = ' '; lineWidth += spaceWidth; }
        const size_t take = (std::min)(word, sizeof(line) - used - 1);
        std::memcpy(line + used, cursor, take); used += take; line[used] = 0;
        lineWidth += wordWidth;
        cursor = end;
        if (*cursor == '\n') { Text(x, y, line, color, size); y += step; used = 0; line[0] = 0; lineWidth = 0.0f; ++cursor; }
        else if (*cursor == ' ') ++cursor;
    }
    if (used) Text(x, y, line, color, size);
}
void Add(Bounds bounds, Kind kind, void* value = nullptr, int argument = 0, float low = 0.0f, float high = 1.0f) {
    bounds.y = DrawY(bounds.y);
    if (g_zoneCount < g_zones.size()) g_zones[g_zoneCount++] = {bounds, kind, value, argument, low, high};
}
bool Hover(Bounds r) { return In(g_hoverX, g_hoverY - g_drawOffsetY, r); }

void Card(float x, float y, float w, float h, const char* title) {
    Rect(x, y, w, h, CardColor(), kCardRadius);
    Outline(x, y, w, h, Border(105), kCardRadius);
    StrongText(x + 20, y + 11, title, TextColor(), 1.02f);
    Line(x + 20, y + 41, x + w - 20, y + 41, Border(118));
}

void Toggle(float x, float y, float w, const char* label, bool& value, bool compact = false) {
    const Bounds area{x, y, w, 34};
    const auto motion = Animate(&value, Hover(area), value);
    const float t = motion.selected;
    const auto fill = appearance::BlendOver(Accent(static_cast<int>(255 * t)), Palette().border);
    const auto knob = appearance::BlendOver(appearance::WithAlpha(OnAccent(Accent(), CardColor()),
        static_cast<int>(255 * t)), IsLightTheme() ? Color(255,255,255) : Color(209,211,223));

    if (motion.hover > 0.01f)
        Rect(x + 2, y + 1, w - 4, 32, Accent(static_cast<int>(19 * motion.hover)), 6);
    if (compact) {
        const float cx = x + 10, cy = y + 9;
        Rect(cx, cy, 16, 16, appearance::BlendOver(Accent(static_cast<int>(255 * t)), Field()), 4);
        Outline(cx, cy, 16, 16, fill, 4, 1.2f);
        if (t > 0.01f)
            Icon(MenuIcons::Check, cx + 8, cy + 8, 10 + 6 * t, appearance::WithAlpha(knob, static_cast<int>(255 * t)));
        Text(x + 36, y + 7, label, TextColor(), 0.89f);
    } else {
        Text(x + 10, y + 7, label, TextColor(), 0.89f);
        const float sx = x + w - 44;
        Rect(sx, y + 7.5f, 34, 19, fill, 9.5f);
        Icon(MenuIcons::Disc, sx + 9.5f + 15 * t, y + 17, 15 + motion.hover, knob);
    }
    Add(area, Kind::Toggle, &value);
}

void Slider(float x, float y, float w, const char* label, float& value, float low, float high, const char* suffix, int precision = 1) {
    const float bx = x + 10.0f, bw = w - 20.0f, by = y + 30.0f;
    const Bounds hit{bx, by - 11.0f, bw, 24.0f};
    const auto motion = Animate(&value, g_slider == &value || Hover(hit));
    Text(bx, y, label, TextColor(), 0.86f);
    char number[48]{};
    std::snprintf(number, sizeof(number), "%.*f%s", precision, value, suffix);
    RightStrong(bx + bw, y, number, Accent(), 0.84f);

    const float fraction = std::clamp((value - low) / (high - low), 0.0f, 1.0f);
    const float handleX = bx + bw * fraction;
    const auto ramp = [&](float start, float end, uint32_t first, uint32_t last) {
        renderer::DrawRectGradientH(g_x + (bx + start * bw) * g_scale, g_y + DrawY(by - 2) * g_scale,
            (end - start) * bw * g_scale, 4 * g_scale, first, last);
    };
    const bool hue = &value == &g_cfg.uiAccentHue || &value == &g_cfg.tracerHue || &value == &g_cfg.espNeutralHue ||
        &value == &g_cfg.espAllyHue || &value == &g_cfg.espPoliceHue || &value == &g_cfg.espCriminalHue;
    const bool colorPicker = hue || &value == &g_cfg.uiAccentSaturation || &value == &g_cfg.uiAccentValue;
    if (hue) {
        for (int stop = 0; stop < 6; ++stop) {
            const auto ink = [](int index) { return appearance::Hsv(index * 60.0f, 0.63f, 0.92f); };
            ramp(stop / 6.0f, (stop + 1) / 6.0f, ink(stop), ink(stop + 1));
        }
    } else if (&value == &g_cfg.uiAccentSaturation) {
        ramp(0, 1, Color(228, 228, 228), appearance::Hsv(g_cfg.uiAccentHue, 1, 0.95f));
    } else if (&value == &g_cfg.uiAccentValue) {
        ramp(0, 1, Color(0, 0, 0), appearance::Hsv(g_cfg.uiAccentHue, g_cfg.uiAccentSaturation, 1));
    } else {
        Rect(bx, by - 1.5f, bw, 3, Border(220), 1.5f);
        if (fraction > 0) Rect(bx, by - 1.5f, bw * fraction, 3, Accent(), 1.5f);
    }
    if (motion.hover > 0.01f) Dot(handleX, by, 10.0f, Accent(static_cast<int>(45 * motion.hover)));
    if (colorPicker) Icon(MenuIcons::Disc, handleX, by, 16 + motion.hover * 2, CardColor());
    Icon(MenuIcons::Disc, handleX, by, 12 + motion.hover * 2, colorPicker ? TextColor() : Accent());
    Add(hit, Kind::Slider, &value, 0, low, high);
}

Bounds ChoiceField(Bounds row) {
    const float width = (std::min)(184.0f, row.w * 0.56f);
    return {row.x + row.w - width - 10.0f, row.y + 5.0f, width, 30.0f};
}
Bounds ChoiceArrow(Bounds row, int direction) {
    const auto field = ChoiceField(row);
    return {direction < 0 ? field.x : field.x + field.w - 28.0f, field.y, 28.0f, field.h};
}

void Choice(float x, float y, float w, const char* label, int& value, const char* const* options, int count) {
    const Bounds area{x, y, w, 40.0f};
    const Bounds field = ChoiceField(area), previous = ChoiceArrow(area, -1), next = ChoiceArrow(area, 1);
    Text(x + 10.0f, y + 12.5f, label, TextColor(), 0.82f);
    Rect(field.x, field.y, field.w, field.h, Field(), kFieldRadius);
    Outline(field.x, field.y, field.w, field.h, Hover(field) ? Accent(165) : Border(155), kFieldRadius);

    const auto drawArrow = [](Bounds arrow, float dir) {
        const auto color = Hover(arrow) ? Accent() : Muted();
        const float cx = arrow.x + arrow.w * 0.5f, cy = arrow.y + arrow.h * 0.5f;
        Line(cx - dir * 2, cy - 4, cx + dir * 2, cy, color, 1.5f);
        Line(cx + dir * 2, cy, cx - dir * 2, cy + 4, color, 1.5f);
    };
    drawArrow(previous, -1.0f);
    drawArrow(next, 1.0f);
    const auto name = options[std::clamp(value, 0, count - 1)];
    const float scale = (std::min)(0.83f, (field.w - 60) / (std::max)(1.0f, renderer::MeasureTextWidth(name)));
    StrongText(field.x + (field.w - renderer::MeasureTextWidth(name, scale)) * 0.5f,
        field.y + (field.h - renderer::GetTextHeight(scale)) * 0.5f, name, TextColor(), scale);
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
    const Bounds area{x, y, w, 40.0f};
    const bool capturing = (g_keyCapture == &value);
    const auto name = capturing ? std::string(KeyboardOnlyBinding(&value)
        ? (g_keyCaptureMouseRejected ? "Keyboard only - press a key..." : "Press a keyboard key...")
        : "Press a key or mouse button...") : KeyName(value);
    if (capturing) {
        Rect(x + 10.0f, y + 5.0f, w - 20.0f, 30.0f, Accent(30), kFieldRadius);
        Outline(x + 10.0f, y + 5.0f, w - 20.0f, 30.0f, Accent(220), kFieldRadius);
        StrongText(x + 20.0f, y + 13.0f, name.c_str(), Accent(), 0.74f);
    } else {
        Text(x + 10.0f, y + 12.5f, label, TextColor(), 0.82f);
        const float keyWidth = (std::max)(78.0f, renderer::MeasureTextWidth(name.c_str(), 0.73f) + 22.0f);
        const float kx = x + w - 10.0f - keyWidth;
        // Subtle mechanical keycap bottom ledge
        Rect(kx, y + 8.0f, keyWidth, 27.0f, Color(0, 0, 0, IsLightTheme() ? 22 : 95), kFieldRadius);
        RectGradV(kx, y + 6.0f, keyWidth, 26.0f,
            appearance::WithAlpha(appearance::ShiftTone(Palette().field, IsLightTheme() ? 6 : 8), Opacity()),
            Field(), kFieldRadius);
        Outline(kx, y + 6.0f, keyWidth, 26.0f, Hover(area) ? Accent(180) : Border(165), kFieldRadius);
        RightStrong(x + w - 21.0f, y + 12.5f, name.c_str(), Hover(area) ? Accent() : TextColor(), 0.73f);
    }
    Line(x + 10.0f, y + 39.5f, x + w - 10.0f, y + 39.5f, Border(75), 0.75f);
    Add(area, Kind::Bind, &value);
}

void Button(float x, float y, float w, const char* label, Kind kind, bool primary = false, int argument = 0, float height = 35.0f) {
    const Bounds area{x, y, w, height};
    const float hover = Animate(reinterpret_cast<const void*>(
        (static_cast<uintptr_t>(kind) << 16) ^ static_cast<uintptr_t>(argument) ^ 0xBEEF0001ULL),
        Hover(area)).hover;
    const auto fill = primary ? Accent(static_cast<int>(232 + 23 * hover)) :
        appearance::BlendOver(Accent(static_cast<int>(27 * hover)), Field());
    Rect(x, y, w, height, fill, kFieldRadius);
    if (!primary) Outline(x, y, w, height, appearance::BlendOver(Accent(static_cast<int>(140 * hover)), Border()), kFieldRadius);
    StrongText(x + (w - renderer::MeasureTextWidth(label, 0.85f)) * 0.5f,
        y + (height - renderer::GetTextHeight(0.85f)) * 0.5f,
        label, primary ? OnAccent(fill, CardColor()) : TextColor(), 0.85f);
    Add(area, kind, nullptr, argument);
}

void Row(float x, float y, float w, const char* label, const char* value, uint32_t color = 0) {
    Text(x + 10.0f, y, label, Muted(), 0.79f);
    RightStrong(x + w - 10.0f, y, value, color ? color : TextColor(), 0.78f);
    Line(x + 10.0f, y + 23.0f, x + w - 10.0f, y + 23.0f, Border(60), 0.7f);
}

void Tabs(const char* const* labels, int count) {
    static float underlineX = kLeft;
    static float underlineWidth = 0;
    float x = kLeft;
    Line(kLeft, 149, kContentRight, 149, Border(118));
    for (int i = 0; i < count; ++i) {
        const float width = renderer::MeasureTextWidth(labels[i], 0.9f);
        const Bounds area{x - 6, 112, width + 12, 37};
        const auto motion = Animate(reinterpret_cast<const void*>(static_cast<uintptr_t>(0xB000u + i)), Hover(area));
        const auto ink = appearance::BlendOver(appearance::WithAlpha(TextColor(),
            static_cast<int>(motion.hover * 255)), Muted());
        StrongText(x, 118, labels[i], i == g_subpage ? Accent() : ink, 0.9f);
        if (i == g_subpage) {
            underlineX = Approach(underlineX, x, 45);
            underlineWidth = Approach(underlineWidth, width, 45);
        }
        Add(area, Kind::Subpage, nullptr, i);
        x += width + 34;
    }
    Rect(underlineX, 147, underlineWidth, 2.5f, Accent(), 1);
}

void Banner(const char* title, const char* description, uint32_t color = 0) {
    const auto signal = color ? color : Muted();
    const float y = 584 - 8 * (1 - SmoothStep(g_pageProgress));
    Icon(MenuIcons::Disc, kLeft + 9, y + 3, 20, appearance::WithAlpha(signal, 38));
    Dot(kLeft + 9, y, 1, signal);
    Rect(kLeft + 8.25f, y + 2, 1.5f, 5, signal);
    const float start = kLeft + 28;
    const float afterTitle = start + renderer::MeasureTextWidth(title, 0.84f) + 14;
    const float width = renderer::MeasureTextWidthRegular(description, 1.0f);
    const bool inlineText = afterTitle + width * 0.79f < kContentRight;
    const float size = (std::min)(0.79f, (kContentWidth - 32) / (std::max)(1.0f, width));
    StrongText(start, y - (inlineText ? 6 : 16), title, TextColor(), 0.84f);
    Text(inlineText ? afterTitle : start, y + (inlineText ? -5 : 4), description, Muted(), size);
}

aim_control::State AimState() {
    using S = aim_control::State;
    if (!g_cfg.aimbotEnabled) return S::Disabled;
    if (!g_status.hasLocalPlayer) return S::WaitingPlayer;
    if (!g_status.battleEntities) return S::EntitiesUnavailable;
    if (!g_status.mainCamera) return S::WaitingCamera;
    if (g_cfg.menuOpen) return S::MenuOpen;
    if (g_cfg.aimRequireKey && !rr::input::IsKeyDown(g_cfg.aimKey, g_cfg.protectedLaunch)) return S::KeyUp;
    return aim_control::GetDiagnostics().state;
}

// ---------------------------------------------------------------------------
// Pages (strictly verified non-overlapping coordinates within y=124..558)
// ---------------------------------------------------------------------------

void AimPage() {
    auto tab0 = RR_S("Aimbot");
    auto tab1 = RR_S("Silent aim");
    auto tab2 = RR_S("Weapon controls");
    const char* tabs[] = {tab0.c_str(), tab1.c_str(), tab2.c_str()};
    Tabs(tabs, 3);
    auto b0 = RR_S("Head");
    auto b1 = RR_S("Chest");
    auto b2 = RR_S("Pelvis");
    const char* bones[] = {b0.c_str(), b1.c_str(), b2.c_str()};
    constexpr float cw = kCardWidth - 20.0f;
    if (g_subpage == 0) {
        Card(kLeft, 164.0f, kCardWidth, 396.0f, RR_S("Aimbot"));
        Card(kRight, 164.0f, kCardWidth, 396.0f, RR_S("Acquisition"));
        Toggle(kLeft + 10.0f, 208.0f, cw, RR_S("Enable aimbot"), g_cfg.aimbotEnabled);
        Toggle(kLeft + 10.0f, 245.0f, cw, RR_S("Require activation key"), g_cfg.aimRequireKey);
        Toggle(kLeft + 10.0f, 282.0f, cw, RR_S("Skip party and clan allies"), g_cfg.aimTeamCheck);
        Toggle(kLeft + 10.0f, 319.0f, cw, RR_S("Ignore civilians"), g_cfg.aimIgnoreCivilians);
        Toggle(kLeft + 10.0f, 356.0f, cw, RR_S("Ignore knocked / dead"), g_cfg.aimIgnoreDead);
        Choice(kLeft + 10.0f, 398.0f, cw, RR_S("Target joint"), g_cfg.aimBone, bones, 3);
        Bind(kLeft + 10.0f, 444.0f, cw, RR_S("Activation key"), g_cfg.aimKey);
        Wrapped(kLeft + 20.0f, 502.0f, cw - 20.0f, RR_S("Close the menu to engage the activation key in-game."), Muted(), 0.72f);

        Slider(kRight + 10.0f, 214.0f, cw, RR_S("Acquisition radius"), g_cfg.aimFovPx, 30.0f, 1200.0f, RR_S(" px"), 0);
        Slider(kRight + 10.0f, 276.0f, cw, RR_S("Smoothing  /  1 = instant"), g_cfg.aimSmooth, 1.0f, 20.0f, "", 1);
        Slider(kRight + 10.0f, 338.0f, cw, RR_S("Maximum range"), g_cfg.aimMaxDistance, 10.0f, 500.0f, RR_S(" m"), 0);
        Toggle(kRight + 10.0f, 402.0f, cw, RR_S("Ignore targets behind walls"), g_cfg.aimIgnoreBehindWalls);
        Toggle(kRight + 10.0f, 440.0f, cw, RR_S("Show acquisition circle"), g_cfg.aimShowFov);
        Wrapped(kRight + 20.0f, 492.0f, cw - 20.0f, RR_S("Solid walls and intact glass block acquisition; broken glass and foliage pass."), Muted(), 0.71f);

        const auto scan = aimbot::GetAcquisitionDiagnostics();
        char detail[160]{};
        std::snprintf(detail, sizeof(detail), RR_S("Scan %u  |  range %u  |  ally %u  |  civ %u  |  dead %u  |  fov %u  |  no point %u"),
            scan.candidates, scan.outsideRange, scan.teammate, scan.civilian, scan.dead, scan.outsideFov, scan.noAimPoint);
        Banner(aim_control::StateName(AimState()), !g_status.hasLocalPlayer
            ? g_status.playerBindingStatus.load(std::memory_order_acquire) : detail);
    } else if (g_subpage == 1) {
        Card(kLeft, 164.0f, kCardWidth, 396.0f, RR_S("Shot targeting"));
        Card(kRight, 164.0f, kCardWidth, 396.0f, RR_S("Acquisition"));
        Toggle(kLeft + 10.0f, 208.0f, cw, RR_S("Enable silent aim"), g_cfg.silentAimEnabled);
        Toggle(kLeft + 10.0f, 245.0f, cw, RR_S("Skip party and clan allies"), g_cfg.silentAimTeamCheck);
        Toggle(kLeft + 10.0f, 282.0f, cw, RR_S("Ignore civilians"), g_cfg.silentAimIgnoreCivilians);
        Toggle(kLeft + 10.0f, 319.0f, cw, RR_S("Ignore knocked / dead"), g_cfg.silentAimIgnoreDead);
        Toggle(kLeft + 10.0f, 356.0f, cw, RR_S("Ignore targets behind walls"), g_cfg.silentAimIgnoreBehindWalls);
        Choice(kLeft + 10.0f, 404.0f, cw, RR_S("Shot target joint"), g_cfg.silentAimBone, bones, 3);
        Wrapped(kLeft + 20.0f, 464.0f, cw - 20.0f, RR_S("Redirects outgoing shot vectors without snapping your view model."), Muted(), 0.72f);

        Toggle(kRight + 10.0f, 208.0f, cw, RR_S("Restrict to screen radius"), g_cfg.silentAimUseFov);
        Slider(kRight + 10.0f, 266.0f, cw, RR_S("Screen radius"), g_cfg.silentAimFovPx, 30.0f, 800.0f, RR_S(" px"), 0);
        Slider(kRight + 10.0f, 336.0f, cw, RR_S("Maximum range"), g_cfg.silentAimMaxDistance, 30.0f, 500.0f, RR_S(" m"), 0);
        Toggle(kRight + 10.0f, 404.0f, cw, RR_S("Show selection circle"), g_cfg.silentAimShowFov);
        Wrapped(kRight + 20.0f, 464.0f, cw - 20.0f, RR_S("Solid walls and intact glass block acquisition when obstacle filtering is enabled."), Muted(), 0.72f);

        const auto diagnostic = silent_aim::GetDiagnostics();
        Banner(silent_aim::StateName(diagnostic.state), g_cfg.silentAimIgnoreBehindWalls
            ? target_visibility::StateName(target_visibility::GetDiagnostics().result)
            : RR_S("Obstacle filter disabled; server shot validation still applies.").c_str(),
            diagnostic.hooked ? Accent() : Color(246, 181, 90));
    } else {
        Card(kLeft, 164.0f, kCardWidth, 396.0f, RR_S("Weapon handling"));
        Card(kRight, 164.0f, kCardWidth, 396.0f, RR_S("View optics"));
        Toggle(kLeft + 10.0f, 210.0f, cw, RR_S("Suppress kick"), g_cfg.noRecoil);
        Toggle(kLeft + 10.0f, 250.0f, cw, RR_S("Suppress weapon spread"), g_cfg.noSpread);
        Toggle(kLeft + 10.0f, 290.0f, cw, RR_S("Auto-fire semi-auto"), g_cfg.rapidFire);
        Wrapped(kLeft + 20.0f, 342.0f, cw - 20.0f, RR_S("Converts semi-auto weapons to continuous fire at their exact server cooldown ceiling while holding fire."), Muted(), 0.78f);

        Toggle(kRight + 10.0f, 210.0f, cw, RR_S("Override field of view"), g_cfg.customFovEnabled);
        Slider(kRight + 10.0f, 272.0f, cw, RR_S("View field of view"), g_cfg.customFov, 60.0f, 120.0f, RR_S(" deg"), 0);
        Wrapped(kRight + 20.0f, 354.0f, cw - 20.0f, RR_S("Disabling the override restores the active viewpoint's live native field of view automatically."), Muted(), 0.78f);
        Banner(RR_S("Weapon controls"), RR_S("Kick, spread, rapid fire, and FOV overrides apply immediately."));
    }
}

void WalkPreview(float x, float width) {
    constexpr float y = 124.0f;
    Card(x, y, width, 436.0f, "Pose preview");
    const Bounds stage{x + 12, y + 50, width - 24, 304};
    const float mid = stage.x + stage.w * 0.5f;
    const float floor = stage.y + stage.h - 35.0f;
    RectGradV(stage.x, stage.y, stage.w, stage.h, Color(16, 18, 26), Color(39, 43, 58), 7);

    // Registration marks stay quiet behind the white overlay lines.
    const uint32_t rule = Color(156, 182, 183, 47);
    for (int i = 0; i <= 20; ++i) {
        const float ty = stage.y + 17.0f + 13.0f * i;
        const float tick = i % 5 == 0 ? 9.0f : 4.0f;
        Line(stage.x + 5.0f, ty, stage.x + 5.0f + tick, ty, rule);
    }
    for (int i = -3; i <= 3; ++i)
        Line(mid + i * 19.0f, floor - 18.0f, mid + i * 43.0f, stage.y + stage.h - 2.0f, rule);
    for (float dy : {-18.0f, -10.0f, 2.0f, 22.0f}) {
        const float half = 57.0f + (dy + 18.0f) * 1.4f;
        Line(mid - half, floor + dy, mid + half, floor + dy, rule);
    }
    if (g_walkPlaying) g_walkCycle = std::fmod(g_walkCycle + g_frameMs / kWalkPeriodMs, 1.0f);
    esp_visuals::DrawPreview(g_x + stage.x * g_scale, g_y + DrawY(stage.y) * g_scale,
        stage.w * g_scale, stage.h * g_scale, g_cfg, g_walkCycle);

    const float row = stage.y + stage.h + 9;
    const Bounds transport{x + 13, row, 68, 29};
    const auto playback = Animate(&g_walkPlaying, Hover(transport));
    Rect(transport.x, row, transport.w, transport.h, Accent(static_cast<int>(18 + playback.hover * 30)), 6);
    if (g_walkPlaying) {
        Rect(transport.x + 10, row + 9, 3, 11, Accent(), 1);
        Rect(transport.x + 15, row + 9, 3, 11, Accent(), 1);
    } else {
        Tri(transport.x + 10, row + 8, transport.x + 10, row + 21, transport.x + 20, row + 14.5f, Accent());
    }
    StrongText(transport.x + 24, row + 6, g_walkPlaying ? "Pause" : "Play", Accent(), 0.76f);
    Add(transport, Kind::Toggle, &g_walkPlaying);

    const Bounds track{x + 97, row, width - 116, transport.h};
    const float marker = track.x + g_walkCycle * track.w;
    const auto scrub = Animate(&g_walkCycle, Hover(track) || g_slider == &g_walkCycle);
    Rect(track.x, row + 13.5f, track.w, 3, Border(), 1.5f);
    if (marker > track.x) Rect(track.x, row + 13.5f, marker - track.x, 3, Accent(), 1.5f);
    Icon(MenuIcons::Disc, marker, row + 15, 11 + 3 * scrub.hover, Accent());
    Add(track, Kind::Slider, &g_walkCycle, 0, 0, 1);
    float legendX = x + 17;
    if (g_cfg.espHealthBar) {
        Dot(legendX + 3, row + 48, 3, appearance::Hsv(115, 0.64f, IsLightTheme() ? 0.48f : 0.91f));
        Text(legendX + 12, row + 40, RR_S("Health"), Muted(), 0.75f);
        legendX += 58;
    }
    if (g_cfg.espArmorBar) {
        Dot(legendX + 3, row + 48, 3, IsLightTheme() ? Color(43, 122, 171) : Color(106, 192, 246));
        Text(legendX + 12, row + 40, RR_S("Armor"), Muted(), 0.75f);
        legendX += 54;
    }
    if (g_cfg.espInventoryValue) {
        Dot(legendX + 3, row + 48, 3, appearance::Rgb(92, 220, 152, 250));
        Text(legendX + 12, row + 40, RR_S("Value"), Muted(), 0.75f);
    }
    char time[32]{};
    std::snprintf(time, sizeof(time), "%.2f / 1.60 s", g_walkCycle * kWalkPeriodMs / 1000.0f);
    RightText(x + width - 14.0f, row + 39.0f, time, Muted(), 0.75f);
}

// Synthetic sample confined to the style preview.
void DrawTracePreview(Bounds view, float ageMs, float scale) {
    if (view.w < 32 || view.h < 32 || ageMs < 0 || ageMs >= g_cfg.tracerLifetimeMs) return;
    const float phase = ageMs / g_cfg.tracerLifetimeMs;
    const float travelMs = (std::min)(85.0f, g_cfg.tracerLifetimeMs * 0.25f);
    const float head = SmoothStep(0.2f + ageMs /
        (g_cfg.tracerRepeat ? (std::min)(travelMs, g_cfg.tracerIntervalMs * 0.7f) : travelMs));
    const float tail = SmoothStep((phase - 0.40f) / 0.65f);
    const float fade = 1 - SmoothStep((phase - 0.35f) / 0.65f);
    const float glow = g_cfg.tracerGlow * 0.01f;
    const float width = g_cfg.tracerWidth * scale;
    const float offset = g_cfg.tracerOrigin == 0 ? 0.4f : g_cfg.tracerOrigin == 1 ? 0.0f : -0.4f;
    const float cx = view.x + view.w * 0.5f, cy = view.y + view.h * 0.5f;
    const float dx = view.w * offset, dy = view.h * 0.40f;
    const float end = 1 - (std::min)(0.28f, 10 * scale / std::hypot(dx, dy));
    const float shift = g_cfg.tracerColorMode == 1 ? 0 : ageMs * 0.36f * g_cfg.tracerColorSpeed;
    const auto tint = [&](float t) {
        const float hue = g_cfg.tracerHue + shift + (g_cfg.tracerColorMode == 0 ? 360 * t : 0);
        const float alpha = fade * SmoothStep((t - tail) * 8);
        return appearance::Hsv(hue, 0.82f, 1, static_cast<int>(255 * alpha));
    };
    const float stop = head * end;
    if (stop <= tail) return;
    constexpr int steps = 48;
    float previous = tail;
    uint32_t color = tint(previous);
    for (int i = 1; i <= steps; ++i) {
        const float t = std::lerp(tail, stop, static_cast<float>(i) / steps);
        const auto next = tint(t);
        renderer::DrawGlowLine(cx + dx * (1 - previous), cy + dy * (1 - previous),
            cx + dx * (1 - t), cy + dy * (1 - t), width, color, next, glow);
        previous = t;
        color = next;
    }
    const float x = cx + dx * (1 - stop), y = cy + dy * (1 - stop);
    const int alpha = static_cast<int>(color >> 24);
    if (glow > 0) renderer::DrawCircleFilled(x, y, width * 1.8f,
        appearance::WithAlpha(color, static_cast<int>(alpha * glow * 0.4f)), 24);
    renderer::DrawCircleFilled(x, y, width * 0.72f, Color(248, 249, 255, alpha), 20);
}

void TracePage() {
    constexpr float lx = kLeft + 10, rx = kRight + 10, w = kCardWidth - 20;
    const char* colors[] = {"Rainbow", "Solid", "Color cycle"};
    const char* origins[] = {"Right", "Center", "Left"};
    Card(kLeft, 124, kCardWidth, 436, "Trace style");
    Choice(lx, 178, w, "Color mode", g_cfg.tracerColorMode, colors, 3);
    Slider(lx, 232, w, "Starting hue", g_cfg.tracerHue, 0, 360, " deg", 0);
    if (g_cfg.tracerColorMode != 1)
        Slider(lx, 295, w, "Color speed", g_cfg.tracerColorSpeed, 0, 3, " Hz", 2);
    else
        Rect(lx + 10, 300, w - 20, 20, appearance::Hsv(g_cfg.tracerHue, 0.82f, 1), 5);
    Slider(lx, 358, w, "Width", g_cfg.tracerWidth, 1, 8, " px", 1);
    Slider(lx, 421, w, "Lifetime", g_cfg.tracerLifetimeMs, 150, 2000, " ms", 0);
    Slider(lx, 484, w, "Glow", g_cfg.tracerGlow, 0, 100, "%", 0);

    Card(kRight, 124, kCardWidth, 436, "Preview");
    Toggle(kRight + kCardWidth - 129, 128, 119, "Animate", g_cfg.tracerEnabled);
    const Bounds stage{rx + 4, 179, w - 8, 177};
    RectGradV(stage.x, stage.y, stage.w, stage.h, Color(16, 18, 26), Color(39, 43, 58), 7);
    const float cx = stage.x + stage.w * 0.5f, cy = stage.y + stage.h * 0.5f;
    for (int i = -4; i <= 4; ++i) {
        Line(cx + i * 36, stage.y + 8, cx + i * 36, stage.y + stage.h - 8, Color(164, 181, 215, 18));
        if (std::abs(i) < 3)
            Line(stage.x + 8, cy + i * 36, stage.x + stage.w - 8, cy + i * 36, Color(164, 181, 215, 18));
    }
    const auto ink = Color(219, 224, 243, 210);
    for (float side : {-1.0f, 1.0f}) {
        Line(cx + side * 4, cy, cx + side * 9, cy, ink, 1.5f);
        Line(cx, cy + side * 4, cx, cy + side * 9, ink, 1.5f);
    }
    float ageMs = 0.30f * g_cfg.tracerLifetimeMs;
    if (g_cfg.tracerEnabled) {
        const float period = g_cfg.tracerRepeat ? g_cfg.tracerIntervalMs : g_cfg.tracerLifetimeMs + 160;
        g_tracePreviewPhase = std::fmod(g_tracePreviewPhase + g_frameMs / period, 1.0f);
        ageMs = g_tracePreviewPhase * period;
    }
    DrawTracePreview({g_x + stage.x * g_scale, g_y + DrawY(stage.y) * g_scale,
        stage.w * g_scale, stage.h * g_scale}, ageMs, g_scale);
    Choice(rx, 370, w, "Start side", g_cfg.tracerOrigin, origins, 3);
    Toggle(rx, 424, w, "Custom preview timing", g_cfg.tracerRepeat);
    if (g_cfg.tracerRepeat)
        Slider(rx, 484, w, "Preview interval", g_cfg.tracerIntervalMs, 60, 600, " ms", 0);
    else
        Wrapped(rx + 10, 480, w - 20, "The preview loops after each sample fades.", Muted(), 0.80f);
    Banner("Live traces", g_cfg.tracerEnabled
        ? "Real shot origin and impact data drive live bullet trails."
        : "Enable Animate to draw live bullet trails.");
}

void CargoFilterView() {
    const size_t totalCargos = world_esp::GetCargoCatalogCount();
    const size_t selectedCount = world_esp::CountSelectedCargoFilters(g_cfg);

    Card(kLeft, 124.0f, kContentWidth, 436.0f, RR_S("Cargo filter"));

    // Header actions
    Button(kContentRight - 96.0f, 130.0f, 82.0f, RR_S("Back"), Kind::CargoFilterClose, true, 0, 26.0f);
    Button(kContentRight - 166.0f, 130.0f, 62.0f, RR_S("All"), Kind::CargoFilterAll, false, 1, 26.0f);
    Button(kContentRight - 236.0f, 130.0f, 62.0f, RR_S("None"), Kind::CargoFilterNone, false, 0, 26.0f);

    char countMsg[64]{};
    std::snprintf(countMsg, sizeof(countMsg), "%zu / %zu active", selectedCount, totalCargos);
    RightStrong(kContentRight - 248.0f, 136.0f, countMsg,
        selectedCount > 0 ? Accent() : Color(235, 110, 110), 0.78f);

    // Filter toolbar: Event spawns pill + rarity quick-toggle pills + pagination
    float px = kLeft + 14.0f;
    {
        const Bounds evArea{px, 172.0f, 114.0f, 26.0f};
        const bool on = g_cfg.espCargoShowEventSpawns;
        const auto m = Animate(&g_cfg.espCargoShowEventSpawns, Hover(evArea), on);
        Rect(evArea.x, evArea.y, evArea.w, evArea.h,
            on ? Accent(28) : appearance::BlendOver(Accent(static_cast<int>(18 * m.hover)), Field()), 6.0f);
        Outline(evArea.x, evArea.y, evArea.w, evArea.h, on ? Accent(195) : Border(140), 6.0f);
        const float cbX = evArea.x + 7.0f, cbY = evArea.y + 6.0f;
        Rect(cbX, cbY, 14.0f, 14.0f, on ? Accent() : Field(), 3.0f);
        Outline(cbX, cbY, 14.0f, 14.0f, on ? Accent() : Border(155), 3.0f);
        if (on) Icon(MenuIcons::Check, cbX + 7.0f, cbY + 7.0f, 11.0f, OnAccent(Accent(), CardColor()));
        Text(evArea.x + 26.0f, evArea.y + 5.5f, RR_S("Events").c_str(), on ? TextColor() : Muted(), 0.74f);
        Add(evArea, Kind::Toggle, &g_cfg.espCargoShowEventSpawns);
        px += evArea.w + 8.0f;
    }

    for (uint8_t rarity = 0; rarity <= 6; ++rarity) {
        bool exists = false;
        for (size_t i = 0; i < totalCargos; ++i) {
            if (world_esp::GetCargoCatalogRarity(i) == rarity) { exists = true; break; }
        }
        if (!exists) continue;

        const char* rName = world_esp::CargoRarityName(rarity);
        const uint32_t rCol = world_esp::CargoRarityColorRgba(rarity);
        const float pw = (std::max)(66.0f, renderer::MeasureTextWidth(rName, 0.72f) + 22.0f);
        if (px + pw > kContentRight - 140.0f) break;

        const Bounds rArea{px, 172.0f, pw, 26.0f};
        const bool allOn = world_esp::HasAllRarityCargoSelected(g_cfg, rarity);
        const auto m = Animate(reinterpret_cast<const void*>(0xCF00ULL + rarity), Hover(rArea), allOn);
        Rect(rArea.x, rArea.y, rArea.w, rArea.h,
            allOn ? appearance::WithAlpha(rCol, 38) : appearance::BlendOver(Accent(static_cast<int>(16 * m.hover)), Field()), 6.0f);
        Outline(rArea.x, rArea.y, rArea.w, rArea.h,
            appearance::WithAlpha(rCol, allOn ? 210 : (m.hover > 0.05f ? 150 : 85)), 6.0f);
        Rect(rArea.x + 7.0f, rArea.y + 9.0f, 7.0f, 8.0f, appearance::WithAlpha(rCol, Opacity()), 2.0f);
        Text(rArea.x + 18.0f, rArea.y + 5.5f, rName,
            allOn ? TextColor() : Muted(), 0.72f);
        Add(rArea, Kind::CargoFilterRarity, nullptr, static_cast<int>(rarity));
        px += pw + 6.0f;
    }

    constexpr int kCols = 3;
    constexpr int kRows = 5;
    constexpr int kPerPage = kCols * kRows;
    const int pageCount = (std::max)(1, static_cast<int>((totalCargos + kPerPage - 1) / kPerPage));
    g_cargoFilterPage = std::clamp(g_cargoFilterPage, 0, pageCount - 1);

    Button(kContentRight - 40.0f, 172.0f, 26.0f, ">", Kind::CargoFilterPage, false, 1, 26.0f);
    Button(kContentRight - 134.0f, 172.0f, 26.0f, "<", Kind::CargoFilterPage, false, -1, 26.0f);
    char pageMsg[24]{};
    std::snprintf(pageMsg, sizeof(pageMsg), "%d / %d", g_cargoFilterPage + 1, pageCount);
    const float pmW = renderer::MeasureTextWidth(pageMsg, 0.76f);
    StrongText(kContentRight - 108.0f + (68.0f - pmW) * 0.5f, 177.5f, pageMsg, TextColor(), 0.76f);

    const int startIdx = g_cargoFilterPage * kPerPage;
    const int endIdx = (std::min)(static_cast<int>(totalCargos), startIdx + kPerPage);
    constexpr float kGridX = kLeft + 14.0f;
    constexpr float kGridY = 208.0f;
    constexpr float kGapX = 8.0f;
    constexpr float kGapY = 7.0f;
    constexpr float kTileW = (kContentWidth - 28.0f - kGapX * (kCols - 1)) / static_cast<float>(kCols);
    constexpr float kTileH = 58.0f;

    // Pass 1: containers, rarity accents, names, rarity labels, checkboxes
    for (int slot = 0; slot < (endIdx - startIdx); ++slot) {
        const size_t itemIdx = static_cast<size_t>(startIdx + slot);
        const int col = slot % kCols;
        const int row = slot / kCols;
        const float tx = kGridX + static_cast<float>(col) * (kTileW + kGapX);
        const float ty = kGridY + static_cast<float>(row) * (kTileH + kGapY);
        const Bounds area{tx, ty, kTileW, kTileH};
        const bool selected = world_esp::IsCargoCatalogSelected(g_cfg, itemIdx);
        const uint8_t rarity = world_esp::GetCargoCatalogRarity(itemIdx);
        const uint32_t rCol = world_esp::CargoRarityColorRgba(rarity);
        const bool hov = Hover(area);

        RectGradV(tx, ty, kTileW, kTileH,
            selected ? Accent(30) : (hov ? Accent(16) : Field()),
            selected ? Accent(12) : Field(), 6.0f);
        Outline(tx, ty, kTileW, kTileH,
            appearance::WithAlpha(rCol, selected ? 205 : (hov ? 150 : 75)), 6.0f, selected ? 1.25f : 1.0f);
        Rect(tx + 3.0f, ty + 8.0f, 3.0f, kTileH - 16.0f, appearance::WithAlpha(rCol, Opacity()), 1.5f);
        Rect(tx + 9.0f, ty + 8.0f, 42.0f, 42.0f, Color(14, 16, 24, Opacity(175)), 5.0f);

        Wrapped(tx + 57.0f, ty + 7.0f, kTileW - 86.0f, world_esp::GetCargoCatalogName(itemIdx),
            selected ? TextColor() : Muted(), 0.69f);
        Text(tx + 57.0f, ty + kTileH - 16.0f, world_esp::CargoRarityName(rarity),
            appearance::WithAlpha(rCol, Opacity(235)), 0.63f);

        const float cbX = tx + kTileW - 22.0f, cbY = ty + 21.0f;
        Rect(cbX, cbY, 15.0f, 15.0f, selected ? Accent() : Side(), 3.5f);
        Outline(cbX, cbY, 15.0f, 15.0f, selected ? Accent() : Border(140), 3.5f);
        if (selected) Icon(MenuIcons::Check, cbX + 7.5f, cbY + 7.5f, 11.0f, OnAccent(Accent(), CardColor()));

        Add(area, Kind::CargoFilterToggleItem, nullptr, static_cast<int>(itemIdx));
    }

    // Pass 2: cargo sprite atlas thumbnails
    for (int slot = 0; slot < (endIdx - startIdx); ++slot) {
        const size_t itemIdx = static_cast<size_t>(startIdx + slot);
        const int col = slot % kCols;
        const int row = slot / kCols;
        const float tx = kGridX + static_cast<float>(col) * (kTileW + kGapX);
        const float ty = kGridY + static_cast<float>(row) * (kTileH + kGapY);
        world_esp::DrawCargoIconByIndex(itemIdx, tx + 11.0f, ty + 10.0f, 38.0f, 38.0f);
    }

    if (totalCargos > 0) {
        char rangeMsg[64]{};
        std::snprintf(rangeMsg, sizeof(rangeMsg), "Showing %d-%d of %zu cargos", startIdx + 1, endIdx, totalCargos);
        Text(kLeft + 16.0f, 536.0f, rangeMsg, Muted(), 0.72f);
        RightStrong(kContentRight - 16.0f, 536.0f, RR_S("Click rarity chips or cards to toggle").c_str(), Muted(), 0.70f);
    }

    char summaryMsg[112]{};
    std::snprintf(summaryMsg, sizeof(summaryMsg),
        "%zu of %zu cargo types active  |  Event spawns: %s  (persisted in profile).",
        selectedCount, totalCargos, g_cfg.espCargoShowEventSpawns ? "Shown" : "Hidden");
    Banner(RR_S("Cargo visibility filter"), summaryMsg);
}

void WorldEspPage() {
    if (g_cargoFilterOpen) {
        CargoFilterView();
        return;
    }

    constexpr float cw = kCardWidth - 20.0f;
    Card(kLeft, 124.0f, kCardWidth, 436.0f, RR_S("Items & Cargo"));
    Card(kRight, 124.0f, kCardWidth, 436.0f, RR_S("Base Value & Stats"));

    Toggle(kLeft + 10.0f, 174.0f, cw, RR_S("World item ESP"), g_cfg.espItems);
    Toggle(kLeft + 10.0f, 212.0f, cw, RR_S("Item icon images"), g_cfg.espItemIcons);
    Slider(kLeft + 10.0f, 258.0f, cw, RR_S("Min item value"), g_cfg.espItemMinValue, 0.0f, 10000.0f, RR_S(" $"), 0);
    Toggle(kLeft + 10.0f, 322.0f, cw, RR_S("World cargo ESP"), g_cfg.espCargo);
    Toggle(kLeft + 10.0f, 360.0f, cw, RR_S("Cargo icon images"), g_cfg.espCargoIcons);
    Slider(kLeft + 10.0f, 410.0f, cw, RR_S("World ESP range"), g_cfg.espWorldMaxDistance, 50.0f, kEspDistanceLimitM, RR_S(" m"), 0);

    char filterBtn[64]{};
    std::snprintf(filterBtn, sizeof(filterBtn), "Cargo filter (%zu / %zu)",
        world_esp::CountSelectedCargoFilters(g_cfg), world_esp::GetCargoCatalogCount());
    Button(kLeft + 20.0f, 468.0f, cw - 20.0f, filterBtn, Kind::CargoFilterOpen, false, 0, 32.0f);
    Wrapped(kLeft + 20.0f, 510.0f, cw - 20.0f,
        RR_S("Displays world loot, rarity-colored cargo & custom filter selection."), Muted(), 0.72f);

    Toggle(kRight + 10.0f, 174.0f, cw, RR_S("Base value ESP"), g_cfg.espBases);
    Toggle(kRight + 10.0f, 212.0f, cw, RR_S("Hide empty plots"), g_cfg.espBasesHideEmpty);
    Slider(kRight + 10.0f, 258.0f, cw, RR_S("Base ESP range"), g_cfg.espBaseMaxDistance, 100.0f, kEspDistanceLimitM, RR_S(" m"), 0);
    Line(kRight + 20.0f, 330.0f, kRight + kCardWidth - 20.0f, 330.0f, Border(110));

    char buf[48]{};
    std::snprintf(buf, sizeof(buf), "%u", g_status.espWorldItemCount.load());
    Row(kRight + 10.0f, 348.0f, cw, RR_S("Tracked world items"), buf);
    std::snprintf(buf, sizeof(buf), "%u", g_status.espWorldCargoCount.load());
    Row(kRight + 10.0f, 384.0f, cw, RR_S("Tracked cargo crates"), buf);
    std::snprintf(buf, sizeof(buf), "%u", g_status.espBaseCount.load());
    Row(kRight + 10.0f, 420.0f, cw, RR_S("Tracked bases"), buf);
    Wrapped(kRight + 20.0f, 472.0f, cw - 20.0f,
        RR_S("Shows known value, dirty/clean tables, storage/racks/vehicles, defense points, and decoders per building."), Muted(), 0.74f);

    Banner(RR_S("World overlays"), g_status.hasLocalPlayer
        ? RR_S("World loot, cargo, and plot base breakdowns update live from match entities.")
        : RR_S("Enter a match to populate world loot, cargo, and plot base cards."));
}

void EspPage() {
    if (g_subpage == 1) {
        TracePage();
        return;
    }
    if (g_subpage == 2) {
        WorldEspPage();
        return;
    }
    constexpr float panel = 422.0f, col = 195.0f;
    constexpr float left = kLeft + 10, right = kLeft + 218;
    Card(kLeft, 124, panel, 436, RR_S("Display options"));
    Toggle(kLeft + panel - 129, 128, 119, RR_S("Enabled"), g_cfg.espEnabled);
    StrongText(left + 10, 174, RR_S("Character"), Muted(), 0.83f);
    StrongText(right + 10, 174, RR_S("Details"), Muted(), 0.83f);
    Toggle(left, 200, col, RR_S("Skeleton"), g_cfg.espSkeleton, true);
    Toggle(left, 232, col, RR_S("Bounding frame"), g_cfg.espBoxes, true);
    Toggle(left, 264, col, RR_S("Corner frame"), g_cfg.espCornerBox, true);
    Toggle(left, 296, col, RR_S("Health bar"), g_cfg.espHealthBar, true);
    Toggle(left, 328, col, RR_S("Armor bar"), g_cfg.espArmorBar, true);
    Toggle(left, 360, col, RR_S("Head dot"), g_cfg.espHeadDot, true);
    Toggle(left, 392, col, RR_S("Motion prediction"), g_cfg.espSmooth, true);
    Toggle(right, 200, col, RR_S("Role badge"), g_cfg.espRoleTag, true);
    Toggle(right, 232, col, RR_S("Distance"), g_cfg.espDistance, true);
    Toggle(right, 264, col, RR_S("Weapon icon"), g_cfg.espWeaponIcon, true);
    Toggle(right, 296, col, RR_S("Weapon name"), g_cfg.espWeaponName, true);
    Toggle(right, 328, col, RR_S("Inventory value"), g_cfg.espInventoryValue, true);
    Toggle(right, 360, col, RR_S("Snaplines"), g_cfg.espSnaplines, true);
    Toggle(right, 392, col, RR_S("Center reticle"), g_cfg.drawCrosshair, true);
    Toggle(right, 424, col, RR_S("Hide allies"), g_cfg.espHideTeammates, true);
    Line(kLeft + 20, 463, kLeft + panel - 20, 463, Border(110));
    Slider(left, 480, col, RR_S("Line weight"), g_cfg.espLineThickness, 0.5f, 5.0f, RR_S(" px"), 2);
    Slider(right, 480, col, RR_S("Sight range"), g_cfg.espMaxDistance, 30.0f, kEspDistanceLimitM, RR_S(" m"), 0);
    Button(kLeft + 20, 522, panel - 40, RR_S("Edit overlay style"), Kind::EspStyle, false, 0, 28);
    constexpr float previewX = kLeft + panel + 14.0f;
    WalkPreview(previewX, kContentRight - previewX);

    char title[96]{};
    std::snprintf(title, sizeof(title), RR_S("%d tracked  /  %u rendered  /  %u skeletons"),
        g_status.espEntityCount, g_status.espRenderedCount.load(), g_status.espSkeletonCount.load());
    Banner(g_status.hasLocalPlayer ? title : RR_S("Previewing sample character").c_str(),
        !g_status.hasLocalPlayer ? g_status.playerBindingStatus.load(std::memory_order_acquire)
        : g_status.espCameraSynchronized.load()
            ? RR_S("Pose and projection synchronized at active viewpoint render.").c_str()
            : RR_S("Local actor resolved; waiting for active view capture.").c_str());
}

void MovementPage() {
    constexpr float cw = kCardWidth - 20.0f;
    Card(kLeft, 124.0f, kCardWidth, 436.0f, RR_S("Noclip & traversal"));
    Card(kRight, 124.0f, kCardWidth, 436.0f, RR_S("Speed & anchors"));
    Toggle(kLeft + 10.0f, 168.0f, cw, RR_S("Enable noclip"), g_cfg.noclipEnabled);
    Toggle(kLeft + 10.0f, 204.0f, cw, RR_S("Fly mode"), g_cfg.noclipFlyMode);
    Toggle(kLeft + 10.0f, 240.0f, cw, RR_S("Server sync steering"), g_cfg.noclipServerSync);
    Toggle(kLeft + 10.0f, 276.0f, cw, RR_S("Sync to server on disable"), g_cfg.noclipSyncOnDisable);
    Toggle(kLeft + 10.0f, 312.0f, cw, RR_S("Pass through walls"), g_cfg.noclipThroughWalls);
    Toggle(kLeft + 10.0f, 348.0f, cw, RR_S("Pass through doors"), g_cfg.noclipThroughDoors);
    Toggle(kLeft + 10.0f, 384.0f, cw, RR_S("Disable trigger contacts"), g_cfg.disableTriggerContacts);
    Toggle(kLeft + 10.0f, 420.0f, cw, RR_S("Zero gravity in noclip"), g_cfg.zeroGravityInNoclip);
    Toggle(kLeft + 10.0f, 456.0f, cw, RR_S("Suppress reconciliation"), g_cfg.suppressReconciliation);
    Toggle(kLeft + 10.0f, 492.0f, cw, RR_S("Suppress interpolation"), g_cfg.suppressPositionOffsetLerp);

    Slider(kRight + 10.0f, 172.0f, cw, RR_S("Travel speed"), g_cfg.flySpeed, 2.0f, 60.0f, RR_S(" m/s"), 1);
    Slider(kRight + 10.0f, 238.0f, cw, RR_S("Sprint multiplier"), g_cfg.fastMultiplier, 1.0f, 5.0f, "x", 1);
    Button(kRight + 20.0f, 310.0f, cw - 20.0f, RR_S("Sync to server position"), Kind::SyncServer, true, 0, 34.0f);
    Button(kRight + 20.0f, 352.0f, cw - 20.0f, RR_S("Save current anchor"), Kind::SaveAnchor, false, 0, 34.0f);
    Button(kRight + 20.0f, 394.0f, cw - 20.0f, RR_S("Return to saved anchor"), Kind::ReturnAnchor, false, 0, 34.0f);
    Button(kRight + 20.0f, 436.0f, cw - 20.0f, RR_S("Toggle local safe-door preview"), Kind::SafeDoor, false, 0, 34.0f);

    char syncLabel[48]{};
    uint32_t syncColor = Muted();
    if (!g_status.hasServerPos) {
        std::snprintf(syncLabel, sizeof(syncLabel), RR_S("WAITING"));
    } else if (g_status.serverBlocked) {
        std::snprintf(syncLabel, sizeof(syncLabel), RR_S("BLOCKED (%.1fm)"), g_status.serverDesyncDist);
        syncColor = Color(248, 113, 113);
    } else if (g_status.serverDesyncDist > 1.25f) {
        std::snprintf(syncLabel, sizeof(syncLabel), RR_S("CATCHING UP (%.1fm)"), g_status.serverDesyncDist);
        syncColor = Color(250, 194, 84);
    } else {
        std::snprintf(syncLabel, sizeof(syncLabel), RR_S("IN SYNC"));
        syncColor = Accent();
    }
    Row(kRight + 10.0f, 488.0f, cw, RR_S("Server sync"), syncLabel, syncColor);
    Row(kRight + 10.0f, 520.0f, cw, RR_S("Saved anchor"), g_status.hasSavedAnchor ? RR_S("SET").c_str() : RR_S("NONE").c_str(),
        g_status.hasSavedAnchor ? Accent() : Muted());

    char moveDetail[160]{};
    std::snprintf(moveDetail, sizeof(moveDetail), RR_S("Main loop %s  |  Collision %s  |  Prediction %s"),
        g_status.unityUpdateHookActive ? RR_S("CONNECTED").c_str() : RR_S("WAITING").c_str(),
        g_status.broadPhaseHooksActive ? RR_S("CONNECTED").c_str() : (g_cfg.protectedLaunch && g_cfg.lazyNoclipHooks ? RR_S("STANDBY").c_str() : RR_S("WAITING").c_str()),
        g_status.reconcilHooksActive ? RR_S("CONNECTED").c_str() : (g_cfg.protectedLaunch && g_cfg.lazyNoclipHooks ? RR_S("STANDBY").c_str() : RR_S("WAITING").c_str()));
    Banner(g_cfg.noclipEnabled ? RR_S("Noclip active").c_str() : RR_S("Movement ready").c_str(),
        !g_status.hasLocalPlayer ? g_status.playerBindingStatus.load(std::memory_order_acquire) : moveDetail,
        (g_status.unityUpdateHookActive && (g_status.broadPhaseHooksActive || (g_cfg.protectedLaunch && g_cfg.lazyNoclipHooks)))
            ? Accent() : Color(250, 194, 84));
}

void Preview() {
    const float x = kRight + 20.0f, y = 368.0f, w = kCardWidth - 40.0f, h = 176.0f;
    Text(x, y - 23.0f, "Pose preview", Muted(), 0.80f);
    Rect(x, y, w, h, IsLightTheme() ? Color(18, 22, 32) : Side(), 6.0f);
    Outline(x, y, w, h, Border(150), 6.0f);
    esp_visuals::DrawPreview(g_x + x * g_scale, g_y + DrawY(y) * g_scale, w * g_scale, h * g_scale, g_cfg);
}

void AppearancePage() {
    const char* tabs[] = {"Interface", "Visual styling", "Rendering"};
    Tabs(tabs, 3);
    constexpr float cw = kCardWidth - 20.0f;
    Card(kLeft, 164.0f, kCardWidth, 396.0f,
         g_subpage == 0 ? "Color & accent" : g_subpage == 1 ? "Role palette" : "Geometry");
    Card(kRight, 164.0f, kCardWidth, 396.0f,
         g_subpage == 0 ? "Layout & HUD" : g_subpage == 1 ? "Lines & preview" : "Equipment & labels");
    if (g_subpage == 0) {
        const char* themes[] = {"Ink", "Graphite", "Paper"};
        const char* accents[] = {"Teal", "Cyan", "Violet", "Amber", "Rose", "Custom HSV"};
        Choice(kLeft + 10.0f, 212.0f, cw, "Surface theme", g_cfg.uiTheme, themes, 3);
        Choice(kLeft + 10.0f, 274.0f, cw, "Accent color", g_cfg.uiAccentPreset, accents, 6);
        Slider(kLeft + 10.0f, 344.0f, cw, "Custom hue", g_cfg.uiAccentHue, 0.0f, 360.0f, " deg", 0);
        Slider(kLeft + 10.0f, 410.0f, cw, "Custom saturation", g_cfg.uiAccentSaturation, 0.0f, 1.0f, "", 2);
        Slider(kLeft + 10.0f, 476.0f, cw, "Custom brightness", g_cfg.uiAccentValue, 0.0f, 1.0f, "", 2);

        Slider(kRight + 10.0f, 216.0f, cw, "Panel opacity", g_cfg.uiOpacity, 0.4f, 1.0f, "", 2);
        Slider(kRight + 10.0f, 286.0f, cw, "Interface scale", g_cfg.uiScale, 0.7f, 1.6f, "x", 2);
        Slider(kRight + 10.0f, 356.0f, cw, "Corner radius", g_cfg.uiCornerRadius, 0.0f, 20.0f, " px", 0);
        Toggle(kRight + 10.0f, 434.0f, cw, "Show compact status HUD", g_cfg.showHudWatermark);
        Wrapped(kRight + 20.0f, 492.0f, cw - 20.0f, "The panel adapts automatically to fit any resolution.", Muted(), 0.75f);
    } else if (g_subpage == 1) {
        Toggle(kLeft + 10.0f, 210.0f, cw, "Use custom role colors", g_cfg.espCustomColors);
        Slider(kLeft + 10.0f, 268.0f, cw, "Neutral character hue", g_cfg.espNeutralHue, 0.0f, 360.0f, " deg", 0);
        Slider(kLeft + 10.0f, 334.0f, cw, "Party and clan hue", g_cfg.espAllyHue, 0.0f, 360.0f, " deg", 0);
        Slider(kLeft + 10.0f, 400.0f, cw, "Police hue", g_cfg.espPoliceHue, 0.0f, 360.0f, " deg", 0);
        Slider(kLeft + 10.0f, 466.0f, cw, "Criminal hue", g_cfg.espCriminalHue, 0.0f, 360.0f, " deg", 0);

        Slider(kRight + 10.0f, 214.0f, cw, RR_S("Skeleton line weight"), g_cfg.espLineThickness, 0.5f, 5.0f, RR_S(" px"), 2);
        Slider(kRight + 10.0f, 280.0f, cw, "Label scale", g_cfg.espTextScale, 0.5f, 1.5f, "x", 2);
        Preview();
    } else {
        Toggle(kLeft + 10.0f, 210.0f, cw, RR_S("Outline geometry"), g_cfg.espOutline);
        Toggle(kLeft + 10.0f, 248.0f, cw, RR_S("Avoid overlapping labels"), g_cfg.espDeclutter);
        Toggle(kLeft + 10.0f, 286.0f, cw, RR_S("Hide dead characters"), g_cfg.espHideDead);
        Toggle(kLeft + 10.0f, 324.0f, cw, RR_S("Show health numbers"), g_cfg.espHealthNumbers);
        Slider(kLeft + 10.0f, 384.0f, cw, RR_S("Frame line weight"), g_cfg.espBoxThickness, 0.5f, 3.0f, RR_S(" px"), 2);
        Slider(kLeft + 10.0f, 462.0f, cw, RR_S("Skeleton opacity"), g_cfg.espSkeletonOpacity, 0.1f, 1.0f, "", 2);

        Toggle(kRight + 10.0f, 210.0f, cw, RR_S("Show weapon variant"), g_cfg.espWeaponTier);
        Slider(kRight + 10.0f, 276.0f, cw, RR_S("Weapon icon scale"), g_cfg.espWeaponScale, 0.5f, 1.5f, "x", 2);
        Slider(kRight + 10.0f, 354.0f, cw, RR_S("Label background opacity"), g_cfg.espLabelOpacity, 0.0f, 1.0f, "", 2);
        Wrapped(kRight + 20.0f, 444.0f, cw - 20.0f, RR_S("Preview renders through the exact live overlay pipeline and installed weapon atlas."), Muted(), 0.76f);
    }
    Banner(RR_S("Appearance"), RR_S("Changes apply live. Save a profile to persist between sessions."));
}

void ProfilesPage() {
    Card(kLeft, 124.0f, 260.0f, 436.0f, "Configurations");
    for (int i = 0; i < settings::kSlotCount; ++i) {
        const Bounds r{kLeft + 12.0f, 178.0f + static_cast<float>(i) * 86.0f, 236.0f, 72.0f};
        const bool active = (g_profile == i);
        const bool hov = Hover(r);
        RectGradV(r.x, r.y, r.w, r.h,
            active ? Accent(34) : (hov ? Accent(16) : Field()),
            active ? Accent(14) : Field(), 8.0f);
        Outline(r.x, r.y, r.w, r.h, active ? Accent(165) : (hov ? Accent(95) : Border(125)), 8.0f);
        if (active) Rect(r.x + 2.0f, r.y + 14.0f, 3.0f, r.h - 28.0f, Accent(), 1.5f);
        StrongText(r.x + 16.0f, r.y + 14.0f, settings::GetSlotName(i), active ? Accent() : TextColor(), 0.90f);
        Text(r.x + 16.0f, r.y + 40.0f, i == 0 ? "Auto-loaded at startup" : "Manual save & load", Muted(), 0.71f);
        Add(r, Kind::Profile, nullptr, i);
    }
    const float rx = kLeft + 278.0f;
    const float rw = kContentRight - rx;
    Card(rx, 124.0f, rw, 436.0f, "Manage profile");
    StrongText(rx + 20.0f, 182.0f, settings::GetSlotName(g_profile), TextColor(), 1.24f);
    Wrapped(rx + 20.0f, 224.0f, rw - 40.0f, "Save targeting, visuals, movement, tools, bindings, and appearance together into a local INI slot.", Muted(), 0.80f);
    Button(rx + 20.0f, 308.0f, rw - 40.0f, "Save current choices", Kind::Save, true, 0, 38.0f);
    Button(rx + 20.0f, 360.0f, rw - 40.0f, "Load selected profile", Kind::Load, false, 0, 38.0f);
    Button(rx + 20.0f, 412.0f, rw - 40.0f, "Reset configurable defaults", Kind::Reset, false, 0, 38.0f);
    Text(rx + 20.0f, 486.0f, "Stored locally", Muted(), 0.72f);

    const auto status = settings::GetStatus();
    Banner(status.success ? "Profile storage" : "Profile action failed",
        status.message.empty() ? "Save Default to auto-load your preferred setup." : status.message.c_str(),
        status.success ? Accent() : Color(250, 194, 84));
}

void ToolsPage() {
    constexpr float cw = kCardWidth - 20.0f;
    const auto diagnostic = tools::GetDiagnostics();
    Card(kLeft, 124.0f, kCardWidth, 436.0f, "Container contents");
    Card(kRight, 124.0f, kCardWidth, 436.0f, "Runtime diagnostics");
    Toggle(kLeft + 10.0f, 174.0f, cw, "Instant visual reveal", g_cfg.instantLootReveal);
    Toggle(kLeft + 10.0f, 214.0f, cw, "Top-left item $ value", g_cfg.revealShowItemValue);
    Wrapped(kLeft + 20.0f, 260.0f, cw - 20.0f, "Hides the black cover visually while keeping all reveal timers and animations untouched.", Muted(), 0.78f);
    Toggle(kLeft + 10.0f, 362.0f, cw, "360 spin", g_cfg.characterModelSpin);
    Wrapped(kLeft + 20.0f, 412.0f, cw - 20.0f, "Continuously spins the replacement character model at the chosen rate. The original character is unaffected.", Muted(), 0.76f);
    Slider(kLeft + 10.0f, 466.0f, cw, "360 spin speed", g_cfg.characterModelSpinSpeed, 0.1f, 5.0f, " rev/s", 2);

    Row(kRight + 10.0f, 184.0f, cw, "Visual reveal hook", diagnostic.hooked ? "CONNECTED" : "WAITING",
        diagnostic.hooked ? Accent() : Muted());
    char count[48]{};
    std::snprintf(count, sizeof(count), "%llu", static_cast<unsigned long long>(diagnostic.callbacks));
    Row(kRight + 10.0f, 226.0f, cw, "Callbacks", count);
    std::snprintf(count, sizeof(count), "%llu", static_cast<unsigned long long>(diagnostic.revealed));
    Row(kRight + 10.0f, 268.0f, cw, "Items previewed", count);
    std::snprintf(count, sizeof(count), "%llu", static_cast<unsigned long long>(diagnostic.failures));
    Row(kRight + 10.0f, 310.0f, cw, "Unavailable / invalid", count);
    Row(kRight + 10.0f, 352.0f, cw, "Feature state", (g_cfg.instantLootReveal || g_cfg.revealShowItemValue) ? "ENABLED" : "DISABLED",
        (g_cfg.instantLootReveal || g_cfg.revealShowItemValue) ? Accent() : Muted());

    Banner(tools::StateName(diagnostic.state),
        "Visual-only overlay: zero changes to game reveal timers or animations.",
        diagnostic.hooked ? Accent() : Muted());
}

void ModelsPage() {
    const char* tabs[] = {"Own character", "Garamaraman", "Tung tung tung sahur"};
    Tabs(tabs, 3);
    const int selection = std::clamp(g_subpage, 0, models::kSelectionCount - 1);
    const auto diagnostic = models::GetDiagnostics();
    constexpr float cw = kCardWidth - 20.0f;

    Card(kLeft, 164.0f, kCardWidth, 396.0f, "Model slot");
    Card(kRight, 164.0f, kCardWidth, 396.0f, "Swap runtime");

    Row(kLeft + 10.0f, 212.0f, cw, "Selected tab", models::SelectionName(selection),
        selection == 0 ? Muted() : Accent());
    Row(kLeft + 10.0f, 254.0f, cw, "Scope", selection == 0 ? "GAME DEFAULT" : "LOCAL VISUAL ONLY");
    Row(kLeft + 10.0f, 296.0f, cw, "Model height", selection == 0 ? "-" : selection == 1 ? "1.90 m" : "1.85 m");
    const bool selectionReady = selection > 0 && diagnostic.assetsReady;
    Row(kLeft + 10.0f, 338.0f, cw, "Baked assets",
        selection == 0 ? "NOT USED" : selectionReady ? "READY" : "BUILT ON FIRST USE",
        selectionReady ? Accent() : Muted());
    Wrapped(kLeft + 20.0f, 392.0f, cw - 20.0f, models::SelectionSummary(selection), Muted(), 0.76f);
    Wrapped(kLeft + 20.0f, 486.0f, cw - 20.0f, selection == 0
        ? "Click a model tab above to replace your character. The original renderers come back on this tab."
        : "Tabs switch the character model live. The original renderers stay hidden only while a model tab is active.",
        Muted(), 0.72f);

    char value[48]{};
    Row(kRight + 10.0f, 212.0f, cw, "State", models::StateName(diagnostic.state),
        diagnostic.state == models::State::Active ? Accent() : Muted());
    std::snprintf(value, sizeof(value), "%d / %d", diagnostic.selection, models::kSelectionCount - 1);
    Row(kRight + 10.0f, 254.0f, cw, "Selected model", value);
    std::snprintf(value, sizeof(value), "%u", diagnostic.partsShown);
    Row(kRight + 10.0f, 296.0f, cw, "Model parts shown", value);
    std::snprintf(value, sizeof(value), "%u", diagnostic.renderersHidden);
    Row(kRight + 10.0f, 338.0f, cw, "Renderers hidden", value);
    Row(kRight + 10.0f, 380.0f, cw, "Game character",
        g_status.hasLocalPlayer ? (g_status.battleCharacter ? "RESOLVED" : "WAITING") : "STANDBY",
        g_status.hasLocalPlayer && g_status.battleCharacter ? Accent() : Muted());
    Wrapped(kRight + 20.0f, 430.0f, cw - 20.0f,
        "The swap is client-side: your view of your character uses the baked model while the server and other users keep the normal one. Save the profile to keep the selected tab.", Muted(), 0.74f);

    Banner(models::StateName(diagnostic.state), diagnostic.detail,
        diagnostic.state == models::State::Active ? Accent() : Muted());
}

int& SkinSlotForCategory(skinchanger::Category cat) {
    switch (cat) {
        case skinchanger::Category::Masks: return g_cfg.skinMaskIndex;
        case skinchanger::Category::CostumesMale: return g_cfg.skinBodyIndex;
        case skinchanger::Category::CostumesFemale: return g_cfg.skinFBodyIndex;
        case skinchanger::Category::Bags: return g_cfg.skinBagIndex;
    }
    return g_cfg.skinMaskIndex;
}

void DrawSkinAtlasTile(const uint32_t* atlasPixels, uint32_t atlasW, uint32_t atlasH,
                       const skinchanger::ItemInfo* item, float x, float y, float w, float h) {
    if (!atlasPixels || !item || atlasW == 0 || atlasH == 0) return;
    const float srcW = (item->u1 - item->u0) * static_cast<float>(atlasW);
    const float srcH = (item->v1 - item->v0) * static_cast<float>(atlasH);
    float drawW = w;
    float drawH = h;
    float drawX = x;
    float drawY = y;
    if (srcW > 0.0f && srcH > 0.0f && w > 0.0f && h > 0.0f) {
        const float fit = (std::min)(w / srcW, h / srcH);
        drawW = srcW * fit;
        drawH = srcH * fit;
        drawX = x + (w - drawW) * 0.5f;
        drawY = y + (h - drawH) * 0.5f;
    }
    renderer::DrawImageRgba(atlasPixels, static_cast<int>(atlasW), static_cast<int>(atlasH),
        g_x + drawX * g_scale, g_y + DrawY(drawY) * g_scale, drawW * g_scale, drawH * g_scale,
        item->u0, item->v0, item->u1, item->v1, Color(255, 255, 255, Opacity()));
}

void SkinsPage() {
    char t0[32]{}, t1[32]{}, t2[32]{}, t3[32]{};
    std::snprintf(t0, sizeof(t0), "Masks (%zu)", skinchanger::GetCategoryCount(skinchanger::Category::Masks));
    std::snprintf(t1, sizeof(t1), "Costumes M (%zu)", skinchanger::GetCategoryCount(skinchanger::Category::CostumesMale));
    std::snprintf(t2, sizeof(t2), "Costumes F (%zu)", skinchanger::GetCategoryCount(skinchanger::Category::CostumesFemale));
    std::snprintf(t3, sizeof(t3), "Bags (%zu)", skinchanger::GetCategoryCount(skinchanger::Category::Bags));
    const char* tabs[] = {t0, t1, t2, t3};
    Tabs(tabs, 4);

    const int catRaw = std::clamp(g_subpage, 0, 3);
    const auto category = static_cast<skinchanger::Category>(catRaw);
    const int total = static_cast<int>(skinchanger::GetCategoryCount(category));
    constexpr int kCols = 3, kRows = 4, kPerPage = kCols * kRows;
    const int pageCount = (std::max)(1, (total + kPerPage - 1) / kPerPage);
    int& page = g_skinPages[static_cast<size_t>(catRaw)];
    page = std::clamp(page, 0, pageCount - 1);

    constexpr float kGridCardW = 474.0f;
    constexpr float kRightX = kLeft + kGridCardW + 12.0f;
    constexpr float kRightW = kContentRight - kRightX;
    Card(kLeft, 162.0f, kGridCardW, 398.0f, "Catalog");
    Card(kRightX, 162.0f, kRightW, 398.0f, RR_S("Selected skin").c_str());

    // Compact page selector in top-right of the gallery card header.
    const Bounds prevBtn{kLeft + 332.0f, 170.0f, 26.0f, 24.0f};
    const Bounds nextBtn{kLeft + 432.0f, 170.0f, 26.0f, 24.0f};
    const auto drawPageBtn = [&](Bounds b, const char* sym, int delta) {
        const bool hov = Hover(b);
        Rect(b.x, b.y, b.w, b.h, hov ? Accent(38) : Field(), 5.0f);
        Outline(b.x, b.y, b.w, b.h, hov ? Accent(175) : Border(140), 5.0f);
        StrongText(b.x + (b.w - renderer::MeasureTextWidth(sym, 0.80f)) * 0.5f, b.y + 4.5f, sym,
            hov ? Accent() : TextColor(), 0.80f);
        Add(b, Kind::SkinPage, nullptr, delta);
    };
    drawPageBtn(prevBtn, "<", -1);
    char pageText[32]{};
    std::snprintf(pageText, sizeof(pageText), "%d / %d", page + 1, pageCount);
    const float ptW = renderer::MeasureTextWidth(pageText, 0.76f);
    StrongText(kLeft + 362.0f + (66.0f - ptW) * 0.5f, 175.0f, pageText, Muted(), 0.76f);
    drawPageBtn(nextBtn, ">", 1);

    uint32_t atlasW = 0, atlasH = 0;
    const uint32_t* atlasPixels = skinchanger::GetPreviewAtlasPixels(&atlasW, &atlasH);
    const int activeIdx = SkinSlotForCategory(category);
    const int startIdx = page * kPerPage;
    const int endIdx = (std::min)(total, startIdx + kPerPage);

    constexpr float kTileW = 144.0f, kTileH = 74.0f, kGap = 9.0f;
    constexpr float kStartX = kLeft + 12.0f, kStartY = 212.0f;

    // Pass 1: card containers, selection borders, rarity accents, and labels.
    for (int slot = 0; slot < (endIdx - startIdx); ++slot) {
        const int itemIdx = startIdx + slot;
        const auto* item = skinchanger::GetCategoryItem(category, itemIdx);
        if (!item) continue;
        const int col = slot % kCols;
        const int row = slot / kCols;
        const float tx = kStartX + static_cast<float>(col) * (kTileW + kGap);
        const float ty = kStartY + static_cast<float>(row) * (kTileH + kGap);
        const Bounds area{tx, ty, kTileW, kTileH};
        const bool selected = (itemIdx == activeIdx);
        const bool hov = Hover(area);
        const uint32_t rarityCol = skinchanger::RarityColorRgba(item->rarity);
        const uint32_t rarityBorder = appearance::WithAlpha(rarityCol, selected ? 225 : (hov ? 165 : 95));

        RectGradV(tx, ty, kTileW, kTileH,
            selected ? Accent(38) : (hov ? Accent(18) : Field()),
            selected ? Accent(16) : Field(), 7.0f);
        Outline(tx, ty, kTileW, kTileH, selected ? Accent(215) : rarityBorder, 7.0f, selected ? 1.4f : 1.0f);
        Rect(tx + 3.0f, ty + 10.0f, 3.0f, kTileH - 20.0f, appearance::WithAlpha(rarityCol, Opacity()), 1.5f);
        Rect(tx + 9.0f, ty + 11.0f, 52.0f, 52.0f, Color(14, 16, 24, Opacity(165)), 6.0f);

        Wrapped(tx + 67.0f, ty + 12.0f, kTileW - 73.0f, item->name, selected ? Accent() : TextColor(), 0.70f);
        Text(tx + 67.0f, ty + kTileH - 19.0f, skinchanger::RarityName(item->rarity),
            appearance::WithAlpha(rarityCol, Opacity(225)), 0.65f);
        Add(area, Kind::SkinSelect, nullptr, itemIdx);
    }

    // Pass 2: icon quads drawn sequentially so every thumbnail shares one atlas batch.
    for (int slot = 0; slot < (endIdx - startIdx); ++slot) {
        const int itemIdx = startIdx + slot;
        const auto* item = skinchanger::GetCategoryItem(category, itemIdx);
        if (!item) continue;
        const int col = slot % kCols;
        const int row = slot / kCols;
        const float tx = kStartX + static_cast<float>(col) * (kTileW + kGap);
        const float ty = kStartY + static_cast<float>(row) * (kTileH + kGap);
        DrawSkinAtlasTile(atlasPixels, atlasW, atlasH, item, tx + 11.0f, ty + 13.0f, 48.0f, 48.0f);
    }

    if (total > 0) {
        char rangeMsg[48]{};
        std::snprintf(rangeMsg, sizeof(rangeMsg), "Showing %d-%d of %d items", startIdx + 1, endIdx, total);
        Text(kLeft + 14.0f, 538.0f, rangeMsg, Muted(), 0.72f);
    }

    // Right inspector: master switch, active preview icon, options, and reset buttons.
    const float rPadW = kRightW - 20.0f;
    Toggle(kRightX + 10.0f, 208.0f, rPadW, RR_S("Enable skins"), g_cfg.skinChangerEnabled);

    const Bounds showcase{kRightX + 14.0f, 248.0f, kRightW - 28.0f, 122.0f};
    const auto* previewItem = activeIdx >= 0 ? skinchanger::GetCategoryItem(category, activeIdx) : nullptr;
    const uint32_t previewRarity = previewItem ? skinchanger::RarityColorRgba(previewItem->rarity) : Border(140);
    RectGradV(showcase.x, showcase.y, showcase.w, showcase.h, Field(), Side(), 8.0f);
    Outline(showcase.x, showcase.y, showcase.w, showcase.h, appearance::WithAlpha(previewRarity, Opacity(previewItem ? 185 : 95)), 8.0f);
    if (previewItem) {
        Rect(showcase.x + 10.0f, showcase.y + 17.0f, 88.0f, 88.0f, Color(16, 18, 28, Opacity(225)), 7.0f);
        DrawSkinAtlasTile(atlasPixels, atlasW, atlasH, previewItem,
            showcase.x + 12.0f, showcase.y + 19.0f, 84.0f, 84.0f);
        Wrapped(showcase.x + 104.0f, showcase.y + 18.0f, showcase.w - 114.0f, previewItem->name, TextColor(), 0.79f);
        StrongText(showcase.x + 104.0f, showcase.y + 72.0f, skinchanger::RarityName(previewItem->rarity),
            appearance::WithAlpha(previewRarity, Opacity()), 0.74f);
        Text(showcase.x + 104.0f, showcase.y + 92.0f, RR_S("Client-sided").c_str(), Accent(), 0.68f);
    } else {
        StrongText(showcase.x + 14.0f, showcase.y + 38.0f, RR_S("Default appearance").c_str(), Muted(), 0.86f);
        Wrapped(showcase.x + 14.0f, showcase.y + 64.0f, showcase.w - 28.0f,
            RR_S("Select any item card on the left to equip locally."), Muted(), 0.72f);
    }

    Toggle(kRightX + 10.0f, 378.0f, rPadW, RR_S("Pair M/F costumes"), g_cfg.skinPairCostumes, true);
    Toggle(kRightX + 10.0f, 411.0f, rPadW, RR_S("Force show mask"), g_cfg.skinForceShowMask, true);
    Toggle(kRightX + 10.0f, 444.0f, rPadW, RR_S("Force show bag"), g_cfg.skinForceShowBag, true);

    const float halfBtnW = (kRightW - 36.0f) * 0.5f;
    Button(kRightX + 14.0f, 486.0f, halfBtnW, "Default slot", Kind::SkinClearSlot, false, 0, 32.0f);
    Button(kRightX + 22.0f + halfBtnW, 486.0f, halfBtnW, "Reset all", Kind::SkinResetAll, false, 0, 32.0f);

    auto diag = skinchanger::GetDiagnostics();
    if (!diag.atlasReady && !atlasPixels) {
        diag.detail = "Preview atlas unavailable. Use the current DLL build.";
    } else if (!atlasPixels) {
        diag.detail = "Preview atlas could not be decoded.";
    } else if (diag.atlasReady && renderer::ImageUploadFailureCount() != 0) {
        diag.detail = "Preview atlas decoded, but GPU texture upload failed.";
    }
    char resolvedBuf[64]{};
    std::snprintf(resolvedBuf, sizeof(resolvedBuf), "Hooks %s  |  Hit %llu",
        diag.hooked ? "OK" : "IDLE", static_cast<unsigned long long>(diag.hookHits));
    Text(kRightX + 16.0f, 532.0f, resolvedBuf, diag.hooked ? Accent() : Muted(), 0.72f);

    Banner(skinchanger::StateName(diag.state), diag.detail,
        diag.state == skinchanger::State::Active ? Accent() : (diag.hooked ? Accent(180) : Muted()));
}

void SystemPage() {
    const char* tabs[] = {"Keybinds", "Runtime", "Advanced"};
    Tabs(tabs, 3);
    constexpr float cw = kCardWidth - 20.0f;
    Card(kLeft, 164.0f, kCardWidth, 396.0f,
         g_subpage == 0 ? "Keybinds" : g_subpage == 1 ? "Runtime" : "Hook strategy");
    Card(kRight, 164.0f, kCardWidth, 396.0f,
         g_subpage == 0 ? "Recovery & unload" : g_subpage == 1 ? "Render pipeline" : "Session status");
    if (g_subpage == 0) {
        Bind(kLeft + 10.0f, 214.0f, cw, RR_S("Open / close menu"), g_cfg.toggleMenuKey);
        Bind(kLeft + 10.0f, 276.0f, cw, RR_S("Toggle noclip"), g_cfg.toggleNoclipKey);
        Bind(kLeft + 10.0f, 338.0f, cw, RR_S("Save anchor"), g_cfg.saveAnchorKey);
        Bind(kLeft + 10.0f, 400.0f, cw, RR_S("Return to anchor"), g_cfg.returnAnchorKey);

        Bind(kRight + 10.0f, 214.0f, cw, RR_S("Unload features"), g_cfg.unloadKey);
        Wrapped(kRight + 20.0f, 286.0f, cw - 20.0f, RR_S("Menu and unload shortcuts accept keyboard keys only. Escape cancels capture. F4 always toggles the panel."), Muted(), 0.78f);
        Button(kRight + 20.0f, 470.0f, cw - 20.0f, RR_S("Unload features"), Kind::Unload, false, 0, 38.0f);
    } else if (g_subpage == 1) {
        char count[48]{};
        Row(kLeft + 10.0f, 216.0f, cw, RR_S("Game state"), g_status.hasLocalPlayer ? RR_S("IN MATCH").c_str() : RR_S("WAITING").c_str(),
            g_status.hasLocalPlayer ? Accent() : Color(250, 194, 84));
        Row(kLeft + 10.0f, 254.0f, cw, RR_S("Main-thread loop"), g_status.unityUpdateHookActive ? RR_S("CONNECTED").c_str() : RR_S("WAITING").c_str(),
            g_status.unityUpdateHookActive ? Accent() : Muted());
        Row(kLeft + 10.0f, 292.0f, cw, RR_S("View capture"), g_status.espCameraSynchronized.load() ? RR_S("SYNCED").c_str() : RR_S("FALLBACK").c_str());
        std::snprintf(count, sizeof(count), "%d", g_status.espEntityCount);
        Row(kLeft + 10.0f, 330.0f, cw, RR_S("Tracked actors"), count);
        std::snprintf(count, sizeof(count), "%u", g_status.espSkeletonCount.load());
        Row(kLeft + 10.0f, 368.0f, cw, RR_S("Skeletons"), count);
        const auto visibility = target_visibility::GetDiagnostics();
        Row(kLeft + 10.0f, 406.0f, cw, RR_S("Obstacle trace"), visibility.ready ? RR_S("READY").c_str() : RR_S("WAITING").c_str(),
            visibility.ready ? Accent() : Muted());
        char visibilityDetail[240]{};
        std::snprintf(visibilityDetail, sizeof(visibilityDetail), "%s: %s",
            target_visibility::StageName(visibility.stage), visibility.detail);
        Wrapped(kLeft + 20.0f, 452.0f, cw - 20.0f, visibilityDetail, Muted(), 0.71f);

        const auto aim = aim_control::GetDiagnostics();
        const auto silent = silent_aim::GetDiagnostics();
        Row(kRight + 10.0f, 216.0f, cw, RR_S("Renderer"), g_status.dxgiHookActive ? RR_S("CONNECTED").c_str() : RR_S("WAITING").c_str(),
            g_status.dxgiHookActive ? Accent() : Muted());
        Row(kRight + 10.0f, 254.0f, cw, RR_S("Aim hook"), aim.hooked ? RR_S("CONNECTED").c_str() : RR_S("WAITING").c_str(),
            aim.hooked ? Accent() : Muted());
        Row(kRight + 10.0f, 292.0f, cw, RR_S("Shot hook"), silent.hooked ? RR_S("CONNECTED").c_str() : RR_S("WAITING").c_str(),
            silent.hooked ? Accent() : Muted());
        std::snprintf(count, sizeof(count), "%llu", static_cast<unsigned long long>(g_status.presentCount.load()));
        Row(kRight + 10.0f, 330.0f, cw, RR_S("Presented frames"), count);
        std::snprintf(count, sizeof(count), "%llu", static_cast<unsigned long long>(silent.redirected));
        Row(kRight + 10.0f, 368.0f, cw, RR_S("Redirected shots"), count);
        std::snprintf(count, sizeof(count), "%llu", static_cast<unsigned long long>(visibility.queries));
        Row(kRight + 10.0f, 406.0f, cw, RR_S("Obstacle queries"), count);
        Row(kRight + 10.0f, 444.0f, cw, RR_S("Fault guard"), il2cpp::g_guardInvokeFn.load() ? RR_S("STACK-LIVE VEH").c_str() : RR_S("PAGED SAFE").c_str(), Accent());
    } else {
        Toggle(kLeft + 10.0f, 214.0f, cw, RR_S("Prefer data hooks"), g_cfg.preferDataHooksOnly);
        Toggle(kLeft + 10.0f, 254.0f, cw, RR_S("Allow inline fallbacks"), g_cfg.allowInlineFallbacks);
        Wrapped(kLeft + 20.0f, 314.0f, cw - 20.0f, RR_S("Runtime hook strategy switches are session-only and excluded from saved profiles."), Muted(), 0.78f);

        Row(kRight + 10.0f, 216.0f, cw, RR_S("Launch mode"), g_cfg.protectedLaunch ? RR_S("PROTECTED (EAC)").c_str() : RR_S("DIRECT").c_str(),
            g_cfg.protectedLaunch ? Accent() : Muted());
        Row(kRight + 10.0f, 256.0f, cw, RR_S("EOS startup guard"),
            g_status.eosStartupPatched ? RR_S("APPLIED").c_str() : (g_cfg.guardEosAntiCheatStartup && g_status.eacGuardHooksActive ? RR_S("ARMED").c_str() : RR_S("INACTIVE").c_str()));
        Row(kRight + 10.0f, 296.0f, cw, RR_S("Integrity callbacks"), g_cfg.guardIntegrityCallbacks ? RR_S("GUARDED").c_str() : RR_S("UNCHANGED").c_str());
        Row(kRight + 10.0f, 336.0f, cw, RR_S("Security callbacks"), g_cfg.guardSecurityViolation ? RR_S("GUARDED").c_str() : RR_S("UNCHANGED").c_str());
        Row(kRight + 10.0f, 376.0f, cw, RR_S("Actor reports"), g_cfg.sanitizePlayerReport ? RR_S("FILTERED").c_str() : RR_S("UNCHANGED").c_str());
    }
    Banner("Keyboard navigation", "Tab moves focus. Enter or Space activates. Left and Right adjust sliders and choices.");
}

// ---------------------------------------------------------------------------
// Layout, animations, input handling
// ---------------------------------------------------------------------------

void Layout() {
    const float width = static_cast<float>((std::max)(1, renderer::GetScreenWidth()));
    const float height = static_cast<float>((std::max)(1, renderer::GetScreenHeight()));
    const float fit = (std::min)((width - 24.0f) / kWidth, (height - 24.0f) / kHeight);
    g_scale = (std::max)(0.15f, (std::min)(std::clamp(g_cfg.uiScale, 0.7f, 1.6f), fit));
    if (!g_positioned) {
        g_x = (width - kWidth * g_scale) * 0.5f;
        g_y = (height - kHeight * g_scale) * 0.5f;
        g_positioned = true;
    }
    g_x = std::clamp(g_x, 0.0f, (std::max)(0.0f, width - kWidth * g_scale));
    g_y = std::clamp(g_y, 0.0f, (std::max)(0.0f, height - kHeight * g_scale));
}

void UpdateAnimations() {
    const auto now = std::chrono::steady_clock::now();
    const std::chrono::duration<float, std::milli> elapsed = now - g_animationTime;
    g_frameMs = (std::min)(elapsed.count(), 100.0f);
#ifdef RR_RENDERER_TESTING
    if (g_testFrameMs >= 0) g_frameMs = g_testFrameMs;
#endif
    g_animationTime = now;
    g_menuReveal = std::clamp(g_menuReveal + g_frameMs / (g_cfg.menuOpen ? 185.0f : -125.0f), 0.0f, 1.0f);
    static int previousPage = -1, previousTab = -1;
    if (previousPage != g_page || previousTab != g_subpage) {
        g_pageProgress = previousPage < 0 ? 1.0f : 0.0f;
        previousPage = g_page;
        previousTab = g_subpage;
        g_motion.fill({});
    }
    g_pageProgress = (std::min)(1.0f, g_pageProgress + g_frameMs / 205.0f);
    g_drawOffsetY = 10 * (1 - SmoothStep(g_menuReveal));
}

void SetSliderValue(float* target, float value, float low, float high) {
    *target = std::clamp(value, low, high);
    if (target == &g_walkCycle) g_walkPlaying = false;
    if (target == &g_cfg.uiAccentHue || target == &g_cfg.uiAccentSaturation || target == &g_cfg.uiAccentValue)
        g_cfg.uiAccentPreset = 5;
}
void ApplySlider(float x) {
    if (!g_slider) return;
    const float fraction = std::clamp((x - g_sliderX) / g_sliderWidth, 0.0f, 1.0f);
    SetSliderValue(g_slider, g_sliderMin + fraction * (g_sliderMax - g_sliderMin), g_sliderMin, g_sliderMax);
}
void CancelCapture(HWND window) {
    g_dragWindow = false; g_slider = nullptr; g_keyCapture = nullptr;
    g_keyCaptureMouseRejected = false;
    if (window && GetCapture() == window) ReleaseCapture();
}
void ResetPolledInput(HWND window) {
    CancelCapture(g_polledWindow ? g_polledWindow : window);
    g_polledWindow = window;
    g_previousKeys.fill(false);
    g_keyRepeatAt.fill(0);
    g_pollFocused = false;
    g_hoverX = g_hoverY = -100.0f;
}
bool IsMouseKey(int key) {
    return key == VK_LBUTTON || key == VK_RBUTTON || key == VK_MBUTTON ||
        key == VK_XBUTTON1 || key == VK_XBUTTON2;
}
void DispatchPolledButton(HWND window, int key, LPARAM point) {
    switch (key) {
        case VK_LBUTTON: HandleWindowMessage(window, WM_LBUTTONDOWN, MK_LBUTTON, point); break;
        case VK_RBUTTON: HandleWindowMessage(window, WM_RBUTTONDOWN, MK_RBUTTON, point); break;
        case VK_MBUTTON: HandleWindowMessage(window, WM_MBUTTONDOWN, MK_MBUTTON, point); break;
        case VK_XBUTTON1: HandleWindowMessage(window, WM_XBUTTONDOWN, MAKEWPARAM(MK_XBUTTON1, XBUTTON1), point); break;
        case VK_XBUTTON2: HandleWindowMessage(window, WM_XBUTTONDOWN, MAKEWPARAM(MK_XBUTTON2, XBUTTON2), point); break;
        default: break;
    }
}

void ProcessInputSnapshot(HWND window, const InputSnapshot& snapshot) {
    std::lock_guard<std::recursive_mutex> lock(g_mutex);
    if (g_polledWindow != window) ResetPolledInput(window);
    const auto previous = g_previousKeys;
    g_previousKeys = snapshot.down;
    if (!window || !snapshot.focused) {
        CancelCapture(window);
        g_pollFocused = false;
        g_keyRepeatAt.fill(0);
        g_hoverX = g_hoverY = -100.0f;
        return;
    }
    if (snapshot.pointerValid) g_lastPointer = snapshot.cursor;
    if (!g_pollFocused) {
        g_pollFocused = true;
        g_keyRepeatAt.fill(0);
        return;
    }
    struct DispatchScope {
        DispatchScope(bool shift) { g_dispatchingPoll = true; g_polledShift = shift; }
        ~DispatchScope() { g_dispatchingPoll = false; }
    } dispatch(snapshot.down[VK_SHIFT] || snapshot.down[VK_LSHIFT] || snapshot.down[VK_RSHIFT]);
    const auto pressed = [&](int key) {
        return key > 0 && key < 255 && snapshot.down[static_cast<size_t>(key)] &&
            !previous[static_cast<size_t>(key)];
    };
    const LPARAM point = MAKELPARAM(g_lastPointer.x, g_lastPointer.y);
    const bool capturingKey = g_cfg.menuOpen && g_keyCapture;
    if (capturingKey) {
        for (int key = 1; key < 255; ++key) {
            if (!pressed(key)) continue;
            if (IsMouseKey(key)) DispatchPolledButton(window, key, point);
            else HandleWindowMessage(window, WM_KEYDOWN, static_cast<WPARAM>(key), 0);
            break;
        }
    } else {
        const bool toggle = pressed(g_cfg.toggleMenuKey) || pressed(VK_F4);
        if (toggle) HandleWindowMessage(window, WM_KEYDOWN,
            static_cast<WPARAM>(pressed(VK_F4) ? VK_F4 : g_cfg.toggleMenuKey), 0);
        if (pressed(g_cfg.unloadKey) && g_cfg.unloadKey != g_cfg.toggleMenuKey && g_cfg.unloadKey != VK_F4)
            HandleWindowMessage(window, WM_KEYDOWN, static_cast<WPARAM>(g_cfg.unloadKey), 0);
        constexpr int navigationKeys[] = {VK_TAB, VK_LEFT, VK_RIGHT, VK_RETURN, VK_SPACE, VK_ESCAPE};
        for (const int key : navigationKeys) {
            if (key == g_cfg.toggleMenuKey || key == g_cfg.unloadKey) continue;
            const size_t index = static_cast<size_t>(key);
            if (!snapshot.down[index]) { g_keyRepeatAt[index] = 0; continue; }
            if (pressed(key)) {
                g_keyRepeatAt[index] = snapshot.timeMs + 350;
                HandleWindowMessage(window, WM_KEYDOWN, static_cast<WPARAM>(key), 0);
            } else if ((key == VK_TAB || key == VK_LEFT || key == VK_RIGHT) &&
                g_keyRepeatAt[index] && snapshot.timeMs >= g_keyRepeatAt[index]) {
                g_keyRepeatAt[index] = snapshot.timeMs + 45;
                HandleWindowMessage(window, WM_KEYDOWN, static_cast<WPARAM>(key), static_cast<LPARAM>(0x40000000));
            }
        }
    }
    RECT client{};
    const bool inside = snapshot.pointerValid && GetClientRect(window, &client) &&
        snapshot.cursor.x >= client.left && snapshot.cursor.y >= client.top &&
        snapshot.cursor.x < client.right && snapshot.cursor.y < client.bottom;
    if (snapshot.pointerValid && (inside || g_dragWindow || g_slider))
        HandleWindowMessage(window, WM_MOUSEMOVE, snapshot.down[VK_LBUTTON] ? MK_LBUTTON : 0, point);
    else g_hoverX = g_hoverY = -100.0f;
    if (!capturingKey && inside && pressed(VK_LBUTTON))
        DispatchPolledButton(window, VK_LBUTTON, point);
    if (previous[VK_LBUTTON] && !snapshot.down[VK_LBUTTON])
        HandleWindowMessage(window, WM_LBUTTONUP, 0, point);
}

void Activate(const Zone& zone, HWND window, float pixelX, int direction = 1) {
    switch (zone.kind) {
        case Kind::Navigation:
            g_pageSubpages[static_cast<size_t>(g_page)] = g_subpage;
            g_page = zone.argument;
            g_subpage = g_pageSubpages[static_cast<size_t>(g_page)];
            if (g_page == 7) g_subpage = std::clamp(g_cfg.characterModel, 0, models::kSelectionCount - 1);
            g_cargoFilterOpen = false;
            g_focus = -1;
            g_zoneCount = 0;
            break;
        case Kind::EspStyle:
            g_pageSubpages[static_cast<size_t>(g_page)] = g_subpage;
            g_page = 3; g_subpage = 1; g_pageSubpages[3] = 1;
            g_cargoFilterOpen = false;
            g_focus = -1;
            g_zoneCount = 0;
            break;
        case Kind::Subpage:
            g_subpage = zone.argument; g_pageSubpages[static_cast<size_t>(g_page)] = g_subpage; g_focus = -1;
            g_cargoFilterOpen = false;
            g_zoneCount = 0;
            // The Models page tabs are the live model selector.
            if (g_page == 7) g_cfg.characterModel = std::clamp(g_subpage, 0, models::kSelectionCount - 1);
            break;
        case Kind::Close:
            g_cargoFilterOpen = false;
            g_cfg.menuOpen = false;
            CancelCapture(window);
            break;
        case Kind::Toggle:
            *static_cast<bool*>(zone.value) = !*static_cast<bool*>(zone.value);
            if (zone.value == &g_cfg.skinChangerEnabled ||
                zone.value == &g_cfg.skinForceShowMask ||
                zone.value == &g_cfg.skinForceShowBag) {
                skinchanger::NotifySelectionChanged();
            }
            break;
        case Kind::Choice: { auto& value = *static_cast<int*>(zone.value); value = (value + direction + zone.argument) % zone.argument; break; }
        case Kind::Bind: g_keyCapture = static_cast<int*>(zone.value); g_keyCaptureMouseRejected = false; break;
        case Kind::Slider:
            g_slider = static_cast<float*>(zone.value); g_sliderMin = zone.low; g_sliderMax = zone.high;
            g_sliderX = g_x + zone.bounds.x * g_scale; g_sliderWidth = zone.bounds.w * g_scale;
            SetCapture(window); ApplySlider(pixelX); break;
        case Kind::Profile: g_profile = zone.argument; break;
        case Kind::Save: settings::Save(g_profile); break;
        case Kind::Load:
            settings::Load(g_profile);
            if (g_page == 7) g_subpage = g_pageSubpages[7] = std::clamp(g_cfg.characterModel, 0, models::kSelectionCount - 1);
            skinchanger::NotifySelectionChanged();
            break;
        case Kind::Reset:
            settings::ResetToDefaults();
            if (g_page == 7) g_subpage = g_pageSubpages[7] = std::clamp(g_cfg.characterModel, 0, models::kSelectionCount - 1);
            skinchanger::NotifySelectionChanged();
            break;
        case Kind::SaveAnchor: noclip::SaveAnchor(); break;
        case Kind::ReturnAnchor: if (g_status.hasSavedAnchor) noclip::RequestTeleport(g_status.anchorPos); break;
        case Kind::SyncServer: noclip::RequestSyncToServer(); break;
        case Kind::SafeDoor: noclip::RequestSafeDoorState(!g_status.safeDoorUnlockedState); break;
        case Kind::Unload: g_unloadRequested.store(true); break;
        case Kind::SkinSelect: {
            const auto cat = static_cast<skinchanger::Category>(std::clamp(g_subpage, 0, 3));
            const int total = static_cast<int>(skinchanger::GetCategoryCount(cat));
            if (zone.argument >= 0 && zone.argument < total) {
                SkinSlotForCategory(cat) = zone.argument;
                if (g_cfg.skinPairCostumes) {
                    if (cat == skinchanger::Category::CostumesMale) {
                        const int eq = skinchanger::FindEquivalentCostumeIndex(cat, zone.argument, skinchanger::Category::CostumesFemale);
                        if (eq >= 0) g_cfg.skinFBodyIndex = eq;
                    } else if (cat == skinchanger::Category::CostumesFemale) {
                        const int eq = skinchanger::FindEquivalentCostumeIndex(cat, zone.argument, skinchanger::Category::CostumesMale);
                        if (eq >= 0) g_cfg.skinBodyIndex = eq;
                    }
                }
                g_cfg.skinChangerEnabled = true;
                skinchanger::NotifySelectionChanged();
            }
            break;
        }
        case Kind::SkinPage: {
            const size_t catIdx = static_cast<size_t>(std::clamp(g_subpage, 0, 3));
            const auto cat = static_cast<skinchanger::Category>(catIdx);
            const int total = static_cast<int>(skinchanger::GetCategoryCount(cat));
            const int pageCount = (std::max)(1, (total + 11) / 12);
            g_skinPages[catIdx] = (g_skinPages[catIdx] + zone.argument + pageCount) % pageCount;
            break;
        }
        case Kind::SkinClearSlot: {
            const auto cat = static_cast<skinchanger::Category>(std::clamp(g_subpage, 0, 3));
            SkinSlotForCategory(cat) = -1;
            skinchanger::NotifySelectionChanged();
            break;
        }
        case Kind::SkinResetAll:
            g_cfg.skinMaskIndex = -1;
            g_cfg.skinBodyIndex = -1;
            g_cfg.skinFBodyIndex = -1;
            g_cfg.skinBagIndex = -1;
            skinchanger::NotifySelectionChanged();
            break;
        case Kind::CargoFilterOpen:
            g_cargoFilterOpen = true;
            g_focus = -1;
            g_zoneCount = 0;
            break;
        case Kind::CargoFilterClose:
            g_cargoFilterOpen = false;
            g_focus = -1;
            g_zoneCount = 0;
            break;
        case Kind::CargoFilterToggleItem:
            if (zone.argument >= 0) {
                const size_t idx = static_cast<size_t>(zone.argument);
                const bool cur = world_esp::IsCargoCatalogSelected(g_cfg, idx);
                world_esp::SetCargoCatalogSelected(g_cfg, idx, !cur);
            }
            break;
        case Kind::CargoFilterAll:
            world_esp::SetAllCargoFilters(g_cfg, true);
            break;
        case Kind::CargoFilterNone:
            world_esp::SetAllCargoFilters(g_cfg, false);
            break;
        case Kind::CargoFilterRarity:
            if (zone.argument >= 0 && zone.argument <= 6) {
                world_esp::ToggleRarityCargoFilters(g_cfg, static_cast<uint8_t>(zone.argument));
            }
            break;
        case Kind::CargoFilterPage: {
            const int total = static_cast<int>(world_esp::GetCargoCatalogCount());
            const int pageCount = (std::max)(1, (total + 14) / 15);
            g_cargoFilterPage = (g_cargoFilterPage + zone.argument + pageCount) % pageCount;
            break;
        }
    }
}

void Hud() {
    if (!g_cfg.showHudWatermark) return;
    char seg1[64]{}, seg2[64]{}, seg3[64]{};
    std::snprintf(seg1, sizeof(seg1), "AIM %s", g_cfg.aimbotEnabled ? (g_status.aimLocked ? "LOCK" : "ON") : "OFF");
    std::snprintf(seg2, sizeof(seg2), "VIS %d", g_cfg.espEnabled ? g_status.espEntityCount : 0);
    if (g_cfg.noclipEnabled && g_status.hasServerPos) {
        std::snprintf(seg3, sizeof(seg3), "SYNC %s%.1fm",
            g_status.serverBlocked ? "BLK " : "", g_status.serverDesyncDist);
    } else {
        std::snprintf(seg3, sizeof(seg3), "RIGS %u", g_status.espSkeletonCount.load());
    }
    char full[224]{};
    std::snprintf(full, sizeof(full), "RR %s  |  %s  |  %s  |  %s", kRuntimeVersion, seg1, seg2, seg3);
    const float size = (std::min)(0.74f * g_cfg.uiScale,
        (std::max)(100.0f, static_cast<float>(renderer::GetScreenWidth()) - 80.0f) /
        (std::max)(1.0f, renderer::MeasureTextWidth(full, 1.0f)));
    const float h = renderer::GetTextHeight(size) + 16.0f;
    const float badgeW = renderer::MeasureTextWidth("RR", size) + 12.0f;
    const float restW = renderer::MeasureTextWidth(full + 3, size);
    const float totalW = badgeW + restW + 26.0f;
    const float x = 16.0f, y = 14.0f;

    renderer::DrawRoundedRectFilled(x + 1.0f, y + 2.0f, totalW, h, Radius(8.0f), Color(0, 0, 0, 95));
    renderer::DrawRoundedRectGradientV(x, y, totalW, h, Radius(8.0f), CardTop(), SideBottom());
    renderer::DrawRoundedRectOutline(x, y, totalW, h, Radius(8.0f), 1.0f, Border(175));
    renderer::DrawRectGradientH(x + 6.0f, y, totalW - 12.0f, 1.5f, Accent(220), Accent(0));
    renderer::DrawRoundedRectFilled(x + 6.0f, y + 5.0f, badgeW, h - 10.0f, Radius(4.0f), Accent(235));
    renderer::DrawText(x + 12.0f, y + (h - renderer::GetTextHeight(size)) * 0.5f,
        OnAccent(Accent(235), Side()), "RR", size);
    renderer::DrawText(x + badgeW + 14.0f, y + (h - renderer::GetTextHeight(size)) * 0.5f,
        TextColor(), full + 3, size);
}

bool PageHasActiveFeature(int page) {
    switch (page) {
        case 0: return g_cfg.aimbotEnabled || g_cfg.silentAimEnabled || g_cfg.noRecoil || g_cfg.noSpread;
        case 1: return g_cfg.espEnabled || g_cfg.drawCrosshair || g_cfg.espItems || g_cfg.espCargo || g_cfg.espBases;
        case 2: return g_cfg.noclipEnabled;
        case 6: return g_cfg.instantLootReveal || g_cfg.revealShowItemValue || g_cfg.characterModelSpin;
        case 7: return g_cfg.characterModel != 0;
        case 8: return g_cfg.skinChangerEnabled && (g_cfg.skinMaskIndex >= 0 ||
            g_cfg.skinBodyIndex >= 0 || g_cfg.skinFBodyIndex >= 0 || g_cfg.skinBagIndex >= 0);
        default: return false;
    }
}

constexpr std::array<obf::FixedBlob<char, 64>, 9> kNavigation{
    RR_TBL("Aimbot"), RR_TBL("Visuals"), RR_TBL("Movement"), RR_TBL("Appearance"),
    RR_TBL("Profiles"), RR_TBL("System"), RR_TBL("Tools"), RR_TBL("Models"), RR_TBL("Skins")
};

void Sidebar() {
    Rect(0, 0, kSidebar, kHeight, Side(), kPanelRadius);
    Rect(kSidebar - kPanelRadius, 0, kPanelRadius, kHeight, Side());
    Line(kSidebar, 1, kSidebar, kHeight - 1, Border(110));

    // The two cuts in the mark follow the ridgeline at the foot of the rail.
    Tri(21, 51, 37, 23, 53, 51, Accent());
    Tri(29, 51, 37, 37, 45, 51, Side());
    Tri(44, 43, 51, 31, 62, 51, Accent(165));
    Tri(44, 43, 62, 51, 49, 51, Accent(165));
    StrongText(71, 23, "Overlay", TextColor(), 1.26f);

    constexpr int order[] = {0, 1, 2, 6, 7, 8, 3, 4, 5};
    constexpr float positions[] = {80, 114, 148, 316, 356, 396, 182, 216, 250};
    auto navHeight = [](int page) { return (page == 3 || page == 4 || page == 5) ? 38.0f : 33.0f; };
    StrongText(26, 60, "Gameplay", Muted(), 0.76f);
    StrongText(26, 294, "Preferences", Muted(), 0.76f);
    static float selection = positions[0];
    selection = Approach(selection, positions[g_page], 42);
    Rect(12, selection, kSidebar - 24, navHeight(g_page), Accent(27), 8);
    for (const int page : order) {
        const float h = navHeight(page);
        const Bounds area{12, positions[page], kSidebar - 24, h};
        const auto motion = Animate(&kNavigation[page], Hover(area));
        const bool active = page == g_page;
        if (!active && motion.hover > 0.01f)
            Rect(area.x, area.y, area.w, area.h, Accent(static_cast<int>(17 * motion.hover)), 8);
        const auto ink = active ? Accent() : appearance::BlendOver(
            appearance::WithAlpha(TextColor(), static_cast<int>(255 * motion.hover)), Muted());
        constexpr MenuIcons::Icon icons[] = {MenuIcons::Target, MenuIcons::Eye, MenuIcons::Move,
            MenuIcons::Palette, MenuIcons::Layers, MenuIcons::Sliders, MenuIcons::Case, MenuIcons::Figure, MenuIcons::Mask};
        Icon(icons[page], 35, area.y + h * 0.5f, 19, ink);
        const auto label = kNavigation[page].Dec();
        const float textY = area.y + (h - renderer::GetTextHeight(0.92f)) * 0.5f - 1.0f;
        if (active) StrongText(56, textY, label.c_str(), ink, 0.92f);
        else Text(56, textY, label.c_str(), ink, 0.92f);
        if (PageHasActiveFeature(page)) Dot(area.x + area.w - 14, area.y + h * 0.5f, 2.5f, Accent());
        Add(area, Kind::Navigation, nullptr, page);
    }

    static const Landscape landscape;
    static float pan = 0;
    pan = Approach(pan, (selection - positions[0]) / (positions[5] - positions[0]), 140);
    constexpr float crop = (kSidebar - 2) * 2 / Landscape::width;
    const float u = (1 - crop) * (0.18f + 0.64f * pan);
    // Shorter landscape strip under the taller eight-entry navigation list.
    renderer::DrawImageRgba(landscape.pixels.data(), Landscape::width, Landscape::height,
        g_x + g_scale, g_y + DrawY(444) * g_scale, (kSidebar - 2) * g_scale, 108 * g_scale,
        u, 0.21f, u + crop, 0.785f, Accent(IsLightTheme() ? 175 : 235));

    Line(20, 558, kSidebar - 20, 558, Border(110));
    const Bounds profile{12, 565, kSidebar - 24, 48};
    if (Hover(profile)) Rect(profile.x, profile.y, profile.w, profile.h, Accent(18), 8);
    Dot(37, 589, 16, Accent(36), 32);
    Dot(37, 585, 4, Accent(), 20);
    Rect(30, 591, 14, 6, Accent(), 3);
    Text(64, 570, "Profile", Muted(), 0.74f);
    StrongText(64, 587, settings::GetSlotName(g_profile), TextColor(), 0.90f);
    Line(158, 585, 162, 589, Muted(), 1.4f);
    Line(162, 589, 158, 593, Muted(), 1.4f);
    Add(profile, Kind::Navigation, nullptr, 4);
}

void Header() {
    const float travel = 1 - SmoothStep(g_pageProgress);
    const auto headerTitle = kNavigation[g_page].Dec();
    StrongText(kLeft, 23 + 4 * travel, headerTitle.c_str(), TextColor(), 1.63f);
    if (g_page == 1) {
        constexpr const char* tabs[] = {"Characters", "Bullet traces", "World"};
        constexpr float x = kContentRight - 462, width = 94;
        static float index = 0;
        index = Approach(index, static_cast<float>(g_subpage), 42);
        Rect(x - 3, 21, 3 * width + 6, 38, Field(), 9);
        Rect(x + index * width, 24, width, 32, Accent(34), 7);
        for (int i = 0; i < 3; ++i) {
            const Bounds tab{x + width * i, 24, width - 1, 32};
            const auto ink = g_subpage == i ? Accent() : (Hover(tab) ? TextColor() : Muted());
            StrongText(tab.x + (width - renderer::MeasureTextWidth(tabs[i], 0.85f)) * 0.5f,
                31, tabs[i], ink, 0.85f);
            Add(tab, Kind::Subpage, nullptr, i);
        }
    }
    const char* session = g_status.hasLocalPlayer ? "In match" : "Standby";
    const auto status = g_status.hasLocalPlayer ? Accent() : Muted();
    const float sessionX = kContentRight - 67 - renderer::MeasureTextWidthRegular(session, 0.85f);
    Dot(sessionX - 12, 40, 3.2f, status);
    Text(sessionX, 31, session, Muted(), 0.85f);
    Line(kContentRight - 46, 31, kContentRight - 46, 49, Border(150));

    const Bounds close{kContentRight - 30, 24, 32, 32};
    const auto hover = Animate("close", Hover(close)).hover;
    Rect(close.x, close.y, close.w, close.h, Border(static_cast<int>(hover * 95)), 7);
    const float cx = close.x + 16, cy = close.y + 16;
    const auto ink = hover > 0.25f ? TextColor() : Muted();
    Icon(MenuIcons::Close, cx, cy, 18, ink);
    Add(close, Kind::Close);
}

void Footer() {
    Line(kLeft, 580, kContentRight, 580, Border(110));
    if (g_keyCapture) {
        Text(kLeft, 592, "Press a key. Esc cancels.", Accent(), 0.79f);
    } else {
        char build[48]{};
        std::snprintf(build, sizeof(build), "%sv%s", g_cfg.protectedLaunch ? RR_S("PROT / ") : "", kRuntimeVersion);
        Text(kLeft, 592, build, Muted(), 0.76f);
    }
    float right = kContentRight;
    const auto hint = [&](const char* key, const char* action) {
        const float width = renderer::MeasureTextWidth(key, 0.69f) + 10;
        right -= renderer::MeasureTextWidthRegular(action, 0.76f);
        Text(right, 592, action, Muted(), 0.76f);
        right -= width + 7;
        Rect(right, 591, width, 19, CardColor(), 4);
        Outline(right, 591, width, 19, Border(170), 4);
        StrongText(right + 5, 593, key, TextColor(), 0.69f);
        right -= 17;
    };
    hint("F4", "Close");
    hint("Enter", "Select");
    hint("Tab", "Focus");
}

void DrawVectorCursor(float x, float y) {
    // Crisp layered vector arrow cursor with dark border and glowing accent core
    Tri(x - 1.0f, y - 1.0f, x - 1.0f, y + 17.5f, x + 13.0f, y + 11.5f, Color(0, 0, 0, 225));
    Tri(x, y, x, y + 15.5f, x + 11.5f, y + 10.5f, TextColor());
    Tri(x + 1.5f, y + 3.0f, x + 1.5f, y + 12.0f, x + 8.0f, y + 9.2f, Accent(235));
}

} // namespace

bool IsCapturingInput() { std::lock_guard<std::recursive_mutex> lock(g_mutex); return g_keyCapture != nullptr; }

bool HasInputFocus(HWND window) {
    DWORD windowProcess = 0, foregroundProcess = 0;
    const HWND foreground = GetForegroundWindow();
    if (window && IsWindow(window) && !IsIconic(window) && foreground) {
        GetWindowThreadProcessId(window, &windowProcess);
        GetWindowThreadProcessId(foreground, &foregroundProcess);
        return windowProcess != 0 && windowProcess == foregroundProcess;
    }
    return false;
}

void PollInput(HWND window) {
    InputSnapshot snapshot;
    snapshot.timeMs = GetTickCount64();
    snapshot.focused = HasInputFocus(window);
    std::array<bool, 256> keysDown{};
    const bool capturing = g_cfg.menuOpen && g_keyCapture;
    rr::input::SnapshotKeys(window, capturing, keysDown, g_cfg.protectedLaunch);
    if (capturing) {
        snapshot.down = keysDown;
    } else {
        const int keys[] = {g_cfg.toggleMenuKey, g_cfg.unloadKey, VK_F4,
            VK_TAB, VK_LEFT, VK_RIGHT, VK_RETURN, VK_SPACE, VK_ESCAPE,
            VK_SHIFT, VK_LSHIFT, VK_RSHIFT,
            VK_LBUTTON, VK_RBUTTON, VK_MBUTTON, VK_XBUTTON1, VK_XBUTTON2};
        for (const int key : keys) {
            if (key > 0 && key < 255)
                snapshot.down[static_cast<size_t>(key)] = keysDown[static_cast<size_t>(key)];
        }
    }
    snapshot.pointerValid = (g_cfg.menuOpen || g_menuReveal > 0.0f) && window &&
        GetCursorPos(&snapshot.cursor) && ScreenToClient(window, &snapshot.cursor);
    ProcessInputSnapshot(window, snapshot);
}

void ResetInput(HWND window) {
    std::lock_guard<std::recursive_mutex> lock(g_mutex);
    ResetPolledInput(window);
}

bool HandleWindowMessage(HWND window, UINT message, WPARAM wParam, LPARAM lParam) {
    std::lock_guard<std::recursive_mutex> lock(g_mutex);
    if (message == WM_CANCELMODE || message == WM_KILLFOCUS || message == WM_CAPTURECHANGED) {
        CancelCapture(window);
        return false;
    }
    if (g_cfg.menuOpen && g_keyCapture) {
        int key = 0;
        if (message == WM_KEYDOWN || message == WM_SYSKEYDOWN) key = static_cast<int>(wParam);
        if (message == WM_LBUTTONDOWN) key = VK_LBUTTON;
        if (message == WM_RBUTTONDOWN) key = VK_RBUTTON;
        if (message == WM_MBUTTONDOWN) key = VK_MBUTTON;
        if (message == WM_XBUTTONDOWN) key = GET_XBUTTON_WPARAM(wParam) == XBUTTON1 ? VK_XBUTTON1 : VK_XBUTTON2;
        if (key) {
            if ((message == WM_KEYDOWN || message == WM_SYSKEYDOWN) && (lParam & 0x40000000)) return true;
            const bool mouseButton = key == VK_LBUTTON || key == VK_RBUTTON || key == VK_MBUTTON ||
                key == VK_XBUTTON1 || key == VK_XBUTTON2;
            if (mouseButton && KeyboardOnlyBinding(g_keyCapture)) { g_keyCaptureMouseRejected = true; return true; }
            if (key != VK_ESCAPE && key < 255) *g_keyCapture = key;
            g_keyCapture = nullptr; g_keyCaptureMouseRejected = false; return true;
        }
    }
    if ((message == WM_KEYDOWN || message == WM_SYSKEYDOWN) && !(lParam & 0x40000000)) {
        const int key = static_cast<int>(wParam);
        if (key == g_cfg.toggleMenuKey || key == VK_F4) {
            g_cfg.menuOpen = !g_cfg.menuOpen;
            if (!g_cfg.menuOpen) CancelCapture(window);
            return true;
        }
        if (key == g_cfg.unloadKey) { g_unloadRequested.store(true); return true; }
    }
    if (!g_cfg.menuOpen) return false;
    Layout();
    if ((message == WM_KEYDOWN || message == WM_SYSKEYDOWN) && g_zoneCount) {
        if (wParam == VK_TAB) {
            g_keyboardFocus = true;
            const int count = static_cast<int>(g_zoneCount);
            const bool backwards = g_dispatchingPoll ? g_polledShift : rr::input::IsThreadShiftDown();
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
                } else if (zone.kind == Kind::Choice) Activate(zone, window, 0.0f, direction);
                return true;
            }
            if (wParam == VK_RETURN || wParam == VK_SPACE) {
                if (!(lParam & 0x40000000) && zone.kind != Kind::Slider) Activate(zone, window, 0.0f);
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
    RECT client{};
    if (!GetClientRect(window, &client)) return false;
    const float px = static_cast<float>(point.x) * static_cast<float>(renderer::GetScreenWidth()) /
        static_cast<float>((std::max)(1L, client.right - client.left));
    const float py = static_cast<float>(point.y) * static_cast<float>(renderer::GetScreenHeight()) /
        static_cast<float>((std::max)(1L, client.bottom - client.top));
    g_hoverX = (px - g_x) / g_scale;
    g_hoverY = (py - g_y) / g_scale;
    if (message == WM_MOUSEWHEEL && g_page == 1 && g_subpage == 2 && g_cargoFilterOpen &&
        In(g_hoverX, g_hoverY, {kLeft, 124.0f, kContentWidth, 436.0f})) {
        const int wheelDelta = GET_WHEEL_DELTA_WPARAM(wParam);
        const int total = static_cast<int>(world_esp::GetCargoCatalogCount());
        const int pageCount = (std::max)(1, (total + 14) / 15);
        if (wheelDelta < 0) g_cargoFilterPage = (g_cargoFilterPage + 1) % pageCount;
        else if (wheelDelta > 0) g_cargoFilterPage = (g_cargoFilterPage + pageCount - 1) % pageCount;
        return true;
    }
    if (message == WM_MOUSEWHEEL && g_page == 8 && In(g_hoverX, g_hoverY, {kLeft, 130.0f, 480.0f, 430.0f})) {
        const int wheelDelta = GET_WHEEL_DELTA_WPARAM(wParam);
        const size_t catIdx = static_cast<size_t>(std::clamp(g_subpage, 0, 3));
        const int total = static_cast<int>(skinchanger::GetCategoryCount(static_cast<skinchanger::Category>(catIdx)));
        const int pageCount = (std::max)(1, (total + 11) / 12);
        if (wheelDelta < 0) g_skinPages[catIdx] = (g_skinPages[catIdx] + 1) % pageCount;
        else if (wheelDelta > 0) g_skinPages[catIdx] = (g_skinPages[catIdx] + pageCount - 1) % pageCount;
        return true;
    }
    if (message == WM_MOUSEMOVE) {
        if (g_dragWindow) { g_x = px - g_dragOffsetX; g_y = py - g_dragOffsetY; Layout(); return true; }
        if (g_slider) { ApplySlider(px); return true; }
    }
    if (message == WM_LBUTTONUP) {
        const bool captured = g_dragWindow || g_slider;
        g_dragWindow = false; g_slider = nullptr;
        if (GetCapture() == window) ReleaseCapture();
        return captured || In(g_hoverX, g_hoverY, {0.0f, 0.0f, kWidth, kHeight});
    }
    if (message == WM_LBUTTONDOWN) {
        for (size_t i = g_zoneCount; i > 0; --i) {
            const auto& zone = g_zones[i - 1];
            if (!In(g_hoverX, g_hoverY, zone.bounds)) continue;
            g_keyboardFocus = false;
            g_focus = static_cast<int>(i - 1);
            if (zone.kind == Kind::Choice) {
                if (In(g_hoverX, g_hoverY, ChoiceArrow(zone.bounds, -1))) Activate(zone, window, px, -1);
                else if (In(g_hoverX, g_hoverY, ChoiceArrow(zone.bounds, 1))) Activate(zone, window, px, 1);
            } else Activate(zone, window, px);
            return true;
        }
        if (In(g_hoverX, g_hoverY, {0.0f, 0.0f, kWidth, kHeaderHeight})) {
            g_dragWindow = true; g_dragOffsetX = px - g_x; g_dragOffsetY = py - g_y; SetCapture(window); return true;
        }
    }
    return In(g_hoverX, g_hoverY, {0.0f, 0.0f, kWidth, kHeight});
}

void RenderFrame() {
    ::rr::il2cpp::RunGuarded([]() {
        world_esp::RenderOverlay();
        aimbot::RenderOverlay();
        tools::RenderOverlay();
    });
    std::lock_guard<std::recursive_mutex> lock(g_mutex);
    UpdateAnimations();
    g_zoneCount = 0;
    if (!g_cfg.menuOpen && g_menuReveal <= 0) { Hud(); return; }
    Layout();

    const float panelOffset = g_drawOffsetY;
    const renderer::ScopedOpacity fade(SmoothStep(g_menuReveal));
    Rect(-6, 1, kWidth + 12, kHeight + 10, Color(0, 0, 0, Opacity(32)), kPanelRadius);
    Rect(-2, 2, kWidth + 4, kHeight + 3, Color(0, 0, 0, Opacity(65)), kPanelRadius);
    Rect(0, 0, kWidth, kHeight, Surface(), kPanelRadius);
    Sidebar();
    Outline(0, 0, kWidth, kHeight, Border(143), kPanelRadius);
    Header();

    const float progress = SmoothStep(g_pageProgress);
    g_drawOffsetY = panelOffset + kBodyOffset + 8 * (1 - progress);
    {
        const renderer::ScopedOpacity transition(0.55f + 0.45f * progress);
        switch (g_page) {
            case 0: AimPage(); break;
            case 1: EspPage(); break;
            case 2: MovementPage(); break;
            case 3: AppearancePage(); break;
            case 4: ProfilesPage(); break;
            case 5: SystemPage(); break;
            case 6: ToolsPage(); break;
            case 7: ModelsPage(); break;
            case 8: SkinsPage(); break;
            default: break;
        }
    }
    g_drawOffsetY = panelOffset;
    Footer();

    // Bounds are recorded in panel coordinates, including transition offsets.
    g_drawOffsetY = 0;
    if (g_keyboardFocus && g_focus >= 0 && static_cast<size_t>(g_focus) < g_zoneCount) {
        const auto& zone = g_zones[static_cast<size_t>(g_focus)];
        const auto r = zone.kind == Kind::Choice ? ChoiceField(zone.bounds) : zone.bounds;
        Outline(r.x - 2.0f, r.y - 2.0f, r.w + 4.0f, r.h + 4.0f, Accent(215), kFieldRadius, 1.3f);
    }

    // Crisp vector software cursor when Unity hides the hardware pointer
    CURSORINFO cursor{sizeof(CURSORINFO)};
    const bool nativeCursor = GetCursorInfo(&cursor) && (cursor.flags & CURSOR_SHOWING);
    if (g_cfg.menuOpen && !nativeCursor && g_hoverX >= 0.0f && g_hoverY >= 0.0f &&
        g_hoverX < kWidth && g_hoverY < kHeight) {
        DrawVectorCursor(g_hoverX, g_hoverY);
    }
}

#ifdef RR_RENDERER_TESTING
namespace testing {
void SetFrameDelta(float elapsedMs) { g_testFrameMs = elapsedMs; }
void PollInput(HWND window, const InputSnapshot& snapshot) { ProcessInputSnapshot(window, snapshot); }
void ResetInput(HWND window) { rr::menu::ResetInput(window); }
bool CopyBounds(Bounds bounds, float* rectangle) {
    if (!rectangle) return false;
    rectangle[0] = g_x + bounds.x * g_scale; rectangle[1] = g_y + bounds.y * g_scale;
    rectangle[2] = bounds.w * g_scale; rectangle[3] = bounds.h * g_scale;
    return true;
}
bool ControlBounds(const void* target, float* rectangle) {
    std::lock_guard<std::recursive_mutex> lock(g_mutex);
    for (size_t i = 0; i < g_zoneCount; ++i)
        if (g_zones[i].value == target && target) return CopyBounds(g_zones[i].bounds, rectangle);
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
    for (size_t i = 0; i < g_zoneCount; ++i)
        if (g_zones[i].kind == Kind::Navigation && g_zones[i].argument == page)
            return CopyBounds(g_zones[i].bounds, rectangle);
    return false;
}
bool SubpageBounds(int page, float* rectangle) {
    std::lock_guard<std::recursive_mutex> lock(g_mutex);
    for (size_t i = 0; i < g_zoneCount; ++i)
        if (g_zones[i].kind == Kind::Subpage && g_zones[i].argument == page)
            return CopyBounds(g_zones[i].bounds, rectangle);
    return false;
}
bool ReadWalkPreview(float* playBounds, float* trackBounds, bool& playing, float& cycle) {
    std::lock_guard<std::recursive_mutex> lock(g_mutex);
    playing = g_walkPlaying;
    cycle = g_walkCycle;
    return ControlBounds(&g_walkPlaying, playBounds) && ControlBounds(&g_walkCycle, trackBounds);
}
void PanelBounds(float* rectangle) {
    std::lock_guard<std::recursive_mutex> lock(g_mutex);
    Layout(); CopyBounds({0.0f, 0.0f, kWidth, kHeight}, rectangle);
}
}
#endif

} // namespace rr::menu
