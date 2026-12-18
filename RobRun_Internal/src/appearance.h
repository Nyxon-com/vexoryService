#pragma once
#include "config.h"
#include "esp_geometry.h"
#include <algorithm>
#include <cmath>

namespace rr::appearance {

inline constexpr uint32_t Rgb(int r, int g, int b, int alpha = 255) {
    return static_cast<uint32_t>(std::clamp(r, 0, 255)) |
        (static_cast<uint32_t>(std::clamp(g, 0, 255)) << 8) |
        (static_cast<uint32_t>(std::clamp(b, 0, 255)) << 16) |
        (static_cast<uint32_t>(std::clamp(alpha, 0, 255)) << 24);
}

struct MenuPalette {
    uint32_t surface, sidebar, card, field, border, text, muted;
};

inline constexpr MenuPalette kMidnightPalette{
    Rgb(18, 19, 25), Rgb(23, 24, 32), Rgb(30, 31, 40), Rgb(22, 23, 30),
    Rgb(67, 69, 84), Rgb(241, 242, 249), Rgb(170, 172, 190)
};
inline constexpr MenuPalette kGraphitePalette{
    Rgb(23, 24, 25), Rgb(29, 30, 31), Rgb(37, 38, 40), Rgb(28, 29, 30),
    Rgb(83, 84, 86), Rgb(246, 245, 240), Rgb(177, 178, 179)
};
inline constexpr MenuPalette kLightPalette{
    Rgb(243, 244, 249), Rgb(232, 234, 243), Rgb(255, 255, 255), Rgb(243, 244, 249),
    Rgb(184, 188, 206), Rgb(31, 32, 46), Rgb(83, 86, 108)
};

inline constexpr uint32_t ShiftTone(uint32_t color, int delta) {
    const int r = static_cast<int>(color & 0xFFu) + delta;
    const int g = static_cast<int>((color >> 8) & 0xFFu) + delta;
    const int b = static_cast<int>((color >> 16) & 0xFFu) + delta;
    const int a = static_cast<int>((color >> 24) & 0xFFu);
    return Rgb(r, g, b, a);
}

inline constexpr const MenuPalette& MenuTheme(int theme) {
    if (theme == 2) return kLightPalette;
    if (theme == 1) return kGraphitePalette;
    return kMidnightPalette;
}

inline uint32_t Hsv(float hue, float saturation, float value, int alpha = 255) {
    if (!std::isfinite(hue) || !std::isfinite(saturation) || !std::isfinite(value)) return Rgb(180, 190, 205, alpha);
    hue = std::fmod(std::fmod(hue, 360.0f) + 360.0f, 360.0f) / 60.0f;
    saturation = std::clamp(saturation, 0.0f, 1.0f);
    value = std::clamp(value, 0.0f, 1.0f);
    const float c = value * saturation;
    const float x = c * (1.0f - std::fabs(std::fmod(hue, 2.0f) - 1.0f));
    float r = 0, g = 0, b = 0;
    if (hue < 1) { r = c; g = x; }
    else if (hue < 2) { r = x; g = c; }
    else if (hue < 3) { g = c; b = x; }
    else if (hue < 4) { g = x; b = c; }
    else if (hue < 5) { r = x; b = c; }
    else { r = c; b = x; }
    const float m = value - c;
    return Rgb(static_cast<int>(std::lround((r + m) * 255)),
        static_cast<int>(std::lround((g + m) * 255)), static_cast<int>(std::lround((b + m) * 255)), alpha);
}
inline uint32_t Accent(int alpha = 255) {
    constexpr float hues[] = {176.0f, 198.0f, 264.0f, 36.0f, 344.0f};
    if (g_cfg.uiAccentPreset >= 0 && g_cfg.uiAccentPreset < 5)
        return Hsv(hues[g_cfg.uiAccentPreset], 0.78f, 0.96f, alpha);
    return Hsv(g_cfg.uiAccentHue, g_cfg.uiAccentSaturation, g_cfg.uiAccentValue, alpha);
}
inline uint32_t WithAlpha(uint32_t color, int alpha) {
    return (color & 0x00FFFFFFu) | (static_cast<uint32_t>(std::clamp(alpha, 0, 255)) << 24);
}
inline uint32_t BlendOver(uint32_t foreground, uint32_t background) {
    const float alpha = static_cast<float>(foreground >> 24) / 255.0f;
    const auto channel = [=](int shift) {
        const float first = static_cast<float>((foreground >> shift) & 255u);
        const float second = static_cast<float>((background >> shift) & 255u);
        return static_cast<int>(std::lround(first * alpha + second * (1.0f - alpha)));
    };
    return Rgb(channel(0), channel(8), channel(16));
}
inline float RelativeLuminance(uint32_t color) {
    const auto linear = [=](int shift) {
        const float value = static_cast<float>((color >> shift) & 255u) / 255.0f;
        return value <= 0.04045f ? value / 12.92f : std::pow((value + 0.055f) / 1.055f, 2.4f);
    };
    return 0.2126f * linear(0) + 0.7152f * linear(8) + 0.0722f * linear(16);
}
inline float ContrastRatio(uint32_t first, uint32_t second) {
    const float a = RelativeLuminance(first), b = RelativeLuminance(second);
    return ((std::max)(a, b) + 0.05f) / ((std::min)(a, b) + 0.05f);
}
// The interface adapts a display color only; overlay colors and stored HSV stay raw.
inline uint32_t InterfaceAccent(uint32_t backdrop, int alpha = 255) {
    if (g_cfg.uiAccentPreset == 2 && g_cfg.uiTheme != 2) return Rgb(177, 161, 255, alpha);
    struct Cache { uint32_t raw = 0, backdrop = 0, readable = 0; bool valid = false; };
    // Not thread_local: see aimbot.cpp. This image is manually mapped without
    // a TLS directory, so __declspec(thread) dereferences the host's TLS slot.
    static Cache cache;
    const uint32_t raw = Accent();
    backdrop = WithAlpha(backdrop, 255);
    if (!cache.valid || cache.raw != raw || cache.backdrop != backdrop) {
        const auto readable = [=](uint32_t color) {
            // Capture fields use the strongest tinted background behind accent text.
            return ContrastRatio(color, BlendOver(WithAlpha(color, 42), backdrop)) >= 4.6f;
        };
        uint32_t color = raw;
        const int endpoint = RelativeLuminance(backdrop) > 0.5f ? 0 : 255;
        for (int step = 1; step <= 32 && !readable(color); ++step) {
            const float mix = static_cast<float>(step) / 32.0f;
            const auto channel = [=](int shift) {
                const float value = static_cast<float>((raw >> shift) & 255u);
                return static_cast<int>(std::lround(value + (static_cast<float>(endpoint) - value) * mix));
            };
            color = Rgb(channel(0), channel(8), channel(16));
        }
        cache = {raw, backdrop, color, true};
    }
    return WithAlpha(cache.readable, alpha);
}
inline uint32_t InterfaceOnAccent(uint32_t fill) {
    const uint32_t dark = Rgb(0, 0, 0), light = Rgb(255, 255, 255);
    return ContrastRatio(dark, fill) >= ContrastRatio(light, fill) ? dark : light;
}
inline uint32_t RoleColor(int role, bool ally) {
    if (!g_cfg.espCustomColors) return esp::RoleColor(role, ally);
    const float hue = ally ? g_cfg.espAllyHue : role == 3 ? g_cfg.espPoliceHue :
        (role == 2 || role == 5) ? g_cfg.espCriminalHue : g_cfg.espNeutralHue;
    return Hsv(hue, ally || role == 3 || role == 2 || role == 5 ? 0.72f : 0.30f, 0.96f, 240);
}
} // namespace rr::appearance
